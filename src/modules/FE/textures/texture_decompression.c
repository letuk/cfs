#include "module/functions.h"

// Decompression of texture files. The file holds big-endian codes of 9 bits. Each
// code stands for a string of a table that starts with the 256 single bytes. Every
// second code adds the last two strings as a new one. The strings together form a
// run-length encoding of the pixels.
enum {
    CODE_BITS = 9,
    CODE_COUNT = 1 << CODE_BITS,
    CODE_END = CODE_COUNT - 1,
    MAX_STRING = 6, // longest string that is added
    BUFFER_SIZE = 0x100
};

typedef struct TextureString {
    unsigned char length;
    unsigned char bytes[7];
} TextureString;
typedef char CheckTextureString[sizeof(TextureString) == 8 ? 1 : -1];

// The next byte of the strings is a control byte: bit 7 selects a repeated byte
// instead of a literal run, the other bits are the number of pixels.
typedef enum RunState { RUN_CONTROL, RUN_LITERAL, RUN_REPEAT } RunState;

#pragma pack(push, 1)
// GLOBAL: FE 0x20741e20
static AFILE* s_file;
// GLOBAL: FE 0x20741e24
static unsigned char* s_output;
// GLOBAL: FE 0x20741e2a
static unsigned long s_bytesRead;
// GLOBAL: FE 0x20741e2e
static unsigned long s_filePosition;
// GLOBAL: FE 0x20741e32
static unsigned char* s_input;
// Unused bits of the byte at s_input.
// GLOBAL: FE 0x20741e36
static int s_bitsLeft;
// GLOBAL: FE 0x20741e3a
static unsigned s_bytesLeft;
// Up to two bytes of the previous block precede the next one.
// GLOBAL: FE 0x20741e3e
static unsigned char s_buffer[BUFFER_SIZE + 2];
// GLOBAL: FE 0x20741f40
static TextureString s_strings[CODE_COUNT];
// GLOBAL: FE 0x20742f40
static unsigned short s_lastString;
// First code of a pair, -1 before it.
// GLOBAL: FE 0x20742f42
static int s_firstCode;
// Cleared with the strings and not used otherwise.
// GLOBAL: FE 0x20742f46
static unsigned char s_unknown2f46;
// GLOBAL: FE 0x20742f4f
static unsigned char s_unknown2f4f;
// GLOBAL: FE 0x20742f50
static unsigned char s_runState;
// GLOBAL: FE 0x20742f51
static unsigned char s_runLength;
#pragma pack(pop)

static void ExpandTexture(void);
static int ReadTextureCode(void);
static void InitializeTextureStrings(void);
static const TextureString* NextTextureString(void);

// Decompresses the texture at the current position of the file. The result points
// behind the last pixel.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20736820
// FUNCTION: FE 0x20736820
void* DecompressTexture(void* pixels, AFILE* file)
{
    s_output = pixels;
    s_file = file;
    s_bytesLeft = 0;
    s_bitsLeft = 8;
    InitializeTextureStrings();
    s_runState = RUN_CONTROL;
    ExpandTexture();
    if (s_bytesLeft) {
        // Returns the part of the buffer that belongs to the next data.
        ImportTable.api.link->file_position_get(file, &s_filePosition);
        ImportTable.api.link->file_position_set(file, s_filePosition - s_bytesLeft, POSITION_BEGINNING);
    }
    return s_output;
}

// An undefined string of length 0, possible in a damaged file, runs through 2^32
// bytes as in retail.
// Retail is hand-written assembly.
// Original: FE.DLL 0x207368db
// FUNCTION: FE 0x207368db
static void ExpandTexture(void)
{
    const TextureString* string;

    while ((string = NextTextureString()) != NULL) {
        unsigned char* output = s_output;
        const unsigned char* input = string->bytes;
        unsigned remaining = string->length;

        do {
            const unsigned char value = *input++;

            switch (s_runState) {
            case RUN_CONTROL:
                s_runLength = value & 0x7f;
                s_runState = value & 0x80 ? RUN_REPEAT : RUN_LITERAL;
                break;
            case RUN_LITERAL:
                *output++ = value;
                if (--s_runLength == 0)
                    s_runState = RUN_CONTROL;
                break;
            default:
                memset(output, value, s_runLength);
                output += s_runLength;
                s_runState = RUN_CONTROL;
                break;
            }
        } while (--remaining != 0);
        s_output = output;
    }
}

// Returns the next code or -1 at the end. Retail sets the carry flag at the end.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20736951
// FUNCTION: FE 0x20736951
static int ReadTextureCode(void)
{
    unsigned code;

    if (s_bytesLeft < 2) {
        memmove(s_buffer, s_input, s_bytesLeft);
        s_input = s_buffer;
        ImportTable.api.link->file_read(s_file, s_buffer + s_bytesLeft, BUFFER_SIZE, &s_bytesRead);
        s_bytesLeft += s_bytesRead;
    }

    code = s_input[0] << 8 | s_input[1];
    // A code always ends in the second byte.
    s_bitsLeft += 8 - CODE_BITS;
    if (s_bitsLeft) {
        code >>= s_bitsLeft;
        ++s_input;
        --s_bytesLeft;
    } else {
        s_input += 2;
        s_bytesLeft -= 2;
        s_bitsLeft = 8;
    }
    code &= CODE_COUNT - 1;
    if (code < CODE_END)
        return code;
    // The rest of the last byte is not used.
    if (s_bitsLeft != 8)
        --s_bytesLeft;
    return -1;
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20736a23
// FUNCTION: FE 0x20736a23
static void InitializeTextureStrings(void)
{
    int i;

    for (i = 0; i < 0x100; ++i) {
        s_strings[i].length = 1;
        s_strings[i].bytes[0] = (unsigned char)i;
    }
    s_lastString = 0xff;
    s_firstCode = -1;
    s_unknown2f46 = 0;
    s_unknown2f4f = 0;
}

// Reconstruction helper. Copies at least one byte, ascending.
static void AppendTextureString(unsigned char* output, const TextureString* string)
{
    const unsigned char* input = string->bytes;
    unsigned remaining = string->length;

    do {
        *output++ = *input++;
    } while (--remaining != 0);
}

// Returns NULL at the end, retail -1.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20736a61
// FUNCTION: FE 0x20736a61
static const TextureString* NextTextureString(void)
{
    const int code = ReadTextureCode();

    if (code < 0)
        return NULL;
    if (s_firstCode == -1) {
        s_firstCode = code;
    } else {
        if (s_lastString >= CODE_END - 1) {
            // The table is full and starts again behind the single bytes.
            s_lastString = 0xff;
        } else {
            const TextureString* first = &s_strings[s_firstCode];
            const TextureString* second = &s_strings[code];

            const unsigned char length = (unsigned char)(first->length + second->length);

            if (length <= MAX_STRING) {
                TextureString* string = &s_strings[++s_lastString];

                // The new string can overwrite one of its parts after a restart.
                string->length = length;
                AppendTextureString(string->bytes, first);
                AppendTextureString(string->bytes + first->length, second);
            }
        }
        s_firstCode = -1;
    }
    return &s_strings[code];
}
