/* Herramienta de compilación: genera vuelta.ico con la misma forma que la bandeja. */
#include <stdio.h>
#include <windows.h>
#include "icono.h"

int main(int argc, char **argv)
{
    static const int lados[] = {16, 20, 24, 32, 48, 64};
    enum { N = sizeof lados / sizeof *lados };
    FILE *f = argc > 1 ? fopen(argv[1], "wb") : NULL;
    if (!f) return 1;

    WORD cab[3] = {0, 1, N};
    fwrite(cab, sizeof cab, 1, f);

    DWORD pos = 6 + 16 * N;
    for (int i = 0; i < N; i++) {
        DWORD l = lados[i], mascara = (l + 31) / 32 * 4 * l, bytes = 40 + l * l * 4 + mascara;
        BYTE dim[4] = {(BYTE)l, (BYTE)l, 0, 0};
        WORD fmt[2] = {1, 32};
        fwrite(dim, 4, 1, f);
        fwrite(fmt, 4, 1, f);
        fwrite(&bytes, 4, 1, f);
        fwrite(&pos, 4, 1, f);
        pos += bytes;
    }

    for (int i = 0; i < N; i++) {
        int l = lados[i];
        BITMAPINFOHEADER b = {sizeof b, l, l * 2, 1, 32};
        fwrite(&b, sizeof b, 1, f);
        for (int y = l - 1; y >= 0; y--)
            for (int x = 0; x < l; x++) {
                unsigned p = iconoPixel(x, y, l, 0x1F9D73, 0x1F9D73, 1);
                fwrite(&p, 4, 1, f);
            }
        for (int n = (l + 31) / 32 * 4 * l; n > 0; n--) fputc(0, f);
    }
    return fclose(f);
}
