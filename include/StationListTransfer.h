#ifndef PICARDIO_STATION_LIST_TRANSFER_H
#define PICARDIO_STATION_LIST_TRANSFER_H

#include "StationManager.h"

/** @brief Begrenzter Dateiaustausch nach browserseitiger JSON-Prüfung, ohne Allokationen. */
namespace StationListTransfer
{
    constexpr size_t MAX_BODY = 32768;
    /** @brief Prüft Revision und 70 eindeutige alte Slotnummern, jeweils LF-getrennt. */
    bool order(char *body, size_t length, uint32_t &revision, uint8_t (&indices)[MAX_STATIONS]);
    /** @brief Prüft Revision und je Slot Kurzname, Name, URL und Favorit, jeweils LF-getrennt. */
    bool parse(char *body, size_t length, uint32_t &revision, Station *out);
}

#endif
