/** Zugriff auf das Radio über Web Serial und esptool-js. Nur diese Datei kennt die Bibliothek, die Seite arbeitet mit dem Objekt aus verbindeGeraet(). */

import { ESPLoader, Transport } from "./esptool-js/bundle.js";
import { CHIP_NAME, FlasherFehler, RADIO_KENNUNGEN, istRadioAnschluss, md5Hex, pruefeBrowser } from "./kern.js";

const ROM_BAUD = 115200; // Geschwindigkeit des ROM-Bootloaders. An der Buchse USB bleibt es dabei: Dort wirkt die Geschwindigkeit nicht, und esptool-js schließt den Anschluss dann nicht für einen Wechsel.
const FLASH_KENNUNG_MIN = 0x12; // Größenbyte der Flashkennung für 256 KB, die Größe ist 2 hoch Kennung
const FLASH_KENNUNG_MAX = 0x19; // Größenbyte für 32 MB
const RESET_MS = 100; // Dauer des Resetpulses über RTS
const LESE_BLOCK = 0x40000; // Bytes je Leseauftrag. esptool-js hängt jedes Paket an ein neues Feld an, kleine Aufträge halten das Kopieren klein.
const SUMMEN_FRIST_MS = 3000; // Wartezeit auf die MD5-Summe nach einem Leseauftrag

function warte(ms) {
  return new Promise((weiter) => setTimeout(weiter, ms));
}

function hex(bytes) {
  return Array.from(bytes, (byte) => byte.toString(16).padStart(2, "0")).join("");
}

/**
 * Liest die Merkmale des Browsers und gibt den Textschlüssel des Hinweises zurück, null für einen zugelassenen Testbrowser. Web Serial gibt es nur über https oder localhost. Die Markennamen nennen nur Browser auf Chromium-Grundlage, Firefox nennt seine Version in der Kennung.
 */
export function browserHinweis() {
  const daten = navigator.userAgentData;
  const firefox = /Firefox\/(\d+)/.exec(navigator.userAgent);
  return pruefeBrowser({
    firefox: firefox ? Number(firefox[1]) : null,
    serial: "serial" in navigator,
    marken: daten?.brands?.map((marke) => marke.brand) ?? null,
    mobil: daten?.mobile ?? /Android|iPhone|iPad|iPod/i.test(navigator.userAgent),
  });
}

/**
 * Lässt den Anschluss wählen, bringt das Gerät in den Download-Modus und liest Chip, Revision, MAC und Flashgröße. Geschrieben wird dabei nichts, esptool-js lädt nur sein Hilfsprogramm in den Arbeitsspeicher.
 * Muss aus einem Klick heraus aufgerufen werden, sonst öffnet der Browser die Anschlussauswahl nicht.
 * @param {{protokoll: (text: string) => void}} optionen Senke für die Meldungen von esptool-js
 * @returns {Promise<object>} Gerät mit chip, revision (Haupt * 100 + Neben, null wenn kein ESP32-S3), mac, flashGroesse in Bytes (null wenn nicht erkannt) sowie lies(), schreibe(), md5(), neustart() und trenne()
 * @throws {FlasherFehler} fehler.keinAnschluss ohne Auswahl, fehler.falscherAnschluss bei einem Anschluss, der nicht zum integrierten USB-Anschluss passt, fehler.verbindung wenn das Gerät nicht antwortet
 */
export async function verbindeGeraet({ protokoll }) {
  let port;
  try {
    // Der Filter lässt in der Auswahl des Browsers nur den integrierten USB-Anschluss zu.
    port = await navigator.serial.requestPort({ filters: RADIO_KENNUNGEN });
  } catch (fehler) {
    // NotFoundError: Auswahl geschlossen, ohne einen Anschluss zu wählen.
    if (fehler?.name === "NotFoundError") throw new FlasherFehler("fehler.keinAnschluss");
    throw fehler;
  }
  // Zweite Sperre, falls ein Browser den Filter nicht anwendet: Ein anderer Anschluss wird gar nicht erst geöffnet, das Gerät daran bleibt ungestört.
  const info = port.getInfo();
  if (!istRadioAnschluss(info)) throw new FlasherFehler("fehler.falscherAnschluss");
  const transport = new Transport(port, false);
  const terminal = { clean() {}, writeLine: (text) => protokoll(`${text}\n`), write: protokoll };
  // esptool-js verwendet für USB-Serial-JTAG die passende Resetfolge in den Download-Modus.
  const lader = new ESPLoader({ transport, baudrate: ROM_BAUD, romBaudrate: ROM_BAUD, terminal, debugLogging: false });

  const trenne = async () => {
    try {
      await transport.disconnect();
    } catch (fehler) {
      protokoll(`Trennen: ${fehler}\n`);
    }
  };
  // RTS zieht den Reset, DTR bleibt aus, sonst startete der Chip erneut im Download-Modus. Beide Leitungen werden in einem Aufruf gesetzt: Transport.setRTS() setzt DTR auf den zuletzt gemerkten Wert, und der steht nach dem Verbinden auf "an".
  const neustart = async () => {
    try {
      await transport.setSignals(false, true);
      await warte(RESET_MS);
      await transport.setSignals(false, false);
    } catch (fehler) {
      protokoll(`Neustart: ${fehler}\n`);
    }
  };

  let revision = null;
  let mac = null;
  let flashGroesse = null;
  try {
    await lader.main();
    if (lader.chip.CHIP_NAME === CHIP_NAME && !lader.secureDownloadMode) {
      revision = (await lader.chip.getMajorChipVersion(lader)) * 100 + (await lader.chip.getMinorChipVersion(lader));
      mac = await lader.chip.readMac(lader);
      const kennung = ((await lader.readFlashId()) >> 16) & 0xff;
      if (kennung >= FLASH_KENNUNG_MIN && kennung <= FLASH_KENNUNG_MAX) flashGroesse = 2 ** kennung;
    }
  } catch (fehler) {
    protokoll(`${fehler}\n`);
    // Der Verbindungsversuch kann den Chip schon in den Download-Modus gebracht haben, ohne Neustart bliebe der Bildschirm dunkel.
    await neustart();
    await trenne();
    throw new FlasherFehler("fehler.verbindung");
  }

  return {
    chip: lader.chip.CHIP_NAME,
    revision,
    mac,
    flashGroesse,
    /**
     * Liest einen Flashbereich und prüft jeden Leseauftrag gegen die MD5-Summe, die das Hilfsprogramm im Gerät über die gesendeten Daten bildet. Dieselbe Prüfung macht esptool beim Lesen.
     * @param {number} adresse Anfang im Flash
     * @param {number} groesse Länge in Bytes
     * @param {(gelesen: number, gesamt: number) => void} [melde] Fortschritt in Bytes
     * @returns {Promise<Uint8Array>}
     * @throws {FlasherFehler} fehler.lesen bei Abbruch, falscher Länge oder falscher Prüfsumme
     */
    async lies(adresse, groesse, melde) {
      const daten = new Uint8Array(groesse);
      try {
        for (let offset = 0; offset < groesse; offset += LESE_BLOCK) {
          const laenge = Math.min(LESE_BLOCK, groesse - offset);
          const teil = await lader.readFlash(adresse + offset, laenge, (paket, gelesen) => melde?.(offset + gelesen, groesse));
          // Nach den Daten sendet das Hilfsprogramm deren MD5-Summe. esptool-js 0.7.1 holt sie nicht ab, sie läge sonst vor der Antwort auf den nächsten Befehl.
          const summe = await transport.read(SUMMEN_FRIST_MS);
          if (teil.length !== laenge || summe.length !== 16 || hex(summe) !== md5Hex(teil)) throw new Error(`Lesen ab 0x${(adresse + offset).toString(16)}: Länge oder Prüfsumme stimmt nicht`);
          daten.set(teil, offset);
        }
      } catch (fehler) {
        protokoll(`${fehler}\n`);
        throw new FlasherFehler("fehler.lesen");
      }
      return daten;
    },
    /**
     * Schreibt die Teile nacheinander, komprimiert und ohne Änderung am Abbildkopf. Vorher gelöscht wird nur der Bereich, den ein Teil selbst belegt.
     * @param {{daten: Uint8Array, adresse: number}[]} teile
     * @param {(index: number, geschrieben: number, gesamt: number) => void} melde Fortschritt je Teil in komprimierten Bytes
     */
    async schreibe(teile, melde) {
      await lader.writeFlash({
        fileArray: teile.map((teil) => ({ data: teil.daten, address: teil.adresse })),
        flashMode: "keep",
        flashFreq: "keep",
        flashSize: "keep",
        eraseAll: false,
        compress: true,
        reportProgress: melde,
      });
    },
    /** MD5 eines Flashbereichs als Kleinbuchstaben-Hex, vom Gerät berechnet. */
    async md5(adresse, groesse) {
      return String(await lader.flashMd5sum(adresse, groesse)).toLowerCase();
    },
    neustart,
    trenne,
  };
}
