#pragma once
#include <math.h>

static float cobertura(float d)
{
    float a = 0.5f - d;
    return a < 0 ? 0 : a > 1 ? 1 : a;
}

/* Devuelve ARGB sin premultiplicar. La comparten la bandeja y el .ico del ejecutable. */
static unsigned iconoPixel(int px, int py, int lado, unsigned anillo, unsigned punto, int conPunto)
{
    float u = lado / 16.0f, x = px + 0.5f, y = py + 0.5f;
    float cx = 7.25f * u, cy = 8.75f * u, radio = 5.4f * u;
    float dx = x - cx, dy = y - cy;
    float aAnillo = cobertura(fabsf(sqrtf(dx * dx + dy * dy) - radio) - 0.9f * u);
    float aPunto = 0;

    if (conPunto) {
        float ex = x - (cx + radio * 0.7071f), ey = y - (cy - radio * 0.7071f);
        float d = sqrtf(ex * ex + ey * ey);
        aPunto = cobertura(d - 2.7f * u);
        aAnillo *= 1 - cobertura(d - 3.8f * u);
    }

    float a = aAnillo + aPunto;
    if (a > 1) a = 1;
    return ((unsigned)(a * 255 + 0.5f) << 24) | (aPunto > aAnillo ? punto : anillo);
}
