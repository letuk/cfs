#ifndef COMBATFS_RIFF_READER_H
#define COMBATFS_RIFF_READER_H

#include "files/files.h"
#include <mmsystem.h>
#include <stddef.h>

struct RiffChunkHeader
{
    FOURCC id;
    ULONG size;
};

// Reconstructed class name. Retail ECX-based methods and destructor establish
// an owning C++ file reader with no virtual dispatch. Chunk metadata is read
// directly by the wave loader; its layout is verified in both callers.
class RiffReader
{
    AFILE* file_;
public:
    RiffChunkHeader chunk;
    RiffReader();
    ~RiffReader();
    bool Open(const char* name);
    bool ReadHeader();
    bool FindChunk(FOURCC id, FOURCC type = 0);
    bool ReadChunk(void** data, ULONG* size = NULL, bool terminate = false);
    bool SkipChunk();
private:
    bool headerReady_;
};

typedef char VerifyRiffReader[sizeof(RiffChunkHeader) == 8 && sizeof(RiffReader) == 16 &&
    offsetof(RiffReader, chunk) == 4 ? 1 : -1];

#endif
