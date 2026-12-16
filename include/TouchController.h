#ifndef PICARDIO_TOUCH_CONTROLLER_H
#define PICARDIO_TOUCH_CONTROLLER_H

#include <cstddef>
#include <cstdint>

/** @brief Einzelberührung in nativen Hochformatkoordinaten. */
struct TouchPoint
{
    uint16_t x = 0;
    uint16_t y = 0;
    bool pressed = false;
};

/** @brief Erkennt CST328 oder CST3530 am separaten Touchbus und liest eine Berührung. */
class TouchController
{
public:
    enum class Kind : uint8_t { None, Cst328, Cst3530 };
    enum class Status : uint8_t { Unchecked, Ready, BusError, Missing, WriteError, ShortRead, InvalidData, InvalidCoordinates };
    /** @brief Prüft bei V1 Signatur und Auflösung, bei V2 Datenzugriff und Bestätigung. */
    bool begin();
    /** @brief Liest einen Kontakt. Fehler liefern false und keinen alten Kontakt. */
    bool read(TouchPoint &point);
    /** @brief Ausgewähltes Protokoll, None bei fehlgeschlagenem Start. */
    Kind kind() const { return m_kind; }
    /** @brief Name des ausgewählten Protokolls für die technische Diagnose. */
    const char *name() const;
    /** @brief Ergebnis des letzten Startversuchs für das angegebene Protokoll. */
    Status probeStatus(Kind kind) const { return kind == Kind::Cst328 ? m_v1Status : m_v2Status; }
    /** @brief Ergebnis des letzten Lesezugriffs. */
    Status status() const { return m_status; }
    /** @brief Deutscher Diagnosetext zum Zugriffsstatus. */
    static const char *statusName(Status status);
    /** @brief Kennung aus D202 bei V1, bei V2 ohne ausgelesene Chipkennung null. */
    uint16_t chipType() const { return m_chipType; }
    /** @brief Native Breite, bei V1 ausgelesen, bei V2 durch die Boarddaten vorgegeben. */
    uint16_t width() const { return m_width; }
    /** @brief Native Höhe, bei V1 ausgelesen, bei V2 durch die Boarddaten vorgegeben. */
    uint16_t height() const { return m_height; }
    /** @brief Liefert die Anzahl fehlgeschlagener Übertragungen oder Datenprüfungen. */
    uint32_t errors() const { return m_errors; }

private:
    bool probe();
    bool beginCst328();
    bool beginCst3530();
    bool readCst328(TouchPoint &point);
    bool readCst3530(TouchPoint &point);
    bool writeRegister(uint32_t reg, const uint8_t *data = nullptr, size_t length = 0, bool stop = true);
    bool readRegister(uint32_t reg, uint8_t *data, size_t length);
    bool acceptPoint(TouchPoint &point, uint16_t x, uint16_t y);
    uint8_t address() const { return m_kind == Kind::Cst328 ? 0x1A : 0x58; }
    bool m_ready = false;
    Kind m_kind = Kind::None;
    Status m_status = Status::Unchecked;
    Status m_v1Status = Status::Unchecked;
    Status m_v2Status = Status::Unchecked;
    uint16_t m_chipType = 0;
    uint16_t m_width = 0;
    uint16_t m_height = 0;
    uint32_t m_errors = 0;
};

#endif
