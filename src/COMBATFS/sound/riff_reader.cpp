#include "riff_reader.h"
#include "memory/memory.h"

// Original: COMBATFS.EXE 0x00409260
// FUNCTION: COMBATFS 0x00409260
RiffReader::RiffReader() : file_(NULL), headerReady_(false)
{
}

// Original: COMBATFS.EXE 0x00409270
// FUNCTION: COMBATFS 0x00409270
RiffReader::~RiffReader()
{
    if (file_)
        CloseFileRecord(file_);
}

// Original: COMBATFS.EXE 0x00409280
// FUNCTION: COMBATFS 0x00409280
bool RiffReader::Open(const char* name)
{
    if (OpenFileRecord(&file_, name, TYPE_NONE, OPEN_READ) != 0)
        return false;
    return ReadHeader();
}

// Original: COMBATFS.EXE 0x004092b0
// FUNCTION: COMBATFS 0x004092b0
bool RiffReader::ReadHeader()
{
    ULONG bytesRead;
    ReadFileRecord(file_, &chunk, sizeof(chunk), &bytesRead);
    headerReady_ = bytesRead == sizeof(chunk);
    return headerReady_;
}

// Original: COMBATFS.EXE 0x004092e0
// FUNCTION: COMBATFS 0x004092e0
bool RiffReader::FindChunk(FOURCC id, FOURCC type)
{
    while (headerReady_) {
        if (chunk.id == FOURCC_RIFF || chunk.id == FOURCC_LIST) {
            if (id != FOURCC_RIFF && id != FOURCC_LIST)
                return false;
            if (id == chunk.id) {
                FOURCC foundType;
                ULONG bytesRead;
                ReadFileRecord(file_, &foundType, sizeof(foundType), &bytesRead);
                if (bytesRead != sizeof(foundType))
                    return false;
                if (foundType == type)
                    return ReadHeader();
            }
            if (SetFileRecordPosition(file_, chunk.size - 4, POSITION_CURRENT) != 0)
                return false;
        } else {
            if (!id || id == chunk.id) {
                headerReady_ = false;
                return true;
            }
            if (SetFileRecordPosition(file_, chunk.size, POSITION_CURRENT) != 0)
                return false;
        }
        ReadHeader();
    }
    return false;
}

// Original: COMBATFS.EXE 0x004093c0
// FUNCTION: COMBATFS 0x004093c0
bool RiffReader::ReadChunk(void** data, ULONG* size, bool terminate)
{
    ULONG paddedSize = (chunk.size + 1) & ~1UL;
    AllocateMemory(1, terminate ? paddedSize + 1 : paddedSize, data, FALSE);
    if (terminate)
        ((char*)*data)[paddedSize] = '\0';
    ULONG bytesRead;
    ReadFileRecord(file_, *data, paddedSize, &bytesRead);
    if (paddedSize != ((bytesRead + 1) & ~1UL)) {
        FreeMemory(data);
        if (size)
            *size = 0;
        return false;
    }
    if (size)
        *size = chunk.size;
    ReadHeader();
    return true;
}

// Original: COMBATFS.EXE 0x00409450
// FUNCTION: COMBATFS 0x00409450
bool RiffReader::SkipChunk()
{
    if (SetFileRecordPosition(file_, (chunk.size + 1) & ~1UL, POSITION_CURRENT) != 0)
        return false;
    return ReadHeader();
}
