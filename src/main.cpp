#include "windows.h"
#include "resource.h"

static constexpr const wchar_t* kWndClassName = L"MousetrapHiddenWnd";
static constexpr UINT kHotkeyId = 1;
static constexpr UINT kTrayIconId = 1;
static constexpr UINT WM_TRAYICON = WM_APP + 1;

static NOTIFYICONDATAW g_nid{};
static bool g_trayAdded = false;

static bool AddTrayIcon(HWND hWnd, HINSTANCE hInstance)
{
    g_nid = {};
    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = hWnd;
    g_nid.uID = kTrayIconId;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;
    g_nid.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON));
    wcscpy_s(g_nid.szTip, L"Mousetrap \x2014 Ctrl+Alt+C");
    g_trayAdded = Shell_NotifyIconW(NIM_ADD, &g_nid) != FALSE;
    return g_trayAdded;
}

static void RemoveTrayIcon()
{
    if (g_trayAdded)
    {
        Shell_NotifyIconW(NIM_DELETE, &g_nid);
        g_trayAdded = false;
    }
}

static void ShowTrayMenu(HWND hWnd)
{
    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return;

    AppendMenuW(hMenu, MF_STRING, ID_MENU_EXIT, L"Exit");

    POINT pt{};
    GetCursorPos(&pt);

    SetForegroundWindow(hWnd);
    const UINT cmd = TrackPopupMenu(hMenu,
        TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_RETURNCMD,
        pt.x, pt.y, 0, hWnd, nullptr);
    PostMessageW(hWnd, WM_NULL, 0, 0);
    DestroyMenu(hMenu);

    if (cmd == ID_MENU_EXIT)
        DestroyWindow(hWnd);
}

static void CenterCursor()
{
    const int cx = GetSystemMetrics(SM_CXSCREEN);
    const int cy = GetSystemMetrics(SM_CYSCREEN);
    SetCursorPos(cx / 2, cy / 2);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_HOTKEY:
        if (wParam == kHotkeyId)
        {
            CenterCursor();
        }
        return 0;
    case WM_TRAYICON:
        if (lParam == WM_RBUTTONUP)
            ShowTrayMenu(hWnd);
        return 0;
    case WM_DESTROY:
        RemoveTrayIcon();
        UnregisterHotKey(hWnd, kHotkeyId);
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
    // fix desktop scale
    if (!SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))
        SetProcessDPIAware();

    // rigister window class
    WNDCLASSEXW wc{};
    wc.hInstance = hInstance;
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.lpszClassName = kWndClassName;

    if (!RegisterClassExW(&wc))
        return 1;

    // create window
    HWND hWnd = CreateWindowExW(
        0,
        kWndClassName,
        L"Mousertrap",
        WS_OVERLAPPED,
        0, 0, 0, 0,
        nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
        return 2;    

    // register hotkey
    if (!RegisterHotKey(hWnd, kHotkeyId,
                        MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'C'))
    {
        const DWORD err = GetLastError();
        DestroyWindow(hWnd);
        return (err == ERROR_HOTKEY_ALREADY_REGISTERED) ? 10 : 11;        
    }

    // add icon to tray
    if (!AddTrayIcon(hWnd, hInstance))
    {
        DestroyWindow(hWnd);
        return 12;
    }

    // messages cycle
    MSG msg{};
    BOOL bRet;
    while ((bRet =GetMessageW(&msg, nullptr, 0, 0)) != 0)
    {
        if (bRet == -1)
            return 3;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return static_cast<int>(msg.wParam);
}