/* A mono 16-bit WAV writer for the host render tools. */
#pragma once
#include <stdio.h>
#include <stdlib.h>

static void write_wav(const char *path, const float *x, int n, unsigned rate)
{
    FILE *f = fopen(path, "wb");
    if (!f) {
        perror(path);
        exit(1);
    }
    unsigned bytes = (unsigned)n * 2;
    unsigned hdr[] = {0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 0x00010001, rate, rate * 2, 0x00100002,
                      0x61746164, bytes};
    fwrite(hdr, sizeof hdr, 1, f);
    for (int i = 0; i < n; i++) {
        float v = x[i] > 1 ? 1 : x[i] < -1 ? -1 : x[i];
        short s = (short)(v * 32767);
        fwrite(&s, 2, 1, f);
    }
    fclose(f);
}
