// SpotifyBar: widget mínimo de Spotify para la barra de tareas de Windows 11.
// Usa los controles multimedia de Windows (SMTC): sin API de Spotify, sin login, sin red.
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <objidl.h>
#include <inspectable.h>
#include <roapi.h>
#include <winstring.h>
#include <shcore.h>
#include <algorithm>
using std::max;
using std::min;
#include <gdiplus.h>
using namespace Gdiplus;

// ---------- WinRT: solo las interfaces que hacen falta, sin SDK ----------
// El orden de los métodos y los GUID salen de Windows.Media.winmd. Los "_n" no se usan.

typedef INT64 Token;

struct IAsyncOp : IInspectable // IAsyncOperation<T>
{
    virtual HRESULT STDMETHODCALLTYPE put_Completed(IUnknown *handler) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Completed(IUnknown **handler) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetResults(void *result) = 0;
};
struct IStreamRef : IInspectable { virtual HRESULT STDMETHODCALLTYPE OpenReadAsync(IAsyncOp **op) = 0; };
struct IMediaProps : IInspectable
{
    virtual HRESULT STDMETHODCALLTYPE get_Title(HSTRING *v) = 0;
    virtual HRESULT STDMETHODCALLTYPE _1() = 0;
    virtual HRESULT STDMETHODCALLTYPE _2() = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Artist(HSTRING *v) = 0;
    virtual HRESULT STDMETHODCALLTYPE _3() = 0;
    virtual HRESULT STDMETHODCALLTYPE _4() = 0;
    virtual HRESULT STDMETHODCALLTYPE _5() = 0;
    virtual HRESULT STDMETHODCALLTYPE _6() = 0;
    virtual HRESULT STDMETHODCALLTYPE _7() = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Thumbnail(IStreamRef **v) = 0;
};
struct IControls : IInspectable
{
    virtual HRESULT STDMETHODCALLTYPE _1() = 0;
    virtual HRESULT STDMETHODCALLTYPE _2() = 0;
    virtual HRESULT STDMETHODCALLTYPE _3() = 0;
    virtual HRESULT STDMETHODCALLTYPE _4() = 0;
    virtual HRESULT STDMETHODCALLTYPE _5() = 0;
    virtual HRESULT STDMETHODCALLTYPE _6() = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsNextEnabled(boolean *v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsPreviousEnabled(boolean *v) = 0;
};
struct IPlaybackInfo : IInspectable
{
    virtual HRESULT STDMETHODCALLTYPE get_Controls(IControls **v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_PlaybackStatus(int *v) = 0;
};
struct ISession : IInspectable
{
    virtual HRESULT STDMETHODCALLTYPE get_SourceAppUserModelId(HSTRING *v) = 0;
    virtual HRESULT STDMETHODCALLTYPE TryGetMediaPropertiesAsync(IAsyncOp **op) = 0;
    virtual HRESULT STDMETHODCALLTYPE _1() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPlaybackInfo(IPlaybackInfo **v) = 0;
    virtual HRESULT STDMETHODCALLTYPE _2() = 0;
    virtual HRESULT STDMETHODCALLTYPE _3() = 0;
    virtual HRESULT STDMETHODCALLTYPE _4() = 0;
    virtual HRESULT STDMETHODCALLTYPE _5() = 0;
    virtual HRESULT STDMETHODCALLTYPE _6() = 0;
    virtual HRESULT STDMETHODCALLTYPE _7() = 0;
    virtual HRESULT STDMETHODCALLTYPE TrySkipNextAsync(IAsyncOp **op) = 0;
    virtual HRESULT STDMETHODCALLTYPE TrySkipPreviousAsync(IAsyncOp **op) = 0;
    virtual HRESULT STDMETHODCALLTYPE _8() = 0;
    virtual HRESULT STDMETHODCALLTYPE _9() = 0;
    virtual HRESULT STDMETHODCALLTYPE TryTogglePlayPauseAsync(IAsyncOp **op) = 0;
    virtual HRESULT STDMETHODCALLTYPE _10() = 0;
    virtual HRESULT STDMETHODCALLTYPE _11() = 0;
    virtual HRESULT STDMETHODCALLTYPE _12() = 0;
    virtual HRESULT STDMETHODCALLTYPE _13() = 0;
    virtual HRESULT STDMETHODCALLTYPE _14() = 0;
    virtual HRESULT STDMETHODCALLTYPE _15() = 0;
    virtual HRESULT STDMETHODCALLTYPE add_PlaybackInfoChanged(IUnknown *h, Token *t) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_PlaybackInfoChanged(Token t) = 0;
    virtual HRESULT STDMETHODCALLTYPE add_MediaPropertiesChanged(IUnknown *h, Token *t) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_MediaPropertiesChanged(Token t) = 0;
};
struct ISessionList : IInspectable // IVectorView<Session>
{
    virtual HRESULT STDMETHODCALLTYPE GetAt(UINT32 i, ISession **v) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Size(UINT32 *v) = 0;
};
struct IManager : IInspectable
{
    virtual HRESULT STDMETHODCALLTYPE _1() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetSessions(ISessionList **v) = 0;
    virtual HRESULT STDMETHODCALLTYPE _2() = 0;
    virtual HRESULT STDMETHODCALLTYPE _3() = 0;
    virtual HRESULT STDMETHODCALLTYPE add_SessionsChanged(IUnknown *h, Token *t) = 0;
};
struct IManagerStatics : IInspectable { virtual HRESULT STDMETHODCALLTYPE RequestAsync(IAsyncOp **op) = 0; };

const GUID IID_Statics = {0x2050c4ee, 0x11a0, 0x57de, {0xae, 0xd7, 0xc9, 0x7c, 0x70, 0x33, 0x82, 0x45}};
const GUID IID_ManagerDone = {0x10f0074e, 0x923d, 0x5510, {0x8f, 0x4a, 0xdd, 0xe3, 0x77, 0x54, 0xca, 0x0e}};
const GUID IID_PropsDone = {0x84593a3d, 0x951a, 0x55b6, {0x83, 0x53, 0x52, 0x05, 0xe5, 0x77, 0x79, 0x7b}};
const GUID IID_StreamDone = {0x3dddecf4, 0x1d39, 0x58e8, {0x83, 0xb1, 0xdb, 0xed, 0x54, 0x1c, 0x7f, 0x35}};
const GUID IID_SessionsEvent = {0x2e2a8630, 0xdc8c, 0x530a, {0x97, 0x46, 0xbc, 0x98, 0x4d, 0x4b, 0x02, 0x9e}};
const GUID IID_MediaEvent = {0x0f2ce2b7, 0xafa7, 0x5ed0, {0x8c, 0xb6, 0x8c, 0x40, 0xcf, 0x9b, 0x3a, 0x5f}};
const GUID IID_PlaybackEvent = {0x2bdf1426, 0xd41f, 0x5896, {0x89, 0x7f, 0xef, 0xc0, 0xb0, 0xfa, 0x73, 0x92}};
const GUID IID_Agile = {0x94ea2b94, 0xe9cc, 0x49e0, {0xc0, 0xff, 0xee, 0x64, 0xca, 0x8f, 0x5b, 0x90}};
const GUID IID_Unk = {0, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}};
const GUID IID_Stream = {0x0000000c, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}};

// Windows avisa desde otros hilos: el aviso solo se reenvía como mensaje al hilo de la interfaz.
// Sin destructor virtual: Invoke debe ir justo detrás de Release en la tabla de métodos.
struct Callback final : IUnknown
{
    LONG refs = 1;
    const GUID &iid;
    HWND target;
    UINT msg;
    WPARAM id;
    Callback(const GUID &i, HWND t, UINT m, WPARAM w) : iid(i), target(t), msg(m), id(w) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID r, void **out) override
    {
        bool ok = IsEqualGUID(r, iid) || IsEqualGUID(r, IID_Unk) || IsEqualGUID(r, IID_Agile);
        *out = ok ? this : nullptr;
        if (ok) AddRef();
        return ok ? S_OK : E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs); }
    ULONG STDMETHODCALLTYPE Release() override
    {
        LONG n = InterlockedDecrement(&refs);
        if (!n) delete this;
        return n;
    }
    virtual HRESULT STDMETHODCALLTYPE Invoke(void *, void *)
    {
        PostMessageW(target, msg, id, 0);
        return S_OK;
    }
};

template <class T> void Drop(T *&p) { if (p) { p->Release(); p = nullptr; } }

// ---------- Estado ----------

enum { MSG_MANAGER = WM_APP, MSG_SESSIONS, MSG_PLAYBACK, MSG_MEDIA, MSG_PROPS, MSG_ART };
enum Zone { NONE, INFO, PREV, PLAY, NEXT };
enum { TICK = 1, MARQUEE = 2, MENU_AUTO = 1, MENU_EXIT = 2 };

HWND hub;  // ventana oculta: recibe avisos y vive todo el programa
HWND bar;  // el widget; se recrea si se reinicia el Explorador
HWND tray;

IManager *manager;
ISession *session;
IAsyncOp *managerOp, *mediaOp;
Token playbackToken, mediaToken;
WPARAM generation;

WCHAR title[256], artist[256];
Bitmap *art;
bool playing;
boolean canNext = 1, canPrev = 1;

RECT area;
float scale = 1;
bool shown, light;
Zone hover, pressed;
float scroll, scrollMax;

void Refresh(bool redraw);

// ---------- Spotify ----------

void Await(IAsyncOp *op, const GUID &iid, UINT msg, WPARAM id)
{
    auto cb = new Callback(iid, hub, msg, id);
    op->put_Completed(cb);
    cb->Release();
}

void RequestManager()
{
    if (manager || managerOp) return;
    const WCHAR name[] = L"Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager";
    HSTRING_HEADER header;
    HSTRING cls;
    IManagerStatics *statics = nullptr;
    WindowsCreateStringReference(name, ARRAYSIZE(name) - 1, &header, &cls);
    if (FAILED(RoGetActivationFactory(cls, IID_Statics, (void **)&statics))) return; // se reintenta en el próximo tick
    if (SUCCEEDED(statics->RequestAsync(&managerOp))) Await(managerOp, IID_ManagerDone, MSG_MANAGER, 0);
    statics->Release();
}

bool SetText(WCHAR (&dst)[256], HSTRING src)
{
    PCWSTR text = WindowsGetStringRawBuffer(src, nullptr);
    WCHAR cut[256];
    lstrcpynW(cut, text, 256);
    bool changed = lstrcmpW(dst, cut) != 0;
    lstrcpyW(dst, cut);
    WindowsDeleteString(src);
    return changed;
}

void ReadPlayback(bool force)
{
    IPlaybackInfo *info = nullptr;
    IControls *controls = nullptr;
    if (!session || FAILED(session->GetPlaybackInfo(&info)) || !info) return;
    int status = 0;
    boolean next = 1, prev = 1;
    info->get_PlaybackStatus(&status);
    if (SUCCEEDED(info->get_Controls(&controls)) && controls)
    {
        controls->get_IsNextEnabled(&next);
        controls->get_IsPreviousEnabled(&prev);
        controls->Release();
    }
    info->Release();
    bool now = status == 4; // Playing
    if (!force && now == playing && next == canNext && prev == canPrev) return;
    playing = now; canNext = next; canPrev = prev;
    Refresh(true);
}

void ReadMedia()
{
    if (!session) return;
    ++generation; // si llega otra canción mientras leemos, gana la última
    Drop(mediaOp);
    if (SUCCEEDED(session->TryGetMediaPropertiesAsync(&mediaOp)) && mediaOp)
        Await(mediaOp, IID_PropsDone, MSG_PROPS, generation);
}

void OnProps()
{
    IMediaProps *props = nullptr;
    HRESULT hr = mediaOp->GetResults(&props);
    Drop(mediaOp);
    if (FAILED(hr) || !props) return;
    HSTRING t = nullptr, a = nullptr;
    props->get_Title(&t);
    props->get_Artist(&a);
    bool changed = SetText(title, t);
    changed |= SetText(artist, a);
    if (changed) { scroll = 0; Refresh(true); }

    IStreamRef *thumb = nullptr;
    props->get_Thumbnail(&thumb);
    if (thumb)
    {
        if (SUCCEEDED(thumb->OpenReadAsync(&mediaOp)) && mediaOp) Await(mediaOp, IID_StreamDone, MSG_ART, generation);
        thumb->Release();
    }
    else if (changed) { delete art; art = nullptr; Refresh(true); }
    props->Release();
}

void OnArt()
{
    IUnknown *winrt = nullptr;
    IStream *stream = nullptr;
    HRESULT hr = mediaOp->GetResults(&winrt);
    Drop(mediaOp);
    if (FAILED(hr) || !winrt) return;
    if (SUCCEEDED(CreateStreamOverRandomAccessStream(winrt, IID_Stream, (void **)&stream)))
    {
        Bitmap full(stream);
        if (full.GetLastStatus() == Ok)
        {
            auto small = new Bitmap(96, 96, PixelFormat32bppPARGB);
            Graphics g(small);
            g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
            g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
            g.DrawImage(&full, 0, 0, 96, 96);
            delete art;
            art = small;
            Refresh(true);
        }
    }
    Drop(stream);
    winrt->Release();
}

void FindSession()
{
    if (session)
    {
        session->remove_PlaybackInfoChanged(playbackToken);
        session->remove_MediaPropertiesChanged(mediaToken);
        Drop(session);
    }
    ISessionList *list = nullptr;
    if (manager && SUCCEEDED(manager->GetSessions(&list)) && list)
    {
        UINT32 n = 0;
        list->get_Size(&n);
        for (UINT32 i = 0; i < n && !session; i++)
        {
            ISession *s = nullptr;
            HSTRING id = nullptr;
            if (FAILED(list->GetAt(i, &s)) || !s) continue;
            s->get_SourceAppUserModelId(&id);
            if (StrStrIW(WindowsGetStringRawBuffer(id, nullptr), L"spotify")) session = s;
            else s->Release();
            WindowsDeleteString(id);
        }
        list->Release();
    }
    if (session)
    {
        auto p = new Callback(IID_PlaybackEvent, hub, MSG_PLAYBACK, 0);
        auto m = new Callback(IID_MediaEvent, hub, MSG_MEDIA, 0);
        session->add_PlaybackInfoChanged(p, &playbackToken);
        session->add_MediaPropertiesChanged(m, &mediaToken);
        p->Release();
        m->Release();
        ReadPlayback(true);
        ReadMedia();
    }
    Refresh(true);
}

void OnManager()
{
    HRESULT hr = managerOp->GetResults(&manager);
    Drop(managerOp);
    if (FAILED(hr) || !manager) return;
    Token t;
    auto cb = new Callback(IID_SessionsEvent, hub, MSG_SESSIONS, 0);
    manager->add_SessionsChanged(cb, &t);
    cb->Release();
    FindSession();
}

void Click(Zone zone)
{
    IAsyncOp *op = nullptr;
    if (zone == INFO) ShellExecuteW(nullptr, nullptr, L"spotify:", nullptr, nullptr, SW_SHOWNORMAL);
    if (!session) return;
    if (zone == PLAY) session->TryTogglePlayPauseAsync(&op);
    if (zone == NEXT) session->TrySkipNextAsync(&op);
    // Spotify decide: pasados unos segundos reinicia la canción; al principio va a la anterior.
    if (zone == PREV) session->TrySkipPreviousAsync(&op);
    Drop(op);
}

// ---------- Dibujo ----------

float Width() { return float(area.right - area.left); }
float Height() { return float(area.bottom - area.top); }
float ButtonsLeft() { return Width() - 100 * scale; }

Zone HitTest(int x)
{
    float i = (x - ButtonsLeft()) / (32 * scale);
    return i < 0 ? INFO : i < 1 ? PREV : i < 2 ? PLAY : i < 3 ? NEXT : NONE;
}

Color Ink(BYTE alpha) { return light ? Color(alpha, 27, 27, 27) : Color(alpha, 255, 255, 255); }

void Round(GraphicsPath &p, const RectF &r, float radius)
{
    float d = radius * 2;
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
    p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
    p.CloseFigure();
}

void Fill(Graphics &g, const RectF &r, float radius, Color color)
{
    GraphicsPath path;
    SolidBrush brush(color);
    Round(path, r, radius);
    g.FillPath(&brush, &path);
}

// Recorta con "…"; con el ratón encima, el texto largo se desliza.
void Text(Graphics &g, const WCHAR *text, const Font &font, Color color, RectF box)
{
    StringFormat fmt(StringFormat::GenericTypographic());
    fmt.SetFormatFlags(fmt.GetFormatFlags() | StringFormatFlagsNoWrap);
    fmt.SetLineAlignment(StringAlignmentCenter);
    SolidBrush brush(color);
    RectF measured;
    g.MeasureString(text, -1, &font, PointF(0, 0), &fmt, &measured);
    float over = measured.Width - box.Width;
    if (over > 0) scrollMax = max(scrollMax, over);
    if (over > 0 && hover == INFO)
    {
        float offset = max(0.0f, min(over, scroll - 30 * scale));
        g.SetClip(box);
        g.DrawString(text, -1, &font, RectF(box.X - offset, box.Y, measured.Width + 10 * scale, box.Height), &fmt, &brush);
        g.ResetClip();
    }
    else
    {
        fmt.SetTrimming(StringTrimmingEllipsisCharacter);
        g.DrawString(text, -1, &font, box, &fmt, &brush);
    }
}

void Button(Graphics &g, const Font &icons, int index, const WCHAR *glyph, Zone zone, bool enabled)
{
    float size = 32 * scale;
    RectF box(ButtonsLeft() + index * size, (Height() - size) / 2, size, size);
    if (enabled && hover == zone)
        Fill(g, RectF(box.X + scale, box.Y + scale, size - 2 * scale, size - 2 * scale), 5 * scale, Ink(pressed == zone ? 22 : 38));
    StringFormat fmt;
    fmt.SetAlignment(StringAlignmentCenter);
    fmt.SetLineAlignment(StringAlignmentCenter);
    SolidBrush brush(Ink(!enabled ? 80 : pressed == zone ? 170 : 255));
    g.DrawString(glyph, -1, &icons, box, &fmt, &brush);
}

void Paint(Graphics &g)
{
    float s = scale, h = Height();
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);

    g.Clear(Ink(1)); // casi invisible, pero recibe el ratón
    if (hover) Fill(g, RectF(0, 4 * s, Width(), h - 8 * s), 5 * s, Color(light ? 90 : 18, 255, 255, 255));

    float cover = 32 * s, x = 8 * s, right = ButtonsLeft();
    if (right >= x + cover)
    {
        RectF box(x, (h - cover) / 2, cover, cover);
        if (art)
        {
            GraphicsPath path;
            Round(path, box, 4 * s);
            TextureBrush brush(art, WrapModeClamp);
            brush.TranslateTransform(box.X, box.Y);
            brush.ScaleTransform(cover / 96, cover / 96);
            g.FillPath(&brush, &path);
        }
        else Fill(g, box, 4 * s, Ink(40));
        x += cover + 9 * s;
    }

    scrollMax = 0;
    if (right - x >= 36 * s)
    {
        Font titleFont(L"Segoe UI Semibold", 12.5f * s, FontStyleRegular, UnitPixel);
        Font artistFont(L"Segoe UI", 11.5f * s, FontStyleRegular, UnitPixel);
        float w = right - x - 6 * s, line = 17 * s, top = (h - 2 * line) / 2;
        Text(g, title, titleFont, Ink(255), RectF(x, top, w, line));
        Text(g, artist, artistFont, Ink(175), RectF(x, top + line, w, line));
    }

    Font icons(L"Segoe Fluent Icons", 14 * s, FontStyleRegular, UnitPixel);
    Button(g, icons, 0, L"\uE892", PREV, canPrev);
    Button(g, icons, 1, playing ? L"\uE769" : L"\uE768", PLAY, true);
    Button(g, icons, 2, L"\uE893", NEXT, canNext);
}

void Draw()
{
    SIZE size = {area.right - area.left, area.bottom - area.top};
    if (!bar || size.cx <= 0 || size.cy <= 0) return;
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = size.cx;
    bi.bmiHeader.biHeight = -size.cy;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void *bits = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP dib = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (dib)
    {
        {
            Bitmap bmp(size.cx, size.cy, size.cx * 4, PixelFormat32bppPARGB, (BYTE *)bits);
            Graphics g(&bmp);
            Paint(g);
            g.Flush(FlushIntentionSync);
        }
        HGDIOBJ old = SelectObject(dc, dib);
        POINT pos = {area.left, area.top}, src = {};
        BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        UpdateLayeredWindow(bar, nullptr, &pos, &size, dc, &src, 0, &blend, ULW_ALPHA);
        SelectObject(dc, old);
        DeleteObject(dib);
    }
    DeleteDC(dc);

    static bool running;
    bool run = hover == INFO && scrollMax > 0;
    if (run != running)
    {
        running = run;
        scroll = 0;
        if (run) SetTimer(hub, MARQUEE, 33, nullptr); else KillTimer(hub, MARQUEE);
    }
}

// ---------- Ventana y posición ----------

// Hueco libre entre el borde izquierdo (u otros widgets) y el botón Inicio.
RECT FreeArea(float s)
{
    RECT t, r;
    GetWindowRect(tray, &t);
    int gap = int(6 * s), widest = int(320 * s), narrowest = int(100 * s);
    HWND button = FindWindowExW(tray, nullptr, L"Start", nullptr);
    int start = button && GetWindowRect(button, &r) ? r.left : t.left;

    int left = t.left;
    for (HWND w = nullptr; (w = FindWindowExW(tray, w, nullptr, nullptr));)
        if (IsWindowVisible(w) && GetWindowRect(w, &r) && r.right > r.left &&
            r.right - r.left < (t.right - t.left) / 4 && r.right <= start)
            left = max(left, int(r.right));
    left += gap;
    int width = min(widest, start - gap - left);
    if (width >= narrowest) return {left, t.top, left + width, t.bottom};

    // Iconos alineados a la izquierda: se coloca junto al reloj.
    HWND notify = FindWindowExW(tray, nullptr, L"TrayNotifyWnd", nullptr);
    if (start - t.left < narrowest && notify && GetWindowRect(notify, &r))
        return {r.left - gap - widest, t.top, r.left - gap, t.bottom};
    return {}; // no cabe: mejor ocultarse que tapar iconos
}

bool TaskbarHidden()
{
    RECT t, f;
    MONITORINFO mi = {sizeof(mi)};
    GetWindowRect(tray, &t);
    GetMonitorInfoW(MonitorFromWindow(tray, MONITOR_DEFAULTTOPRIMARY), &mi);
    const RECT &m = mi.rcMonitor;
    if (!IsWindowVisible(tray) || t.top > m.bottom - 10) return true; // ocultación automática
    HWND fg = GetForegroundWindow();
    if (!fg || fg == tray || fg == bar) return false;
    WCHAR c[64] = L"";
    GetClassNameW(fg, c, 64);
    if (!lstrcmpW(c, L"Progman") || !lstrcmpW(c, L"WorkerW") || StrStrW(c, L"Windows.UI.") == c || StrStrW(c, L"XamlExplorer") == c)
        return false; // escritorio, menú Inicio, vista de tareas
    GetWindowRect(fg, &f);
    return f.left <= m.left && f.top <= m.top && f.right >= m.right && f.bottom >= m.bottom;
}

void EnsureWindow()
{
    HWND current = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (bar && current == tray && IsWindow(bar)) return;
    if (bar && IsWindow(bar)) DestroyWindow(bar);
    bar = nullptr;
    tray = current;
    shown = false;
    area = {};
    hover = pressed = NONE;
    if (!tray) return; // el Explorador se está reiniciando
    // La barra de tareas es la dueña: así el widget siempre queda por encima de ella.
    bar = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"SpotifyBar", L"SpotifyBar",
                          WS_POPUP, 0, 0, 0, 0, tray, nullptr, GetModuleHandleW(nullptr), nullptr);
}

void Refresh(bool redraw)
{
    EnsureWindow();
    if (!bar) return;
    bool visible = session && title[0] && !TaskbarHidden();
    if (visible)
    {
        float dpi = GetDpiForWindow(tray) / 96.0f;
        RECT r = FreeArea(dpi);
        if (!EqualRect(&r, &area) || dpi != scale) { area = r; scale = dpi; redraw = true; }
        visible = !IsRectEmpty(&area);
    }
    if (visible && (redraw || !shown)) Draw();
    if (visible != shown)
    {
        ShowWindow(bar, visible ? SW_SHOWNA : SW_HIDE);
        shown = visible;
    }
}

// ---------- Ajustes ----------

const WCHAR RUN_KEY[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

void ExeCommand(WCHAR (&out)[MAX_PATH + 2])
{
    out[0] = L'"';
    DWORD n = GetModuleFileNameW(nullptr, out + 1, MAX_PATH - 1);
    out[n + 1] = L'"';
    out[n + 2] = 0;
}

bool Autostart()
{
    WCHAR exe[MAX_PATH + 2], value[MAX_PATH + 2];
    DWORD size = sizeof(value);
    ExeCommand(exe);
    return !RegGetValueW(HKEY_CURRENT_USER, RUN_KEY, L"SpotifyBar", RRF_RT_REG_SZ, nullptr, value, &size) && !lstrcmpiW(exe, value);
}

void ToggleAutostart()
{
    WCHAR exe[MAX_PATH + 2];
    ExeCommand(exe);
    if (Autostart()) RegDeleteKeyValueW(HKEY_CURRENT_USER, RUN_KEY, L"SpotifyBar");
    else RegSetKeyValueW(HKEY_CURRENT_USER, RUN_KEY, L"SpotifyBar", REG_SZ, exe, (lstrlenW(exe) + 1) * sizeof(WCHAR));
}

void ReadTheme()
{
    DWORD value = 0, size = sizeof(value);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"SystemUsesLightTheme",
                 RRF_RT_REG_DWORD, nullptr, &value, &size);
    light = value == 1;
}

void ShowMenu()
{
    POINT p;
    GetCursorPos(&p);
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, Autostart() ? MF_CHECKED : 0, MENU_AUTO, L"Iniciar con Windows");
    AppendMenuW(menu, 0, MENU_EXIT, L"Salir");
    SetForegroundWindow(bar); // para que el menú se cierre al hacer clic fuera
    int choice = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_BOTTOMALIGN | TPM_RIGHTBUTTON, p.x, p.y, 0, bar, nullptr);
    DestroyMenu(menu);
    if (choice == MENU_AUTO) ToggleAutostart();
    if (choice == MENU_EXIT) PostQuitMessage(0);
}

// ---------- Mensajes ----------

void SetHover(Zone zone)
{
    if (zone == hover) return;
    hover = zone;
    Draw();
}

LRESULT CALLBACK BarProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE; // no robar el foco
    case WM_MOUSEMOVE:
        if (!hover)
        {
            TRACKMOUSEEVENT t = {sizeof(t), TME_LEAVE, h, 0};
            TrackMouseEvent(&t);
        }
        SetHover(HitTest(GET_X_LPARAM(l)));
        return 0;
    case WM_MOUSELEAVE: pressed = NONE; SetHover(NONE); return 0;
    case WM_LBUTTONDOWN: pressed = HitTest(GET_X_LPARAM(l)); Draw(); return 0;
    case WM_LBUTTONUP:
    {
        Zone zone = HitTest(GET_X_LPARAM(l));
        bool click = zone == pressed;
        pressed = NONE;
        Draw();
        if (click) Click(zone);
        return 0;
    }
    case WM_RBUTTONUP: ShowMenu(); return 0;
    case WM_SETTINGCHANGE: ReadTheme(); if (shown) Draw(); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

LRESULT CALLBACK HubProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_TIMER:
        if (w == MARQUEE)
        {
            scroll += 1.2f * scale;
            if (scroll > scrollMax + 90 * scale) scroll = 0;
            Draw();
        }
        else { RequestManager(); Refresh(false); }
        return 0;
    case MSG_MANAGER: if (managerOp) OnManager(); return 0;
    case MSG_SESSIONS: FindSession(); return 0;
    case MSG_PLAYBACK: ReadPlayback(false); return 0;
    case MSG_MEDIA: ReadMedia(); return 0;
    case MSG_PROPS: if (w == generation && mediaOp) OnProps(); return 0;
    case MSG_ART: if (w == generation && mediaOp) OnArt(); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int)
{
    CreateMutexW(nullptr, TRUE, L"SpotifyBar.SingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    RoInitialize(RO_INIT_SINGLETHREADED);
    ULONG_PTR gdiplus;
    GdiplusStartupInput input;
    GdiplusStartup(&gdiplus, &input, nullptr);

    WNDCLASSW wc = {};
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, (PCWSTR)IDC_ARROW);
    wc.lpfnWndProc = BarProc;
    wc.lpszClassName = L"SpotifyBar";
    RegisterClassW(&wc);
    wc.lpfnWndProc = HubProc;
    wc.lpszClassName = L"SpotifyBarHub";
    RegisterClassW(&wc);
    hub = CreateWindowExW(0, L"SpotifyBarHub", nullptr, 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, inst, nullptr);

    ReadTheme();
    RequestManager();
    SetTimer(hub, TICK, 1000, nullptr);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (bar && IsWindow(bar)) DestroyWindow(bar);
    ExitProcess(0);
}
