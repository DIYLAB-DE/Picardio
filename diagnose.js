/** Liest ausschließlich technische Touchmeldungen. Kein Flashen, kein Reset und keine Befehle an die Anwendung. */
import { RADIO_KENNUNGEN, istRadioAnschluss } from "./kern.js";
import { text } from "./texte.js";

/** Verwirft Radio-, Datei- und Netzwerkmeldungen aus dem gemeinsam genutzten Diagnosekanal. */
export function touchZeile(zeile) {
  return /^(Firmware:|Touch:|Touchprobe:|Boardzuordnung:|Keine bestätigte Boardrevision\.|TOUCH |Display:|Speicher:)/.test(zeile);
}

export function starteDiagnose() {
  const el = (id) => document.getElementById(id);
  let sprache = navigator.language.toLowerCase().startsWith("de") ? "de" : "en";
  let status = "diagnose.bereit";
  let laeuft = false;
  let reader = null;
  let log = "";
  const uebersetze = () => {
    document.documentElement.lang = sprache;
    document.title = `Picardio: ${text(sprache, "diagnose.titel")}`;
    for (const element of document.querySelectorAll("[data-i18n]")) element.textContent = text(sprache, element.dataset.i18n);
    el("status").textContent = text(sprache, status);
  };
  const melde = (schluessel) => { status = schluessel; uebersetze(); };
  el("sprache").addEventListener("click", () => { sprache = sprache === "de" ? "en" : "de"; uebersetze(); });
  el("lesen").addEventListener("click", async () => {
    if (laeuft) return;
    laeuft = true;
    el("lesen").disabled = true;
    el("zurueck").hidden = true;
    let port = null;
    let offen = false;
    try {
      port = await navigator.serial.requestPort({ filters: RADIO_KENNUNGEN });
      if (!istRadioAnschluss(port.getInfo())) throw new Error("USB");
      await port.open({ baudRate: 115200 });
      offen = true;
      await port.setSignals({ dataTerminalReady: true, requestToSend: false });
      reader = port.readable.getReader();
      el("trennen").disabled = false;
      melde("diagnose.aktiv");
      const decoder = new TextDecoder();
      let rest = "";
      while (laeuft) {
        const { value, done } = await reader.read();
        if (done) break;
        rest += decoder.decode(value, { stream: true });
        const zeilen = rest.split("\n");
        rest = zeilen.pop().slice(-2048);
        for (const zeile of zeilen) {
          const sauber = zeile.replace(/\r$/, "");
          if (touchZeile(sauber)) log = (log + sauber + "\n").slice(-50000);
        }
        el("protokoll").textContent = log;
        el("speichern").disabled = !log;
      }
      melde("diagnose.beendet");
    } catch {
      melde("diagnose.fehler");
    } finally {
      if (reader) { reader.releaseLock(); reader = null; }
      if (offen) { try { await port.close(); } catch { /* Ein abgezogenes Gerät ist bereits getrennt. */ } }
      laeuft = false;
      el("lesen").disabled = !("serial" in navigator);
      el("trennen").disabled = true;
      el("zurueck").hidden = false;
    }
  });
  el("trennen").addEventListener("click", async () => {
    laeuft = false;
    if (reader) { try { await reader.cancel(); } catch { /* Der Lesekanal kann bereits beendet sein. */ } }
  });
  el("speichern").addEventListener("click", () => {
    const url = URL.createObjectURL(new Blob([log], { type: "text/plain;charset=utf-8" }));
    const link = document.createElement("a");
    link.href = url;
    link.download = "Picardio-Touchtest.txt";
    link.click();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
  });
  el("lesen").disabled = !("serial" in navigator);
  if (el("lesen").disabled) status = "diagnose.browser";
  uebersetze();
}

if (typeof document !== "undefined" && document.getElementById("lesen")) starteDiagnose();
