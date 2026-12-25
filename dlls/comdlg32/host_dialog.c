/*
 * Host-side native Ubuntu file dialog bridge client for comdlg32.dll.
 */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <winsock2.h>
#include <ws2tcpip.h>

#define COBJMACROS
#include "windef.h"
#include "winbase.h"
#include "winuser.h"
#include "wingdi.h"
#include "winreg.h"
#include "shlwapi.h"
#include "commdlg.h"
#include "cderr.h"
#include "cdlg.h"

#include "wine/debug.h"

WINE_DEFAULT_DEBUG_CHANNEL(commdlg);

/* ---------------- Dynamic byte buffer ---------------- */

struct strbuf
{
    char *data;
    size_t len;
    size_t cap;
    BOOL oom;
};

static void sb_init(struct strbuf *sb)
{
    sb->data = NULL;
    sb->len = 0;
    sb->cap = 0;
    sb->oom = FALSE;
}

static void sb_free(struct strbuf *sb)
{
    free(sb->data);
    sb->data = NULL;
    sb->len = 0;
    sb->cap = 0;
}

static BOOL sb_reserve(struct strbuf *sb, size_t extra)
{
    size_t needed, new_cap;
    char *p;

    if (sb->oom) return FALSE;
    needed = sb->len + extra + 1;
    if (needed <= sb->cap) return TRUE;
    new_cap = sb->cap ? sb->cap * 2 : 512;
    while (new_cap < needed) new_cap *= 2;
    p = realloc(sb->data, new_cap);
    if (!p)
    {
        sb->oom = TRUE;
        return FALSE;
    }
    sb->data = p;
    sb->cap = new_cap;
    return TRUE;
}

static void sb_append_mem(struct strbuf *sb, const char *s, size_t n)
{
    if (!sb_reserve(sb, n)) return;
    memcpy(sb->data + sb->len, s, n);
    sb->len += n;
    sb->data[sb->len] = '\0';
}

static void sb_append_str(struct strbuf *sb, const char *s)
{
    if (s) sb_append_mem(sb, s, strlen(s));
}

static void sb_append_char(struct strbuf *sb, char c)
{
    sb_append_mem(sb, &c, 1);
}

static void sb_append_json_utf8(struct strbuf *sb, const char *s)
{
    const unsigned char *p = (const unsigned char *)(s ? s : "");
    char esc[8];

    sb_append_char(sb, '"');
    while (*p)
    {
        unsigned char c = *p++;
        if (c == '"') sb_append_str(sb, "\\\"");
        else if (c == '\\') sb_append_str(sb, "\\\\");
        else if (c == '\b') sb_append_str(sb, "\\b");
        else if (c == '\f') sb_append_str(sb, "\\f");
        else if (c == '\n') sb_append_str(sb, "\\n");
        else if (c == '\r') sb_append_str(sb, "\\r");
        else if (c == '\t') sb_append_str(sb, "\\t");
        else if (c < 0x20)
        {
            snprintf(esc, sizeof(esc), "\\u%04x", c);
            sb_append_str(sb, esc);
        }
        else sb_append_char(sb, (char)c);
    }
    sb_append_char(sb, '"');
}

static char *wide_to_utf8(const WCHAR *w)
{
    int len;
    char *out;

    if (!w) return NULL;
    len = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    if (len <= 0) return NULL;
    out = malloc(len);
    if (!out) return NULL;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, out, len, NULL, NULL);
    return out;
}

static void sb_append_json_wide(struct strbuf *sb, const WCHAR *w)
{
    char *u = wide_to_utf8(w ? w : L"");
    sb_append_json_utf8(sb, u ? u : "");
    free(u);
}

/* ---------------- Minimal JSON parser ---------------- */

static void json_skip_ws(const char **p)
{
    while (**p == ' ' || **p == '\t' || **p == '\r' || **p == '\n') (*p)++;
}

static int hex_val(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static BOOL json_parse_hex4(const char **p, unsigned int *out)
{
    unsigned int v = 0;
    int i, d;

    for (i = 0; i < 4; i++)
    {
        d = hex_val((*p)[i]);
        if (d < 0) return FALSE;
        v = (v << 4) | (unsigned int)d;
    }
    *p += 4;
    *out = v;
    return TRUE;
}

static void sb_append_codepoint_utf8(struct strbuf *sb, unsigned int cp)
{
    char buf[4];

    if (cp <= 0x7f)
    {
        buf[0] = (char)cp;
        sb_append_mem(sb, buf, 1);
    }
    else if (cp <= 0x7ff)
    {
        buf[0] = (char)(0xc0 | (cp >> 6));
        buf[1] = (char)(0x80 | (cp & 0x3f));
        sb_append_mem(sb, buf, 2);
    }
    else if (cp <= 0xffff)
    {
        buf[0] = (char)(0xe0 | (cp >> 12));
        buf[1] = (char)(0x80 | ((cp >> 6) & 0x3f));
        buf[2] = (char)(0x80 | (cp & 0x3f));
        sb_append_mem(sb, buf, 3);
    }
    else if (cp <= 0x10ffff)
    {
        buf[0] = (char)(0xf0 | (cp >> 18));
        buf[1] = (char)(0x80 | ((cp >> 12) & 0x3f));
        buf[2] = (char)(0x80 | ((cp >> 6) & 0x3f));
        buf[3] = (char)(0x80 | (cp & 0x3f));
        sb_append_mem(sb, buf, 4);
    }
}

static BOOL json_parse_string(const char **p, char **out)
{
    struct strbuf sb;

    json_skip_ws(p);
    if (**p != '"') return FALSE;
    (*p)++;
    sb_init(&sb);

    while (**p)
    {
        char c = *(*p)++;
        if (c == '"')
        {
            if (sb.oom)
            {
                sb_free(&sb);
                return FALSE;
            }
            if (!sb.data)
            {
                *out = calloc(1, 1);
                return *out != NULL;
            }
            *out = sb.data;
            return TRUE;
        }
        if (c == '\\')
        {
            char e = *(*p)++;
            if (!e) break;
            if (e == '"' || e == '\\' || e == '/') sb_append_char(&sb, e);
            else if (e == 'b') sb_append_char(&sb, '\b');
            else if (e == 'f') sb_append_char(&sb, '\f');
            else if (e == 'n') sb_append_char(&sb, '\n');
            else if (e == 'r') sb_append_char(&sb, '\r');
            else if (e == 't') sb_append_char(&sb, '\t');
            else if (e == 'u')
            {
                unsigned int cp = 0, low = 0;
                if (!json_parse_hex4(p, &cp)) break;
                if (cp >= 0xd800 && cp <= 0xdbff && (*p)[0] == '\\' && (*p)[1] == 'u')
                {
                    const char *save = *p;
                    *p += 2;
                    if (json_parse_hex4(p, &low) && low >= 0xdc00 && low <= 0xdfff)
                        cp = 0x10000 + (((cp - 0xd800) << 10) | (low - 0xdc00));
                    else
                        *p = save;
                }
                sb_append_codepoint_utf8(&sb, cp);
            }
            else break;
        }
        else
        {
            sb_append_char(&sb, c);
        }
    }

    sb_free(&sb);
    return FALSE;
}

static BOOL json_skip_value(const char **p);

static BOOL json_skip_array(const char **p)
{
    json_skip_ws(p);
    if (**p != '[') return FALSE;
    (*p)++;
    json_skip_ws(p);
    if (**p == ']')
    {
        (*p)++;
        return TRUE;
    }
    while (**p)
    {
        if (!json_skip_value(p)) return FALSE;
        json_skip_ws(p);
        if (**p == ',') { (*p)++; continue; }
        if (**p == ']') { (*p)++; return TRUE; }
        return FALSE;
    }
    return FALSE;
}

static BOOL json_skip_object(const char **p)
{
    char *key = NULL;

    json_skip_ws(p);
    if (**p != '{') return FALSE;
    (*p)++;
    json_skip_ws(p);
    if (**p == '}')
    {
        (*p)++;
        return TRUE;
    }
    while (**p)
    {
        key = NULL;
        if (!json_parse_string(p, &key)) return FALSE;
        free(key);
        json_skip_ws(p);
        if (**p != ':') return FALSE;
        (*p)++;
        if (!json_skip_value(p)) return FALSE;
        json_skip_ws(p);
        if (**p == ',') { (*p)++; continue; }
        if (**p == '}') { (*p)++; return TRUE; }
        return FALSE;
    }
    return FALSE;
}

static BOOL json_skip_value(const char **p)
{
    char *tmp = NULL;

    json_skip_ws(p);
    if (**p == '"')
    {
        if (!json_parse_string(p, &tmp)) return FALSE;
        free(tmp);
        return TRUE;
    }
    if (**p == '[') return json_skip_array(p);
    if (**p == '{') return json_skip_object(p);
    if (!strncmp(*p, "true", 4)) { *p += 4; return TRUE; }
    if (!strncmp(*p, "false", 5)) { *p += 5; return TRUE; }
    if (!strncmp(*p, "null", 4)) { *p += 4; return TRUE; }
    if (**p == '-' || (**p >= '0' && **p <= '9'))
    {
        if (**p == '-') (*p)++;
        if (!(**p >= '0' && **p <= '9')) return FALSE;
        while (**p >= '0' && **p <= '9') (*p)++;
        if (**p == '.')
        {
            (*p)++;
            while (**p >= '0' && **p <= '9') (*p)++;
        }
        if (**p == 'e' || **p == 'E')
        {
            (*p)++;
            if (**p == '+' || **p == '-') (*p)++;
            while (**p >= '0' && **p <= '9') (*p)++;
        }
        return TRUE;
    }
    return FALSE;
}

static BOOL json_parse_int(const char **p, int *out)
{
    char *end = NULL;
    long v;

    json_skip_ws(p);
    if (!(**p == '-' || (**p >= '0' && **p <= '9'))) return FALSE;
    v = strtol(*p, &end, 10);
    if (end == *p) return FALSE;
    *p = end;
    *out = (int)v;
    return TRUE;
}

/* ---------------- Config lookup ---------------- */

static BOOL get_bridge_config(char *host, size_t host_len, unsigned short *port, char *token, size_t token_len)
{
    char addr[128];
    DWORD n;
    char *colon;
    long pval;

    n = GetEnvironmentVariableA("OFFICE_HOST_UI_ADDR", addr, sizeof(addr));
    if (!n || n >= sizeof(addr)) return FALSE;
    n = GetEnvironmentVariableA("OFFICE_HOST_UI_TOKEN", token, (DWORD)token_len);
    if (!n || n >= token_len) return FALSE;

    colon = strrchr(addr, ':');
    if (!colon || colon == addr) return FALSE;
    *colon = '\0';
    pval = strtol(colon + 1, NULL, 10);
    if (pval <= 0 || pval > 65535) return FALSE;
    if (strlen(addr) >= host_len) return FALSE;
    strcpy(host, addr);
    *port = (unsigned short)pval;
    return TRUE;
}

static enum host_dialog_mode parse_mode_string(const WCHAR *s)
{
    if (!s || !s[0]) return HOST_DLG_MODE_NATIVE;
    if (!wcsicmp(s, L"wine") || !wcsicmp(s, L"classic") || !wcsicmp(s, L"builtin"))
        return HOST_DLG_MODE_WINE;
    if (!wcsicmp(s, L"auto"))
        return HOST_DLG_MODE_AUTO;
    return HOST_DLG_MODE_NATIVE;
}

static BOOL read_reg_mode(const WCHAR *subkey, WCHAR *buf, DWORD buf_chars)
{
    DWORD type = 0, bytes = buf_chars * sizeof(WCHAR);
    LSTATUS st;

    st = RegGetValueW(HKEY_CURRENT_USER, subkey, L"Mode", RRF_RT_REG_SZ, &type, buf, &bytes);
    return st == ERROR_SUCCESS && buf[0] != 0;
}

enum host_dialog_mode host_dialog_get_mode(void)
{
    char host[64], token[256];
    unsigned short port;
    WCHAR buf[64], exe_path[MAX_PATH], app_key[MAX_PATH + 64];
    const WCHAR *exe_name;
    DWORD n;

    if (!get_bridge_config(host, sizeof(host), &port, token, sizeof(token)))
        return HOST_DLG_MODE_WINE;

    n = GetEnvironmentVariableW(L"OFFICE_FILE_DIALOG_MODE", buf, ARRAY_SIZE(buf));
    if (n > 0 && n < ARRAY_SIZE(buf))
        return parse_mode_string(buf);

    n = GetModuleFileNameW(NULL, exe_path, ARRAY_SIZE(exe_path));
    if (n > 0 && n < ARRAY_SIZE(exe_path))
    {
        exe_name = PathFindFileNameW(exe_path);
        if (exe_name && exe_name[0])
        {
            swprintf(app_key, ARRAY_SIZE(app_key), L"Software\\Wine\\AppDefaults\\%s\\FileDialog", exe_name);
            if (read_reg_mode(app_key, buf, ARRAY_SIZE(buf)))
                return parse_mode_string(buf);
        }
    }

    if (read_reg_mode(L"Software\\Wine\\FileDialog", buf, ARRAY_SIZE(buf)))
        return parse_mode_string(buf);

    return HOST_DLG_MODE_NATIVE;
}

/* ---------------- Modal worker-thread RPC ---------------- */

struct rpc_task
{
    char host[64];
    unsigned short port;
    char *req;
    size_t req_len;
    char *resp;
    BOOL ok;
};

static DWORD WINAPI rpc_worker_proc(LPVOID arg)
{
    struct rpc_task *task = arg;
    WSADATA wsa;
    SOCKET s = INVALID_SOCKET;
    struct sockaddr_in sin;
    size_t sent = 0;
    struct strbuf sb;
    char chunk[1024];

    sb_init(&sb);
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        return 1;

    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET)
    {
        WSACleanup();
        return 1;
    }

    memset(&sin, 0, sizeof(sin));
    sin.sin_family = AF_INET;
    sin.sin_port = htons(task->port);
    sin.sin_addr.s_addr = inet_addr(task->host);
    if (sin.sin_addr.s_addr == INADDR_NONE)
        sin.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (connect(s, (struct sockaddr *)&sin, sizeof(sin)) != 0)
    {
        TRACE("host-ui-bridge connect failed (%d)\n", WSAGetLastError());
        closesocket(s);
        WSACleanup();
        return 1;
    }

    while (sent < task->req_len)
    {
        int n = send(s, task->req + sent, (int)(task->req_len - sent), 0);
        if (n <= 0)
        {
            closesocket(s);
            WSACleanup();
            return 1;
        }
        sent += (size_t)n;
    }
    shutdown(s, SD_SEND);

    for (;;)
    {
        int n = recv(s, chunk, sizeof(chunk), 0);
        if (n <= 0) break;
        sb_append_mem(&sb, chunk, (size_t)n);
        if (sb.oom || memchr(chunk, '\n', (size_t)n)) break;
    }

    closesocket(s);
    WSACleanup();

    if (!sb.oom && sb.data && sb.len > 0)
    {
        task->resp = sb.data;
        task->ok = TRUE;
    }
    else
    {
        sb_free(&sb);
    }
    return task->ok ? 0 : 1;
}

static char *send_modal_rpc(HWND owner, char *req, size_t req_len, const char *host, unsigned short port)
{
    struct rpc_task task;
    HANDLE thread;
    HWND prev_focus = NULL;
    BOOL disabled_owner = FALSE;
    BOOL saw_quit = FALSE;
    WPARAM quit_wparam = 0;

    memset(&task, 0, sizeof(task));
    strcpy(task.host, host);
    task.port = port;
    task.req = req;
    task.req_len = req_len;

    if (owner && IsWindow(owner) && IsWindowEnabled(owner))
    {
        prev_focus = GetFocus();
        EnableWindow(owner, FALSE);
        disabled_owner = TRUE;
    }

    thread = CreateThread(NULL, 0, rpc_worker_proc, &task, 0, NULL);
    if (!thread)
    {
        if (disabled_owner) EnableWindow(owner, TRUE);
        return NULL;
    }

    for (;;)
    {
        DWORD wait = MsgWaitForMultipleObjects(1, &thread, FALSE, INFINITE, QS_ALLINPUT);
        if (wait == WAIT_OBJECT_0)
            break;
        if (wait == WAIT_OBJECT_0 + 1)
        {
            MSG msg;
            while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
            {
                if (msg.message == WM_QUIT)
                {
                    saw_quit = TRUE;
                    quit_wparam = msg.wParam;
                }
                else
                {
                    TranslateMessage(&msg);
                    DispatchMessageW(&msg);
                }
            }
        }
        else
        {
            break;
        }
    }

    CloseHandle(thread);

    if (disabled_owner && IsWindow(owner))
    {
        EnableWindow(owner, TRUE);
        SetForegroundWindow(owner);
        SetActiveWindow(owner);
        if (prev_focus && IsWindow(prev_focus) && (prev_focus == owner || IsChild(owner, prev_focus)))
            SetFocus(prev_focus);
    }
    if (saw_quit)
        PostQuitMessage((int)quit_wparam);

    return task.ok ? task.resp : NULL;
}

static void format_parent_window(HWND owner, char *out, size_t out_len)
{
    HWND root;
    ATOM wayland_atom;
    ULONG_PTR xid;

    out[0] = '\0';
    if (!owner) return;
    root = GetAncestor(owner, GA_ROOT);
    if (!root) root = owner;
    wayland_atom = (ATOM)(ULONG_PTR)GetPropW(root, L"__wine_wayland_exported_handle");
    if (wayland_atom && GlobalGetAtomNameA(wayland_atom, out, (int)out_len))
        return;
    xid = (ULONG_PTR)GetPropW(root, L"__wine_x11_whole_window");
    if (xid)
        snprintf(out, out_len, "x11:%lx", (unsigned long)xid);
}

void host_dialog_free_result(struct host_dialog_result *res)
{
    UINT i;

    if (!res) return;
    if (res->paths)
    {
        for (i = 0; i < res->path_count; i++)
            free(res->paths[i]);
        free(res->paths);
        res->paths = NULL;
    }
    res->path_count = 0;
    res->filter_index = -1;
}

static BOOL parse_response_json(const char *json, struct host_dialog_result *res)
{
    const char *p = json;
    char *status = NULL;

    res->status = HOST_DLG_FALLBACK;
    res->paths = NULL;
    res->path_count = 0;
    res->filter_index = -1;

    json_skip_ws(&p);
    if (*p != '{') return FALSE;
    p++;

    for (;;)
    {
        char *key = NULL;
        json_skip_ws(&p);
        if (*p == '}') { p++; break; }
        if (!json_parse_string(&p, &key)) goto fail;
        json_skip_ws(&p);
        if (*p != ':') { free(key); goto fail; }
        p++;
        json_skip_ws(&p);

        if (!strcmp(key, "status"))
        {
            free(status);
            status = NULL;
            if (!json_parse_string(&p, &status)) { free(key); goto fail; }
        }
        else if (!strcmp(key, "filter_index"))
        {
            int idx = -1;
            if (!json_parse_int(&p, &idx)) { free(key); goto fail; }
            res->filter_index = idx;
        }
        else if (!strcmp(key, "paths"))
        {
            if (*p != '[') { free(key); goto fail; }
            p++;
            json_skip_ws(&p);
            if (*p == ']') p++;
            else
            {
                for (;;)
                {
                    char *u8 = NULL;
                    WCHAR *dos = NULL;
                    WCHAR **arr;
                    if (!json_parse_string(&p, &u8)) { free(key); goto fail; }
                    dos = wine_get_dos_file_name(u8);
                    free(u8);
                    if (dos)
                    {
                        WCHAR *copy = malloc((lstrlenW(dos) + 1) * sizeof(WCHAR));
                        if (copy)
                        {
                            lstrcpyW(copy, dos);
                            arr = realloc(res->paths, (res->path_count + 1) * sizeof(WCHAR *));
                            if (arr)
                            {
                                res->paths = arr;
                                res->paths[res->path_count++] = copy;
                            }
                            else free(copy);
                        }
                        HeapFree(GetProcessHeap(), 0, dos);
                    }
                    json_skip_ws(&p);
                    if (*p == ',') { p++; continue; }
                    if (*p == ']') { p++; break; }
                    free(key);
                    goto fail;
                }
            }
        }
        else
        {
            if (!json_skip_value(&p)) { free(key); goto fail; }
        }
        free(key);
        json_skip_ws(&p);
        if (*p == ',') { p++; continue; }
        if (*p == '}') { p++; break; }
        goto fail;
    }

    if (status && !strcmp(status, "ok") && res->path_count > 0)
        res->status = HOST_DLG_OK;
    else if (status && !strcmp(status, "advanced") && res->path_count == 1)
        res->status = HOST_DLG_ADVANCED;
    else if (status && !strcmp(status, "cancel"))
        res->status = HOST_DLG_CANCEL;
    else
        res->status = HOST_DLG_FALLBACK;

    free(status);
    if (res->status != HOST_DLG_OK && res->status != HOST_DLG_ADVANCED)
        host_dialog_free_result(res);
    return TRUE;

fail:
    free(status);
    host_dialog_free_result(res);
    return FALSE;
}

enum host_dialog_status host_dialog_show(const struct host_dialog_params *params,
                                         struct host_dialog_result *res)
{
    char host[64], token[256], parent_win[256];
    unsigned short port;
    struct strbuf sb;
    char *unix_folder = NULL, *resp = NULL;
    UINT i;

    memset(res, 0, sizeof(*res));
    res->status = HOST_DLG_FALLBACK;
    res->filter_index = -1;

    if (!get_bridge_config(host, sizeof(host), &port, token, sizeof(token)))
        return HOST_DLG_FALLBACK;

    format_parent_window(params->owner, parent_win, sizeof(parent_win));

    if (params->initial_folder && params->initial_folder[0])
        unix_folder = wine_get_unix_file_name(params->initial_folder);

    sb_init(&sb);
    sb_append_str(&sb, "{\"token\":");
    sb_append_json_utf8(&sb, token);
    sb_append_str(&sb, ",\"op\":\"file_dialog\",\"mode\":");
    sb_append_json_utf8(&sb, params->mode ? params->mode : "open");
    sb_append_str(&sb, ",\"title\":");
    sb_append_json_wide(&sb, params->title);
    sb_append_str(&sb, ",\"accept_label\":");
    sb_append_json_wide(&sb, params->accept_label);
    sb_append_str(&sb, ",\"parent_window\":");
    sb_append_json_utf8(&sb, parent_win);
    sb_append_str(&sb, params->multiple ? ",\"multiple\":true" : ",\"multiple\":false");
    sb_append_str(&sb, ",\"current_folder\":");
    sb_append_json_utf8(&sb, unix_folder ? unix_folder : "");
    sb_append_str(&sb, ",\"current_name\":");
    sb_append_json_wide(&sb, params->current_name);
    sb_append_str(&sb, params->has_custom_controls ? ",\"has_custom_controls\":true" : ",\"has_custom_controls\":false");
    sb_append_str(&sb, params->allow_fallback_switch ? ",\"allow_fallback_switch\":true" : ",\"allow_fallback_switch\":false");
    {
        char fbuf[32];
        snprintf(fbuf, sizeof(fbuf), ",\"current_filter_index\":%d", params->current_filter_index);
        sb_append_str(&sb, fbuf);
    }
    sb_append_str(&sb, ",\"filters\":[");
    for (i = 0; i < params->filter_count; i++)
    {
        if (i) sb_append_char(&sb, ',');
        sb_append_str(&sb, "{\"name\":");
        sb_append_json_wide(&sb, params->filters[i].pszName);
        sb_append_str(&sb, ",\"patterns\":[");
        sb_append_json_wide(&sb, params->filters[i].pszSpec);
        sb_append_str(&sb, "]}");
    }
    sb_append_str(&sb, "]}\n");

    if (unix_folder)
        HeapFree(GetProcessHeap(), 0, unix_folder);

    if (sb.oom || !sb.data)
    {
        sb_free(&sb);
        return HOST_DLG_FALLBACK;
    }

    resp = send_modal_rpc(params->owner, sb.data, sb.len, host, port);
    sb_free(&sb);
    if (!resp)
        return HOST_DLG_FALLBACK;

    TRACE("host-ui-bridge response: %s\n", resp);
    parse_response_json(resp, res);
    free(resp);
    return res->status;
}
