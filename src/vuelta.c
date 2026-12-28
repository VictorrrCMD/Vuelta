#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <commctrl.h>
#include <dwmapi.h>
#include "icono.h"

#define MINUTOS      3      /* tiempo entre vueltas la primera vez que se abre */
#define MINUTOS_MAX  120
#define PAUSA_MS     2000   /* sin tocar nada antes de mover el cursor */

/* Radio en px a 96 ppp. Cada paso dura ~15 ms: las vueltas tardan unos 0,75, 1 y 1,5 s. */
static const struct { short radio, pasos; } TAMANOS[3] = {{14, 48}, {40, 64}, {90, 96}};

#define ATAJO_MODS    (MOD_CONTROL | MOD_ALT)
#define ATAJO_TECLA   'G'
#define ATAJO_TEXTO   L"Ctrl + Alt + G"
#define ATAJO2_TECLA  'H'
#define ATAJO2_TEXTO  L"Ctrl + Alt + H"

#define CLASE        L"VueltaVentana"
#define CLASE_AVISO  L"VueltaAviso"
#define NOMBRE       L"Vuelta"
#define REG_APP      L"Software\\Vuelta"
#define REG_RUN      L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define REG_APROBADO L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run"

enum { T_VUELTA = 1, T_PASO, T_RELOJ, T_SWITCH, T_MANUAL, T_CLIC, T_AVISO };
enum { ID_ACTIVO = 100, ID_INICIO, ID_AHORA, ID_ABRIR, ID_SALIR, /* 104: lo usa el instalador */
       ID_AJUSTES, ID_ATRAS, ID_MINUTOS, ID_MENOS, ID_MAS, ID_TAMANO /* y los dos siguientes */ };
enum { WM_BANDEJA = WM_APP + 1, WM_MOSTRAR };

/* Medidas a 96 ppp */
enum { ANCHO = 304, ALTO = 384, ANILLO_Y = 96, ANILLO_R = 72, ANILLO_G = 6,
       FILA_X = 12, FILA_Y = 188, FILA_H = 44, BOTON_X = 24, BOTON_Y = 288, BOTON_H = 40, NOTA_Y = 342,
       GLIFO_Y = 8, GLIFO_L = 36, ATRAS_X = 14, AJUSTES_X = 254,
       TIEMPO_Y = 60, CAMPO_Y = 86, CAMPO_X = 76, CAMPO_W = 152, CIFRA_X = 104, CIFRA_W = 40,
       TAMANO_Y = 146, FICHA_Y = 172, FICHA_W = 80, FICHA_H = 84, HUECO = 8,
       AVISO_W = 172, AVISO_H = 48 };

typedef struct { DWORD fondo, texto, suave, pista, acento, boton, borde, apagado, perilla, resalte; } Paleta;

static const Paleta CLARO  = {0xF6F6F3, 0x1D1F1C, 0x5A5E57, 0xDDDFD8, 0x0F7A58, 0xFFFFFF, 0xCFD2CA, 0x7C8178, 0xFFFFFF, 0xECEDE8};
static const Paleta OSCURO = {0x1E1F1D, 0xF0F1ED, 0xA9ADA4, 0x3A3D38, 0x5CCB9E, 0x2C2E2B, 0x454843, 0x868B82, 0x1E1F1D, 0x292B28};

static HINSTANCE inst;
static HWND ventana, chkActivo, chkInicio, btnAhora, btnAjustes, foco, aviso;
static HWND btnAtras, etqTiempo, edMinutos, btnMenos, btnMas, radTamano[3];
static HFONT fNumero, fTitulo, fTexto, fNota, fGlifo;
static HICON icono;
static Paleta pal;
static UINT ppp = 96, msgBarra;
static BOOL activo = TRUE, esperando, barraClara, oscuro, atajo, atajo2, enAjustes, escribiendo;
static ULONGLONG limite, dobleClic;
static float perilla[2];
static int minutos = MINUTOS, tamano;

static int paso = -1, pasos = 48;
static POINT origen, ultimo;
static float centroX, centroY, radioPx, angulo0;

static int E(int v) { return MulDiv(v, ppp, 96); }
static float Ef(float v) { return v * ppp / 96.0f; }
static COLORREF cr(DWORD c) { return RGB(c >> 16 & 255, c >> 8 & 255, c & 255); }
static DWORD periodo(void) { return minutos * 60000u; }

/* ---------- Registro ---------- */

static DWORD leerDword(HKEY raiz, LPCWSTR clave, LPCWSTR valor, DWORD defecto)
{
    DWORD v, n = sizeof v;
    return RegGetValueW(raiz, clave, valor, RRF_RT_REG_DWORD, NULL, &v, &n) ? defecto : v;
}

static void guardar(LPCWSTR valor, DWORD v)
{
    RegSetKeyValueW(HKEY_CURRENT_USER, REG_APP, valor, REG_DWORD, &v, sizeof v);
}

static BOOL inicioActivado(void)
{
    BYTE b[12];
    DWORD n = sizeof b;
    if (RegGetValueW(HKEY_CURRENT_USER, REG_RUN, NOMBRE, RRF_RT_REG_SZ, NULL, NULL, NULL)) return FALSE;
    /* El Administrador de tareas desactiva el arranque aquí: primer byte impar. */
    if (!RegGetValueW(HKEY_CURRENT_USER, REG_APROBADO, NOMBRE, RRF_RT_REG_BINARY, NULL, b, &n) && (b[0] & 1)) return FALSE;
    return TRUE;
}

static void ponerInicio(BOOL si)
{
    if (si) {
        WCHAR ruta[MAX_PATH], orden[MAX_PATH + 8];
        DWORD n = GetModuleFileNameW(NULL, ruta, MAX_PATH);
        if (!n || n >= MAX_PATH) return;
        wsprintfW(orden, L"\"%s\" /bg", ruta);
        RegSetKeyValueW(HKEY_CURRENT_USER, REG_RUN, NOMBRE, REG_SZ, orden, (lstrlenW(orden) + 1) * sizeof(WCHAR));
        RegDeleteKeyValueW(HKEY_CURRENT_USER, REG_APROBADO, NOMBRE);
    } else {
        RegDeleteKeyValueW(HKEY_CURRENT_USER, REG_RUN, NOMBRE);
    }
}

/* ---------- Dibujo ---------- */

typedef struct { HDC destino, dc; HBITMAP bmp; HGDIOBJ previo; DWORD *px; int x, y, w, h; } Lienzo;

static BOOL abrirLienzo(Lienzo *l, HDC destino, const RECT *r, DWORD fondo)
{
    l->destino = destino;
    l->x = r->left; l->y = r->top;
    l->w = r->right - r->left; l->h = r->bottom - r->top;
    if (l->w <= 0 || l->h <= 0) return FALSE;
    BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), l->w, -l->h, 1, 32}};
    l->bmp = CreateDIBSection(destino, &bi, DIB_RGB_COLORS, (void **)&l->px, NULL, 0);
    if (!l->bmp) return FALSE;
    l->dc = CreateCompatibleDC(destino);
    l->previo = SelectObject(l->dc, l->bmp);
    SetViewportOrgEx(l->dc, -l->x, -l->y, NULL);
    SetBkMode(l->dc, TRANSPARENT);
    for (int i = l->w * l->h; i--;) l->px[i] = fondo;
    return TRUE;
}

static void cerrarLienzo(Lienzo *l)
{
    BitBlt(l->destino, l->x, l->y, l->w, l->h, l->dc, l->x, l->y, SRCCOPY);
    SelectObject(l->dc, l->previo);
    DeleteDC(l->dc);
    DeleteObject(l->bmp);
}

static void mezclar(DWORD *p, DWORD c, float a)
{
    if (a <= 0) return;
    DWORD k = (DWORD)(a * 256), q = 256 - k;
    *p = ((((*p & 0xFF00FF) * q + (c & 0xFF00FF) * k) >> 8) & 0xFF00FF) |
         ((((*p & 0x00FF00) * q + (c & 0x00FF00) * k) >> 8) & 0x00FF00);
}

static void caja(Lienzo *l, float x, float y, float w, float h, float r, DWORD c)
{
    float mx = x + w / 2, my = y + h / 2;
    for (int j = 0; j < l->h; j++) {
        float dy = fabsf(j + l->y + 0.5f - my) - h / 2 + r;
        if (dy > r + 1) continue;
        for (int i = 0; i < l->w; i++) {
            float dx = fabsf(i + l->x + 0.5f - mx) - w / 2 + r;
            float ax = dx > 0 ? dx : 0, ay = dy > 0 ? dy : 0;
            float dentro = dx > dy ? dx : dy;
            mezclar(&l->px[j * l->w + i], c, cobertura(sqrtf(ax * ax + ay * ay) + (dentro < 0 ? dentro : 0) - r));
        }
    }
}

#define DOS_PI 6.2831853f

/* Arco horario desde las 12, con puntas redondas. fin va de 0 a 1. */
static void arco(Lienzo *l, float cx, float cy, float radio, float grosor, float fin, DWORD c)
{
    float ex = cx + radio * sinf(fin * DOS_PI), ey = cy - radio * cosf(fin * DOS_PI);
    for (int j = 0; j < l->h; j++)
        for (int i = 0; i < l->w; i++) {
            float x = i + l->x + 0.5f, y = j + l->y + 0.5f, dx = x - cx, dy = y - cy;
            float d = fabsf(sqrtf(dx * dx + dy * dy) - radio);
            if (d > grosor) continue;
            if (fin < 1) {
                float t = atan2f(dx, -dy) / DOS_PI;
                if (t < 0) t += 1;
                if (t > fin) {
                    float a = sqrtf(dx * dx + (dy + radio) * (dy + radio));
                    float b = sqrtf((x - ex) * (x - ex) + (y - ey) * (y - ey));
                    d = a < b ? a : b;
                }
            }
            mezclar(&l->px[j * l->w + i], c, cobertura(d - grosor / 2));
        }
}

static void texto(Lienzo *l, HFONT f, DWORD c, LPCWSTR s, int x, int y, int w, int h, UINT modo)
{
    RECT r = {x, y, x + w, y + h};
    SelectObject(l->dc, f);
    SetTextColor(l->dc, cr(c));
    DrawTextW(l->dc, s, -1, &r, modo | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

static RECT zonaAnillo(void)
{
    int r = ANILLO_R + 8;
    RECT z = {E(ANCHO / 2 - r), E(ANILLO_Y - r), E(ANCHO / 2 + r), E(ANILLO_Y + r)};
    return z;
}

static void refrescarAnillo(void)
{
    RECT z = zonaAnillo();
    InvalidateRect(ventana, &z, FALSE);
}

static void pintarAjustes(Lienzo *l)
{
    int ancho = ANCHO - 2 * BOTON_X;
    float b = GetFocus() == edMinutos ? Ef(2) : Ef(1);
    caja(l, Ef(CAMPO_X), Ef(CAMPO_Y), Ef(CAMPO_W), Ef(BOTON_H), Ef(8), b > Ef(1) ? pal.acento : pal.borde);
    caja(l, Ef(CAMPO_X) + b, Ef(CAMPO_Y) + b, Ef(CAMPO_W) - 2 * b, Ef(BOTON_H) - 2 * b, Ef(8) - b, pal.boton);
    texto(l, fTexto, pal.suave, L"min", E(CIFRA_X + CIFRA_W + 5), E(CAMPO_Y), E(40), E(BOTON_H), DT_LEFT);
    texto(l, fTitulo, pal.texto, L"Ajustes", E(ATRAS_X + GLIFO_L + 4), E(GLIFO_Y), E(160), E(GLIFO_L), DT_LEFT);
    texto(l, fTexto, pal.texto, L"Tamaño de la vuelta", E(BOTON_X), E(TAMANO_Y), E(ancho), E(20), DT_LEFT);
    texto(l, fNota, pal.suave, L"Los cambios se guardan al momento.", E(BOTON_X), E(NOTA_Y), E(ancho), E(20), DT_LEFT);
}

static void pintarVentana(HDC dc, const RECT *r)
{
    Lienzo l;
    if (!abrirLienzo(&l, dc, r, pal.fondo)) return;
    if (enAjustes) {
        pintarAjustes(&l);
        cerrarLienzo(&l);
        return;
    }

    ULONGLONG ahora = GetTickCount64();
    DWORD resta = !activo ? periodo() : limite > ahora ? (DWORD)(limite - ahora) : 0;
    LPCWSTR pie = L"próxima vuelta";
    float avance = 1 - resta / (float)periodo();
    BOOL girando = paso >= 0;

    if (girando) { avance = paso / (float)pasos; resta = 0; pie = L"dando la vuelta"; }
    else if (!activo) pie = L"en pausa";
    else if (esperando) { resta = 0; avance = 1; pie = L"esperando pausa"; }

    float cx = Ef(ANCHO / 2), cy = Ef(ANILLO_Y), radio = Ef(ANILLO_R - ANILLO_G / 2.0f), g = Ef(ANILLO_G);
    arco(&l, cx, cy, radio, g, 1, pal.pista);
    if (activo || girando) {
        float p = Ef(6);
        arco(&l, cx, cy, radio, g, avance, pal.acento);
        caja(&l, cx + radio * sinf(avance * DOS_PI) - p, cy - radio * cosf(avance * DOS_PI) - p, 2 * p, 2 * p, p, pal.acento);
    }

    WCHAR s[16];
    int seg = (resta + 999) / 1000;
    wsprintfW(s, L"%d:%02d", seg / 60, seg % 60);
    texto(&l, fNumero, activo || girando ? pal.texto : pal.suave, s, 0, E(ANILLO_Y - 34), E(ANCHO), E(48), DT_CENTER);
    texto(&l, fNota, pal.suave, pie, 0, E(ANILLO_Y + 14), E(ANCHO), E(20), DT_CENTER);
    texto(&l, fNota, pal.suave, L"Si cierras la ventana, sigue en la bandeja.", E(BOTON_X), E(NOTA_Y), E(ANCHO - 2 * BOTON_X), E(20), DT_LEFT);
    cerrarLienzo(&l);
}

static void pintarControl(const NMCUSTOMDRAW *n)
{
    Lienzo l;
    RECT r;
    HWND h = n->hdr.hwndFrom;
    GetClientRect(h, &r);
    if (!abrirLienzo(&l, n->hdc, &r, pal.fondo)) return;

    BOOL sobre = n->uItemState & CDIS_HOT, pulsado = n->uItemState & CDIS_SELECTED;
    BOOL conFoco = GetFocus() == h && !(SendMessageW(h, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS);
    float w = (float)r.right, alto = (float)r.bottom, rad = Ef(8), u = Ef(1);
    WCHAR s[48];
    GetWindowTextW(h, s, 48);

    int ficha = GetDlgCtrlID(h) - ID_TAMANO;
    BOOL esFicha = ficha >= 0 && ficha < 3, elegida = esFicha && ficha == tamano, util = IsWindowEnabled(h);
    BOOL marco = esFicha || h == btnAhora || h == btnMenos || h == btnMas;
    LPCWSTR glifo = h == btnAjustes ? L"\xE713" : h == btnAtras ? L"\xE72B" : h == btnMenos ? L"\xE738" : h == btnMas ? L"\xE710" : NULL;

    DWORD relleno = util && (sobre || pulsado) ? pal.resalte : marco && util ? pal.boton : pal.fondo;
    if (conFoco || elegida) {
        /* La ficha elegida ya va en acento, así que su foco se marca con el color del texto. */
        caja(&l, 0, 0, w, alto, rad, conFoco && elegida ? pal.texto : pal.acento);
        caja(&l, 2 * u, 2 * u, w - 4 * u, alto - 4 * u, rad - 2 * u, relleno);
    } else {
        float b = marco ? u : 0;
        if (marco) caja(&l, 0, 0, w, alto, rad, pulsado ? pal.apagado : pal.borde);
        caja(&l, b, b, w - 2 * b, alto - 2 * b, rad - b, relleno);
    }

    if (glifo) {
        texto(&l, fGlifo, util ? pal.texto : pal.apagado, glifo, 0, 0, r.right, r.bottom, DT_CENTER);
    } else if (esFicha) {
        static const float radios[3] = {5, 11, 19};
        arco(&l, w / 2, Ef(33), Ef(radios[ficha]), Ef(2.5f), 1, elegida ? pal.acento : pal.apagado);
        texto(&l, fNota, pal.texto, s, 0, E(58), r.right, E(20), DT_CENTER);
    } else if (h == btnAhora) {
        texto(&l, fTexto, pal.texto, s, E(12), 0, r.right - E(24), r.bottom, DT_LEFT);
        texto(&l, fNota, pal.suave, atajo2 ? ATAJO2_TEXTO : L"Atajo ocupado", E(12), 0, r.right - E(24), r.bottom, DT_RIGHT);
    } else {
        float t = perilla[h == chkInicio], sw = Ef(40), sh = Ef(22), x = w - sw - Ef(12), y = (alto - sh) / 2, m = Ef(4);
        DWORD c = pal.apagado;
        mezclar(&c, pal.acento, t);
        caja(&l, x, y, sw, sh, sh / 2, c);
        caja(&l, x + m + t * (sw - sh), y + m, sh - 2 * m, sh - 2 * m, sh / 2 - m, pal.perilla);
        texto(&l, fTexto, pal.texto, s, E(12), 0, (int)x - E(20), r.bottom, DT_LEFT);
        if (h == chkActivo)
            texto(&l, fNota, pal.suave, atajo ? ATAJO_TEXTO : ATAJO_TEXTO L" ocupado", E(12), 0, (int)x - E(24), r.bottom, DT_RIGHT);
    }
    cerrarLienzo(&l);
}

/* ---------- Tema, fuentes y bandeja ---------- */

static HICON crearIcono(int lado, DWORD anillo, DWORD punto, BOOL conPunto)
{
    BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), lado, -lado, 1, 32}};
    DWORD *px;
    ICONINFO ii = {TRUE};
    ii.hbmColor = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, (void **)&px, NULL, 0);
    if (!ii.hbmColor) return NULL;
    for (int y = 0; y < lado; y++)
        for (int x = 0; x < lado; x++) px[y * lado + x] = iconoPixel(x, y, lado, anillo, punto, conPunto);
    ii.hbmMask = CreateBitmap(lado, lado, 1, 1, NULL);
    HICON h = CreateIconIndirect(&ii);
    DeleteObject(ii.hbmColor);
    DeleteObject(ii.hbmMask);
    return h;
}

static void bandeja(DWORD orden)
{
    NOTIFYICONDATAW n = {sizeof n};
    n.hWnd = ventana;
    n.uID = 1;
    if (orden != NIM_DELETE) {
        HICON viejo = icono;
        DWORD tinta = barraClara ? 0x1D1F1C : 0xFFFFFF;
        icono = crearIcono(GetSystemMetricsForDpi(SM_CXSMICON, GetDpiForSystem()), tinta, barraClara ? CLARO.acento : OSCURO.acento, activo);
        n.uFlags = NIF_ICON | NIF_TIP | NIF_SHOWTIP | NIF_MESSAGE;
        n.uCallbackMessage = WM_BANDEJA;
        n.hIcon = icono;
        wsprintfW(n.szTip, activo ? L"Vuelta: activo, cada %d min\nDoble clic para pausar" : L"Vuelta: en pausa\nDoble clic para activar", minutos);
        Shell_NotifyIconW(orden, &n);
        if (orden == NIM_ADD) {
            n.uVersion = NOTIFYICON_VERSION_4;
            Shell_NotifyIconW(NIM_SETVERSION, &n);
        }
        if (viejo) DestroyIcon(viejo);
    } else {
        Shell_NotifyIconW(NIM_DELETE, &n);
    }
}

/* Con el atajo no hay nada a la vista que confirme el cambio. Ventana propia y no una
   notificación, para que se vea aunque estén apagadas; se destruye al ocultarse. */
static LRESULT CALLBACK procAviso(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_PAINT) {
        PAINTSTRUCT ps;
        Lienzo z;
        RECT r;
        HDC dc = BeginPaint(h, &ps);
        GetClientRect(h, &r);
        if (abrirLienzo(&z, dc, &r, pal.fondo)) {
            float cx = Ef(28), cy = Ef(AVISO_H / 2), radio = Ef(8), p = Ef(3.5f), d = radio * 0.7071f;
            arco(&z, cx, cy, radio, Ef(2.5f), 1, activo ? pal.acento : pal.apagado);
            if (activo) caja(&z, cx + d - p, cy - d - p, 2 * p, 2 * p, p, pal.acento);
            texto(&z, fTexto, pal.texto, activo ? L"Vuelta activada" : L"Vuelta en pausa", E(50), 0, r.right - E(50), r.bottom, DT_LEFT);
            cerrarLienzo(&z);
        }
        EndPaint(h, &ps);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static void avisar(void)
{
    POINT p = {0, 0};
    MONITORINFO mi = {sizeof mi};
    GetCursorPos(&p);
    GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), &mi);
    if (!aviso) {
        DWORD redondeo = DWMWCP_ROUND;
        aviso = CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, CLASE_AVISO, NOMBRE, WS_POPUP, 0, 0, 0, 0, NULL, NULL, inst, NULL);
        if (!aviso) return;
        DwmSetWindowAttribute(aviso, DWMWA_WINDOW_CORNER_PREFERENCE, &redondeo, sizeof redondeo);
    }
    COLORREF b = cr(pal.borde);
    DwmSetWindowAttribute(aviso, DWMWA_BORDER_COLOR, &b, sizeof b);
    SetWindowPos(aviso, HWND_TOPMOST, mi.rcWork.right - E(AVISO_W + 12), mi.rcWork.bottom - E(AVISO_H + 12), E(AVISO_W), E(AVISO_H), SWP_NOACTIVATE | SWP_SHOWWINDOW);
    InvalidateRect(aviso, NULL, FALSE);
    SetTimer(ventana, T_AVISO, 1200, NULL);
}

static void quitarAviso(void)
{
    KillTimer(ventana, T_AVISO);
    if (aviso) DestroyWindow(aviso);
    aviso = NULL;
}

static void cargarTema(void)
{
    static const WCHAR clave[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
    HIGHCONTRASTW hc = {sizeof hc};
    oscuro = !leerDword(HKEY_CURRENT_USER, clave, L"AppsUseLightTheme", 1);
    barraClara = leerDword(HKEY_CURRENT_USER, clave, L"SystemUsesLightTheme", 0);
    pal = oscuro ? OSCURO : CLARO;

    if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON)) {
#define SIS(i) (GetRValue(GetSysColor(i)) << 16 | GetGValue(GetSysColor(i)) << 8 | GetBValue(GetSysColor(i)))
        pal.fondo = pal.boton = pal.resalte = pal.perilla = SIS(COLOR_WINDOW);
        pal.texto = pal.suave = pal.borde = pal.apagado = SIS(COLOR_WINDOWTEXT);
        pal.pista = SIS(COLOR_GRAYTEXT);
        pal.acento = SIS(COLOR_HIGHLIGHT);
    }

    BOOL d = oscuro;
    COLORREF f = cr(pal.fondo), t = cr(pal.texto);
    DwmSetWindowAttribute(ventana, DWMWA_USE_IMMERSIVE_DARK_MODE, &d, sizeof d);
    DwmSetWindowAttribute(ventana, DWMWA_CAPTION_COLOR, &f, sizeof f);
    DwmSetWindowAttribute(ventana, DWMWA_TEXT_COLOR, &t, sizeof t);
    RedrawWindow(ventana, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

static HFONT fuente(int px, int peso, LPCWSTR cara)
{
    return CreateFontW(-E(px), 0, 0, 0, peso, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, cara);
}

/* Windows 10 trae los mismos glifos, en las mismas posiciones, con otro nombre de fuente. */
static HFONT fuenteGlifos(void)
{
    WCHAR cara[LF_FACESIZE] = L"";
    HFONT f = fuente(16, FW_NORMAL, L"Segoe Fluent Icons");
    HDC dc = CreateCompatibleDC(NULL);
    HGDIOBJ previo = SelectObject(dc, f);
    GetTextFaceW(dc, LF_FACESIZE, cara);
    SelectObject(dc, previo);
    DeleteDC(dc);
    if (!lstrcmpiW(cara, L"Segoe Fluent Icons")) return f;
    DeleteObject(f);
    return fuente(16, FW_NORMAL, L"Segoe MDL2 Assets");
}

static void colocar(void)
{
    HFONT viejas[] = {fNumero, fTitulo, fTexto, fNota, fGlifo};
    fNumero = fuente(38, FW_SEMIBOLD, L"Segoe UI Variable Display");
    fTitulo = fuente(16, FW_SEMIBOLD, L"Segoe UI Variable Text");
    fTexto = fuente(14, FW_NORMAL, L"Segoe UI Variable Text");
    fNota = fuente(12, FW_NORMAL, L"Segoe UI Variable Text");
    fGlifo = fuenteGlifos();

    SetWindowFont(etqTiempo, fTexto, FALSE);
    SetWindowFont(edMinutos, fTexto, FALSE);
    SendMessageW(edMinutos, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);
    for (int i = 0; i < 5; i++) if (viejas[i]) DeleteObject(viejas[i]);

    MoveWindow(btnAjustes, E(AJUSTES_X), E(GLIFO_Y), E(GLIFO_L), E(GLIFO_L), TRUE);
    MoveWindow(btnAtras, E(ATRAS_X), E(GLIFO_Y), E(GLIFO_L), E(GLIFO_L), TRUE);
    MoveWindow(etqTiempo, E(BOTON_X), E(TIEMPO_Y), E(ANCHO - 2 * BOTON_X), E(20), TRUE);
    MoveWindow(btnMenos, E(BOTON_X), E(CAMPO_Y), E(CAMPO_X - HUECO - BOTON_X), E(BOTON_H), TRUE);
    /* La cifra es un control aparte: se centra como DrawText para que quede a la altura de "min". */
    TEXTMETRICW tm;
    HDC dc = CreateCompatibleDC(NULL);
    HGDIOBJ previo = SelectObject(dc, fTexto);
    GetTextMetricsW(dc, &tm);
    SelectObject(dc, previo);
    DeleteDC(dc);
    MoveWindow(edMinutos, E(CIFRA_X), E(CAMPO_Y) + (E(BOTON_H) - tm.tmHeight) / 2, E(CIFRA_W), tm.tmHeight, TRUE);
    MoveWindow(btnMas, E(CAMPO_X + CAMPO_W + HUECO), E(CAMPO_Y), E(CAMPO_X - HUECO - BOTON_X), E(BOTON_H), TRUE);
    for (int i = 0; i < 3; i++)
        MoveWindow(radTamano[i], E(BOTON_X + i * (FICHA_W + HUECO)), E(FICHA_Y), E(FICHA_W), E(FICHA_H), TRUE);
    MoveWindow(chkActivo, E(FILA_X), E(FILA_Y), E(ANCHO - 2 * FILA_X), E(FILA_H), TRUE);
    MoveWindow(chkInicio, E(FILA_X), E(FILA_Y + FILA_H), E(ANCHO - 2 * FILA_X), E(FILA_H), TRUE);
    MoveWindow(btnAhora, E(BOTON_X), E(BOTON_Y), E(ANCHO - 2 * BOTON_X), E(BOTON_H), TRUE);
}

/* ---------- La vuelta ---------- */

static BOOL botonPulsado(void)
{
    return (GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON) | GetAsyncKeyState(VK_MBUTTON)) & 0x8000;
}

static void armarReloj(void)
{
    if (!IsWindowVisible(ventana)) return;
    if (enAjustes) {
        KillTimer(ventana, T_RELOJ);
        return;
    }
    ULONGLONG ahora = GetTickCount64();
    if (activo && !esperando && paso < 0 && limite > ahora) SetTimer(ventana, T_RELOJ, (UINT)((limite - ahora) % 1000) + 10, NULL);
    else KillTimer(ventana, T_RELOJ);
    refrescarAnillo();
}

static void programar(void)
{
    esperando = FALSE;
    if (activo) {
        limite = GetTickCount64() + periodo();
        SetCoalescableTimer(ventana, T_VUELTA, periodo(), NULL, 500);
    } else {
        KillTimer(ventana, T_VUELTA);
    }
    armarReloj();
}

/* SendInput cuenta como actividad real para Windows; SetCursorPos por sí solo no. */
static BOOL moverA(int x, int y)
{
    int vx = GetSystemMetrics(SM_XVIRTUALSCREEN), vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN), vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    INPUT in = {INPUT_MOUSE};
    in.mi.dx = (LONG)((((LONGLONG)(x - vx) * 2 + 1) * 32768) / vw);
    in.mi.dy = (LONG)((((LONGLONG)(y - vy) * 2 + 1) * 32768) / vh);
    in.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK;
    ultimo.x = x;
    ultimo.y = y;
    return SendInput(1, &in, sizeof in) == 1;
}

static void terminarVuelta(void)
{
    KillTimer(ventana, T_PASO);
    paso = -1;
    programar();
}

static void empezarVuelta(void)
{
    MONITORINFO mi = {sizeof mi};
    if (paso >= 0) return;
    if (!GetCursorPos(&origen) || !GetMonitorInfoW(MonitorFromPoint(origen, MONITOR_DEFAULTTONEAREST), &mi)) {
        programar();
        return;
    }

    /* El punto de partida queda sobre la circunferencia. Se prueba primero con el centro arriba
       y se va girando de 15 en 15 grados, a un lado y a otro, hasta que el círculo cabe en pantalla. */
    float r = radioPx = (float)E(TAMANOS[tamano].radio);
    float x0 = mi.rcMonitor.left + r, x1 = mi.rcMonitor.right - 1 - r, y0 = mi.rcMonitor.top + r, y1 = mi.rcMonitor.bottom - 1 - r;
    int i = 0;
    for (; i < 24; i++) {
        float a = (i & 1 ? 1 : -1) * ((i + 1) / 2) * DOS_PI / 24;
        centroX = origen.x + r * sinf(a);
        centroY = origen.y - r * cosf(a);
        if (centroX > x0 - 0.5f && centroX < x1 + 0.5f && centroY > y0 - 0.5f && centroY < y1 + 0.5f) break;
    }
    if (i == 24) {
        /* En una esquina ningún círculo pasa por el cursor sin cortarse: se arrima al más cercano. */
        centroX = min(max((float)origen.x, x0), x1);
        centroY = min(max((float)origen.y, y0), y1);
    }
    angulo0 = atan2f(origen.y - centroY, origen.x - centroX);

    ultimo = origen;
    esperando = FALSE;
    pasos = TAMANOS[tamano].pasos;
    paso = 0;
    KillTimer(ventana, T_VUELTA);
    KillTimer(ventana, T_RELOJ);
    SetTimer(ventana, T_PASO, USER_TIMER_MINIMUM, NULL);
}

static void darPaso(void)
{
    POINT p;
    if (paso < 0) return;
    /* Si la persona toma el mouse a mitad de la vuelta, se le cede el control. */
    if (!GetCursorPos(&p) || abs(p.x - ultimo.x) > 2 || abs(p.y - ultimo.y) > 2 || botonPulsado()) {
        terminarVuelta();
        return;
    }
    if (++paso >= pasos) {
        moverA(origen.x, origen.y);
        SetCursorPos(origen.x, origen.y);
        terminarVuelta();
        return;
    }
    float a = angulo0 + DOS_PI * paso / pasos;
    if (!moverA((int)floorf(centroX + radioPx * cosf(a) + 0.5f), (int)floorf(centroY + radioPx * sinf(a) + 0.5f))) {
        terminarVuelta();
        return;
    }
    if (IsWindowVisible(ventana) && !enAjustes) refrescarAnillo();
}

static void tocaVuelta(void)
{
    LASTINPUTINFO li = {sizeof li};
    GetLastInputInfo(&li);
    if (botonPulsado() || GetTickCount() - li.dwTime < PAUSA_MS) {
        esperando = TRUE;
        SetTimer(ventana, T_VUELTA, 1000, NULL);
        armarReloj();
        return;
    }
    empezarVuelta();
}

/* ---------- Ventana ---------- */

static void moverPerillas(BOOL animar)
{
    BOOL permitido = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &permitido, 0);
    if (animar && permitido && IsWindowVisible(ventana)) {
        SetTimer(ventana, T_SWITCH, USER_TIMER_MINIMUM, NULL);
        return;
    }
    perilla[0] = Button_GetCheck(chkActivo) ? 1.0f : 0.0f;
    perilla[1] = Button_GetCheck(chkInicio) ? 1.0f : 0.0f;
    InvalidateRect(chkActivo, NULL, FALSE);
    InvalidateRect(chkInicio, NULL, FALSE);
}

static void pasoPerillas(void)
{
    HWND h[2] = {chkActivo, chkInicio};
    BOOL sigue = FALSE;
    for (int i = 0; i < 2; i++) {
        float meta = Button_GetCheck(h[i]) ? 1.0f : 0.0f, d = meta - perilla[i];
        if (d == 0) continue;
        perilla[i] = fabsf(d) < 0.03f ? meta : perilla[i] + d * 0.35f;
        if (perilla[i] != meta) sigue = TRUE;
        InvalidateRect(h[i], NULL, FALSE);
    }
    if (!sigue) KillTimer(ventana, T_SWITCH);
}

static void ponerActivo(BOOL si)
{
    activo = si;
    Button_SetCheck(chkActivo, si);
    moverPerillas(TRUE);
    if (paso < 0) programar();
    bandeja(NIM_MODIFY);
}

/* ---------- Ajustes ---------- */

static void escribirMinutos(void)
{
    escribiendo = TRUE;
    SetDlgItemInt(ventana, ID_MINUTOS, minutos, FALSE);
    escribiendo = FALSE;
}

static void ponerMinutos(int v)
{
    v = max(1, min(v, MINUTOS_MAX));
    if (v != minutos) {
        minutos = v;
        guardar(L"Minutos", v);
        if (paso < 0) programar();
        bandeja(NIM_MODIFY);
    }
    if ((v == 1 && GetFocus() == btnMenos) || (v == MINUTOS_MAX && GetFocus() == btnMas)) SetFocus(edMinutos);
    EnableWindow(btnMenos, v > 1);
    EnableWindow(btnMas, v < MINUTOS_MAX);
}

/* Al salir del campo, lo que no vale se corrige: vacío o cero vuelve al valor anterior. */
static void cerrarMinutos(void)
{
    UINT v = GetDlgItemInt(ventana, ID_MINUTOS, NULL, FALSE);
    if (v) ponerMinutos((int)v);
    escribirMinutos();
}

static void ponerTamano(int v)
{
    if (v != tamano) guardar(L"Tamano", v);
    tamano = v;
    for (int i = 0; i < 3; i++) {
        LONG e = GetWindowLongW(radTamano[i], GWL_STYLE);
        SetWindowLongW(radTamano[i], GWL_STYLE, i == v ? e | WS_TABSTOP : e & ~WS_TABSTOP);
        Button_SetCheck(radTamano[i], i == v);
        InvalidateRect(radTamano[i], NULL, FALSE);
    }
}

static void ponerVista(BOOL ajustes)
{
    HWND a[] = {btnAtras, etqTiempo, edMinutos, btnMenos, btnMas, radTamano[0], radTamano[1], radTamano[2]};
    HWND p[] = {btnAjustes, chkActivo, chkInicio};
    if (enAjustes == ajustes) return;
    enAjustes = ajustes;
    foco = ajustes ? btnAtras : btnAjustes;
    ShowWindow(foco, SW_SHOWNA);
    if (GetActiveWindow() == ventana) SetFocus(foco);
    for (int i = 0; i < 8; i++) ShowWindow(a[i], ajustes ? SW_SHOWNA : SW_HIDE);
    for (int i = 0; i < 3; i++) ShowWindow(p[i], ajustes ? SW_HIDE : SW_SHOWNA);
    InvalidateRect(ventana, NULL, FALSE);
    armarReloj();
}

static void ocultar(void)
{
    ShowWindow(ventana, SW_HIDE);
    ponerVista(FALSE);
    KillTimer(ventana, T_RELOJ);
    KillTimer(ventana, T_SWITCH);
}

static void mostrar(void)
{
    if (!IsWindowVisible(ventana)) {
        POINT p = {0, 0};
        MONITORINFO mi = {sizeof mi};
        RECT r = {0, 0};
        GetCursorPos(&p);
        GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), &mi);
        /* Primero cambia de monitor, para que WM_DPICHANGED ajuste el tamaño antes de alinear. */
        SetWindowPos(ventana, NULL, mi.rcWork.left, mi.rcWork.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        GetWindowRect(ventana, &r);
        SetWindowPos(ventana, NULL, mi.rcWork.right - (r.right - r.left) - E(12), mi.rcWork.bottom - (r.bottom - r.top) - E(12),
                     0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        Button_SetCheck(chkInicio, inicioActivado());
        moverPerillas(FALSE);
    }
    ShowWindow(ventana, SW_SHOWNORMAL);
    SetForegroundWindow(ventana);
    armarReloj();
}

static void alternarVentana(void)
{
    if (IsWindowVisible(ventana)) ocultar();
    else mostrar();
}

static void menu(int x, int y)
{
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, ID_ABRIR, L"Abrir");
    AppendMenuW(m, MF_STRING, ID_ACTIVO, activo ? L"Pausar\t" ATAJO_TEXTO : L"Activar\t" ATAJO_TEXTO);
    AppendMenuW(m, MF_STRING, ID_AHORA, L"Dar una vuelta ahora\t" ATAJO2_TEXTO);
    AppendMenuW(m, MF_STRING, ID_AJUSTES, L"Ajustes");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, ID_SALIR, L"Salir");
    SetMenuDefaultItem(m, ID_ACTIVO, FALSE);
    SetForegroundWindow(ventana);
    int id = TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, x, y, 0, ventana, NULL);
    DestroyMenu(m);
    switch (id) {
    case ID_ABRIR:  mostrar(); break;
    case ID_ACTIVO: ponerActivo(!activo); break;
    case ID_AHORA:  SetTimer(ventana, T_MANUAL, 300, NULL); break;
    case ID_AJUSTES: mostrar(); ponerVista(TRUE); break;
    case ID_SALIR:  DestroyWindow(ventana); break;
    }
}

static HWND control(LPCWSTR clase, LPCWSTR s, DWORD estilo, int id)
{
    return CreateWindowW(clase, s, WS_CHILD | estilo, 0, 0, 0, 0, ventana, (HMENU)(INT_PTR)id, inst, NULL);
}

static HWND boton(LPCWSTR s, DWORD estilo, int id)
{
    return control(L"BUTTON", s, WS_TABSTOP | estilo, id);
}

/* El orden de creación es el del tabulador. La etiqueta va justo antes del campo
   porque de ahí toma su nombre el lector de pantalla. */
static void crearControles(void)
{
    btnAtras = boton(L"Volver", BS_PUSHBUTTON | WS_GROUP, ID_ATRAS);
    etqTiempo = control(L"STATIC", L"Tiempo entre vueltas", SS_LEFT | SS_CENTERIMAGE, 0);
    edMinutos = control(L"EDIT", L"", WS_TABSTOP | ES_NUMBER | ES_RIGHT | ES_AUTOHSCROLL, ID_MINUTOS);
    btnMenos = boton(L"Un minuto menos", BS_PUSHBUTTON, ID_MENOS);
    btnMas = boton(L"Un minuto más", BS_PUSHBUTTON, ID_MAS);
    radTamano[0] = boton(L"Pequeña", BS_AUTORADIOBUTTON | WS_GROUP, ID_TAMANO);
    radTamano[1] = boton(L"Mediana", BS_AUTORADIOBUTTON, ID_TAMANO + 1);
    radTamano[2] = boton(L"Grande", BS_AUTORADIOBUTTON, ID_TAMANO + 2);
    chkActivo = boton(L"Activo", BS_AUTOCHECKBOX | WS_GROUP | WS_VISIBLE, ID_ACTIVO);
    chkInicio = boton(L"Abrir con Windows", BS_AUTOCHECKBOX | WS_VISIBLE, ID_INICIO);
    btnAhora = boton(L"Dar una vuelta ahora", BS_PUSHBUTTON | WS_VISIBLE, ID_AHORA);
    btnAjustes = boton(L"Ajustes", BS_PUSHBUTTON | WS_VISIBLE, ID_AJUSTES);

    Edit_LimitText(edMinutos, 3);
    Button_SetCheck(chkActivo, activo);
    Button_SetCheck(chkInicio, inicioActivado());
    escribirMinutos();
    ponerMinutos(minutos);
    ponerTamano(tamano);
    foco = chkActivo;
}

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_CREATE:
        ventana = h;
        ppp = GetDpiForWindow(h);
        crearControles();
        atajo = RegisterHotKey(h, 1, ATAJO_MODS | MOD_NOREPEAT, ATAJO_TECLA);
        atajo2 = RegisterHotKey(h, 2, ATAJO_MODS | MOD_NOREPEAT, ATAJO2_TECLA);
        SendMessageW(h, WM_CHANGEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS), 0);
        moverPerillas(FALSE);
        colocar();
        cargarTema();
        bandeja(NIM_ADD);
        programar();
        return 0;

    case WM_TIMER:
        switch (w) {
        case T_VUELTA: KillTimer(h, T_VUELTA); if (activo) tocaVuelta(); break;
        case T_PASO:   darPaso(); break;
        case T_RELOJ:  armarReloj(); break;
        case T_SWITCH: pasoPerillas(); break;
        case T_MANUAL: KillTimer(h, T_MANUAL); empezarVuelta(); break;
        case T_CLIC:   KillTimer(h, T_CLIC); alternarVentana(); break;
        case T_AVISO:  quitarAviso(); break;
        }
        return 0;

    case WM_HOTKEY:
        if (w == 2) {
            empezarVuelta();
            return 0;
        }
        ponerActivo(!activo);
        if (!IsWindowVisible(h)) avisar();
        return 0;

    case WM_COMMAND:
        switch (LOWORD(w)) {
        case ID_ACTIVO: ponerActivo(Button_GetCheck(chkActivo)); break;
        case ID_INICIO:
            ponerInicio(Button_GetCheck(chkInicio));
            Button_SetCheck(chkInicio, inicioActivado());
            moverPerillas(TRUE);
            break;
        case ID_AHORA:  SetTimer(h, T_MANUAL, 300, NULL); break;
        case ID_SALIR:  DestroyWindow(h); break;
        case ID_AJUSTES: ponerVista(TRUE); break;
        case ID_ATRAS:  ponerVista(FALSE); break;
        case ID_MENOS:
        case ID_MAS:
            ponerMinutos(minutos + (LOWORD(w) == ID_MAS ? 1 : -1));
            escribirMinutos();
            break;
        case ID_MINUTOS:
            if (HIWORD(w) == EN_CHANGE && !escribiendo) {
                UINT v = GetDlgItemInt(h, ID_MINUTOS, NULL, FALSE);
                if (v >= 1 && v <= MINUTOS_MAX) ponerMinutos((int)v);
            } else if (HIWORD(w) == EN_SETFOCUS || HIWORD(w) == EN_KILLFOCUS) {
                if (HIWORD(w) == EN_KILLFOCUS) cerrarMinutos();
                InvalidateRect(h, NULL, FALSE);
            }
            break;
        case ID_TAMANO:
        case ID_TAMANO + 1:
        case ID_TAMANO + 2: ponerTamano(LOWORD(w) - ID_TAMANO); break;
        case IDOK:
            if (GetFocus() == edMinutos) { cerrarMinutos(); Edit_SetSel(edMinutos, 0, -1); }
            else if (GetParent(GetFocus()) == h) SendMessageW(GetFocus(), BM_CLICK, 0, 0);
            break;
        case IDCANCEL:  if (enAjustes) ponerVista(FALSE); else ocultar(); break;
        }
        return 0;

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC: {
        COLORREF f = cr(m == WM_CTLCOLOREDIT ? pal.boton : pal.fondo);
        SetTextColor((HDC)w, cr(pal.texto));
        SetBkColor((HDC)w, f);
        SetDCBrushColor((HDC)w, f);
        return (LRESULT)GetStockObject(DC_BRUSH);
    }
    case WM_LBUTTONDOWN: {
        /* El campo se ve más grande que el control de edición: todo su recuadro es clicable. */
        POINT p = {(short)LOWORD(l), (short)HIWORD(l)};
        RECT z = {E(CAMPO_X), E(CAMPO_Y), E(CAMPO_X + CAMPO_W), E(CAMPO_Y + BOTON_H)};
        if (enAjustes && PtInRect(&z, p)) { SetFocus(edMinutos); Edit_SetSel(edMinutos, 0, -1); }
        return 0;
    }

    case WM_NOTIFY:
        if (((NMHDR *)l)->code == NM_CUSTOMDRAW) {
            if (((NMCUSTOMDRAW *)l)->dwDrawStage == CDDS_PREERASE) pintarControl((NMCUSTOMDRAW *)l);
            return CDRF_SKIPDEFAULT;
        }
        return 0;

    case WM_BANDEJA:
        switch (LOWORD(l)) {
        /* El clic simple espera por si llega el segundo; el doble trae otro NIN_SELECT detrás, que se descarta. */
        case NIN_SELECT:
            if (GetTickCount64() - dobleClic > GetDoubleClickTime()) SetTimer(h, T_CLIC, GetDoubleClickTime(), NULL);
            break;
        case WM_LBUTTONDBLCLK:
            KillTimer(h, T_CLIC);
            dobleClic = GetTickCount64();
            ponerActivo(!activo);
            break;
        case NIN_KEYSELECT:  alternarVentana(); break;
        case WM_CONTEXTMENU: menu((short)LOWORD(w), (short)HIWORD(w)); break;
        }
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        pintarVentana(dc, &ps.rcPaint);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_MOSTRAR:    mostrar(); return 0;
    case WM_CLOSE:      ocultar(); return 0;

    case WM_ACTIVATE:
        if (LOWORD(w) == WA_INACTIVE) { if (GetParent(GetFocus()) == h) foco = GetFocus(); }
        else SetFocus(foco);
        return 0;

    case WM_DPICHANGED: {
        const RECT *r = (const RECT *)l;
        ppp = HIWORD(w);
        SetWindowPos(h, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        colocar();
        RedrawWindow(h, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN);
        return 0;
    }
    case WM_SETTINGCHANGE:
        if (w == SPI_SETHIGHCONTRAST || (l && !lstrcmpiW((LPCWSTR)l, L"ImmersiveColorSet"))) {
            cargarTema();
            bandeja(NIM_MODIFY);
        }
        return 0;

    case WM_POWERBROADCAST:
        if (w == PBT_APMRESUMEAUTOMATIC && paso < 0) programar();
        return TRUE;

    case WM_DESTROY:
        bandeja(NIM_DELETE);
        PostQuitMessage(0);
        return 0;
    }
    if (m == msgBarra && msgBarra) { bandeja(NIM_ADD); return 0; }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE previa, LPWSTR args, int modo)
{
    (void)previa; (void)modo;
    BOOL fondo = !lstrcmpiW(args, L"/bg");
    inst = hi;

    CreateMutexW(NULL, FALSE, L"Local\\VueltaUnica");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND otra = FindWindowW(CLASE, NULL);
        if (otra && !fondo) {
            AllowSetForegroundWindow(ASFW_ANY);
            PostMessageW(otra, WM_MOSTRAR, 0, 0);
        }
        return 0;
    }

    DWORD m = leerDword(HKEY_CURRENT_USER, REG_APP, L"Minutos", 0), t = leerDword(HKEY_CURRENT_USER, REG_APP, L"Tamano", 0);
    /* La 1.0 no guardaba los minutos, sino si estaba activa. Ahora siempre se abre activa. */
    BOOL primera = !m && leerDword(HKEY_CURRENT_USER, REG_APP, L"Activo", 2) == 2;
    RegDeleteKeyValueW(HKEY_CURRENT_USER, REG_APP, L"Activo");
    if (m >= 1 && m <= MINUTOS_MAX) minutos = (int)m;
    else guardar(L"Minutos", minutos);
    if (t < 3) tamano = (int)t;
    /* Primer arranque: queda activado. Después solo se actualiza la ruta, por si se movió la carpeta. */
    if (primera || inicioActivado()) ponerInicio(TRUE);

    /* Menús oscuros: uxtheme no publica un nombre, solo el ordinal 135 (SetPreferredAppMode). */
    HMODULE ux = LoadLibraryExW(L"uxtheme.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    int (WINAPI *modoApp)(int) = ux ? (int (WINAPI *)(int))(void *)GetProcAddress(ux, MAKEINTRESOURCEA(135)) : NULL;
    if (modoApp) modoApp(1);

    INITCOMMONCONTROLSEX ic = {sizeof ic, ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&ic);
    msgBarra = RegisterWindowMessageW(L"TaskbarCreated");

    WNDCLASSW wc = {0};
    wc.lpfnWndProc = proc;
    wc.hInstance = hi;
    wc.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1));
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = CLASE;
    RegisterClassW(&wc);
    wc.lpfnWndProc = procAviso;
    wc.lpszClassName = CLASE_AVISO;
    RegisterClassW(&wc);

    DWORD estilo = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN;
    UINT d = GetDpiForSystem();
    RECT r = {0, 0, MulDiv(ANCHO, d, 96), MulDiv(ALTO, d, 96)};
    AdjustWindowRectExForDpi(&r, estilo, FALSE, 0, d);
    if (!CreateWindowW(CLASE, NOMBRE, estilo, 0, 0, r.right - r.left, r.bottom - r.top, NULL, NULL, hi, NULL)) return 1;
    if (!fondo) mostrar();

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (IsDialogMessageW(ventana, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
