#include "wave_data.h"
#include "riff_reader.h"
#include "memory/memory.h"
#include <mmreg.h>
#include <msacm.h>
#include <string.h>

// RIFF smpl chunk records. Names describe the file format; the loader uses
// samplerData as an offset before the first loop, as observed in the retail.
struct WaveSamplerHeader
{
    DWORD manufacturer, product, samplePeriod, midiNote, midiFraction;
    DWORD smpteFormat, smpteOffset, loopCount, samplerData;
};
struct WaveSamplerLoop
{
    DWORD identifier, type, start, end, fraction, playCount;
};

typedef char VerifyWaveRecords[sizeof(WaveSamplerHeader) == 36 && sizeof(WaveSamplerLoop) == 24 &&
    sizeof(ACMSTREAMHEADER) == 84 ? 1 : -1];

// Original: COMBATFS.EXE 0x00409480
// FUNCTION: COMBATFS 0x00409480
BOOL LoadWaveData(const char* name, void** data, ULONG* size, WAVEFORMATEX* format,
    ULONG* loopStart, ULONG* loopEnd, SOUND_REQUEST* request)
{
    void* formatData = NULL;
    void* waveData = NULL;
    ULONG chunkSize;
    RiffReader reader;
    *data = NULL;
    *size = 0;
    if (reader.Open(name) &&
        reader.FindChunk(FOURCC_RIFF, mmioFOURCC('W','A','V','E')) &&
        reader.FindChunk(mmioFOURCC('f','m','t',' ')) &&
        reader.ReadChunk(&formatData, &chunkSize) &&
        ((WAVEFORMATEX*)formatData)->nBlockAlign &&
        reader.FindChunk(mmioFOURCC('d','a','t','a')) &&
        reader.ReadChunk(&waveData, &chunkSize)) {
        WAVEFORMATEX* source = (WAVEFORMATEX*)formatData;
        format->wFormatTag = WAVE_FORMAT_PCM;
        format->nChannels = source->nChannels;
        format->nSamplesPerSec = source->nSamplesPerSec;
        format->cbSize = 0;
        if (source->wFormatTag == WAVE_FORMAT_PCM) {
            format->nAvgBytesPerSec = source->nAvgBytesPerSec;
            format->nBlockAlign = source->nBlockAlign;
            format->wBitsPerSample = source->wBitsPerSample;
            *size = chunkSize;
            AllocateMemory(1, chunkSize, data, FALSE);
            memcpy(*data, waveData, *size);
        } else {
            HACMSTREAM stream = NULL;
            format->wBitsPerSample = 16;
            format->nBlockAlign = format->nChannels * format->wBitsPerSample / 8;
            format->nAvgBytesPerSec = format->nSamplesPerSec * format->nBlockAlign;
            BOOL prepared = FALSE;
            if (acmStreamOpen(&stream, NULL, source, format, NULL, 0, 0, 0) == MMSYSERR_NOERROR) {
                ACMSTREAMHEADER header;
                if (acmStreamSize(stream, chunkSize, size, ACM_STREAMSIZEF_SOURCE) == MMSYSERR_NOERROR) {
                    AllocateMemory(1, *size, data, FALSE);
                    ZeroMemory(&header, sizeof(header));
                    header.cbStruct = sizeof(header);
                    header.pbSrc = (LPBYTE)waveData;
                    header.cbSrcLength = chunkSize;
                    header.pbDst = (LPBYTE)*data;
                    header.cbDstLength = *size;
                    if (acmStreamPrepareHeader(stream, &header, 0) == MMSYSERR_NOERROR) {
                        prepared = TRUE;
                        if (acmStreamConvert(stream, &header, 0) != MMSYSERR_NOERROR)
                            FreeMemory(data);
                    } else {
                        FreeMemory(data);
                    }
                }
                if (prepared)
                    acmStreamUnprepareHeader(stream, &header, 0);
                if (stream)
                    acmStreamClose(stream, 0);
            }
        }
    }
    if (formatData)
        FreeMemory(&formatData);
    if (waveData)
        FreeMemory(&waveData);
    if (loopStart)
        *loopStart = 0;
    if (loopEnd)
        *loopEnd = 0;
    while (reader.FindChunk(mmioFOURCC('s','m','p','l'))) {
        void* samplerData;
        if (reader.ReadChunk(&samplerData, &chunkSize)) {
            WaveSamplerHeader* sampler = (WaveSamplerHeader*)samplerData;
            if (sampler->loopCount > 0) {
                WaveSamplerLoop* loop = (WaveSamplerLoop*)((char*)samplerData + sizeof(*sampler) + sampler->samplerData);
                if (loop->start * format->nBlockAlign < *size &&
                    loop->end * format->nBlockAlign < *size &&
                    loop->end >= loop->start && !loop->type && !loop->playCount) {
                    if (loopStart)
                        *loopStart = loop->start * format->nBlockAlign;
                    if (loopEnd)
                        *loopEnd = loop->end * format->nBlockAlign;
                }
            }
            FreeMemory(&samplerData);
        }
    }
    if (request && request->request && reader.FindChunk(FOURCC_LIST, mmioFOURCC('I','N','F','O'))) {
        request->title_text = NULL;
        while (reader.FindChunk(0)) {
            if ((request->request & 1) && reader.chunk.id == mmioFOURCC('I','N','A','M'))
                reader.ReadChunk((void**)&request->title_text, NULL, true);
            else
                reader.SkipChunk();
        }
    }
    return *data != NULL;
}
