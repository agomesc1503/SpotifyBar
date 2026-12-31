// SpotifyBar: widget mínimo de Spotify para la barra de tareas de Windows 11.
// Usa los controles multimedia de Windows (SMTC): sin API de Spotify y sin login.
// Solo si el usuario conecta su cuenta, SpotifyWeb.h añade lo que suena en otros dispositivos.
// SpotifyUpdate.h busca versiones nuevas en GitHub; se puede desactivar.
#define _WIN32_WINNT 0x0A00
#include <winsock2.h>
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <objidl.h>
#include <inspectable.h>
#include <roapi.h>
#include <winstring.h>
#include <shcore.h>
#include <uiautomation.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <algorithm>
using std::max;
using std::min;
#include <gdiplus.h>
using namespace Gdiplus;
#include "SpotifyWeb.h"
#include "SpotifyUpdate.h"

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

enum { MSG_MANAGER = WM_APP, MSG_SESSIONS, MSG_PLAYBACK, MSG_MEDIA, MSG_PROPS, MSG_ART, MSG_REMOTE, MSG_LINK, MSG_MENU, MSG_BUTTONS, MSG_UPDATE };
enum Zone { NONE, INFO, PREV, PLAY, NEXT };
enum { TICK = 1, MARQUEE, DRAG, VOLUME_SEND, VOLUME_HIDE };
enum { MENU_AUTO = 1, MENU_EXIT, MENU_LOCK, MENU_RESET, MENU_COMPACT, MENU_LINK, MENU_WIDTH, MENU_VOLUME = 100, MENU_UPDATE = 300, MENU_CHECK, MENU_DAILY };
enum { DIALOG_LINK = 100, EDIT_CLIENT, EDIT_REDIRECT, BUTTON_PANEL };
enum Side { AUTO, LEFT, RIGHT };                 // respecto al botón Inicio
enum Grip { IDLE, MOVE, SIZE_LEFT, SIZE_RIGHT }; // qué parte se está arrastrando

HWND hub;  // ventana oculta: recibe avisos y vive todo el programa
HWND bar;  // el widget; se recrea si se reinicia el Explorador
HWND tray; // la barra de tareas donde está: cada pantalla tiene la suya

IManager *manager;
ISession *session;
IAsyncOp *managerOp, *mediaOp;
Token playbackToken, mediaToken;
WPARAM generation;

Track local = {L"", L"", nullptr, false, 1, 1, 1}; // Spotify en este PC
Track remote;                                     // en otro dispositivo
Track *now;                                       // la que se muestra; nulo si no hay ninguna

// Otros dispositivos: solo con la cuenta conectada
bool linked, remoteOk, remoteIsPc;
web::Kind notice; // EXPIRED, DENIED o HIDDEN: remote lleva un aviso en vez de una canción
LONG orders;

// Lo que elige el usuario. Se guarda en el registro, en unidades independientes del zoom (1 = 1 px al 100 %).
const float NARROWEST = 100, WIDEST = 600, COMPACT = 148, READABLE = 200; // COMPACT: portada y botones, sin texto; READABLE: lo mínimo para que el texto sirva
struct Settings
{
    int side = AUTO;
    float pos = 0; // LEFT: desde el borde izquierdo de la barra; RIGHT: desde el reloj, o desde el borde si la barra no lo tiene aparte
    float width = 320;
    int locked = 0;
} settings;
bool compact; // «Portada y botones» elegido a mano. Va en otro valor del registro para no invalidar los ajustes ya guardados
WCHAR screen[32]; // pantalla elegida, como \\.\DISPLAY2; vacío: la principal

RECT area;
int side, lowest, highest; // lado que ocupa de verdad y límites de ese hueco
float scale = 1;
Grip grip;
bool dragging;
POINT grabPoint;
RECT grabArea;
float grabScale;
bool shown, light;
Zone hover, pressed;
float scroll, scrollMax;

void Refresh(bool redraw);
void ConnectDialog();
void HideVolume();
void Draw();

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
    bool playing = status == 4;
    if (!force && playing == local.playing && next == local.canNext && prev == local.canPrev) return;
    local.playing = playing; local.canNext = next; local.canPrev = prev;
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
    bool changed = SetText(local.title, t);
    changed |= SetText(local.artist, a);
    if (changed) { scroll = 0; Refresh(true); }

    IStreamRef *thumb = nullptr;
    props->get_Thumbnail(&thumb);
    if (thumb)
    {
        if (SUCCEEDED(thumb->OpenReadAsync(&mediaOp)) && mediaOp) Await(mediaOp, IID_StreamDone, MSG_ART, generation);
        thumb->Release();
    }
    else if (changed) { delete local.art; local.art = nullptr; Refresh(true); }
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
        if (Bitmap *small = Thumbnail(stream))
        {
            delete local.art;
            local.art = small;
            Refresh(true);
        }
    }
    Drop(stream);
    winrt->Release();
}

void FindSession()
{
    bool had = session;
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
    else if (had) // se ha cerrado Spotify: olvidar la canción y lo que estuviera a medias
    {
        ++generation;
        Drop(mediaOp);
        local.title[0] = 0;
        local.playing = false;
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

// Elige entre este PC y otro dispositivo. Manda el que esté sonando; en pausa, se queda el que ya se veía.
void Choose()
{
    bool here = session && local.title[0];
    bool there = linked && remoteOk && !(session && (local.playing || remoteIsPc)) &&
                 (remote.playing || !here || (now == &remote && !notice));
    Track *best = there ? &remote : here ? &local : nullptr;
    if (best != now) { scroll = 0; HideVolume(); }
    now = best;
}

void SetNotice(web::Kind kind, const WCHAR *what, const WCHAR *todo)
{
    notice = kind;
    remoteIsPc = false;
    delete remote.art;
    remote = {};
    lstrcpyW(remote.title, what);
    lstrcpyW(remote.artist, todo);
}

void OnRemote(web::Update *u)
{
    if (u->newArt && linked) { std::swap(remote.art, u->track.art); Refresh(true); }
    if (linked && u->seq == orders) // si hay órdenes pendientes, esto ya está anticuado
    {
        Bitmap *art = remote.art;
        remoteOk = u->kind != web::NOTHING && u->kind != web::OFFLINE;
        bool same = u->kind == web::PLAYING && !notice && !lstrcmpW(remote.title, u->track.title) && !lstrcmpW(remote.artist, u->track.artist) &&
                    remote.playing == u->track.playing && remote.canPlay == u->track.canPlay &&
                    remote.canNext == u->track.canNext && remote.canPrev == u->track.canPrev;
        if (u->kind == web::PLAYING && !same)
        {
            if (lstrcmpW(remote.title, u->track.title)) scroll = 0;
            notice = web::PLAYING;
            remote = u->track;
            remote.art = art;
        }
        if (u->kind == web::PLAYING) remote.volume = u->track.volume;
        remoteIsPc = u->thisPc;
        if (u->kind == web::EXPIRED) SetNotice(u->kind, L"Conexión caducada", L"Haz clic para volver a conectar");
        if (u->kind == web::DENIED) SetNotice(u->kind, L"Spotify no da acceso", L"Haz clic para saber por qué");
        if (u->kind == web::HIDDEN)
        {
            WCHAR where[256] = L"En ";
            lstrcatW(where, u->track.artist[0] ? u->track.artist : L"otro dispositivo");
            SetNotice(u->kind, L"Sesión privada", where);
        }
        Refresh(!same);
    }
    if (u->newArt) delete u->track.art; // la portada anterior, tras el intercambio
    free(u);
}

void Command(web::Order order, int value = 0)
{
    if (web::Send(order, orders + 1, L"", value)) orders++;
}

void ClickRemote(Zone zone)
{
    if (zone == PLAY && remote.canPlay)
    {
        Command(remote.playing ? web::PAUSE : web::RESUME);
        remote.playing = !remote.playing; // sin esperar a la red
        Refresh(true);
    }
    if (zone == NEXT && remote.canNext) Command(web::SKIP);
    if (zone == PREV && remote.canPrev) Command(web::BACK);
}

void Click(Zone zone)
{
    if (now == &remote && notice == web::EXPIRED) { if (zone == INFO) ConnectDialog(); return; }
    if (now == &remote && notice == web::DENIED)
    {
        if (zone == INFO)
            MessageBoxW(nullptr, L"Spotify ha rechazado la consulta. Comprueba en developer.spotify.com que:\n\n"
                                 L"• La cuenta que creó la app tiene Premium.\n"
                                 L"• La cuenta que escucha está en «User Management» de esa app.\n\n"
                                 L"Se volverá a intentar cada pocos minutos.", L"SpotifyBar", MB_ICONINFORMATION | MB_SETFOREGROUND);
        return;
    }
    if (now == &remote && notice == web::HIDDEN)
    {
        if (zone == INFO)
            MessageBoxW(nullptr, L"El Spotify de tu otro dispositivo está en sesión privada, y mientras tanto Spotify no comparte lo que suena.\n\n"
                                 L"Para verlo aquí, desactiva «Sesión privada» en ese dispositivo. En el ordenador está en el menú de tu foto de perfil.",
                        L"SpotifyBar", MB_ICONINFORMATION | MB_SETFOREGROUND);
        return;
    }
    IAsyncOp *op = nullptr;
    if (zone == INFO) ShellExecuteW(nullptr, nullptr, L"spotify:", nullptr, nullptr, SW_SHOWNORMAL);
    if (now == &remote) { ClickRemote(zone); return; }
    if (!session) return;
    if (zone == PLAY) session->TryTogglePlayPauseAsync(&op);
    if (zone == NEXT) session->TrySkipNextAsync(&op);
    // Spotify decide: pasados unos segundos reinicia la canción; al principio va a la anterior.
    if (zone == PREV) session->TrySkipPreviousAsync(&op);
    Drop(op);
}

// ---------- Volumen ----------
// En este PC se cambia el de Spotify en el mezclador de Windows, sin tocar el del resto de programas.

ISimpleAudioVolume *mixer[8]; // las salidas de audio de Spotify; solo mientras se está ajustando
int mixers;
bool volumeOn;     // se está enseñando
int volumeNow;     // -1: no se puede cambiar
int wheel;         // giro pendiente: los paneles táctiles lo mandan en trocitos

bool IsSpotify(DWORD pid)
{
    WCHAR path[MAX_PATH] = L"";
    DWORD size = MAX_PATH;
    HANDLE process = pid ? OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid) : nullptr;
    if (!process) return false;
    bool ok = QueryFullProcessImageNameW(process, 0, path, &size) && !lstrcmpiW(PathFindFileNameW(path), L"Spotify.exe");
    CloseHandle(process);
    return ok;
}

void AddSessions(IMMDevice *device)
{
    IAudioSessionManager2 *sessions = nullptr;
    IAudioSessionEnumerator *list = nullptr;
    int n = 0;
    if (FAILED(device->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, (void **)&sessions))) return;
    if (SUCCEEDED(sessions->GetSessionEnumerator(&list)) && list) list->GetCount(&n);
    for (int i = 0; i < n && mixers < int(ARRAYSIZE(mixer)); i++)
    {
        IAudioSessionControl *control = nullptr;
        IAudioSessionControl2 *who = nullptr;
        DWORD pid = 0;
        if (FAILED(list->GetSession(i, &control)) || !control) continue;
        if (SUCCEEDED(control->QueryInterface(__uuidof(IAudioSessionControl2), (void **)&who))) who->GetProcessId(&pid);
        if (IsSpotify(pid) && SUCCEEDED(control->QueryInterface(__uuidof(ISimpleAudioVolume), (void **)&mixer[mixers]))) mixers++;
        Drop(who);
        control->Release();
    }
    Drop(list);
    sessions->Release();
}

// Busca Spotify en todas las salidas de audio y devuelve su volumen.
int OpenMixer()
{
    IMMDeviceEnumerator *devices = nullptr;
    IMMDeviceCollection *outputs = nullptr;
    UINT n = 0;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void **)&devices))) return -1;
    if (SUCCEEDED(devices->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &outputs)) && outputs) outputs->GetCount(&n);
    for (UINT i = 0; i < n; i++)
    {
        IMMDevice *device = nullptr;
        if (SUCCEEDED(outputs->Item(i, &device)) && device) AddSessions(device);
        Drop(device);
    }
    Drop(outputs);
    devices->Release();
    int loudest = -1;
    for (int i = 0; i < mixers; i++)
    {
        float level = 0;
        BOOL mute = FALSE;
        mixer[i]->GetMasterVolume(&level);
        mixer[i]->GetMute(&mute);
        loudest = max(loudest, mute ? 0 : int(level * 100 + 0.5f));
    }
    return loudest;
}

bool HasVolume() { return now && !(now == &remote && notice); }

void ChangeVolume(int value, bool relative)
{
    if (!HasVolume()) return;
    if (!volumeOn) volumeNow = now == &remote ? remote.volume : OpenMixer();
    volumeOn = true;
    if (volumeNow >= 0)
    {
        volumeNow = max(0, min(100, relative ? volumeNow + value : value));
        for (int i = 0; i < mixers; i++)
        {
            mixer[i]->SetMasterVolume(volumeNow / 100.0f, nullptr);
            if (volumeNow) mixer[i]->SetMute(FALSE, nullptr);
        }
        if (now == &remote) SetTimer(hub, VOLUME_SEND, 200, nullptr); // al parar la rueda, para no enviar un aluvión
    }
    SetTimer(hub, VOLUME_HIDE, 1500, nullptr);
    Draw();
}

void SendVolume()
{
    KillTimer(hub, VOLUME_SEND);
    if (!volumeOn || now != &remote || notice || volumeNow < 0) return;
    Command(web::VOLUME, volumeNow);
    remote.volume = volumeNow;
}

void HideVolume()
{
    if (!volumeOn) return;
    KillTimer(hub, VOLUME_HIDE);
    KillTimer(hub, VOLUME_SEND);
    volumeOn = false;
    wheel = 0;
    while (mixers) Drop(mixer[--mixers]);
}

void Wheel(int delta)
{
    const int STEP = 5; // por cada muesca de la rueda
    if ((delta < 0) != (wheel < 0)) wheel = 0;
    wheel += delta;
    int change = wheel * STEP / WHEEL_DELTA;
    if (!change) return;
    wheel -= change * WHEEL_DELTA / STEP;
    ChangeVolume(change, true);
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

// Altavoz, barra y porcentaje, en el sitio del artista o de los botones.
void VolumeLine(Graphics &g, const RectF &box)
{
    float s = scale, y = box.Y + box.Height / 2;
    Font icons(L"Segoe Fluent Icons", 12 * s, FontStyleRegular, UnitPixel), font(L"Segoe UI", 11.5f * s, FontStyleRegular, UnitPixel);
    Text(g, volumeNow > 0 ? L"\uE767" : L"\uE74F", icons, Ink(175), RectF(box.X, box.Y, 16 * s, box.Height));
    if (volumeNow < 0) { Text(g, L"No disponible", font, Ink(175), RectF(box.X + 18 * s, box.Y, box.Width - 18 * s, box.Height)); return; }
    WCHAR percent[16];
    wsprintfW(percent, L"%d %%", volumeNow);
    float label = 36 * s, x = box.X + 20 * s, w = min(box.Width - 26 * s - label, 160 * s);
    if (w >= 12 * s)
    {
        Fill(g, RectF(x, y - 2 * s, w, 4 * s), 2 * s, Ink(60));
        if (volumeNow) Fill(g, RectF(x, y - 2 * s, max(4 * s, w * volumeNow / 100), 4 * s), 2 * s, Ink(230));
        x += w + 6 * s;
    }
    Text(g, percent, font, Ink(230), RectF(x, box.Y, label, box.Height));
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
        if (now->art)
        {
            GraphicsPath path;
            Round(path, box, 4 * s);
            TextureBrush brush(now->art, WrapModeClamp);
            brush.TranslateTransform(box.X, box.Y);
            brush.ScaleTransform(cover / 96, cover / 96);
            g.FillPath(&brush, &path);
        }
        else Fill(g, box, 4 * s, Ink(40));
        if (update::found.version) // un punto verde: hay una versión nueva en el menú
        {
            SolidBrush edge(light ? Color(255, 243, 243, 243) : Color(255, 32, 32, 32)), dot(Color(255, 30, 215, 96));
            g.FillEllipse(&edge, box.GetRight() - 7 * s, box.Y - 3 * s, 10 * s, 10 * s);
            g.FillEllipse(&dot, box.GetRight() - 5.5f * s, box.Y - 1.5f * s, 7 * s, 7 * s);
        }
        x += cover + 9 * s;
    }

    scrollMax = 0;
    bool roomy = right - x >= 36 * s;
    if (roomy)
    {
        Font titleFont(L"Segoe UI Semibold", 12.5f * s, FontStyleRegular, UnitPixel);
        Font artistFont(L"Segoe UI", 11.5f * s, FontStyleRegular, UnitPixel);
        float w = right - x - 6 * s, line = 17 * s, top = (h - 2 * line) / 2;
        Text(g, now->title, titleFont, Ink(255), RectF(x, top, w, line));
        if (volumeOn) VolumeLine(g, RectF(x, top + line, w, line));
        else Text(g, now->artist, artistFont, Ink(175), RectF(x, top + line, w, line));
    }
    else if (volumeOn) { VolumeLine(g, RectF(right, (h - 17 * s) / 2, 96 * s, 17 * s)); return; }

    Font icons(L"Segoe Fluent Icons", 14 * s, FontStyleRegular, UnitPixel);
    Button(g, icons, 0, L"\uE892", PREV, now->canPrev);
    Button(g, icons, 1, now->playing ? L"\uE769" : L"\uE768", PLAY, now->canPlay);
    Button(g, icons, 2, L"\uE893", NEXT, now->canNext);
}

void Draw()
{
    SIZE size = {area.right - area.left, area.bottom - area.top};
    if (!bar || !now || size.cx <= 0 || size.cy <= 0) return;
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

// ---------- Botones de la barra ----------
// En Windows 11 no son ventanas: Widgets, el buscador o las apps solo se ven con UI Automation. Cada lectura
// pregunta al Explorador y tarda decenas de ms, así que la hace un hilo propio y aquí se guarda el resultado.

struct Buttons
{
    HWND tray; // a qué barra pertenecen; cambia si se reinicia el Explorador
    int count; // 0: no se han podido leer
    struct Span { int left, right; } at[96]; // de izquierda a derecha
    RECT start; // el botón Inicio, vacío si no se ha encontrado
} buttons;

HANDLE buttonsWake;
ULONGLONG askedAt;
bool asking, settled; // settled: dos lecturas iguales, los iconos ya no se están moviendo

void ReadButtons(IUIAutomation *uia, IUIAutomationCondition *filter, IUIAutomationCacheRequest *cache, Buttons &b)
{
    IUIAutomationElement *root = nullptr;
    IUIAutomationElementArray *all = nullptr;
    int n = 0;
    if (FAILED(uia->ElementFromHandle(b.tray, &root)) || !root) return;
    if (SUCCEEDED(root->FindAllBuildCache(TreeScope_Descendants, filter, cache, &all)) && all) all->get_Length(&n);
    for (int i = 0; i < n && b.count < int(ARRAYSIZE(b.at)); i++)
    {
        IUIAutomationElement *button = nullptr;
        RECT r = {};
        if (FAILED(all->GetElement(i, &button)) || !button) continue;
        if (SUCCEEDED(button->get_CachedBoundingRectangle(&r)) && r.right > r.left)
        {
            BSTR id = nullptr;
            b.at[b.count++] = {int(r.left), int(r.right)};
            if (SUCCEEDED(button->get_CachedAutomationId(&id)) && id && !lstrcmpW(id, L"StartButton")) b.start = r;
            SysFreeString(id);
        }
        button->Release();
    }
    std::sort(b.at, b.at + b.count, [](const Buttons::Span &x, const Buttons::Span &y) { return x.left < y.left; });
    Drop(all);
    root->Release();
}

DWORD WINAPI ButtonsThread(void *)
{
    IUIAutomation *uia = nullptr;
    IUIAutomationCondition *filter = nullptr;
    IUIAutomationCacheRequest *cache = nullptr; // trae todos los rectángulos en una sola llamada
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SUCCEEDED(CoCreateInstance(__uuidof(CUIAutomation), nullptr, CLSCTX_INPROC_SERVER, __uuidof(IUIAutomation), (void **)&uia)))
    {
        VARIANT type = {};
        type.vt = VT_I4;
        type.lVal = UIA_ButtonControlTypeId;
        uia->CreatePropertyCondition(UIA_ControlTypePropertyId, type, &filter);
        if (SUCCEEDED(uia->CreateCacheRequest(&cache))) 
        {
            cache->AddProperty(UIA_BoundingRectanglePropertyId);
            cache->AddProperty(UIA_AutomationIdPropertyId);
        }
    }
    for (;;)
    {
        WaitForSingleObject(buttonsWake, INFINITE);
        auto b = (Buttons *)calloc(1, sizeof(Buttons));
        if (!b) continue;
        b->tray = tray;
        if (b->tray && filter && cache) ReadButtons(uia, filter, cache, *b);
        if (!PostMessageW(hub, MSG_BUTTONS, 0, (LPARAM)b)) free(b);
    }
}

void OnButtons(Buttons *b)
{
    asking = false;
    settled = b->tray == buttons.tray && b->count == buttons.count && !memcmp(b->at, buttons.at, sizeof(b->at));
    buttons = *b;
    free(b);
    Refresh(false);
}

// Pide otra lectura solo si algo ha cambiado. Al abrir o cerrar apps, el Explorador mueve unas ventanas
// ocultas que sí se pueden consultar gratis. Lo que no las mueve (como Widgets) lo recoge el repaso periódico.
void WatchButtons()
{
    static struct Shape { RECT tray, start, apps, notify; UINT dpi; } last;
    Shape shape = {};
    GetWindowRect(tray, &shape.tray);
    GetWindowRect(FindWindowExW(tray, nullptr, L"Start", nullptr), &shape.start);
    GetWindowRect(FindWindowExW(tray, nullptr, L"ReBarWindow32", nullptr), &shape.apps);
    GetWindowRect(FindWindowExW(tray, nullptr, L"TrayNotifyWnd", nullptr), &shape.notify);
    shape.dpi = GetDpiForWindow(tray);
    ULONGLONG waited = GetTickCount64() - askedAt;
    if (asking)
    {
        if (waited > 5000) { buttons.tray = tray; buttons.count = 0; } // el Explorador no contesta: sin UI Automation
        return;
    }
    bool same = buttons.tray == tray && !memcmp(&shape, &last, sizeof(shape));
    if (same && waited < (!buttons.count ? 5000 : settled ? 30000 : 900)) return;
    last = shape;
    if (!buttonsWake)
    {
        buttonsWake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        HANDLE thread = CreateThread(nullptr, 256 << 10, ButtonsThread, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
        if (thread) CloseHandle(thread);
    }
    asking = true;
    askedAt = GetTickCount64();
    SetEvent(buttonsWake);
}

// ---------- Ventana y posición ----------

RECT StartButton()
{
    RECT t, r;
    GetWindowRect(tray, &t);
    if (buttons.tray == tray && buttons.start.right) return buttons.start;
    HWND button = FindWindowExW(tray, nullptr, L"Start", nullptr);
    return button && GetWindowRect(button, &r) ? r : RECT{t.left, t.top, t.left, t.bottom};
}

// Desde dónde se mide la posición en el lado derecho.
int RightEnd(float s)
{
    RECT t, r;
    HWND notify = FindWindowExW(tray, nullptr, L"TrayNotifyWnd", nullptr); // solo existe en la barra principal
    GetWindowRect(tray, &t);
    return (notify && GetWindowRect(notify, &r) ? r.left : t.right) - int(6 * s);
}

// Hueco libre a un lado del botón Inicio, esquivando los botones y los widgets de otros programas. Si hay varios,
// el más cercano al punto pedido o, sin punto, el más ancho. Deja sus bordes en lowest y highest. Falso si no cabe.
const int ANYWHERE = INT_MIN;
bool FindGap(int where, float s, int point)
{
    RECT t, r, start = StartButton();
    GetWindowRect(tray, &t);
    int gap = int(6 * s), narrowest = int(NARROWEST * s), from = t.left, to = start.left;
    bool known = buttons.count && buttons.tray == tray;
    if (where != LEFT)
    {
        // Sin conocer los botones: con los iconos centrados, el último queda tan lejos del borde como Inicio del suyo.
        bool centered = start.left - t.left >= narrowest;
        from = !known && centered ? t.right - (start.left - t.left) : start.right;
        to = RightEnd(s) + gap;
    }

    Buttons::Span taken[ARRAYSIZE(buttons.at) + 16];
    int n = 0;
    if (known) while (n < buttons.count) { taken[n] = buttons.at[n]; n++; }
    DWORD explorer = 0, pid;
    GetWindowThreadProcessId(tray, &explorer);
    for (HWND w = nullptr; n < int(ARRAYSIZE(taken)) && (w = FindWindowExW(tray, w, nullptr, nullptr));)
        if (IsWindowVisible(w) && GetWindowThreadProcessId(w, &pid) && pid != explorer && GetWindowRect(w, &r) && r.right > r.left)
            taken[n++] = {int(r.left), int(r.right)}; // un widget de otro programa
    std::sort(taken, taken + n, [](const Buttons::Span &x, const Buttons::Span &y) { return x.left < y.left; });

    int nearest = INT_MAX;
    lowest = highest = from;
    for (int i = 0; i <= n; i++)
    {
        int left = from + gap, right = (i < n ? min(taken[i].left, to) : to) - gap;
        if (right - left >= narrowest)
        {
            int away = point == ANYWHERE ? 0 : max(0, max(left - point, point - right));
            if (away < nearest || (away == nearest && right - left > highest - lowest)) { nearest = away; lowest = left; highest = right; }
        }
        if (i < n) from = max(from, taken[i].right);
    }
    return nearest != INT_MAX;
}

// Dónde va el widget según los ajustes. Vacío si no cabe: mejor ocultarse que tapar iconos.
RECT Place(float s)
{
    RECT t;
    GetWindowRect(tray, &t);
    int offset = int(settings.pos * s + 0.5f);
    side = settings.side == AUTO ? LEFT : settings.side;
    if (!FindGap(side, s, settings.side == AUTO ? ANYWHERE : side == LEFT ? int(t.left) + offset : RightEnd(s) - offset))
    {
        side = side == LEFT ? RIGHT : LEFT;
        if (!FindGap(side, s, ANYWHERE)) return {};
    }
    int room = highest - lowest, width = int(settings.width * s + 0.5f);
    if (compact || (width > room && room < int(READABLE * s))) width = int(COMPACT * s); // elegido a mano, o no cabe con texto
    width = min(width, room);
    int x = side == RIGHT ? highest - width : lowest;
    if (side == settings.side) x = side == RIGHT ? RightEnd(s) - offset - width : t.left + offset;
    x = max(lowest, min(x, highest - width));
    return {x, t.top, x + width, t.bottom};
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

// ---------- Pantallas ----------

const WCHAR SECOND_TRAY[] = L"Shell_SecondaryTrayWnd"; // una por cada pantalla que no es la principal

void ScreenName(HMONITOR monitor, WCHAR (&name)[32])
{
    MONITORINFOEXW mi = {};
    mi.cbSize = sizeof(mi);
    name[0] = 0;
    if (GetMonitorInfoW(monitor, &mi)) lstrcpynW(name, mi.szDevice, 32);
}

// La barra de la pantalla elegida. Si no está conectada, la principal; al volver a conectarla, vuelve a ella.
HWND ChosenTray()
{
    if (screen[0])
        for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, SECOND_TRAY, nullptr));)
        {
            WCHAR name[32];
            ScreenName(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), name);
            if (!lstrcmpW(name, screen)) return w;
        }
    return FindWindowW(L"Shell_TrayWnd", nullptr);
}

// Elige la pantalla donde está el cursor, si tiene barra de tareas.
void ChooseScreen(POINT p)
{
    HMONITOR monitor = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST);
    if (monitor == MonitorFromWindow(tray, MONITOR_DEFAULTTONEAREST)) return;
    if (monitor == MonitorFromWindow(FindWindowW(L"Shell_TrayWnd", nullptr), MONITOR_DEFAULTTONEAREST)) { screen[0] = 0; return; }
    for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, SECOND_TRAY, nullptr));)
        if (monitor == MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST)) ScreenName(monitor, screen);
}

void EnsureWindow()
{
    HWND current = ChosenTray();
    if (bar && current == tray && IsWindow(bar)) return;
    if (bar && current && IsWindow(bar) && IsWindow(tray))
    {
        // Cambio de pantalla: se conserva la ventana, porque puede que se esté arrastrando.
        tray = current;
        SetWindowLongPtrW(bar, GWLP_HWNDPARENT, (LONG_PTR)tray);
        SetWindowPos(bar, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        return;
    }
    if (bar && IsWindow(bar)) DestroyWindow(bar);
    bar = nullptr;
    tray = current;
    shown = false;
    area = {};
    hover = pressed = NONE;
    grip = IDLE;
    dragging = false;
    KillTimer(hub, DRAG);
    if (!tray) return; // el Explorador se está reiniciando
    // La barra de tareas es la dueña: así el widget siempre queda por encima de ella.
    bar = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"SpotifyBar", L"SpotifyBar",
                          WS_POPUP, 0, 0, 0, 0, tray, nullptr, GetModuleHandleW(nullptr), nullptr);
}

void Refresh(bool redraw)
{
    EnsureWindow();
    Choose();
    if (!bar) return;
    bool hidden = TaskbarHidden(), visible = now && !hidden;
    // Solo se pregunta a Spotify cuando puede servir de algo.
    if (session && local.playing) remoteOk = false;
    web::Watch(linked && !hidden && !(session && local.playing));
    if (visible) WatchButtons();
    if (visible && buttons.tray == tray) // hasta la primera lectura no se sabe dónde ponerlo
    {
        float dpi = GetDpiForWindow(tray) / 96.0f;
        RECT r = Place(dpi);
        if (!EqualRect(&r, &area) || dpi != scale) { area = r; scale = dpi; redraw = true; }
        visible = !IsRectEmpty(&area);
    }
    else visible = false;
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

// Si se mueve el .exe, basta con abrirlo una vez para que el arranque apunte al sitio nuevo.
void RepairAutostart()
{
    if (!RegGetValueW(HKEY_CURRENT_USER, RUN_KEY, L"SpotifyBar", RRF_RT_REG_SZ, nullptr, nullptr, nullptr) && !Autostart())
        ToggleAutostart();
}

void SaveSettings()
{
    RegSetKeyValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"Layout", REG_BINARY, &settings, sizeof(settings));
    DWORD on = compact;
    RegSetKeyValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"Compact", REG_DWORD, &on, sizeof(on));
    on = update::automatic;
    RegSetKeyValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"Updates", REG_DWORD, &on, sizeof(on));
    RegSetKeyValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"Screen", REG_SZ, screen, (lstrlenW(screen) + 1) * sizeof(WCHAR));
}

void LoadSettings()
{
    Settings v;
    DWORD on = 0, size = sizeof(on);
    RegGetValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"Compact", RRF_RT_REG_DWORD, nullptr, &on, &size);
    compact = on == 1;
    on = 1;
    size = sizeof(on);
    if (RegGetValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"Updates", RRF_RT_REG_DWORD, nullptr, &on, &size)) on = 1;
    update::automatic = on != 0;
    size = sizeof(screen);
    if (RegGetValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"Screen", RRF_RT_REG_SZ, nullptr, screen, &size)) screen[0] = 0;
    size = sizeof(v);
    if (RegGetValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"Layout", RRF_RT_REG_BINARY, nullptr, &v, &size) || size != sizeof(v)) return;
    if (v.side < AUTO || v.side > RIGHT || !(v.pos >= 0 && v.pos < 20000) || !(v.width >= NARROWEST && v.width <= WIDEST)) return;
    settings = v;
}

void ReadTheme()
{
    DWORD value = 0, size = sizeof(value);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"SystemUsesLightTheme",
                 RRF_RT_REG_DWORD, nullptr, &value, &size);
    light = value == 1;
}

INT_PTR CALLBACK DialogProc(HWND h, UINT m, WPARAM w, LPARAM)
{
    WCHAR id[64] = L"";
    switch (m)
    {
    case WM_INITDIALOG:
    {
        DWORD size = sizeof(id);
        RegGetValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"ClientId", RRF_RT_REG_SZ, nullptr, id, &size);
        SetDlgItemTextW(h, EDIT_CLIENT, id);
        SetDlgItemTextW(h, EDIT_REDIRECT, L"http://127.0.0.1:8000/callback");
        SendMessageW(h, WM_SETICON, ICON_BIG, (LPARAM)LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1)));
        SetForegroundWindow(h);
        SetFocus(GetDlgItem(h, EDIT_CLIENT));
        return FALSE;
    }
    case WM_COMMAND:
        if (LOWORD(w) == BUTTON_PANEL)
            ShellExecuteW(h, nullptr, L"https://developer.spotify.com/dashboard", nullptr, nullptr, SW_SHOWNORMAL);
        if (LOWORD(w) == IDCANCEL) EndDialog(h, 0);
        if (LOWORD(w) == IDOK)
        {
            GetDlgItemTextW(h, EDIT_CLIENT, id, 64);
            StrTrimW(id, L" \t\r\n");
            int n = 0;
            while (iswxdigit(id[n])) n++;
            if (n != 32 || id[n])
            {
                MessageBoxW(h, L"El Client ID son 32 letras y números. Cópialo de la página de tu app en Spotify.", L"SpotifyBar", MB_ICONINFORMATION);
                return TRUE;
            }
            RegSetKeyValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"ClientId", REG_SZ, id, (n + 1) * sizeof(WCHAR));
            AllowSetForegroundWindow(ASFW_ANY); // que el navegador pueda ponerse delante
            web::Start(hub, MSG_REMOTE, MSG_LINK);
            web::Send(web::CONNECT, orders, id);
            EndDialog(h, 1);
        }
        return TRUE;
    }
    return FALSE;
}

void ConnectDialog()
{
    static bool open;
    if (open) return;
    open = true;
    DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(DIALOG_LINK), nullptr, DialogProc, 0);
    open = false;
}

void Disconnect()
{
    linked = remoteOk = false;
    RegDeleteKeyValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"Token");
    web::Send(web::DISCONNECT, orders);
    delete remote.art;
    remote = {};
    Refresh(true);
}

void OnLink(bool ok, const WCHAR *problem)
{
    if (ok && !linked) { notice = web::PLAYING; remoteOk = false; }
    linked = ok;
    Refresh(true);
    if (problem) MessageBoxW(nullptr, problem, L"SpotifyBar", MB_ICONINFORMATION | MB_SETFOREGROUND);
}

// ---------- Actualizaciones ----------

HANDLE instance; // impide abrir el widget dos veces

void HoldInstance() { instance = CreateMutexW(nullptr, TRUE, L"SpotifyBar.SingleInstance"); }

void UpdateFailed()
{
    if (MessageBoxW(nullptr, L"No se ha podido actualizar. El widget sigue funcionando con la versión de antes.\n\n"
                             L"¿Quieres abrir la página de descarga para hacerlo a mano?", L"SpotifyBar", MB_ICONWARNING | MB_YESNO | MB_SETFOREGROUND) == IDYES)
        ShellExecuteW(nullptr, nullptr, update::PAGE, nullptr, nullptr, SW_SHOWNORMAL);
}

// Abre la versión nueva, que ya está en el sitio de esta. Si no arranca, por ejemplo por el antivirus, deja la de antes.
void Restart()
{
    WCHAR exe[MAX_PATH + 16];
    STARTUPINFOW start = {sizeof(start)};
    PROCESS_INFORMATION process;
    update::Beside(exe, L"");
    CloseHandle(instance); // si no, la nueva creería que el widget ya está abierto
    UINT mode = SetErrorMode(SEM_FAILCRITICALERRORS); // sin avisos de Windows que dejen el widget esperando
    bool opened = CreateProcessW(exe, nullptr, nullptr, nullptr, FALSE, CREATE_DEFAULT_ERROR_MODE, nullptr, nullptr, &start, &process);
    SetErrorMode(mode);
    if (opened)
    {
        if (bar && IsWindow(bar)) DestroyWindow(bar);
        ExitProcess(0);
    }
    HoldInstance();
    update::Undo();
    UpdateFailed();
}

void OnUpdate(update::Result result, update::Release *r)
{
    WCHAR version[32], text[200];
    bool answer = update::asked;
    update::busy = update::asked = false;
    if (result == update::AVAILABLE) update::found = *r;
    if (result == update::UP_TO_DATE) update::found = {};
    free(r);
    if (result == update::INSTALLED) { Restart(); return; }
    if (result == update::FAILED) { UpdateFailed(); return; }
    if (shown) Draw();
    if (!answer) return;
    if (result == update::AVAILABLE)
    {
        update::Name(update::found.version, version);
        wsprintfW(text, L"Hay una versión nueva, la %s. ¿Quieres actualizar ahora?\n\nEl widget se cerrará un momento y volverá a abrirse.", version);
        if (MessageBoxW(nullptr, text, L"SpotifyBar", MB_ICONQUESTION | MB_YESNO | MB_SETFOREGROUND) == IDYES) update::Launch(update::InstallThread);
        return;
    }
    update::Name(update::Current(), version);
    if (result == update::UP_TO_DATE) wsprintfW(text, L"Ya tienes la última versión, la %s.", version);
    else lstrcpyW(text, L"No se ha podido consultar GitHub. Comprueba la conexión y vuelve a intentarlo.");
    MessageBoxW(nullptr, text, L"SpotifyBar", MB_ICONINFORMATION | MB_SETFOREGROUND);
}

void ShowMenu()
{
    POINT p;
    GetCursorPos(&p);
    HMENU menu = CreatePopupMenu();
    static const struct { const WCHAR *name; float width; } SIZES[] = {
        {L"Compacto (solo botones)", NARROWEST}, {L"Pequeño", 200}, {L"Mediano", 320}, {L"Grande", 450}};
    WCHAR version[32], text[80];
    if (update::found.version)
    {
        update::Name(update::found.version, version);
        wsprintfW(text, update::busy ? L"Actualizando a la versión %s…" : L"Actualizar a la versión %s", version);
        AppendMenuW(menu, update::busy ? MF_GRAYED : 0, MENU_UPDATE, text);
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    }
    HMENU sizes = CreatePopupMenu();
    for (int i = 0; i < 4; i++)
        AppendMenuW(sizes, !compact && settings.width == SIZES[i].width ? MF_CHECKED : 0, MENU_WIDTH + i, SIZES[i].name);
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)sizes, L"Tamaño");
    static const int LEVELS[] = {100, 75, 50, 25, 0};
    HMENU volume = CreatePopupMenu();
    for (int level : LEVELS)
    {
        WCHAR text[16];
        wsprintfW(text, L"%d %%", level);
        AppendMenuW(volume, 0, MENU_VOLUME + level, text);
    }
    AppendMenuW(menu, MF_POPUP | (HasVolume() ? 0 : MF_GRAYED), (UINT_PTR)volume, L"Volumen\tRueda del ratón");
    AppendMenuW(menu, compact ? MF_CHECKED : 0, MENU_COMPACT, L"Portada y botones\tClic central");
    AppendMenuW(menu, settings.locked ? MF_CHECKED : 0, MENU_LOCK, L"Bloquear posición y tamaño");
    AppendMenuW(menu, 0, MENU_RESET, L"Restablecer posición y tamaño");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    bool connected = linked && notice != web::EXPIRED;
    AppendMenuW(menu, 0, MENU_LINK, connected ? L"Desconectar mis otros dispositivos" : L"Conectar mis otros dispositivos…");
    AppendMenuW(menu, Autostart() ? MF_CHECKED : 0, MENU_AUTO, L"Iniciar con Windows");
    HMENU updates = CreatePopupMenu();
    update::Name(update::Current(), version);
    wsprintfW(text, L"Versión %s", version);
    AppendMenuW(updates, MF_GRAYED, 0, text);
    AppendMenuW(updates, update::busy ? MF_GRAYED : 0, MENU_CHECK, L"Buscar ahora");
    AppendMenuW(updates, update::automatic ? MF_CHECKED : 0, MENU_DAILY, L"Buscar una vez al día");
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)updates, L"Actualizaciones");
    AppendMenuW(menu, 0, MENU_EXIT, L"Salir");
    SetForegroundWindow(bar); // para que el menú se cierre al hacer clic fuera
    int choice = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_BOTTOMALIGN | TPM_RIGHTBUTTON, p.x, p.y, 0, bar, nullptr);
    DestroyMenu(menu);
    if (choice == MENU_UPDATE) { update::Launch(update::InstallThread); return; }
    if (choice == MENU_CHECK) { update::asked = true; update::Launch(update::CheckThread); return; }
    if (choice == MENU_DAILY) { update::automatic = !update::automatic; SaveSettings(); return; }
    if (choice >= MENU_VOLUME) { ChangeVolume(choice - MENU_VOLUME, false); return; }
    if (choice == MENU_AUTO) ToggleAutostart();
    if (choice == MENU_EXIT) PostQuitMessage(0);
    if (choice == MENU_LOCK) settings.locked = !settings.locked;
    if (choice == MENU_COMPACT) compact = !compact;
    if (choice == MENU_RESET || choice >= MENU_WIDTH) compact = false;
    if (choice == MENU_RESET) { settings = Settings(); screen[0] = 0; }
    if (choice >= MENU_WIDTH) settings.width = SIZES[choice - MENU_WIDTH].width;
    if (choice >= MENU_LOCK && choice != MENU_LINK) { SaveSettings(); Refresh(false); }
    if (choice == MENU_LINK) { if (connected) Disconnect(); else ConnectDialog(); }
}

// ---------- Mensajes ----------

void SetHover(Zone zone)
{
    if (zone == hover) return;
    hover = zone;
    Draw();
}

POINT MousePoint() // en pantalla, en el momento del mensaje
{
    DWORD p = GetMessagePos();
    return {GET_X_LPARAM(p), GET_Y_LPARAM(p)};
}

Grip GripAt(int x)
{
    int edge = int(6 * scale);
    return settings.locked ? IDLE : x < edge ? SIZE_LEFT : x >= Width() - edge ? SIZE_RIGHT : MOVE;
}

void TrackLeave()
{
    TRACKMOUSEEVENT t = {sizeof(t), TME_LEAVE, bar, 0};
    TrackMouseEvent(&t);
}

// Traduce el arrastre a ajustes; Place() se encarga de los límites.
void Drag(POINT p)
{
    if (grip == MOVE) { ChooseScreen(p); EnsureWindow(); }
    if (!tray) return;
    RECT t;
    GetWindowRect(tray, &t);
    float s = GetDpiForWindow(tray) / 96.0f; // cada pantalla puede tener su zoom
    int left = grabArea.left, right = grabArea.right, dx = p.x - grabPoint.x;
    int narrowest = int(NARROWEST * s), widest = int(WIDEST * s);
    if (grip == MOVE)
    {
        // Al pasar el centro por encima de Inicio, salta al otro lado si hay sitio.
        RECT start = StartButton();
        int width = int((right - left) * s / grabScale);
        left = p.x - int((grabPoint.x - grabArea.left) * s / grabScale);
        int center = left + width / 2, wanted = center < (start.left + start.right) / 2 ? LEFT : RIGHT;
        if (!FindGap(wanted, s, center))
        {
            wanted = wanted == LEFT ? RIGHT : LEFT;
            if (!FindGap(wanted, s, center)) return;
        }
        side = wanted;
        width = min(width, highest - lowest);
        left = max(lowest, min(left, highest - width));
        right = left + width;
    }
    else if (grip == SIZE_LEFT) left = max(max(lowest, right - widest), min(left + dx, right - narrowest));
    else right = min(min(highest, left + widest), max(right + dx, left + narrowest));

    // Estirar el borde derecho no fija la posición si aún es la automática.
    if (grip != SIZE_RIGHT || settings.side != AUTO || side == RIGHT)
    {
        settings.side = side;
        settings.pos = max(0, side == LEFT ? int(left - t.left) : RightEnd(s) - right) / s;
    }
    if (grip != MOVE) settings.width = max(NARROWEST, min(WIDEST, (right - left) / s));
    Refresh(false);
}

void EndDrag()
{
    KillTimer(hub, DRAG);
    if (dragging) SaveSettings();
    grip = IDLE;
    dragging = false;
    ReleaseCapture();
    TrackLeave(); // si el ratón acabó fuera, avisa enseguida
}

// Sigue el cursor con un temporizador: la captura del ratón se comparte con el Explorador y puede perderse.
void DragTick()
{
    POINT p;
    GetCursorPos(&p);
    int dx = p.x - grabPoint.x;
    if (!dragging && abs(dx) >= (grip == MOVE ? 8 : 2) * scale)
    {
        dragging = true;
        pressed = NONE; // ya no es un clic
        if (grip != MOVE) compact = false; // al estirarlo manda el ancho nuevo
        SetHover(NONE);
    }
    if (dragging)
    {
        SetCursor(LoadCursorW(nullptr, (PCWSTR)(grip == MOVE ? IDC_SIZEALL : IDC_SIZEWE)));
        Drag(p);
    }
    if (GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON) >= 0) EndDrag();
}

LRESULT CALLBACK BarProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE; // no robar el foco
    case WM_MOUSEMOVE:
        if (grip) return 0; // lo lleva DragTick
        if (!hover) TrackLeave();
        SetHover(HitTest(GET_X_LPARAM(l)));
        return 0;
    case WM_MOUSELEAVE: if (!grip) { pressed = NONE; SetHover(NONE); } return 0;
    case WM_SETCURSOR:
    {
        Grip g = GripAt(MousePoint().x - area.left);
        SetCursor(LoadCursorW(nullptr, (PCWSTR)(g == SIZE_LEFT || g == SIZE_RIGHT ? IDC_SIZEWE : IDC_ARROW)));
        return TRUE;
    }
    case WM_LBUTTONDOWN:
        pressed = HitTest(GET_X_LPARAM(l));
        grip = GripAt(GET_X_LPARAM(l));
        grabPoint = MousePoint();
        grabArea = area;
        grabScale = scale;
        SetCapture(h);
        if (grip) SetTimer(hub, DRAG, 15, nullptr);
        Draw();
        return 0;
    case WM_LBUTTONUP:
    {
        bool dragged = dragging;
        EndDrag();
        if (dragged) return 0;
        Zone zone = HitTest(GET_X_LPARAM(l));
        bool click = zone == pressed;
        pressed = NONE;
        Draw();
        if (click) Click(zone);
        return 0;
    }
    case WM_MOUSEWHEEL: if (!grip) Wheel(GET_WHEEL_DELTA_WPARAM(w)); return 0;
    case WM_MBUTTONUP: // si no hay sitio para el texto no se vería ningún cambio: mejor no hacer nada
        if (grip || settings.locked || (!compact && highest - lowest < int(READABLE * scale) && int(settings.width * scale + 0.5f) > highest - lowest)) return 0;
        compact = !compact;
        SaveSettings();
        Refresh(false);
        return 0;
    case WM_RBUTTONUP: ShowMenu(); return 0;
    case WM_SETTINGCHANGE: settled = false; ReadTheme(); if (shown) Draw(); return 0;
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
        else if (w == DRAG) { if (grip) DragTick(); }
        else if (w == VOLUME_SEND) SendVolume();
        else if (w == VOLUME_HIDE) { HideVolume(); Draw(); }
        else { RequestManager(); Refresh(false); update::Tick(); }
        return 0;
    case MSG_MANAGER: if (managerOp) OnManager(); return 0;
    case MSG_SESSIONS: FindSession(); return 0;
    case MSG_PLAYBACK: ReadPlayback(false); return 0;
    case MSG_MEDIA: ReadMedia(); return 0;
    case MSG_PROPS: if (w == generation && mediaOp) OnProps(); return 0;
    case MSG_ART: if (w == generation && mediaOp) OnArt(); return 0;
    case MSG_REMOTE: OnRemote((web::Update *)l); return 0;
    case MSG_LINK: OnLink(w, (const WCHAR *)l); return 0;
    case MSG_BUTTONS: OnButtons((Buttons *)l); return 0;
    case MSG_UPDATE: OnUpdate(update::Result(w), (update::Release *)l); return 0;
    case MSG_MENU: if (bar) ShowMenu(); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int)
{
    HoldInstance();
    if (GetLastError() == ERROR_ALREADY_EXISTS)
    {
        // Ya está abierto, quizá oculto porque no suena nada: se muestra su menú.
        HWND other = FindWindowExW(HWND_MESSAGE, nullptr, L"SpotifyBarHub", nullptr);
        DWORD pid = 0;
        GetWindowThreadProcessId(other, &pid);
        AllowSetForegroundWindow(pid);
        if (other) PostMessageW(other, MSG_MENU, 0, 0);
        return 0;
    }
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
    LoadSettings();
    RepairAutostart();
    linked = web::HasToken();
    if (linked) web::Start(hub, MSG_REMOTE, MSG_LINK);
    update::Start(hub, MSG_UPDATE);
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
