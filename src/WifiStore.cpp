#include "WifiStore.h"
#include <nvs.h>
#include <cstring>

namespace
{
    const char *slotKey(uint8_t slot) { return slot == 1 ? "wifi-a" : "wifi-b"; }
    bool readProfile(nvs_handle_t handle, const char *key, WifiCredentials &profile)
    {
        size_t size = sizeof(profile);
        profile = {};
        return nvs_get_blob(handle, key, &profile, &size) == ESP_OK && size == sizeof(profile) && profile.valid();
    }
}

bool WifiStore::load(WifiCredentials &profile)
{
    nvs_handle_t handle;
    if (nvs_open("picardio", NVS_READONLY, &handle) != ESP_OK) return false;
    uint8_t slot = 0;
    bool ok = nvs_get_u8(handle, "wifi-slot", &slot) == ESP_OK && (slot == 1 || slot == 2) && readProfile(handle, slotKey(slot), profile);
    m_slot = ok ? slot : 0;
    if (!ok) ok = readProfile(handle, "wifi-v1", profile);
    nvs_close(handle);
    return ok;
}

bool WifiStore::save(const WifiCredentials &profile)
{
    if (!profile.valid()) return false;
    const uint8_t next = m_slot == 1 ? 2 : 1;
    nvs_handle_t handle;
    if (nvs_open("picardio", NVS_READWRITE, &handle) != ESP_OK) return false;
    esp_err_t result = nvs_set_blob(handle, slotKey(next), &profile, sizeof(profile));
    if (result == ESP_OK) result = nvs_commit(handle);
    nvs_close(handle);
    if (result != ESP_OK) return false;
    if (nvs_open("picardio", NVS_READWRITE, &handle) != ESP_OK) return false;
    WifiCredentials checked;
    const bool verified = readProfile(handle, slotKey(next), checked) && !std::memcmp(&checked, &profile, sizeof(profile));
    wifiErase(&checked, sizeof(checked));
    if (!verified) { nvs_close(handle); return false; }
    result = nvs_set_u8(handle, "wifi-slot", next);
    if (result == ESP_OK) result = nvs_commit(handle);
    nvs_close(handle);
    uint8_t selected = 0;
    if (result == ESP_OK && nvs_open("picardio", NVS_READONLY, &handle) == ESP_OK)
    {
        result = nvs_get_u8(handle, "wifi-slot", &selected);
        nvs_close(handle);
    }
    if (result != ESP_OK || selected != next)
    {
        // Das alte Profil selbst wurde nie überschrieben. Eine unbestätigte Aktivierung wird zurückgenommen.
        if (nvs_open("picardio", NVS_READWRITE, &handle) == ESP_OK)
        {
            if (nvs_set_u8(handle, "wifi-slot", m_slot) == ESP_OK) nvs_commit(handle);
            nvs_close(handle);
        }
        return false;
    }
    m_slot = next;
    return true;
}
