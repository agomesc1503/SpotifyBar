// Modo opcional: lo que suena en otros dispositivos, mediante la API web de Spotify.
// Todo ocurre en un hilo propio que no existe hasta que el usuario conecta su cuenta.
// El permiso (refresh token) se guarda cifrado con DPAPI para el usuario de Windows.
#pragma once
#include <winhttp.h>
#include <wincrypt.h>
#include <bcrypt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wctype.h>
#ifndef WINHTTP_OPTION_IPV6_FAST_FALLBACK // faltan en algunas cabeceras de MinGW
#define WINHTTP_OPTION_IPV6_FAST_FALLBACK 140
#endif
#ifndef BCRYPT_SHA256_ALG_HANDLE
#define BCRYPT_SHA256_ALG_HANDLE ((BCRYPT_ALG_HANDLE)0x41)
#endif

const WCHAR SETTINGS_KEY[] = L"Software\\SpotifyBar";

struct Track
{
    WCHAR title[256], artist[256];
    Bitmap *art;
    bool playing;
    boolean canPlay, canNext, canPrev;
    int volume; // 0 a 100; -1 si no se puede cambiar. Solo para otros dispositivos
};

Bitmap *Thumbnail(IStream *stream)
{
    Bitmap full(stream);
    if (full.GetLastStatus() != Ok) return nullptr;
    auto small = new Bitmap(96, 96, PixelFormat32bppPARGB);
    Graphics g(small);
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
    g.DrawImage(&full, 0, 0, 96, 96);
    return small;
}

namespace web
{
const WCHAR API_HOST[] = L"api.spotify.com", LOGIN_HOST[] = L"accounts.spotify.com";
const INTERNET_PORT PORT = INTERNET_DEFAULT_HTTPS_PORT;
const DWORD SECURE = WINHTTP_FLAG_SECURE;
const int CALLBACK_PORT = 8000;
#define CALLBACK_ENCODED "http%3A%2F%2F127.0.0.1%3A8000%2Fcallback"

enum Order { CONNECT, DISCONNECT, RESUME, PAUSE, SKIP, BACK, VOLUME };
enum Kind { PLAYING, NOTHING, EXPIRED, DENIED, HIDDEN, OFFLINE }; // HIDDEN: sesión privada

struct Update // lo recibe y lo libera la ventana
{
    Kind kind;
    LONG seq; // última orden que el hilo había atendido al preguntar
    bool thisPc, newArt;
    Track track;
};

// Compartido entre los dos hilos
struct Item { Order order; LONG seq; int value; WCHAR client[40]; };
SRWLOCK lock = SRWLOCK_INIT;
Item queue[8];
int queued;
volatile LONG watching;
HANDLE wake, thread;
HWND target;
UINT msgUpdate, msgLink;

HINTERNET http; // la comparten todos los hilos

// Solo del hilo de red
char client[40], refreshToken[2048];
WCHAR access[4096];
ULONGLONG accessUntil, blockedUntil, progressAt;
LONG seen;
int failures, progress;
bool isPlaying, canSkipBack, canSeek;
char device[80], artUrl[512];

// ---------- Texto y JSON ----------

struct Buffer
{
    char *data = nullptr;
    size_t size = 0;
    ~Buffer() { free(data); }
    void Clear() { free(data); data = nullptr; size = 0; }
    bool Add(const void *p, size_t n)
    {
        char *bigger = (char *)realloc(data, size + n + 1);
        if (!bigger) return false;
        data = bigger;
        memcpy(data + size, p, n);
        size += n;
        data[size] = 0;
        return true;
    }
    Buffer &operator<<(const char *s) { Add(s, strlen(s)); return *this; }
    const char *Text() const { return data ? data : ""; }
};

const char *Blank(const char *p) { while (*p && strchr(" \t\r\n", *p)) p++; return p; }

// Salta un valor completo.
const char *Skip(const char *p)
{
    p = Blank(p);
    if (*p != '"' && *p != '{' && *p != '[') return p + strcspn(p, ",:}] \t\r\n"); // número, true, false o null
    for (int depth = 0; *p; p++)
    {
        if (*p == '"')
        {
            for (p++; *p && *p != '"'; p++) if (*p == '\\' && p[1]) p++;
            if (!*p) return p;
        }
        else if (*p == '{' || *p == '[') depth++;
        else if (*p == '}' || *p == ']') depth--;
        if (!depth) return p + 1;
    }
    return p;
}

// Valor de una clave del objeto; nulo si no está.
const char *Get(const char *p, const char *key)
{
    if (!p || *(p = Blank(p)) != '{') return nullptr;
    size_t n = strlen(key);
    do
    {
        p = Blank(p + 1);
        if (*p != '"') return nullptr;
        const char *name = p + 1;
        p = Skip(p);
        bool match = size_t(p - name) == n + 1 && !memcmp(name, key, n);
        p = Blank(p);
        if (*p != ':') return nullptr;
        p = Blank(p + 1);
        if (match) return p;
        p = Blank(Skip(p));
    } while (*p == ',');
    return nullptr;
}

// Elemento de una lista; nulo si no hay tantos.
const char *At(const char *p, int i)
{
    if (!p || *(p = Blank(p)) != '[') return nullptr;
    p = Blank(p + 1);
    if (*p == ']') return nullptr;
    while (i--)
    {
        p = Blank(Skip(p));
        if (*p != ',') return nullptr;
        p = Blank(p + 1);
    }
    return *p ? p : nullptr;
}

bool True(const char *p) { return p && !strncmp(p, "true", 4); }

void String(const char *p, WCHAR *out, int size)
{
    *out = 0;
    if (!p || *p != '"') return;
    const char *end = Skip(p++);
    int n = int(end - p) - 1;
    if (n <= 0) return;
    auto wide = (WCHAR *)malloc((n + 1) * sizeof(WCHAR));
    if (!wide) return;
    n = MultiByteToWideChar(CP_UTF8, 0, p, n, wide, n);
    int o = 0;
    for (int i = 0; i < n && o < size - 1; i++)
    {
        WCHAR c = wide[i];
        if (c == '\\' && i + 1 < n)
        {
            c = wide[++i];
            if (c == 'u' && i + 4 < n)
            {
                WCHAR hex[5] = {wide[i + 1], wide[i + 2], wide[i + 3], wide[i + 4], 0};
                c = WCHAR(wcstoul(hex, nullptr, 16));
                i += 4;
            }
            else if (c == 'n' || c == 't' || c == 'r' || c == 'b' || c == 'f') c = ' ';
        }
        if (c) out[o++] = c;
    }
    if (o && IS_HIGH_SURROGATE(out[o - 1])) o--; // no dejar un emoji a medias
    out[o] = 0;
    free(wide);
}

// Para valores ASCII: tokens, identificadores y direcciones. Vacío si no cabe entero.
void Ascii(const char *p, char *out, size_t size)
{
    *out = 0;
    if (!p || *p != '"') return;
    size_t n = Skip(p) - p - 2, o = 0;
    if (n >= size) return;
    for (p++; n--; p++) if (*p != '\\') out[o++] = *p; // "\/" es lo único que puede aparecer
    out[o] = 0;
}

// ---------- Red ----------

// Devuelve el código HTTP, o 0 si no hay conexión.
int Request(const WCHAR *host, const WCHAR *verb, const WCHAR *path, const WCHAR *headers, const Buffer *body, Buffer &out, int *retry = nullptr)
{
    out.Clear();
    if (!http)
    {
        HINTERNET opened = WinHttpOpen(L"SpotifyBar", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
        if (!opened) return 0;
        WinHttpSetTimeouts(opened, 5000, 5000, 8000, 8000);
        DWORD gzip = WINHTTP_DECOMPRESSION_FLAG_ALL;
        WinHttpSetOption(opened, WINHTTP_OPTION_DECOMPRESSION, &gzip, sizeof(gzip));
        DWORD yes = 1; // sin esto, una red con IPv6 averiado se queda esperando y no llega a probar IPv4
        WinHttpSetOption(opened, WINHTTP_OPTION_IPV6_FAST_FALLBACK, &yes, sizeof(yes));
        if (InterlockedCompareExchangePointer((void **)&http, opened, nullptr)) WinHttpCloseHandle(opened); // otro hilo se adelantó
    }
    DWORD status = 0, size = sizeof(status), n;
    HINTERNET connection = WinHttpConnect(http, host, PORT, 0);
    HINTERNET request = connection ? WinHttpOpenRequest(connection, verb, path, nullptr, nullptr, nullptr, SECURE) : nullptr;
    if (request)
    {
        DWORD off = WINHTTP_DISABLE_COOKIES, length = body ? DWORD(body->size) : 0;
        WinHttpSetOption(request, WINHTTP_OPTION_DISABLE_FEATURE, &off, sizeof(off));
        if (WinHttpSendRequest(request, headers, headers ? DWORD(-1) : 0, body ? body->data : nullptr, length, length, 0) &&
            WinHttpReceiveResponse(request, nullptr) &&
            WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &size, nullptr))
        {
            DWORD seconds = 0;
            size = sizeof(seconds);
            if (retry && WinHttpQueryHeaders(request, WINHTTP_QUERY_RETRY_AFTER | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &seconds, &size, nullptr))
                *retry = int(min(seconds, DWORD(86400)));
            char chunk[4096];
            for (;;)
            {
                if (!WinHttpReadData(request, chunk, sizeof(chunk), &n)) { status = 0; break; }
                if (!n) break;
                if (out.size + n > 4 << 20 || !out.Add(chunk, n)) { status = 0; break; }
            }
        }
        else status = 0;
        WinHttpCloseHandle(request);
    }
    if (connection) WinHttpCloseHandle(connection);
    return status;
}

// ---------- Permiso ----------

void SaveToken()
{
    Buffer plain;
    plain << client << "\n" << refreshToken;
    DATA_BLOB in = {DWORD(plain.size), (BYTE *)plain.data}, out = {};
    if (!CryptProtectData(&in, L"SpotifyBar", nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) return;
    RegSetKeyValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"Token", REG_BINARY, out.pbData, out.cbData);
    LocalFree(out.pbData);
}

void ForgetToken()
{
    RegDeleteKeyValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"Token");
    refreshToken[0] = 0;
    access[0] = 0;
}

void LoadToken()
{
    BYTE data[4096];
    DWORD size = sizeof(data);
    if (RegGetValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"Token", RRF_RT_REG_BINARY, nullptr, data, &size)) return;
    DATA_BLOB in = {size, data}, out = {};
    if (!CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) return;
    Buffer plain;
    plain.Add(out.pbData, out.cbData);
    LocalFree(out.pbData);
    char *split = strchr(plain.data, '\n');
    if (!split) return;
    *split = 0;
    if (strlen(plain.data) >= sizeof(client) || strlen(split + 1) >= sizeof(refreshToken)) return;
    strcpy(client, plain.data);
    strcpy(refreshToken, split + 1);
}

// Pide un token a Spotify. 1: conseguido; 0: sin conexión; -1: el permiso ya no vale.
int AskToken(const char *id, const Buffer &form)
{
    Buffer reply;
    int status = Request(LOGIN_HOST, L"POST", L"/api/token", L"Content-Type: application/x-www-form-urlencoded", &form, reply);
    if (status == 400 || status == 401) return -1;
    char token[2048];
    if (status != 200) return 0;
    String(Get(reply.Text(), "access_token"), access, 4000);
    if (!access[0]) return 0;
    const char *life = Get(reply.Text(), "expires_in");
    accessUntil = GetTickCount64() + max(60, life ? atoi(life) - 60 : 0) * 1000ull;
    Ascii(Get(reply.Text(), "refresh_token"), token, sizeof(token));
    if (id) strcpy(client, id);
    if (token[0] && strcmp(token, refreshToken)) { strcpy(refreshToken, token); SaveToken(); } // Spotify puede renovarlo
    return 1;
}

void Encode(Buffer &out, const char *s)
{
    for (; *s; s++)
    {
        char hex[4];
        bool plain = (*s >= '0' && *s <= '9') || (*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z') || strchr("-_.~", *s);
        if (plain) out.Add(s, 1);
        else { sprintf(hex, "%%%02X", (unsigned char)*s); out << hex; }
    }
}

// Código HTTP, 0 sin conexión, -1 si hay que volver a conectar la cuenta.
int Api(const WCHAR *verb, const WCHAR *path, Buffer &out, int *retry)
{
    for (int attempt = 0;; attempt++)
    {
        if (!access[0] || GetTickCount64() >= accessUntil)
        {
            Buffer form;
            form << "grant_type=refresh_token&client_id=" << client << "&refresh_token=";
            Encode(form, refreshToken);
            int ok = AskToken(nullptr, form);
            if (ok <= 0) return ok;
        }
        WCHAR header[4096 + 32];
        lstrcpyW(header, L"Authorization: Bearer ");
        lstrcatW(header, access);
        int status = Request(API_HOST, verb, path, header, nullptr, out, retry);
        if (status != 401) return status;
        access[0] = 0;
        if (attempt) return -1;
    }
}

// ---------- Qué suena ----------

void Post(Kind kind, Update *u = nullptr)
{
    if (!u) u = (Update *)calloc(1, sizeof(Update));
    if (!u) return;
    u->kind = kind;
    if (kind != PLAYING && kind != NOTHING) artUrl[0] = 0; // un aviso borra la portada: habrá que enviarla otra vez
    u->seq = seen;
    if (!PostMessageW(target, msgUpdate, 0, (LPARAM)u)) { delete u->track.art; free(u); }
}

Bitmap *Download(const char *url)
{
    WCHAR wide[512], host[128] = L"", path[512] = L"";
    MultiByteToWideChar(CP_UTF8, 0, url, -1, wide, 512);
    URL_COMPONENTS parts = {sizeof(parts)};
    parts.lpszHostName = host;
    parts.dwHostNameLength = 128;
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = 512;
    if (!WinHttpCrackUrl(wide, 0, 0, &parts) || parts.nScheme != INTERNET_SCHEME_HTTPS) return nullptr;
    Buffer image;
    if (Request(host, L"GET", path, nullptr, nullptr, image) != 200) return nullptr; // aquí nunca va el token
    IStream *stream = SHCreateMemStream((BYTE *)image.data, UINT(image.size));
    if (!stream) return nullptr;
    Bitmap *small = Thumbnail(stream);
    stream->Release();
    return small;
}

void ReadPlayer(const char *json)
{
    auto u = (Update *)calloc(1, sizeof(Update));
    if (!u) return;
    Track &t = u->track;
    const char *item = Get(json, "item"), *where = Get(json, "device"), *no = Get(Get(json, "actions"), "disallows");
    const char *show = Get(item, "show"), *artists = Get(item, "artists"), *images = Get(Get(item, "album"), "images");
    String(Get(item, "name"), t.title, 256);
    if (show && *show == '{')
    {
        String(Get(show, "name"), t.artist, 256);
        images = Get(item, "images");
        if (!At(images, 0)) images = Get(show, "images");
    }
    for (int i = 0; const char *a = At(artists, i); i++)
    {
        WCHAR name[256];
        String(Get(a, "name"), name, 256);
        if (lstrlenW(t.artist) + lstrlenW(name) > 250) break;
        if (i) lstrcatW(t.artist, L", ");
        lstrcatW(t.artist, name);
    }
    if (!t.title[0]) lstrcpyW(t.title, L"Spotify"); // anuncios y otros contenidos sin datos

    // Dispositivo: si es este mismo PC, manda lo que diga Windows.
    WCHAR name[128], pc[128], type[32];
    DWORD size = 128;
    String(Get(where, "name"), name, 128);
    String(Get(where, "type"), type, 32);
    u->thisPc = GetComputerNameExW(ComputerNameDnsHostname, pc, &size) && !lstrcmpiW(name, pc) && !lstrcmpiW(type, L"Computer");
    Ascii(Get(where, "id"), device, sizeof(device));
    for (char *c = device; *c; c++) if (!isalnum((unsigned char)*c)) { device[0] = 0; break; }

    const char *position = Get(json, "progress_ms");
    progress = position ? atoi(position) : 0;
    progressAt = GetTickCount64();
    isPlaying = t.playing = True(Get(json, "is_playing"));
    bool free = !True(Get(where, "is_restricted"));
    canSeek = free && !True(Get(no, "seeking"));
    canSkipBack = free && !True(Get(no, "skipping_prev"));
    t.canPlay = free && !True(Get(no, isPlaying ? "pausing" : "resuming"));
    t.canNext = free && !True(Get(no, "skipping_next"));
    t.canPrev = canSeek || canSkipBack;
    const char *loud = Get(where, "volume_percent"), *adjustable = Get(where, "supports_volume");
    t.volume = free && loud && isdigit((unsigned char)*loud) && !(adjustable && *adjustable == 'f') ? min(atoi(loud), 100) : -1;

    // La portada más pequeña que no se vea borrosa.
    char url[512] = "", candidate[512];
    int best = 0;
    for (int i = 0; const char *image = At(images, i); i++)
    {
        const char *w = Get(image, "width");
        int width = w ? atoi(w) : 0;
        Ascii(Get(image, "url"), candidate, sizeof(candidate));
        if (candidate[0] && (!url[0] || (width >= 96 && (width < best || best < 96)))) { strcpy(url, candidate); best = width; }
    }
    if (!strcmp(url, artUrl)) { Post(PLAYING, u); return; }
    auto second = (Update *)malloc(sizeof(Update)); // primero el texto; la portada, cuando llegue
    if (second) *second = *u;
    Post(PLAYING, u);
    if (!second) return;
    second->newArt = true;
    second->track.art = url[0] ? Download(url) : nullptr;
    strcpy(artUrl, second->track.art ? url : "");
    Post(PLAYING, second);
}

// Pregunta qué suena y devuelve cuándo volver a preguntar.
ULONGLONG Poll(int *result = nullptr)
{
    const int ACTIVE = 5000, IDLE = 15000;
    Buffer reply;
    int retry = 0, status = Api(L"GET", L"/v1/me/player?additional_types=episode", reply, &retry);
    if (result) *result = status;
    ULONGLONG now = GetTickCount64();
    if (status == 200 || status == 204) failures = 0;
    if (status == 200 && Get(reply.Text(), "is_playing"))
    {
        const char *item = Get(reply.Text(), "item"), *where = Get(reply.Text(), "device"), *length = Get(item, "duration_ms");
        if ((!item || *item != '{') && !True(Get(reply.Text(), "is_playing")))
        {
            // En sesión privada Spotify no dice qué suena, ni siquiera si suena algo.
            isPlaying = false;
            auto u = True(Get(where, "is_private_session")) ? (Update *)calloc(1, sizeof(Update)) : nullptr;
            if (u) String(Get(where, "name"), u->track.artist, 200);
            Post(u ? HIDDEN : NOTHING, u);
            return now + (u ? ACTIVE : IDLE); // para enterarse pronto de que la sesión ya no es privada
        }
        ReadPlayer(reply.Text());
        if (!isPlaying) return now + IDLE;
        int left = length ? atoi(length) - progress : ACTIVE;
        return now + max(1000, min(ACTIVE, left + 700)); // justo después de cambiar de canción
    }
    isPlaying = false;
    if (status == 200 || status == 204) Post(NOTHING);
    else if (status == -1) { ForgetToken(); Post(EXPIRED); }
    else if (status == 403) { blockedUntil = now + 300000; Post(DENIED); }
    else if (status == 429) blockedUntil = now + max(retry, 5) * 1000ull;
    else if (++failures == 3) Post(OFFLINE);
    return max(blockedUntil, now + IDLE);
}

void Obey(Order order, int value)
{
    const WCHAR *verb = L"PUT";
    WCHAR path[160] = L"/v1/me/player/pause";
    if (order == RESUME) _snwprintf(path, 159, device[0] ? L"/v1/me/player/play?device_id=%hs" : L"/v1/me/player/play", device);
    if (order == VOLUME) _snwprintf(path, 159, L"/v1/me/player/volume?volume_percent=%d", value);
    if (order == SKIP) { verb = L"POST"; lstrcpyW(path, L"/v1/me/player/next"); }
    if (order == BACK)
    {
        // Igual que en Spotify: pasados unos segundos, al principio; si no, a la anterior.
        ULONGLONG at = progress + (isPlaying ? GetTickCount64() - progressAt : 0);
        if (canSeek && (at > 3000 || !canSkipBack)) lstrcpyW(path, L"/v1/me/player/seek?position_ms=0");
        else { verb = L"POST"; lstrcpyW(path, L"/v1/me/player/previous"); }
        progress = 0; // una segunda pulsación seguida va a la anterior
        progressAt = GetTickCount64();
    }
    Buffer reply;
    int retry = 0, status = Api(verb, path, reply, &retry);
    if (status == 429) blockedUntil = GetTickCount64() + max(retry, 5) * 1000ull;
    if (status == 403 && strstr(reply.Text(), "PREMIUM_REQUIRED"))
        PostMessageW(target, msgLink, 1, (LPARAM)L"Spotify solo permite controlar otros dispositivos con una cuenta Premium.");
}

// ---------- Conectar la cuenta (OAuth con PKCE: no hay contraseña ni secreto) ----------

bool Base64Url(const BYTE *raw, DWORD bytes, char *out, DWORD size)
{
    if (!CryptBinaryToStringA(raw, bytes, CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, out, &size)) return false;
    for (; *out; out++)
    {
        if (*out == '+') *out = '-';
        if (*out == '/') *out = '_';
        if (*out == '=') *out = 0;
        if (!*out) break;
    }
    return true;
}

void Param(const char *query, const char *name, char *out, size_t size)
{
    size_t n = strlen(name);
    *out = 0;
    for (const char *p = query; p && *p; p = strchr(p, '&'))
    {
        if (*p == '&') p++;
        if (strncmp(p, name, n) || p[n] != '=') continue;
        size_t length = strcspn(p += n + 1, "& ");
        if (length < size) { memcpy(out, p, length); out[length] = 0; }
        return;
    }
}

void Answer(SOCKET s, const char *status, const char *title, const char *text)
{
    Buffer page, head;
    char length[32];
    page << "<!doctype html><html lang=es><meta charset=utf-8><title>SpotifyBar</title>"
            "<style>body{font:18px 'Segoe UI',sans-serif;background:#181818;color:#fff;display:grid;place-content:center;"
            "height:90vh;text-align:center;padding:0 24px}p{color:#bbb;max-width:34em}</style><h1>" << title << "</h1><p>" << text << "</p>";
    sprintf(length, "%u", unsigned(page.size));
    head << "HTTP/1.1 " << status << "\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\nReferrer-Policy: no-referrer\r\n"
            "Connection: close\r\nContent-Length: " << length << "\r\n\r\n" << page.Text();
    send(s, head.data, int(head.size), 0);
    shutdown(s, SD_SEND);
}

bool Interrupted() // el usuario ha vuelto a conectar o ha desconectado
{
    AcquireSRWLockShared(&lock);
    bool yes = false;
    for (int i = 0; i < queued; i++) yes |= queue[i].order <= DISCONNECT;
    ReleaseSRWLockShared(&lock);
    return yes;
}

void Report(bool linked, const WCHAR *problem) { PostMessageW(target, msgLink, linked, (LPARAM)problem); }

// Atiende la vuelta del navegador. Verdadero cuando ya no hay que esperar más.
bool Serve(SOCKET s, const char *id, const char *state, const char *verifier)
{
    DWORD limit = 2000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char *)&limit, sizeof(limit));
    char request[8192];
    int size = 0;
    for (int n; size < int(sizeof(request)) - 1 && (n = recv(s, request + size, int(sizeof(request)) - 1 - size, 0)) > 0;)
    {
        request[size += n] = 0;
        if (strstr(request, "\r\n\r\n")) break;
    }
    request[size] = 0;
    const char PATH[] = "GET /callback?";
    if (strncmp(request, PATH, sizeof(PATH) - 1)) { if (size) Answer(s, "404 Not Found", "Nada por aquí", ""); return false; }
    char *query = request + sizeof(PATH) - 1;
    query[strcspn(query, " \r\n")] = 0;
    char gotState[64], code[2048];
    Param(query, "state", gotState, sizeof(gotState));
    Param(query, "code", code, sizeof(code));
    if (strcmp(gotState, state)) { Answer(s, "400 Bad Request", "Esta página ya no vale", "Vuelve a pulsar «Conectar» en el widget."); return false; }
    if (!code[0])
    {
        Answer(s, "200 OK", "No se ha conectado", "No se ha dado permiso. Puedes volver a intentarlo desde el widget.");
        Report(refreshToken[0], nullptr);
        return true;
    }
    Buffer form;
    form << "grant_type=authorization_code&client_id=" << id << "&code=" << code << "&redirect_uri=" CALLBACK_ENCODED "&code_verifier=" << verifier;
    if (AskToken(id, form) != 1 || !refreshToken[0])
    {
        Answer(s, "200 OK", "No se ha podido conectar", "Spotify no ha completado la conexión. Vuelve a intentarlo desde el widget.");
        Report(refreshToken[0], nullptr);
        return true;
    }
    blockedUntil = 0;
    artUrl[0] = 0;
    Report(true, nullptr);
    int status = 0;
    Poll(&status);
    if (status == 403)
        Answer(s, "200 OK", "Conectado, pero sin acceso",
               "Spotify ha rechazado la consulta. El dueño del Client ID necesita Premium y tu cuenta debe estar en «User Management» de su app.");
    else Answer(s, "200 OK", "¡Conectado!", "Ya puedes cerrar esta pestaña. El widget mostrará lo que suene en tus otros dispositivos.");
    return true;
}

void Login(const char *id)
{
    char verifier[96], state[48], challenge[64];
    BYTE random[72], hash[32];
    if (BCryptGenRandom(nullptr, random, sizeof(random), BCRYPT_USE_SYSTEM_PREFERRED_RNG) ||
        !Base64Url(random, 48, verifier, sizeof(verifier)) || !Base64Url(random + 48, 24, state, sizeof(state)) ||
        BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, (PUCHAR)verifier, ULONG(strlen(verifier)), hash, sizeof(hash)) ||
        !Base64Url(hash, sizeof(hash), challenge, sizeof(challenge))) return;

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa)) return;
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(CALLBACK_PORT);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // solo accesible desde este PC
    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    BOOL yes = TRUE;
    setsockopt(server, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (char *)&yes, sizeof(yes));
    if (bind(server, (sockaddr *)&address, sizeof(address)) || listen(server, 8))
        Report(refreshToken[0], L"Otro programa está usando el puerto 8000, que hace falta para conectar. Ciérralo y vuelve a intentarlo.");
    else
    {
        Buffer url;
        url << "https://accounts.spotify.com/authorize?response_type=code&client_id=" << id << "&redirect_uri=" CALLBACK_ENCODED
            << "&scope=user-read-playback-state%20user-modify-playback-state&code_challenge_method=S256&code_challenge=" << challenge << "&state=" << state;
        ShellExecuteA(nullptr, "open", url.data, nullptr, nullptr, SW_SHOWNORMAL);
        ULONGLONG deadline = GetTickCount64() + 300000;
        for (bool done = false; !done && GetTickCount64() < deadline && !Interrupted();)
        {
            fd_set set;
            FD_ZERO(&set);
            FD_SET(server, &set);
            timeval pause = {0, 300000};
            if (select(0, &set, nullptr, nullptr, &pause) <= 0) continue;
            SOCKET s = accept(server, nullptr, nullptr);
            if (s == INVALID_SOCKET) continue;
            done = Serve(s, id, state, verifier);
            closesocket(s);
        }
    }
    closesocket(server);
    WSACleanup();
}

// ---------- Hilo ----------

bool Pop(Item &item)
{
    AcquireSRWLockExclusive(&lock);
    bool any = queued > 0;
    if (any)
    {
        item = queue[0];
        memmove(queue, queue + 1, --queued * sizeof(Item));
    }
    ReleaseSRWLockExclusive(&lock);
    return any;
}

DWORD WINAPI Run(void *)
{
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    LoadToken();
    ULONGLONG due = 0, last = 0;
    bool active = false, again = false;
    for (;;)
    {
        Item item;
        if (Pop(item))
        {
            if (item.order == CONNECT)
            {
                char id[40];
                WideCharToMultiByte(CP_UTF8, 0, item.client, -1, id, sizeof(id), nullptr, nullptr);
                Login(id);
                due = 0;
            }
            else if (item.order == DISCONNECT) { ForgetToken(); artUrl[0] = 0; blockedUntil = 0; }
            else if (refreshToken[0])
            {
                if (GetTickCount64() >= blockedUntil) Obey(item.order, item.value);
                due = max(blockedUntil, GetTickCount64() + 500); // Spotify tarda un poco en reflejar el cambio
                again = true;
            }
            seen = item.seq;
            continue;
        }
        bool now = watching && refreshToken[0];
        if (now && !active) due = max(blockedUntil, last + 2000);
        active = now;
        ULONGLONG tick = GetTickCount64();
        if (!active || due > tick)
        {
            WaitForSingleObject(wake, active ? DWORD(due - tick) : INFINITE);
            continue;
        }
        last = tick;
        due = Poll();
        if (again) { again = false; due = max(blockedUntil, min(due, GetTickCount64() + 1500)); }
    }
}

// ---------- Lo que usa la ventana ----------

void Start(HWND window, UINT update, UINT link)
{
    if (thread) return;
    target = window;
    msgUpdate = update;
    msgLink = link;
    wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    thread = CreateThread(nullptr, 256 << 10, Run, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
}

bool Send(Order order, LONG seq, const WCHAR *id = L"", int value = 0)
{
    AcquireSRWLockExclusive(&lock);
    bool room = queued < 8;
    if (room)
    {
        Item &item = queue[queued++];
        item.order = order;
        item.seq = seq;
        item.value = value;
        lstrcpynW(item.client, id, 40);
    }
    ReleaseSRWLockExclusive(&lock);
    SetEvent(wake);
    return room;
}

void Watch(bool on)
{
    if (InterlockedExchange(&watching, on) != on && wake) SetEvent(wake);
}

bool HasToken() { return !RegGetValueW(HKEY_CURRENT_USER, SETTINGS_KEY, L"Token", RRF_RT_REG_BINARY, nullptr, nullptr, nullptr); }
}
