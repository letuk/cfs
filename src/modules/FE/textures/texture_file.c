#include <string.h>
#include "database/database.h"
#include "module/functions.h"

// GLOBAL: FE 0x20745d00
char g_textureDirectory[256];

// Reads the texture files of the scenery: bitmaps, the headerless 256 x 256
// textures of older versions (*.R8), palettes and haze tables.

// Size of a headerless texture before its compression.
enum { RAW_TEXTURE_SIZE = 0x10000 };

// Bytes in front of the pixels of a bitmap with 256 colors.
enum { BITMAP_HEADERS_SIZE = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD) };

enum { BITMAP_SIGNATURE = 0x4d42 }; // "BM"

enum { MEMORY_TEXTURE = 4 };

enum TextureFormat {
    TEXTURE_8_BITS = 1,
    TEXTURE_16_BITS = 2,
    TEXTURE_24_BITS = 4,
    TEXTURE_32_BITS = 5
};

// Texture the caller hands over. The size of the pixel block is reused if it fits.
typedef struct Texture {
    unsigned long size; // of this structure
    int format; // +0x04, TextureFormat
    unsigned long width; // +0x08
    unsigned long height; // +0x0c
    unsigned long pitch; // +0x10
    unsigned long unknown14;
    unsigned long imageSize; // +0x18, with all levels of detail
    void* pixels; // +0x1c
    unsigned long unknown20;
    unsigned long colorCount; // +0x24
    RGBQUAD colors[256]; // +0x28
    int firstLevel; // +0x428, levels of detail to skip
    int level; // +0x42c, levels that were skipped
    int levelCount; // +0x430, levels that follow the first one
} Texture;
typedef char CheckTexture[offsetof(Texture, firstLevel) == 0x428 && sizeof(Texture) == 0x434 ? 1 : -1];

static int ReadTextureImage(AFILE* file, unsigned long fileSize, Texture* texture, int raw);

// Original: FE.DLL 0x2073de70
// FUNCTION: FE 0x2073de70
int ReadTexture(void* output, char* name, char* directory, FILETYPE type)
{
    AFILE* file;
    unsigned long fileSize;
    unsigned long used;
    char path[260];
    char fileName[256];
    Texture texture;
    int result = 1;
    unsigned short hazeTableFound = 1;
    char* end = fileName;
    unsigned long error;

    for (; *name; ++name) {
        if (*name != ' ')
            *end++ = *name;
    }
    *end = '\0';

    ImportTable.api.link->file_path_make(path, NULL, directory, g_textureDirectory);
    ImportTable.api.link->file_path_make(path, NULL, path, fileName);
    error = ImportTable.api.link->file_open(&file, path, TYPE_NONE, OPEN_READ);
    if (error && directory) {
        ImportTable.api.link->file_path_make(path, NULL, directory, fileName);
        error = ImportTable.api.link->file_open(&file, path, TYPE_NONE, OPEN_READ);
    }
    if (error && directory) {
        ImportTable.api.link->file_path_make(path, NULL, g_textureDirectory, fileName);
        error = ImportTable.api.link->file_open(&file, path, TYPE_NONE, OPEN_READ);
    }
    if (error && type == TYPE_HAZEPALETTE) {
        hazeTableFound = 0;
        ImportTable.api.link->file_path_make(path, NULL, g_textureDirectory, "FS5");
        error = ImportTable.api.link->file_open(&file, path, type, OPEN_READ);
    }
    if (error)
        return 0;

    ImportTable.api.link->file_size_get(file, &fileSize);
    switch (type) {
    default:
        memset(&texture, 0, sizeof(texture));
        texture.size = sizeof(texture);
        texture.pixels = output;
        texture.imageSize = RAW_TEXTURE_SIZE;
        result = ReadTextureImage(file, fileSize, &texture, 1);
        break;
    case TYPE_BMP:
        result = ReadTextureImage(file, fileSize, (Texture*)output, 0);
        break;
    case TYPE_HAZEPALETTE:
        ImportTable.api.link->file_read_abort(file, output, 0x1000, &used);
        ImportTable.global.state->haze_table_available = hazeTableFound;
        break;
    case TYPE_PALETTE:
        ImportTable.api.link->file_position_set_abort(file, 0x240, POSITION_BEGINNING);
        ImportTable.api.link->file_read_abort(file, output, 0xc0, &used);
        break;
    }
    ImportTable.api.link->file_close_abort(file);
    return result;
}

// Reads a bitmap or, if raw is set, a texture without header.
// Original: FE.DLL 0x2073e100
// FUNCTION: FE 0x2073e100
static int ReadTextureImage(AFILE* file, unsigned long fileSize, Texture* texture, int raw)
{
    BITMAPFILEHEADER fileHeader;
    BITMAPINFOHEADER header;
    unsigned long used;
    unsigned long skipped = 0;
    unsigned long imageSize;
    int isBitmap;

    ImportTable.api.link->file_read_abort(file, &fileHeader, sizeof(fileHeader), &used);
    ImportTable.api.link->file_read_abort(file, &header, sizeof(header), &used);
    isBitmap = fileHeader.bfType == BITMAP_SIGNATURE && header.biSize == sizeof(header);
    if (isBitmap && raw)
        return 0;

    if (isBitmap) {
        if (header.biClrUsed == 0 && header.biBitCount <= 8)
            header.biClrUsed = 1 << header.biBitCount;
    } else {
        fileHeader.bfOffBits = 0;
        header.biWidth = 256;
        header.biHeight = 256;
        header.biBitCount = 8;
        header.biClrUsed = 0;
    }

    texture->colorCount = header.biClrUsed;
    texture->width = header.biWidth;
    texture->height = header.biHeight;
    texture->pitch = (header.biWidth * header.biBitCount + 31) >> 3 & ~3;
    imageSize = header.biHeight * texture->pitch;
    if (isBitmap) {
        // The size of the file tells whether smaller levels of detail follow.
        if (fileHeader.bfSize == imageSize * 4 / 3 + BITMAP_HEADERS_SIZE) {
            unsigned long width = header.biWidth >> texture->firstLevel;
            unsigned long height = header.biHeight >> texture->firstLevel;
            unsigned long fullPitch;
            int smallest;

            texture->level = texture->firstLevel;
            smallest = width > height ? height : width;
            texture->levelCount = 0;
            while (smallest > 1) {
                smallest >>= 1;
                ++texture->levelCount;
            }
            texture->width = width;
            texture->height = height;
            fullPitch = texture->pitch;
            texture->pitch = (width * header.biBitCount + 31) >> 3 & ~3;
            imageSize = height * texture->pitch * 4 / 3;
            skipped = fullPitch * header.biHeight * 4 / 3 - imageSize;
        } else {
            texture->level = 0;
            texture->levelCount = 0;
        }
    }

    if (imageSize != texture->imageSize) {
        texture->imageSize = imageSize;
        if (texture->pixels)
            ImportTable.api.link->memory_realloc(MEMORY_TEXTURE, imageSize, &texture->pixels);
        else
            ImportTable.api.link->memory_alloc(MEMORY_TEXTURE, imageSize, &texture->pixels, 0);
    }
    if (texture->colorCount > 0)
        ImportTable.api.link->file_read_abort(file, texture->colors, texture->colorCount * sizeof(RGBQUAD), &used);

    if (header.biBitCount == 8)
        texture->format = TEXTURE_8_BITS;
    else if (header.biBitCount == 16)
        texture->format = TEXTURE_16_BITS;
    else if (header.biBitCount == 24)
        texture->format = TEXTURE_24_BITS;
    else if (header.biBitCount == 32)
        texture->format = TEXTURE_32_BITS;

    ImportTable.api.link->file_position_set(file, fileHeader.bfOffBits + skipped, POSITION_BEGINNING);
    if (!isBitmap && fileSize < RAW_TEXTURE_SIZE)
        DecompressTexture(texture->pixels, file);
    else
        ImportTable.api.link->file_read_abort(file, texture->pixels, texture->imageSize, &used);
    return 1;
}
