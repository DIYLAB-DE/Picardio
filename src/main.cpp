#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "I18n.h"
#include "Project.h"
#include "RadioScreen.h"
#include "LcarsTheme.h"
#include "ServiceConsole.h"
#include "UiCapture.h"
#include "TimeService.h"
#include "WebService.h"
#include <cstring>

namespace
{
    constexpr uint32_t SERIAL_BAUD = 115200; ///< Geschwindigkeit des Diagnosekanals
    constexpr uint32_t TOUCH_INTERVAL_MS = 15;
    constexpr uint32_t LOG_INTERVAL_MS = 5000;
    PicardioDisplay display;
    TouchController touch;
    WifiService wifi;
    TimeService clockTime;
    PeripheralService peripherals;
    RadioService radio;
    SdService sd;
    StationService stations;
    RadioController controller(stations, radio);
    SdController sdPlayer(sd, radio);
    LanguageService language;
    BrightnessService brightness;
    WebScreenshot screenshot;
    uint8_t appliedBrightness = BrightnessService::pwm(BrightnessService::DEFAULT_PERCENT);
    uint8_t appliedRotation = Picardio::DISPLAY_ROTATION;
    RadioScreen screen(display, controller, stations, sdPlayer, sd, language);
    WebService web(wifi, radio, controller, stations, sd, sdPlayer, language, brightness, screenshot);
    ServiceConsole console(wifi, sd, controller, stations, sdPlayer);
    UiCapture capture;
    bool displayReady = false;
    bool touchReady = false;
    uint32_t lastTouchRead = 0;
    uint32_t lastLog = 0;
    TouchPoint lastPoint;
    bool lastPressed = false;
    WifiSnapshot lastWifi;
    RadioSnapshot::State lastRadio = RadioSnapshot::State::Starting;
    uint32_t lastServices = 0;
    SdSnapshot::State lastSd = SdSnapshot::State::Starting;

    void logRadio(const RadioSnapshot &sound)
    {
        Serial.printf("RADIO state=%u generation=%lu volume=%u frames=%lu signal=%lu age=%lu rate=%lu bitrate=%lu station=%d playing=%d peaks=%u,%u name=%s\n",
                      static_cast<unsigned>(sound.state), static_cast<unsigned long>(sound.generation), sound.volume,
                      static_cast<unsigned long>(sound.pcmFrames), static_cast<unsigned long>(sound.nonzeroBlocks),
                      static_cast<unsigned long>(sound.pcmAgeMs), static_cast<unsigned long>(sound.sampleRate),
                      static_cast<unsigned long>(sound.bitRate), sound.stationIndex + 1, sound.playingStationIndex + 1, sound.peakLeft, sound.peakRight, sound.stationName);
        if (sound.source == RadioSnapshot::Source::File)
            Serial.printf("FILE state=%u generation=%lu media=%lu time=%lu duration=%lu path=%s title=%s artist=%s\n", static_cast<unsigned>(sound.state), static_cast<unsigned long>(sound.generation), static_cast<unsigned long>(sound.mediaGeneration), static_cast<unsigned long>(sound.elapsed), static_cast<unsigned long>(sound.duration), sound.filePath, sound.title, sound.artist);
    }

    void logSd(const SdSnapshot &card)
    {
        Serial.printf("SD state=%u card=%llu volume=%llu root_files=%lu root_dirs=%lu sample=%lu probes=%lu limited=%u sample_limited=%u\n",
                      static_cast<unsigned>(card.state), static_cast<unsigned long long>(card.cardBytes),
                      static_cast<unsigned long long>(card.volumeBytes), static_cast<unsigned long>(card.rootFiles),
                      static_cast<unsigned long>(card.rootDirectories), static_cast<unsigned long>(card.sampleBytes),
                      static_cast<unsigned long>(card.probes), card.rootLimited, card.sampleLimited);
    }
}

/** @brief Startet LCARS-Oberfläche und Dienste am zugeordneten Waveshare-Board. */
void setup()
{
    Serial.begin(SERIAL_BAUD);
    delay(350);
    Serial.printf("\n%s - %s\n", Picardio::NAME, Picardio::TAGLINE);
    Serial.printf("Firmware: %s, V1/V2-Teststand\n", Picardio::BUILD_LABEL);
    Serial.printf("Speicher: Flash=%u, PSRAM=%u, PSRAM frei=%u Bytes\n", ESP.getFlashChipSize(), ESP.getPsramSize(), ESP.getFreePsram());
    displayReady = display.init();
    if (displayReady)
    {
        display.setRotation(Picardio::DISPLAY_ROTATION);
        display.setColorDepth(16);
        display.fillScreen(LcarsTheme::BACKGROUND);
        display.setBrightness(appliedBrightness);
    }
    touchReady = touch.begin();
    Serial.printf("Display: init=%u, %d x %d, Drehung=%u Grad\n", displayReady, display.width(), display.height(), Picardio::DISPLAY_ROTATION * 90);
    Serial.printf("Touch: bereit=%u, Treiber=%s, Typ=0x%04X, Koordinaten=%u x %u\n", touchReady, touch.name(), touch.chipType(), touch.width(), touch.height());
    Serial.printf("Touchprobe: V1@0x1A=%s, V2@0x58=%s, Status=%s\n", TouchController::statusName(touch.probeStatus(TouchController::Kind::Cst328)), TouchController::statusName(touch.probeStatus(TouchController::Kind::Cst3530)), TouchController::statusName(touch.status()));
    if (touch.kind() == TouchController::Kind::Cst328)
        Serial.println("Boardzuordnung: Waveshare V1 anhand CST328 am Touchbus 1/3.");
    else if (touch.kind() == TouchController::Kind::Cst3530)
        Serial.println("Boardzuordnung: V2 anhand Adresse und CST3530-Protokoll. Auflösung vorgegeben, Hardwareabnahme offen.");
    else
        Serial.println("Keine bestätigte Boardrevision. Touch-Anbindung prüfen.");
    if (displayReady)
    {
        displayReady = screen.begin(touchReady);
        Serial.printf("UI AA bereit=%u, PSRAM frei=%u Bytes\n", displayReady, ESP.getFreePsram());
        if (displayReady && !capture.begin()) Serial.println("UI IMAGE Speicher nicht verfügbar.");
        if (displayReady && !screenshot.begin()) Serial.println("WEB IMAGE Speicher nicht verfügbar.");
    }
    wifi.begin();
    if (!peripherals.begin()) Serial.println("PERIPHERAL Worker konnte nicht starten.");
    if (!clockTime.begin(wifi, peripherals)) Serial.println("TIME Worker konnte nicht starten.");
    stations.begin();
    sd.begin();
    sdPlayer.begin();
    radio.begin(sd);
    language.begin();
    brightness.begin();
    web.begin();
    Serial.println("PICARDIO READY");
    Serial.println("LCARS-Hauptscreen bereit. Start über Play oder RADIO PLAY, Coverupload über HTTP.");
}

/** @brief Verarbeitet Touch und Dienstzustände und meldet Änderungen an die Diagnose. */
void loop()
{
    const uint32_t now = millis();
    radio.greetOnce(language.snapshot(), sdPlayer.folderState() == SdController::FolderState::Loading);
    console.poll(now);
    sdPlayer.update();
    const int wifiSetup = screen.takeWifiSetupRequest();
    if (wifiSetup) wifi.requestSetup(wifiSetup > 0);
    if (console.takeCaptureRequest())
        if (!displayReady || !screen.frameBuffer() || !capture.request(screen.frameBuffer())) Serial.println("UI IMAGE Nicht verfügbar oder noch aktiv.");
    if (touchReady && now - lastTouchRead >= TOUCH_INTERVAL_MS)
    {
        lastTouchRead = now;
        TouchPoint point;
        const bool touchRead = touch.read(point);
        const TouchPoint raw = point;
        point = DisplayOrientation::mapTouch(point, appliedRotation);
        if (point.pressed != lastPressed)
        {
            Serial.printf("TOUCH pressed=%u valid=%u raw=%u,%u screen=%u,%u rotation=%u\n", point.pressed, touchRead, raw.x, raw.y, point.x, point.y, appliedRotation * 90);
            lastPressed = point.pressed;
        }
        if (point.pressed)
            lastPoint = point;
        if (displayReady)
        {
            if (screen.update(point, now)) radio.requestKeyTone();
            const auto hardware = peripherals.snapshot();
            if (touchRead && !point.pressed && !screen.touchActive() && hardware.accelerationValid &&
                millis() - hardware.measuredMs <= 250 && hardware.rotation != DisplayOrientation::UNKNOWN &&
                hardware.rotation != appliedRotation)
            {
                appliedRotation = hardware.rotation;
                display.setRotation(appliedRotation);
                screen.present();
                Serial.printf("DISPLAY rotation=%u\n", appliedRotation);
            }
        }
    }
    if (now - lastServices >= 100)
    {
        lastServices = now;
        const auto network = wifi.snapshot();
        if (network.restartPending && network.restartSeconds == 0)
        {
            Serial.println("NET Profil bestätigt gespeichert, Neustart nach Einrichtung.");
            ESP.restart();
        }
        const auto sound = radio.snapshot();
        const auto card = sd.snapshot();
        if (displayReady)
        {
            const uint8_t nextBrightness = BrightnessService::pwm(brightness.snapshot().percent);
            if (nextBrightness != appliedBrightness)
            {
                display.setBrightness(nextBrightness);
                appliedBrightness = nextBrightness;
            }
            screen.setNetwork(network);
            screen.setTime(clockTime.snapshot());
            screen.refresh(sound, stations.snapshot(), now);
        }
        if (network.state != lastWifi.state || network.saved != lastWifi.saved || network.result != lastWifi.result || network.revision != lastWifi.revision || strcmp(network.ip, lastWifi.ip))
        {
            Serial.printf("NET state=%u ip=%s saved=%u result=%u revision=%lu\n", static_cast<unsigned>(network.state), network.ip, network.saved, static_cast<unsigned>(network.result), static_cast<unsigned long>(network.revision));
            lastWifi = network;
        }
        if (sound.state != lastRadio)
        {
            logRadio(sound);
            lastRadio = sound.state;
        }
        if (card.state != lastSd)
        {
            logSd(card);
            lastSd = card.state;
        }
    }
    if (now - lastLog >= LOG_INTERVAL_MS)
    {
        lastLog = now;
        Serial.printf("Test: Laufzeit=%lu s, Sender=%d, Filter=%s, Sprache=%s, X=%u, Y=%u, Touchfehler=%lu, Heap=%u\n", static_cast<unsigned long>(now / 1000), controller.selected() + 1, controller.favoritesOnly() ? "FAV" : "ALL", screen.language() == Language::German ? "DE" : "EN", lastPoint.x, lastPoint.y, static_cast<unsigned long>(touch.errors()), ESP.getFreeHeap());
        Serial.printf("TOUCH build=%s driver=%s pressed=%u errors=%lu status=%s V1=%s V2=%s\n", Picardio::BUILD_LABEL, touch.name(), lastPressed, static_cast<unsigned long>(touch.errors()), TouchController::statusName(touch.status()), TouchController::statusName(touch.probeStatus(TouchController::Kind::Cst328)), TouchController::statusName(touch.probeStatus(TouchController::Kind::Cst3530)));
        const auto network = wifi.snapshot();
        Serial.printf("NET state=%u ip=%s saved=%u result=%u revision=%lu\n", static_cast<unsigned>(network.state), network.ip, network.saved, static_cast<unsigned>(network.result), static_cast<unsigned long>(network.revision));
        logSd(sd.snapshot());
        logRadio(radio.snapshot());
    }
    web.poll(now, displayReady ? screen.frameBuffer() : nullptr);
    capture.poll();
    vTaskDelay(pdMS_TO_TICKS(5));
}
