// Actualizaciones: pregunta a GitHub si hay una versión publicada más nueva y, solo si el usuario lo pide,
// la descarga y sustituye el .exe. Cada tarea va en un hilo que dura lo que tarda en hacerse.
#pragma once
#include "SpotifyWeb.h"

namespace update
{
const WCHAR HOST[] = L"api.github.com", LATEST[] = L"/repos/agomesc1503/SpotifyBar/releases/latest";
const WCHAR PAGE[] = L"https://github.com/agomesc1503/SpotifyBar/releases/latest";
const char FILES[] = "https://github.com/agomesc1503/SpotifyBar/releases/download/"; // solo se descarga de aquí
const char FILE_NAME[] = "SpotifyBar.exe";

enum Result { UP_TO_DATE, AVAILABLE, UNREACHABLE, INSTALLED, FAILED };
struct Release { UINT64 version; char url[300], sha256[65]; };

HWND target;
UINT message;
bool automatic = true; // buscar al arrancar y una vez al día
bool busy, asked;      // asked: lo ha pedido el usuario, así que hay que contestarle
Release found;         // version 0: nada nuevo
ULONGLONG nextCheck;

// ---------- Versiones ----------

// La que lleva dentro un .exe, como cuatro números de 16 bits.
UINT64 VersionOf(HMODULE module)
{
    HRSRC r = FindResourceW(module, MAKEINTRESOURCEW(1), RT_VERSION);
    HGLOBAL loaded = r ? LoadResource(module, r) : nullptr;
    auto data = loaded ? (const BYTE *)LockResource(loaded) : nullptr;
    if (!data || SizeofResource(module, r) < 40 + sizeof(VS_FIXEDFILEINFO)) return 0;
    auto info = (const VS_FIXEDFILEINFO *)(data + 40); // detrás de la cabecera y del texto VS_VERSION_INFO
    return info->dwSignature == 0xFEEF04BD ? UINT64(info->dwFileVersionMS) << 32 | info->dwFileVersionLS : 0;
}

UINT64 Current() { return VersionOf(GetModuleHandleW(nullptr)); }

// De una etiqueta como V1.3.0 o v1.3. Cero si no lo es.
UINT64 Parse(const char *p)
{
    UINT64 version = 0;
    if (*p == 'v' || *p == 'V') p++;
    for (int i = 0; i < 4; i++)
    {
        int part = 0;
        if (i < 3 && !isdigit((unsigned char)*p) && (!i || *p)) return 0;
        while (isdigit((unsigned char)*p) && part < 65536) part = part * 10 + *p++ - '0';
        if (part > 65535) return 0;
        version = version << 16 | part;
        if (*p == '.') p++;
    }
    return *p ? 0 : version;
}

void Name(UINT64 v, WCHAR (&out)[32]) { wsprintfW(out, L"%d.%d.%d", int(v >> 48), int(v >> 32 & 0xFFFF), int(v >> 16 & 0xFFFF)); }

// ---------- Archivos ----------

void Beside(WCHAR (&path)[MAX_PATH + 16], const WCHAR *suffix)
{
    path[GetModuleFileNameW(nullptr, path, MAX_PATH)] = 0;
    lstrcatW(path, suffix);
}
const WCHAR NEW[] = L".nuevo", OLD[] = L".anterior"; // junto al .exe: así cambiarlo es solo renombrar

void Clean()
{
    WCHAR path[MAX_PATH + 16];
    Beside(path, NEW);
    DeleteFileW(path);
    Beside(path, OLD);
    DeleteFileW(path);
}

bool Write(const WCHAR *path, const web::Buffer &data)
{
    DWORD n = 0;
    HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    bool ok = WriteFile(f, data.data, DWORD(data.size), &n, nullptr) && n == data.size && FlushFileBuffers(f);
    CloseHandle(f);
    return ok;
}

// Un .exe abierto no se puede sobrescribir, pero sí renombrar.
bool Swap(const WCHAR *fresh)
{
    WCHAR exe[MAX_PATH + 16], old[MAX_PATH + 16];
    Beside(exe, L"");
    Beside(old, OLD);
    if (!MoveFileExW(exe, old, MOVEFILE_REPLACE_EXISTING)) return false;
    if (MoveFileExW(fresh, exe, 0)) return true;
    MoveFileExW(old, exe, 0);
    return false;
}

void Undo()
{
    WCHAR exe[MAX_PATH + 16], old[MAX_PATH + 16];
    Beside(exe, L"");
    Beside(old, OLD);
    MoveFileExW(old, exe, MOVEFILE_REPLACE_EXISTING);
}

// ---------- Tareas ----------

Result Check(Release &r)
{
    web::Buffer reply;
    char text[300];
    int status = web::Request(HOST, L"GET", LATEST, L"Accept: application/vnd.github+json", nullptr, reply);
    if (status == 404) return UP_TO_DATE; // aún no hay ninguna publicada
    if (status != 200) return UNREACHABLE;
    web::Ascii(web::Get(reply.Text(), "tag_name"), text, sizeof(text));
    r.version = Parse(text);
    if (r.version <= Current()) return UP_TO_DATE;
    const char *assets = web::Get(reply.Text(), "assets");
    for (int i = 0; const char *a = web::At(assets, i); i++)
    {
        web::Ascii(web::Get(a, "name"), text, sizeof(text));
        if (strcmp(text, FILE_NAME)) continue;
        web::Ascii(web::Get(a, "browser_download_url"), r.url, sizeof(r.url));
        web::Ascii(web::Get(a, "digest"), text, sizeof(text));
        if (strncmp(r.url, FILES, sizeof(FILES) - 1) || strncmp(text, "sha256:", 7) || strlen(text) != 7 + 64) break;
        strcpy(r.sha256, text + 7);
        return AVAILABLE;
    }
    return UP_TO_DATE; // publicada sin el .exe: no hay nada que instalar
}

bool SameHash(const web::Buffer &file, const char *expected)
{
    BYTE hash[32];
    char hex[65];
    if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, (PUCHAR)file.data, ULONG(file.size), hash, sizeof(hash))) return false;
    for (int i = 0; i < 32; i++) sprintf(hex + i * 2, "%02x", hash[i]);
    return !_stricmp(hex, expected);
}

Result Install(const Release &r)
{
    WCHAR url[300], host[128] = L"", path[300] = L"", fresh[MAX_PATH + 16];
    MultiByteToWideChar(CP_UTF8, 0, r.url, -1, url, 300);
    URL_COMPONENTS parts = {sizeof(parts)};
    parts.lpszHostName = host;
    parts.dwHostNameLength = 128;
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = 300;
    web::Buffer file;
    if (!WinHttpCrackUrl(url, 0, 0, &parts) || web::Request(host, L"GET", path, nullptr, nullptr, file) != 200) return FAILED;
    if (!file.size || !SameHash(file, r.sha256)) return FAILED;
    Beside(fresh, NEW);
    bool ok = Write(fresh, file);
    if (ok)
    {
        // Que sea de verdad la versión anunciada; si no, volvería a ofrecerse una y otra vez.
        HMODULE module = LoadLibraryExW(fresh, nullptr, LOAD_LIBRARY_AS_DATAFILE);
        ok = module && VersionOf(module) == r.version;
        if (module) FreeLibrary(module);
    }
    if (ok && Swap(fresh)) return INSTALLED;
    DeleteFileW(fresh);
    return FAILED;
}

DWORD WINAPI CheckThread(void *)
{
    auto r = (Release *)calloc(1, sizeof(Release));
    Result result = r ? Check(*r) : UNREACHABLE;
    if (!PostMessageW(target, message, result, (LPARAM)r)) free(r);
    return 0;
}

DWORD WINAPI InstallThread(void *)
{
    PostMessageW(target, message, Install(found), 0); // found no cambia mientras busy
    return 0;
}

// ---------- Lo que usa la ventana ----------

void Launch(LPTHREAD_START_ROUTINE task)
{
    if (busy) return;
    HANDLE thread = CreateThread(nullptr, 256 << 10, task, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
    if (!thread) return;
    busy = true;
    CloseHandle(thread);
}

void Start(HWND window, UINT msg)
{
    target = window;
    message = msg;
    nextCheck = GetTickCount64() + 60000; // sin estorbar al arranque de Windows
}

void Tick()
{
    if (busy || GetTickCount64() < nextCheck) return;
    nextCheck = GetTickCount64() + 24 * 3600000ull;
    Clean(); // lo que quedara de la última actualización
    if (automatic) Launch(CheckThread);
}
}
