#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <wchar.h>
#include "opendrop/platform_notifications.h"

static HWND g_notification_window;
static HINSTANCE g_instance;

static const wchar_t *event_title(od_notification_type_t type)
{
    switch (type) {
    case OD_NOTIFY_DEVICE_NEARBY: return L"OpenDrop: Device nearby";
    case OD_NOTIFY_INCOMING_REQUEST: return L"OpenDrop: Incoming share";
    case OD_NOTIFY_TRANSFER_COMPLETED: return L"OpenDrop: Transfer complete";
    case OD_NOTIFY_TRANSFER_FAILED: return L"OpenDrop: Transfer failed";
    case OD_NOTIFY_TRANSFER_CANCELLED: return L"OpenDrop: Transfer cancelled";
    case OD_NOTIFY_DEVICE_DISCONNECTED: return L"OpenDrop: Device disconnected";
    default: return L"OpenDrop";
    }
}

static void to_wide(const char *source, wchar_t *target, size_t capacity)
{
    if (capacity == 0u) return;
    target[0] = L'\0';
    if (source == NULL || source[0] == '\0') return;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, source, -1,
                            target, (int)capacity) == 0)
        target[0] = L'\0';
}

static int ensure_window(void)
{
    WNDCLASSW wc;
    if (g_notification_window != NULL) return 0;
    g_instance = GetModuleHandleW(NULL);
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"OpenDropNotificationWindow";
    if (RegisterClassW(&wc) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return -1;
    g_notification_window = CreateWindowExW(0, wc.lpszClassName, L"OpenDrop",
        0, 0, 0, 0, 0, HWND_MESSAGE, NULL, g_instance, NULL);
    return g_notification_window != NULL ? 0 : -1;
}

int od_platform_notification_show(const od_notification_event_t *event)
{
    NOTIFYICONDATAW data;
    wchar_t body[256];
    const char *text;

    if (event == NULL || event->type < OD_NOTIFY_DEVICE_NEARBY ||
        event->type > OD_NOTIFY_DEVICE_DISCONNECTED ||
        event->progress_percent > 100u || ensure_window() != 0)
        return -1;

    if (event->privacy == OD_NOTIFICATION_PRIVACY_PRIVATE) {
        text = "Open OpenDrop to view details.";
    } else if (event->message != NULL && event->message[0] != '\0') {
        text = event->message;
    } else if (event->type == OD_NOTIFY_INCOMING_REQUEST) {
        text = "A device wants to share a file. Review it in OpenDrop.";
    } else if (event->device_name != NULL && event->type == OD_NOTIFY_DEVICE_NEARBY) {
        text = event->device_name;
    } else {
        text = event->filename != NULL ? event->filename : "Open OpenDrop for details.";
    }

    ZeroMemory(&data, sizeof(data));
    data.cbSize = sizeof(data);
    data.hWnd = g_notification_window;
    data.uID = 1u;
    data.uFlags = NIF_ICON | NIF_MESSAGE;
    data.uCallbackMessage = WM_APP + 1u;
    data.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    if (!Shell_NotifyIconW(NIM_ADD, &data))
        return -1;

    data.uFlags = NIF_INFO;
    data.dwInfoFlags = NIIF_INFO;
    data.uTimeout = 5000u;
    to_wide(text, body, sizeof(body) / sizeof(body[0]));
    (void)wcsncpy(data.szInfo, body, ARRAYSIZE(data.szInfo) - 1u);
    (void)wcsncpy(data.szInfoTitle, event_title(event->type),
                  ARRAYSIZE(data.szInfoTitle) - 1u);
    return Shell_NotifyIconW(NIM_MODIFY, &data) ? 0 : -1;
}

int od_platform_notification_sink(const od_notification_event_t *event,
                                  void *context)
{
    (void)context;
    return od_platform_notification_show(event);
}
