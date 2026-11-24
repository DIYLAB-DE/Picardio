// Teilimport der Pfadprüfung aus RetroRadioCrowPanel10, GPL-3.0. Herkunft in docs/LIZENZEN.md.
#include "SdDirectory.h"
#include "StringUtils.h"
#include "SystemEntries.h"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>

bool SdDirectory::validText(const char *value, size_t capacity)
{
    if (!value || !capacity)
        return false;
    const size_t length = strnlen(value, capacity);
    if (length == capacity)
        return false;
    for (size_t i = 0; i < length;)
    {
        const auto first = static_cast<uint8_t>(value[i++]);
        if (first < 0x80)
        {
            if (first < 0x20 || first == 0x7f)
                return false;
            continue;
        }
        unsigned extra;
        uint32_t code, minimum;
        if (first >= 0xc2 && first <= 0xdf)
        {
            extra = 1;
            code = first & 0x1f;
            minimum = 0x80;
        }
        else if (first >= 0xe0 && first <= 0xef)
        {
            extra = 2;
            code = first & 0x0f;
            minimum = 0x800;
        }
        else if (first >= 0xf0 && first <= 0xf4)
        {
            extra = 3;
            code = first & 7;
            minimum = 0x10000;
        }
        else
            return false;
        if (i + extra > length)
            return false;
        while (extra--)
        {
            const auto byte = static_cast<uint8_t>(value[i++]);
            if ((byte & 0xc0) != 0x80)
                return false;
            code = (code << 6) | (byte & 0x3f);
        }
        if (code < minimum || code > 0x10ffff || (code >= 0xd800 && code <= 0xdfff))
            return false;
    }
    return true;
}

bool SdDirectory::validPath(const char *path)
{
    if (!validText(path, sizeof(SdFileEntry::path)) || path[0] != '/')
        return false;
    const size_t length = strlen(path);
    if (length == 1)
        return true;
    if (path[length - 1] == '/' || strchr(path, '\\'))
        return false;
    for (const char *part = path + 1; *part;)
    {
        const char *end = strchr(part, '/');
        const size_t n = end ? static_cast<size_t>(end - part) : strlen(part);
        if (!n || (n == 1 && part[0] == '.') || (n == 2 && part[0] == '.' && part[1] == '.'))
            return false;
        if (!end)
            break;
        part = end + 1;
    }
    return true;
}


bool SdDirectory::supportedName(const char *name)
{
    const char *extension = name ? strrchr(name, '.') : nullptr;
    if (!extension) return false;
    constexpr const char *formats[] = {".mp3", ".aac", ".m4a", ".flac", ".wav", ".ogg", ".oga"};
    for (const char *format : formats) if (!strcasecmp(extension, format)) return true;
    return false;
}

bool SdDirectory::join(char (&target)[256], const char *parent, const char *name)
{
    if (!validPath(parent) || !validText(name, 256) || !name[0] || strchr(name, '/') || SystemEntries::hidden(name, false)) return false;
    const int n = std::snprintf(target, sizeof(target), "%s/%s", strcmp(parent, "/") ? parent : "", name);
    return n > 0 && static_cast<size_t>(n) < sizeof(target) && validPath(target);
}

void SdDirectory::parent(const char *path, char (&target)[256])
{
    stringutils::safeCopyUtf8(target, validPath(path) ? path : "/");
    char *slash = strrchr(target, '/');
    if (!slash || slash == target) target[1] = '\0';
    else *slash = '\0';
}

SdDirectory::Result SdDirectory::scan(const char *mount, const char *path, SdFileEntry *entries, Access &access)
{
    Result result;
    char full[512];
    if (!entries || !mount || !validPath(path)) return result;
    int length = std::snprintf(full, sizeof(full), "%s%s", mount, path);
    if (length < 0 || static_cast<size_t>(length) >= sizeof(full)) return result;
    access.lock();
    DIR *directory = opendir(full);
    access.unlock();
    if (!directory) return result;
    result.state = State::Ready;
    unsigned inspected = 0;
    while (result.state == State::Ready)
    {
        if (access.cancelled()) { result.state = State::Cancelled; break; }
        access.lock();
        errno = 0;
        const auto *item = readdir(directory);
        if (!item)
        {
            if (errno) result.state = State::Error;
            access.unlock();
            break;
        }
        if (++inspected > MAX_INSPECTED)
        {
            result.state = State::Limit;
            access.unlock();
            break;
        }
        SdFileEntry entry{};
        if (SystemEntries::hidden(item->d_name, false)) { access.unlock(); continue; }
        if (!join(entry.path, path, item->d_name)) { ++result.skipped; access.unlock(); continue; }
        stringutils::safeCopyUtf8(entry.name, item->d_name);
        length = std::snprintf(full, sizeof(full), "%s%s", mount, entry.path);
        struct stat info{};
        if (length < 0 || static_cast<size_t>(length) >= sizeof(full) || stat(full, &info))
        {
            result.state = State::Error;
            access.unlock();
            break;
        }
        access.unlock();
        entry.directory = S_ISDIR(info.st_mode);
        if (!entry.directory && (!S_ISREG(info.st_mode) || !supportedName(entry.path))) continue;
        if (result.count == MAX_ENTRIES) { result.state = State::Limit; break; }
        entry.size = entry.directory ? 0 : static_cast<uint64_t>(info.st_size);
        entries[result.count++] = entry;
    }
    access.lock();
    closedir(directory);
    access.unlock();
    if (result.state == State::Ready || result.state == State::Limit)
        std::sort(entries, entries + result.count, [](const SdFileEntry &a, const SdFileEntry &b)
        {
            if (a.directory != b.directory) return a.directory;
            const int order = strcasecmp(a.name, b.name);
            return order ? order < 0 : strcmp(a.path, b.path) < 0;
        });
    else result.count = 0;
    return result;
}
