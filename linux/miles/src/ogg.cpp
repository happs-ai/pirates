// hibachirat's mod: Ogg Vorbis for AIL_decompress_ASI. Windows' Miles decodes a .ogg through its codec
// (miles9\mss64ogg.asi); the game asks it for a whole clip as a .wav image (audio/Voice.cpp ReadWav, the voice clips).
// Here stb_vorbis (third_party/stb_vorbis.c, public domain) decodes the clip into a 16-bit PCM .wav image.
#include "mss.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
// stb_vorbis defines its own __forceinline (the compatibility header's is kept around it).
#pragma push_macro("__forceinline")
#undef __forceinline
#include "stb_vorbis.c"
#pragma pop_macro("__forceinline")

namespace {

void Put16(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

void Put32(uint8_t* p, uint32_t v) {
    Put16(p, v);
    Put16(p + 2, v >> 16);
}

// ".ogg" or "ogg", any letter case.
bool IsOgg(const char* ext) {
    if (ext == NULL) {
        return false;
    }
    if (ext[0] == '.') {
        ext++;
    }
    const char* ogg = "ogg";
    for (int i = 0; i < 3; i++) {
        if (ext[i] == 0 || (ext[i] | 0x20) != ogg[i]) {
            return false;
        }
    }
    return ext[3] == 0;
}

}  // namespace

S32 AILCALL AIL_decompress_ASI(void const* indata, U32 insize, char const* filename_ext, void** wav, U32* wavsize,
                               AILLENGTHYCB callback) {
    (void)callback;
    if (wav == NULL || wavsize == NULL) {
        return 0;
    }
    *wav = NULL;
    *wavsize = 0;
    if (indata == NULL || insize == 0 || !IsOgg(filename_ext)) {
        return 0;
    }
    int channels = 0;
    int rate = 0;
    short* pcm = NULL;
    int frames = stb_vorbis_decode_memory((const unsigned char*)indata, (int)insize, &channels, &rate, &pcm);
    if (frames < 0 || pcm == NULL || channels <= 0) {
        free(pcm);
        return 0;
    }
    uint32_t dataBytes = (uint32_t)frames * (uint32_t)channels * 2;
    uint8_t* image = (uint8_t*)malloc(44 + (size_t)dataBytes);
    if (image == NULL) {
        free(pcm);
        return 0;
    }
    memcpy(image, "RIFF", 4);
    Put32(image + 4, 36 + dataBytes);
    memcpy(image + 8, "WAVEfmt ", 8);
    Put32(image + 16, 16);
    Put16(image + 20, WAVE_FORMAT_PCM);
    Put16(image + 22, (uint32_t)channels);
    Put32(image + 24, (uint32_t)rate);
    Put32(image + 28, (uint32_t)rate * (uint32_t)channels * 2);
    Put16(image + 32, (uint32_t)channels * 2);
    Put16(image + 34, 16);
    memcpy(image + 36, "data", 4);
    Put32(image + 40, dataBytes);
    memcpy(image + 44, pcm, dataBytes);  // little-endian, as the .wav keeps it
    free(pcm);
    *wav = image;
    *wavsize = 44 + dataBytes;
    return 1;
}

// Frees what AIL_decompress_ASI gave.
void AILCALL AIL_mem_free_lock(void* ptr) {
    free(ptr);
}
