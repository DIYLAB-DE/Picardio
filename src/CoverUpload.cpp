#include "CoverUpload.h"
#include "CoverImage.h"
#include <lgfx/utility/lgfx_tjpgd.h>
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

ssize_t CoverUpload::Access::write(int file, const uint8_t *bytes, size_t count) { return ::write(file, bytes, count); }
int CoverUpload::Access::rename(const char *from, const char *to) { return ::rename(from, to); }

bool CoverUpload::validFolder(const char *folder)
{
    return SdDirectory::validPath(folder) && std::strcmp(folder, "/") && std::strlen(folder) + sizeof("/.picardio-cover.tmp") <= 256;
}

bool CoverUpload::validJpeg(const uint8_t *bytes, size_t count, void *decoderBuffer, Access &access)
{
    if (!bytes || !decoderBuffer || count < 100 || count > CoverImage::MAX_BYTES || bytes[0] != 255 || bytes[1] != 216 || bytes[count - 2] != 255 || bytes[count - 1] != 217) return false;
    const auto header = CoverImage::inspect(bytes, count, false);
    if (header.format != CoverImage::Format::Jpeg || header.offset) return false;
    struct Input { const uint8_t *bytes; size_t size, pos = 0; Access &access; unsigned blocks = 0; } input{bytes, count, 0, access};
    const auto read = [](void *context, uint8_t *buffer, uint32_t requested) -> uint32_t
    {
        auto &in = *static_cast<Input *>(context);
        if (in.access.cancelled()) return 0;
        const size_t length = std::min<size_t>(requested, in.size - in.pos);
        if (buffer) std::memcpy(buffer, in.bytes + in.pos, length);
        in.pos += length;
        return length;
    };
    const auto output = [](void *context, void *, JRECT *) -> uint32_t
    {
        auto &in = *static_cast<Input *>(context);
        if (!(++in.blocks % 32)) in.access.yield();
        return !in.access.cancelled();
    };
    lgfxJdec decoder{};
    return lgfx_jd_prepare(&decoder, read, decoderBuffer, DECODER_BYTES, &input) == JDR_OK &&
           decoder.width == header.width && decoder.height == header.height &&
           lgfx_jd_decomp(&decoder, output, 3) == JDR_OK && !access.cancelled();
}

CoverUpload::Outcome CoverUpload::save(const char *mount, const char *folder, const uint8_t *bytes, size_t count, bool replace, void *decoderBuffer, Access &access)
{
    if (!mount || !validFolder(folder)) return {Result::Invalid};
    if (access.cancelled()) return {Result::Cancelled};
    if (!validJpeg(bytes, count, decoderBuffer, access)) return {access.cancelled() ? Result::Cancelled : Result::Invalid};
    char directory[272], target[272], temporary[272], backup[272];
    const auto path = [&](char *out, size_t capacity, const char *suffix)
    {
        const int n = std::snprintf(out, capacity, "%s%s%s", mount, folder, suffix);
        return n > 0 && static_cast<size_t>(n) < capacity;
    };
    if (!path(directory, sizeof(directory), "") || !path(target, sizeof(target), "/folder.jpg") ||
        !path(temporary, sizeof(temporary), "/.picardio-cover.tmp") || !path(backup, sizeof(backup), "/.picardio-cover.bak")) return {Result::Invalid};
    struct stat info{};
    access.lock();
    const bool isDirectory = !stat(directory, &info) && S_ISDIR(info.st_mode);
    const int targetResult = stat(target, &info), targetError = errno;
    const bool exists = targetResult == 0;
    const bool regular = !exists || S_ISREG(info.st_mode);
    const bool reserved = !stat(temporary, &info) || errno != ENOENT || !stat(backup, &info) || errno != ENOENT;
    access.unlock();
    if (!isDirectory) return {Result::Card};
    if (reserved) return {Result::Recovery};
    if (!regular || (targetResult && targetError != ENOENT)) return {Result::Error};
    if (exists && !replace) return {Result::Exists};
    if (access.cancelled()) return {Result::Cancelled};
    access.lock();
    int file = open(temporary, O_WRONLY | O_CREAT | O_EXCL, 0666);
    access.unlock();
    if (file < 0) return {Result::Error};
    bool ok = true;
    for (size_t used = 0; ok && used < count && !access.cancelled();)
    {
        const size_t length = std::min<size_t>(4096, count - used);
        access.lock();
        const auto written = access.write(file, bytes + used, length);
        access.unlock();
        ok = written == static_cast<ssize_t>(length);
        if (ok) used += length;
    }
    access.lock();
    if (fsync(file)) ok = false;
    if (close(file)) ok = false;
    access.unlock();
    // Prüflesen vor jedem Umbenennen. Ein Fehler lässt das vorhandene folder.jpg unangetastet.
    if (ok && !access.cancelled())
    {
        access.lock(); file = open(temporary, O_RDONLY); access.unlock();
        ok = file >= 0;
        auto *block = static_cast<uint8_t *>(decoderBuffer);
        for (size_t readBytes = 0; ok && readBytes < count && !access.cancelled();)
        {
            const size_t length = std::min<size_t>(DECODER_BYTES, count - readBytes);
            access.lock();
            const auto got = ::read(file, block, length);
            access.unlock();
            ok = got == static_cast<ssize_t>(length) && !std::memcmp(block, bytes + readBytes, length);
            readBytes += length;
        }
        access.lock(); if (file >= 0 && close(file)) ok = false; access.unlock();
    }
    if (!ok || access.cancelled())
    {
        const bool cancelled = access.cancelled();
        access.lock(); const bool removed = !unlink(temporary); access.unlock();
        return {removed ? cancelled ? Result::Cancelled : Result::Error : Result::Recovery};
    }
    // FAT ersetzt bestehende Ziele nicht atomar. Das alte Bild bleibt bis zum erfolgreichen zweiten Rename als Sicherung erhalten.
    access.lock();
    bool movedOld = false;
    if (exists) movedOld = access.rename(target, backup) == 0;
    if (exists && !movedOld)
    {
        const bool removed = !unlink(temporary);
        access.unlock();
        return {removed ? Result::Error : Result::Recovery};
    }
    const bool cancelled = access.cancelled();
    if (cancelled || access.rename(temporary, target))
    {
        const bool restored = !movedOld || !access.rename(backup, target);
        const bool removed = !unlink(temporary);
        access.unlock();
        return {restored && removed ? cancelled ? Result::Cancelled : Result::Error : Result::Recovery};
    }
    const bool cleaned = !movedOld || !unlink(backup);
    access.unlock();
    return {cleaned ? Result::Saved : Result::Recovery, true};
}
