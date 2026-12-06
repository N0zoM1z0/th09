#include "PbgArchive.hpp"
#include <stddef.h>
#include <string.h>
#include "Lzss.hpp"
#include "PbgFileBackend.hpp"

// --- Merged from src/PbgArchiveDtor.cpp ---

PbgArchive::~PbgArchive()
{
    Release();
}

// --- Merged from src/PbgArchiveQuery.cpp ---

typedef char PbgArchiveEntrySizeIs10[(sizeof(PbgArchiveEntry) == 0x10) ? 1 : -1];
typedef char PbgArchiveEntryDataOffsetAt4[
    (offsetof(PbgArchiveEntry, dataOffset) == 0x4) ? 1 : -1];
typedef char PbgArchiveEntryDecompressedSizeAt8[
    (offsetof(PbgArchiveEntry, decompressedSize) == 0x8) ? 1 : -1];

struct PbgArchiveStatePrefix
{
    PbgArchiveEntry *entries;
    int entryCount;
};

PbgArchiveEntry *PbgArchive::FindEntry(const char *filename)
{
    PbgArchiveStatePrefix *state = (PbgArchiveStatePrefix *)this;
    if (state->entries == NULL)
        return NULL;

    PbgArchiveEntry *entry = state->entries;
    for (int i = state->entryCount; i > 0; i--, entry++)
    {
        if (_stricmp(filename, entry->filename) == 0)
            return entry;
    }
    return NULL;
}

DWORD PbgArchive::GetEntryDecompressedSize(const char *filename)
{
    PbgArchiveEntry *entry = FindEntry(filename);
    if (entry != NULL)
        return entry->decompressedSize;
    return 0;
}

// --- Merged from src/PbgArchiveRead.cpp ---

struct PbgArchiveReadStatePrefix
{
    PbgArchiveEntry *entries;
    int entryCount;
    char *archiveFilename;
    PbgFileBackend *file;
};

unsigned char *PbgArchive::ReadDecompressEntry(const char *filename,
                                                unsigned char *outBuffer)
{
    PbgArchiveReadStatePrefix *state = (PbgArchiveReadStatePrefix *)this;
    unsigned char *decompressedData;
    unsigned char *compressedData;
    DWORD compressedSize;
    DWORD decompressedSize;

    if (state->file == NULL)
        return NULL;

    PbgArchiveEntry *entry = FindEntry(filename);
    if (entry == NULL)
        goto read_error;

    if (!state->file->Open(state->archiveFilename, g_PbgFileOpenModes[0]))
        goto read_error;

    // AllocEntries creates the following native 0x10-byte sentinel
    // record. The compressed-size word is the difference between the
    // next original entry and this one, on their actual i386 addresses.
    compressedSize = reinterpret_cast<const PbgArchiveEntry *>(
        reinterpret_cast<unsigned int>(entry) + sizeof(PbgArchiveEntry)
    )->dataOffset - entry->dataOffset;
    decompressedSize = entry->decompressedSize;
    compressedData = (unsigned char *)GlobalAlloc(0, compressedSize);
    if (compressedData == NULL)
        goto read_error;

    if (!state->file->Seek(entry->dataOffset, g_PbgFileSeekModes[0]))
        goto free_error;
    if (state->file->Read(compressedData, compressedSize) == 0)
        goto free_error;
    goto read_success;

free_error:
    GlobalFree(compressedData);
read_error:
    return NULL;

read_success:
    decompressedData =
        Lzss::Decode(compressedData, compressedSize, outBuffer, decompressedSize);
    GlobalFree(compressedData);
    return decompressedData;
}

// --- Merged from src/PbgFileBackend.cpp ---

PbgFileBackend::PbgFileBackend()
{
}

PbgFileBackend::~PbgFileBackend()
{
}
