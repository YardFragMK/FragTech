#include "f_types.h"
#include "r_public.h"
#include "gm_public.h"
#include <windows.h>

typedef struct {
    HWND hwnd;
    HWND edit;
} log_win_t;

//=========================================================
// logger functions
//=========================================================
static LRESULT CALLBACK log_win_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    log_win_t* lw = (log_win_t*)GetWindowLongPtrA(hwnd, GWLP_USERDATA);

    if (msg == WM_NCCREATE) {
        CREATESTRUCTA* cs = (CREATESTRUCTA*)lparam;
        lw = (log_win_t*)cs->lpCreateParams;
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)lw);
        if (lw) {
            lw->hwnd = hwnd;
        }
    }

    if (msg == WM_SIZE && lw && lw->edit) {
        int w = (int)LOWORD(lparam);
        int h = (int)HIWORD(lparam);
        MoveWindow(lw->edit, 0, 0, w, h, TRUE);
        return 0;
    }

    if (msg == WM_CLOSE) {
        // kapatilirsa pencereyi gizle
        ShowWindow(hwnd, SW_HIDE);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

bool log_win_open(log_win_t* lw, const char* title, int w, int h) {
    if (!lw || w <= 0 || h <= 0) {
        return false;
    }

    HINSTANCE hinst = GetModuleHandleA(NULL);

    WNDCLASSA wc = { 0 };
    wc.lpfnWndProc = log_win_proc;
    wc.hInstance = hinst;
    wc.lpszClassName = "MotorLogWinClass";
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    RegisterClassA(&wc);

    lw->hwnd = CreateWindowExA(
        0,
        "MotorLogWinClass",
        title,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        w,
        h,
        NULL,
        NULL,
        hinst,
        lw
    );

    if (!lw->hwnd) {
        return false;
    }

    lw->edit = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "EDIT",
        "",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        0,
        0,
        w,
        h,
        lw->hwnd,
        NULL,
        hinst,
        NULL
    );

    ShowWindow(lw->hwnd, SW_SHOW);
    UpdateWindow(lw->hwnd);
    return lw->edit != NULL;
}

void log_win_append(log_win_t* lw, const char* text) {
    if (!lw || !lw->edit || !text) {
        return;
    }

    // metin sonuna imleci tasi ve yeni satiri ekle
    int len = GetWindowTextLengthA(lw->edit);
    SendMessageA(lw->edit, EM_SETSEL, (WPARAM)len, (LPARAM)len);
    SendMessageA(lw->edit, EM_REPLACESEL, FALSE, (LPARAM)text);
    SendMessageA(lw->edit, EM_REPLACESEL, FALSE, (LPARAM)"\r\n");
}

void log_win_close(log_win_t* lw) {
    if (!lw) {
        return;
    }
    if (lw->hwnd) {
        DestroyWindow(lw->hwnd);
        lw->hwnd = NULL;
        lw->edit = NULL;
    }
}

static log_win_t g_log_win = { 0 };

static void con_log(const char* text) {
    log_win_append(&g_log_win, text);
}



//=========================================================
// renderer
//=========================================================
typedef struct {
    void* hwnd;
    int   window_width;
    int   window_height;
    bool  should_close;
} win_state_t;

typedef struct {
    void* module;
    ref_export_t api;
    bool         loaded;
} ref_loader_t;

bool sys_load_renderer(ref_loader_t* rl, const char* dllname, ref_import_t imp) {
    if (!rl || !dllname) {
        return false;
    }

    rl->loaded = false;
    rl->module = (void*)LoadLibraryA(dllname);
    if (!rl->module) {
        if (imp.log_msg) {
            imp.log_msg("HATA: render.dll yuklenemedi");
        }
        return false;
    }

    get_ref_api_fn get_api = (get_ref_api_fn)GetProcAddress((HMODULE)rl->module, "GetRefAPI");
    if (!get_api) {
        if (imp.log_msg) {
            imp.log_msg("HATA: GetRefAPI bulunamadi");
        }
        FreeLibrary((HMODULE)rl->module);
        rl->module = NULL;
        return false;
    }

    rl->api = get_api(imp);

    // surum ve zorunlu fonksiyon kontrolu
    if (rl->api.api_version != REF_API_VERSION || !rl->api.r_init || !rl->api.r_frame) {
        if (imp.log_msg) {
            imp.log_msg("HATA: render.dll API surumu ve fonksiyonlari gecersiz");
        }
        FreeLibrary((HMODULE)rl->module);
        rl->module = NULL;
        return false;
    }

    rl->loaded = true;
    return true;
}

void sys_unload_renderer(ref_loader_t* rl) {
    if (!rl) {
        return;
    }

    if (rl->loaded && rl->api.r_shutdown) {
        rl->api.r_shutdown();
    }

    if (rl->module) {
        FreeLibrary((HMODULE)rl->module);
        rl->module = NULL;
    }

    rl->loaded = false;
}

//=========================================================
// ftgamex64
//=========================================================
typedef struct {
    void* module;
    gm_export_t api;
    bool loaded;
} gm_loader_t;

bool sys_load_gamedll(gm_loader_t* gml, const char* dllname, gm_import_t imp) {
    if (!gml || !dllname) {
        return false;
    }

    gml->loaded = false;
    gml->module = (void*)LoadLibraryA(dllname);
    if (!gml->module) {
        if (imp.log_msg) {
            imp.log_msg("HATA: ftgamex64.dll yuklenemedi");
        }
        return false;
    }

    get_game_api_fn get_api = (get_game_api_fn)GetProcAddress((HMODULE)gml->module, "GetGameAPI");
    if (!get_api) {
        if (imp.log_msg) {
            imp.log_msg("HATA: GetGameAPI bulunamadi");
        }
        FreeLibrary((HMODULE)gml->module);
        gml->module = NULL;
        return false;
    }

    gml->api = get_api(imp);

    // surum ve zorunlu fonksiyon kontrolu
    if (gml->api.api_version != GM_API_VERSION || !gml->api.gm_init || !gml->api.gm_shutdown) {
        if (imp.log_msg) {
            imp.log_msg("HATA: ftgamex64.dll API surumu ve fonksiyonlari gecersiz");
        }
        FreeLibrary((HMODULE)gml->module);
        gml->module = NULL;
        return false;
    }
    
    gml->loaded = true;
    return true;
}

void sys_unload_game(gm_loader_t* gml) {
    if (!gml) {
        return;
    }

    if (gml->loaded && gml->api.gm_shutdown) {
        gml->api.gm_shutdown();
    }

    if (gml->module) {
        FreeLibrary((HMODULE)gml->module);
        gml->module = NULL;
    }

    gml->loaded = false;
}


//=========================================================
// window
//=========================================================

LRESULT CALLBACK win_wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    win_state_t* win = (win_state_t*)GetWindowLongPtrA(hwnd, GWLP_USERDATA);

    if (msg == WM_NCCREATE) {
        CREATESTRUCTA* cs = (CREATESTRUCTA*)lparam;
        win = (win_state_t*)cs->lpCreateParams;
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)win);
        if (win) {
            win->hwnd = (void*)hwnd;
        }
    }

    if (win) {
        switch (msg) {
        case WM_CLOSE:
            win->should_close = true;
            return 0;

        case WM_DESTROY:
            win->should_close = true;
            PostQuitMessage(0);
            return 0;

        case WM_SIZE:
            win->window_width = (int)LOWORD(lparam);
            win->window_height = (int)HIWORD(lparam);
            return 0;
        }
    }

    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

bool win_open(win_state_t* win, const char* class_name, const char* title, int w, int h) {
    if (!win || w <= 0 || h <= 0) {
        return false;
    }

    HINSTANCE hinst = GetModuleHandleA(NULL);

    WNDCLASSA wc = { 0 };
    wc.lpfnWndProc = win_wnd_proc;
    wc.hInstance = hinst;
    wc.lpszClassName = class_name;
    wc.style = CS_OWNDC;
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);

    if (!RegisterClassA(&wc)) {
        return false;
    }

    RECT rect = { 0, 0, w, h };
    DWORD style = WS_OVERLAPPEDWINDOW;
    AdjustWindowRect(&rect, style, FALSE);

    int outer_w = rect.right - rect.left;
    int outer_h = rect.bottom - rect.top;

    HWND hwnd = CreateWindowExA(
        0,
        class_name,
        title,
        style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        outer_w,
        outer_h,
        NULL,
        NULL,
        hinst,
        win
    );

    if (!hwnd) {
        return false;
    }

    win->hwnd = (void*)hwnd;
    win->window_width = w;
    win->window_height = h;
    win->should_close = false;

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    return true;
}

void win_pump(win_state_t* win) {
    if (!win) {
        return;
    }

    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            win->should_close = true;
            break;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
}

void win_close(win_state_t* win) {
    if (!win) {
        return;
    }
    if (win->hwnd) {
        DestroyWindow((HWND)win->hwnd);
        win->hwnd = NULL;
    }
    win->should_close = true;
}



//=========================================================
// motor main function
//=========================================================
int WinMain(void) {
    log_win_open(&g_log_win, "FragTech Konsol", 520, 300);

    win_state_t win = { 0 };
    if (!win_open(&win, "MotorWinClass", "FragTech", 900, 450)) {
        con_log("HATA: Ana pencere acilamadi");
        log_win_close(&g_log_win);
        return 1;
    }

    //renderdll import
    ref_import_t rimp = { 0 };
    rimp.log_msg = con_log;

    ref_loader_t ref = { 0 };
    if (!sys_load_renderer(&ref, "render.dll", rimp)) {
        MessageBoxA(NULL, "render.dll yuklenemedi veya API surumu hatali!", "Hata", MB_ICONERROR);
        win_close(&win);
        log_win_close(&g_log_win);
        return 1;
    }

    if (!ref.api.r_init(win.hwnd, win.window_width, win.window_height)) {
        MessageBoxA(NULL, "r_init basarisiz oldu!", "Renderer Hatasi", MB_ICONERROR);
        con_log("HATA: Renderer baslatilamadi");
        sys_unload_renderer(&ref);
        win_close(&win);
        log_win_close(&g_log_win);
        return 1;
    }

    //gamedll import
    gm_import_t gmimp = { 0 };
    gmimp.log_msg = con_log;

    gm_loader_t gm = { 0 };
    if (!sys_load_gamedll(&gm, "ftgamex64.dll", gmimp)) {
        MessageBoxA(NULL, "ftgamex64.dll yuklenemedi veya API surumu hatali!", "Hata", MB_ICONERROR);
        win_close(&win);
        log_win_close(&g_log_win);
        sys_unload_renderer(&ref);
        return 1;
    }

    con_log("FT: her sey yolunda dostum!");

    int last_w = win.window_width;
    int last_h = win.window_height;

    while (!win.should_close) {
        win_pump(&win);
        if (win.should_close) {
            break;
        }

        if (win.window_width != last_w || win.window_height != last_h) {
            last_w = win.window_width;
            last_h = win.window_height;
            if (ref.api.r_resize) {
                ref.api.r_resize(last_w, last_h);
            }
        }

        ref.api.r_frame(0.10f, 0.12f, 0.16f);
    }

    sys_unload_renderer(&ref);
    sys_unload_game(&gm);
    win_close(&win);
    log_win_close(&g_log_win);
    return 0;
}