#ifndef PICARDIO_STATION_EDIT_H
#define PICARDIO_STATION_EDIT_H

#include "StationManager.h"

/** @brief Austauschbare Senderfelder ohne Favorit, Slot oder Wiedergabebefehl. */
struct StationEdit
{
    char shortName[STATION_SHORTNAME_SIZE] = {};
    char name[STATION_NAME_SIZE] = {};
    char url[STATION_URL_SIZE] = {};
    /** @brief Prüft vollständiges UTF-8 und begrenzte HTTP-/HTTPS-Adressen ohne Kürzung. */
    bool valid() const;
};

#endif
