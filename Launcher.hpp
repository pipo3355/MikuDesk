#pragma once
#include <commctrl.h>
#include <powrprof.h>
#include <reason.h>

namespace launcher {
constexpr auto className = L"MikuDesk.Launcher.1";
constexpr int width = 428, height = 505, rowTop = 168, rowHeight = 43, rowCount = 6;
constexpr int pinnedTab = 1, allTab = 2, closeButton = 3, firstRow = 10;
enum MenuAction {
    settingsButton = 20, sessionButton, powerButton, backButton, cancelButton, confirmButton,
    sleepAction, shutdownAction, restartAction, lockAction, signOutAction
};
enum class Panel { apps, session, power, confirm };
constexpr int footerButtons[] = {settingsButton, sessionButton, powerButton};
constexpr int powerActions[] = {sleepAction, shutdownAction, restartAction};
constexpr int sessionActions[] = {lockAction, signOutAction};

struct Entry {
    wstring name, path;
    std::shared_ptr<const DockIcon> icon;
    taskbar::AppIdList id;
};

struct Match {
    const Entry *entry;
    bool pinned;
};

vector<Match> matchesFor(const vector<Entry> &pinned, const vector<Entry> &apps, const wstring &query, bool showAll) {
    vector<Match> result;
    wstring text = commands::lower(query);
    vector<wstring> words;
    for (size_t pos = text.find_first_not_of(L" \t"); pos != wstring::npos;) {
        size_t end = text.find_first_of(L" \t", pos);
        words.push_back(text.substr(pos, end - pos));
        pos = text.find_first_not_of(L" \t", end);
    }
    if (words.empty() && showAll) {
        for (const auto &app : apps) result.push_back({&app, false});
        return result;
    }
    std::unordered_set<wstring> pinnedNames;
    auto add = [&](const Entry &app, bool isPinned) {
        wstring name = commands::lower(app.name);
        if (!isPinned && pinnedNames.count(name)) return;
        if (std::all_of(words.begin(), words.end(), [&](const wstring &word) { return name.find(word) != wstring::npos; })) {
            result.push_back({&app, isPinned});
            if (isPinned) pinnedNames.insert(std::move(name));
        }
    };
    for (const auto &app : pinned) add(app, true);
    if (!words.empty()) for (const auto &app : apps) add(app, false);
    return result;
}

RECT popupRect(POINT anchor, RECT monitor, float scale) {
    int w = int(lroundf(width * scale)), h = int(lroundf(height * scale));
    int gap = max(1, int(lroundf(9 * scale)));
    int x = clamp(int(anchor.x) - w / 2, int(monitor.left), max(int(monitor.left), int(monitor.right) - w));
    int y = clamp(int(anchor.y) - h - gap, int(monitor.top), max(int(monitor.top), int(monitor.bottom) - h));
    return {x, y, x + w, y + h};
}

inline HWND window = nullptr, edit = nullptr;
inline WNDPROC nativeEdit = nullptr;
inline HFONT font = nullptr;
inline HBRUSH editBrush = nullptr;
inline Surface surface;
inline Buttons buttons;
inline vector<Entry> pinned, apps;
inline vector<Match> results;
inline wstring query;
inline float scale = 1;
inline int selection = 0, scroll = 0;
inline bool showAll = false, loading = false;
inline Panel panel = Panel::apps, previousPanel = Panel::apps;
inline int footerFocus = -1, systemSelection = 0, pendingAction = 0;
#ifdef MIKU_TEST
inline int testSystemAction = 0;
#endif

inline bool visible() { return window && IsWindowVisible(window); }
inline void hide() { if (window) DestroyWindow(window); }
inline void invalidate() { if (window) InvalidateRect(window, nullptr, FALSE); }

void filter() {
    results = matchesFor(pinned, apps, query, showAll);
    selection = scroll = 0;
    buttons.down = buttons.hot = -1;
    invalidate();
}

void refreshPins() {
    if (!window) return;
    pinned.clear();
    for (const auto &pin : pins) {
        if (!pin.path.empty()) pinned.push_back({pin.name, pin.path, pin.icon, {}});
    }
    if (query.empty() && !showAll && pinned.empty()) showAll = true;
    filter();
}

void receive() {
    auto catalog = taskbar::tracker.takeLauncher();
    if (!window || !catalog) return;
    apps.clear();
    for (auto &app : *catalog) apps.push_back({std::move(app.name), {}, {}, std::move(app.id)});
    loading = false;
    filter();
}

void moveSelection(int delta) {
    selection = clamp(selection + delta, 0, max(0, int(results.size()) - 1));
    if (selection < scroll) scroll = selection;
    if (selection >= scroll + rowCount) scroll = selection - rowCount + 1;
    invalidate();
}

void openResult(int index) {
    if (index < 0 || index >= int(results.size())) return;
    Entry app = *results[index].entry;
    hide();
    if (app.id) taskbar::tracker.launchInstalled(app.id);
    else taskbar::tracker.launch(app.path);
}

void setTab(bool all) {
    footerFocus = -1;
    showAll = all;
    if (!query.empty()) SetWindowTextW(edit, L"");
    else filter();
    SetFocus(edit);
}

U searchColor() { return p.light ? 0xffedf4f3 : 0xff16292d; }

struct ActionLabel { const wchar_t *text; wchar_t icon; };
ActionLabel actionLabel(int action) {
    switch (action) {
    case settingsButton: return {tr(L"Параметры", L"Settings"), 0xe713};
    case sessionButton: return {tr(L"Учётная запись", L"Account"), 0xe77b};
    case powerButton: return {tr(L"Питание", L"Power"), 0xe7e8};
    case sleepAction: return {tr(L"Спящий режим", L"Sleep"), 0xe708};
    case shutdownAction: return {tr(L"Завершение работы", L"Shut down"), 0xe7e8};
    case restartAction: return {tr(L"Перезагрузка", L"Restart"), 0xe777};
    case lockAction: return {tr(L"Заблокировать", L"Lock"), 0xe72e};
    case signOutAction: return {tr(L"Выйти из системы", L"Sign out"), 0xe8ac};
    }
    return {L"", 0};
}

bool requestPower(int action) {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token)) return false;
    TOKEN_PRIVILEGES privileges{}, previous{};
    DWORD size = sizeof(previous);
    bool ok = false;
    if (LookupPrivilegeValueW(nullptr, SE_SHUTDOWN_NAME, &privileges.Privileges[0].Luid)) {
        privileges.PrivilegeCount = 1;
        privileges.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        if (AdjustTokenPrivileges(token, FALSE, &privileges, sizeof(previous), &previous, &size) &&
            GetLastError() == ERROR_SUCCESS) {
            if (action == sleepAction) ok = SetSuspendState(FALSE, FALSE, FALSE) != 0;
            else ok = ExitWindowsEx(action == shutdownAction ? EWX_POWEROFF : EWX_REBOOT,
                                    SHTDN_REASON_MAJOR_OTHER | SHTDN_REASON_FLAG_PLANNED) != FALSE;
            AdjustTokenPrivileges(token, FALSE, &previous, 0, nullptr, nullptr);
        }
    }
    CloseHandle(token);
    return ok;
}

void runSystemAction(int action) {
    hide();
#ifdef MIKU_TEST
    testSystemAction = action;
    return;
#endif
    bool ok = false;
    switch (action) {
    case settingsButton: ok = run(L"ms-settings:"); break;
    case lockAction: ok = LockWorkStation() != FALSE; break;
    case signOutAction: ok = ExitWindowsEx(EWX_LOGOFF, SHTDN_REASON_MAJOR_OTHER | SHTDN_REASON_FLAG_PLANNED) != FALSE; break;
    case sleepAction:
    case shutdownAction:
    case restartAction: ok = requestPower(action); break;
    }
    if (!ok) {
        MessageBoxW(nullptr, tr(L"Windows не выполнила команду.", L"Windows could not complete the action."),
                    L"MikuDesk", MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
    }
}

void switchPanel(Panel next) {
    panel = next;
    systemSelection = 0;
    buttons.hot = buttons.down = -1;
    ShowWindow(edit, next == Panel::apps ? SW_SHOW : SW_HIDE);
    SetFocus(next == Panel::apps ? edit : window);
    invalidate();
}

void systemClick(int action) {
    switch (action) {
    case sessionButton: switchPanel(Panel::session); return;
    case powerButton: switchPanel(Panel::power); return;
    case backButton:
        footerFocus = -1;
        switchPanel(Panel::apps);
        return;
    case cancelButton: switchPanel(previousPanel); return;
    case confirmButton:
        if (panel == Panel::confirm && pendingAction) runSystemAction(pendingAction);
        return;
    case shutdownAction:
    case restartAction:
    case signOutAction:
        pendingAction = action;
        previousPanel = panel;
        switchPanel(Panel::confirm);
        return;
    }
    runSystemAction(action);
}

void paintSystem(C &c, U text, U secondary, U accent, U seam, U active, U hovered) {
    if (panel == Panel::confirm) {
        const wchar_t *question = pendingAction == shutdownAction ? tr(L"Завершить работу?", L"Shut down?")
            : pendingAction == restartAction ? tr(L"Перезагрузить компьютер?", L"Restart the computer?")
                                             : tr(L"Выйти из системы?", L"Sign out?");
        c.ic(actionLabel(pendingAction).icon, width / 2.f, 176, 30, accent);
        c.tx(question, 20, 203, width - 40, 42, 21, text, 2, 1);
        c.tx(tr(L"Сохраните открытые документы.", L"Save any open documents."),
             20, 247, width - 40, 32, 14, secondary, 1, 1);
        auto confirmControl = [&](int id, int x, const wchar_t *label, bool picked) {
            bool hot = c.hit(id, x, 304, 185, 42);
            c.box(x, 304, 185, 42, 8, hot || picked ? active : searchColor(), picked ? accent : seam);
            c.tx(label, x + 7, 304, 171, 42, 13.5f, text, 1, 1);
        };
        confirmControl(cancelButton, 21, tr(L"Отмена", L"Cancel"), systemSelection == 0);
        confirmControl(confirmButton, 222, actionLabel(pendingAction).text, systemSelection == 1);
        return;
    }

    const int *actions = panel == Panel::power ? powerActions : sessionActions;
    int count = panel == Panel::power ? int(std::size(powerActions)) : int(std::size(sessionActions));
    int start = 239 - count * 29;
    for (int i = 0; i < count; ++i) {
        auto label = actionLabel(actions[i]);
        int y = start + i * 58;
        bool hot = c.hit(actions[i], 20, y, width - 40, 50);
        c.box(20, y, width - 40, 50, 9, i == systemSelection ? active : hot ? hovered : searchColor());
        c.ic(label.icon, 46, y + 25, 16, accent);
        c.tx(label.text, 68, y, width - 99, 50, 16, text, 1);
    }
    c.line(16, 432, width - 16, 432, seam);
    if (c.hit(backButton, 16, 443, 118, 40)) c.box(16, 443, 118, 40, 8, hovered);
    c.ic(0xe72b, 35, 463, 14, accent);
    c.tx(tr(L"Назад", L"Back"), 51, 443, 78, 40, 14, text, 1);
}

void paint(C &c) {
    U background = p.light ? 0xfff8fbfb : 0xff111c20;
    U headerLeft = p.light ? 0xffd5f4ee : 0xff174144;
    U headerRight = p.light ? 0xffeaf7f4 : 0xff172d33;
    U text = p.light ? 0xff142b30 : fg;
    U secondary = p.light ? 0xff456065 : 0xffa4b9bc;
    U accent = p.light ? 0xff08776f : ac;
    U seam = p.light ? 0xffc7dad9 : 0xff294448;
    U active = p.light ? 0xffdbf2ed : 0xff213d40;
    U hovered = p.light ? 0xffecf4f3 : 0xff1a2e33;
    c.box(0, 0, width, height, 0, background);
    c.fade(0, 0, width, 59, 0, headerLeft, headerRight);
    c.box(16, 15, 30, 30, 9, p.light ? 0xffb7e9dd : 0xff102f32);
    c.mikuMark(22, 21, 18, accent);
    const wchar_t *title = panel == Panel::power ? actionLabel(powerButton).text
        : panel == Panel::session ? actionLabel(sessionButton).text : panel == Panel::confirm
        ? tr(L"Подтверждение", L"Confirmation") : tr(L"Приложения", L"Applications");
    c.tx(title, 56, 8, 294, 44, 21, text, 2);
    if (c.hit(closeButton, width - 49, 12, 33, 35)) c.box(width - 49, 12, 33, 35, 7, hovered);
    c.ic(0xe711, width - 32, 29, 13, secondary);
    c.line(0, 59, width, 59, seam);
    if (panel != Panel::apps) {
        paintSystem(c, text, secondary, accent, seam, active, hovered);
        return;
    }

    c.box(16, 72, width - 32, 42, 9, searchColor(), seam);
    c.ic(0xe721, 36, 93, 16, accent);

    auto tab = [&](int id, float x, float w, const wchar_t *label, bool picked) {
        bool hot = c.hit(id, x, 126, w, 32);
        if (hot || picked) c.box(x, 126, w, 32, 8, picked ? active : hovered);
        c.tx(label, x + 12, 126, w - 24, 32, 13.5f, picked ? accent : secondary, picked ? 2 : 1);
    };
    tab(pinnedTab, 16, 147, tr(L"Закреплённые", L"Pinned"), query.empty() && !showAll);
    tab(allTab, 169, 148, tr(L"Все приложения", L"All apps"), !query.empty() || showAll);

    for (int i = scroll; i < min(int(results.size()), scroll + rowCount); ++i) {
        const auto &match = results[i];
        const auto &app = *match.entry;
        int y = rowTop + (i - scroll) * rowHeight;
        bool hot = c.hit(firstRow + i - scroll, 16, y, width - 32, rowHeight - 2);
        if (i == selection || hot)
            c.box(16, y, width - 32, rowHeight - 2, 8, i == selection ? active : hovered);
        if (i == selection) c.box(16, y + 9, 3, rowHeight - 20, 1.5f, accent);
        if (app.icon && app.icon->img) c.img(app.icon->img.get(), 27, y + 8, 25, 25, 4);
        else {
            c.box(27, y + 8, 25, 25, 6, searchColor());
            c.ic(0xe71d, 39.5f, y + 20.5f, 13, accent);
        }
        c.tx(app.name, 62, y, width - 108, rowHeight - 2, 15, text, 1);
        if (i == selection) c.ic(0xe970, width - 36, y + 20, 12, accent);
    }
    if (results.empty()) {
        const wchar_t *message = loading && (showAll || !query.empty())
            ? tr(L"Загружаем приложения…", L"Loading apps…")
            : !query.empty() ? tr(L"Совпадений нет", L"No matches")
            : showAll ? tr(L"Список приложений недоступен", L"App list unavailable")
                      : tr(L"В доке пока нет закреплённых ярлыков", L"No apps pinned to the dock");
        c.tx(message, 25, rowTop + 43, width - 50, 56, 15, secondary, 1, 1);
    }

    c.line(16, 432, width - 16, 432, seam);
    for (int i = 0; i < int(std::size(footerButtons)); ++i) {
        int x = 16 + i * 133;
        auto label = actionLabel(footerButtons[i]);
        bool hot = c.hit(footerButtons[i], x, 439, 130, 36);
        if (hot || i == footerFocus) c.box(x, 439, 130, 36, 8, i == footerFocus ? active : hovered);
        c.ic(label.icon, x + 16, 457, 15, accent);
        c.tx(label.text, x + 29, 439, 96, 36, 12.5f, text, 1);
    }
    c.tx(tr(L"↑ ↓  Выбор    Enter  Открыть", L"↑ ↓  Select    Enter  Open"),
         18, 475, 269, 26, 12.5f, secondary);
    if (!results.empty()) c.mono(num(selection + 1) + L" / " + num(int(results.size())),
                                 width - 115, 475, 97, 26, 11.5f, secondary, 2);
}

bool key(WPARAM vk) {
    if (panel != Panel::apps) {
        if (vk == VK_ESCAPE) {
            systemClick(panel == Panel::confirm ? cancelButton : backButton);
            return true;
        }
        bool reverseTab = vk == VK_TAB && GetKeyState(VK_SHIFT) < 0;
        int count = panel == Panel::power ? int(std::size(powerActions)) : 2;
        if (vk == VK_UP || vk == VK_LEFT || reverseTab || vk == VK_DOWN || vk == VK_RIGHT || vk == VK_TAB) {
            int delta = vk == VK_UP || vk == VK_LEFT || reverseTab ? -1 : 1;
            systemSelection = (systemSelection + delta + count) % count;
            invalidate();
            return true;
        }
        if (vk == VK_RETURN) {
            int action = panel == Panel::confirm ? (systemSelection ? confirmButton : cancelButton)
                       : panel == Panel::power ? powerActions[systemSelection] : sessionActions[systemSelection];
            systemClick(action);
            return true;
        }
        return false;
    }
    if (vk == VK_TAB) {
        int delta = GetKeyState(VK_SHIFT) < 0 ? -1 : 1;
        footerFocus = (footerFocus + 1 + delta + 4) % 4 - 1;
        SetFocus(footerFocus < 0 ? edit : window);
        invalidate();
        return true;
    }
    if (vk == VK_RETURN && footerFocus >= 0) {
        systemClick(footerButtons[footerFocus]);
        return true;
    }
    switch (vk) {
    case VK_ESCAPE: hide(); return true;
    case VK_RETURN: openResult(selection); return true;
    case VK_UP: moveSelection(-1); return true;
    case VK_DOWN: moveSelection(1); return true;
    case VK_PRIOR: moveSelection(-rowCount); return true;
    case VK_NEXT: moveSelection(rowCount); return true;
    }
    return false;
}

LRESULT CALLBACK editProc(HWND h, UINT message, WPARAM wp, LPARAM lp) {
    WNDPROC original = nativeEdit;
    if (message == WM_KEYDOWN && key(wp)) return 0;
    if (message == WM_CHAR && (wp == L'\r' || wp == L'\t' || wp == 27)) return 0;
    if (message == WM_SETFOCUS && footerFocus >= 0) {
        footerFocus = -1;
        invalidate();
    }
    if (message == WM_MOUSEWHEEL) {
        moveSelection(GET_WHEEL_DELTA_WPARAM(wp) > 0 ? -1 : 1);
        return 0;
    }
    return CallWindowProcW(original, h, message, wp, lp);
}

LRESULT CALLBACK proc(HWND h, UINT message, WPARAM wp, LPARAM lp) {
    switch (message) {
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(h, &ps);
        RECT r{};
        GetClientRect(h, &r);
        surface.reset(r.right, r.bottom);
        if (surface.bitmap) {
            {
                C c(surface.bitmap.get(), scale, &buttons, ink);
                paint(c);
            }
            BitBlt(dc, 0, 0, r.right, r.bottom, surface.dc, 0, 0, SRCCOPY);
        }
        EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_CTLCOLOREDIT: {
        HDC dc = reinterpret_cast<HDC>(wp);
        U bg = searchColor();
        SetBkColor(dc, RGB((bg >> 16) & 255, (bg >> 8) & 255, bg & 255));
        SetTextColor(dc, p.light ? RGB(20, 43, 48) : RGB(237, 237, 237));
        return reinterpret_cast<LRESULT>(editBrush);
    }
    case WM_COMMAND:
        if (edit && reinterpret_cast<HWND>(lp) == edit && HIWORD(wp) == EN_CHANGE) {
            wchar_t value[129]{};
            GetWindowTextW(edit, value, int(std::size(value)));
            query = value;
            filter();
            return 0;
        }
        break;
    case WM_MOUSEMOVE: {
        int hit = buttons.detect(GET_X_LPARAM(lp) / scale, GET_Y_LPARAM(lp) / scale);
        if (hit != buttons.hot) {
            buttons.hot = hit;
            TRACKMOUSEEVENT tracking{sizeof(tracking), TME_LEAVE, h, 0};
            TrackMouseEvent(&tracking);
            invalidate();
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        buttons.hot = -1;
        invalidate();
        return 0;
    case WM_LBUTTONDOWN:
        buttons.down = buttons.detect(GET_X_LPARAM(lp) / scale, GET_Y_LPARAM(lp) / scale);
        return 0;
    case WM_LBUTTONUP: {
        int hit = buttons.detect(GET_X_LPARAM(lp) / scale, GET_Y_LPARAM(lp) / scale);
        if (std::exchange(buttons.down, -1) != hit) return 0;
        if (hit == closeButton) hide();
        else if (hit == pinnedTab || hit == allTab) setTab(hit == allTab);
        else if (hit >= firstRow && hit < firstRow + rowCount) openResult(scroll + hit - firstRow);
        else if (hit >= settingsButton && hit <= signOutAction) systemClick(hit);
        return 0;
    }
    case WM_MOUSEWHEEL:
        if (panel == Panel::apps) moveSelection(GET_WHEEL_DELTA_WPARAM(wp) > 0 ? -1 : 1);
        return 0;
    case WM_KEYDOWN:
        if (key(wp)) return 0;
        break;
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE && visible()) hide();
        return 0;
    case WM_CLOSE:
        hide();
        return 0;
    case WM_NCDESTROY:
        window = edit = nullptr;
        panel = previousPanel = Panel::apps;
        footerFocus = -1;
        pendingAction = 0;
        if (font) DeleteObject(std::exchange(font, nullptr));
        if (editBrush) DeleteObject(std::exchange(editBrush, nullptr));
        surface.reset();
        results.clear();
        pinned.clear();
        apps.clear();
        query.clear();
        buttons = Buttons{};
        break;
    }
    return DefWindowProcW(h, message, wp, lp);
}

bool open(HWND dock, POINT anchor, RECT monitor, float dpiScale) {
    if (visible()) {
        hide();
        return true;
    }
    scale = min({dpiScale, float(monitor.right - monitor.left) / width, float(monitor.bottom - monitor.top) / height});
    if (scale <= 0.f) return false;
    RECT rect = popupRect(anchor, monitor, scale);
    window = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, className,
                              tr(L"Приложения MikuDesk", L"MikuDesk applications"), WS_POPUP | WS_CLIPCHILDREN,
                              rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
                              dock, nullptr, inst, nullptr);
    if (!window) return false;
    auto px = [](int v) { return int(lroundf(v * scale)); };
    U bg = searchColor();
    editBrush = CreateSolidBrush(RGB((bg >> 16) & 255, (bg >> 8) & 255, bg & 255));
    font = CreateFontW(-px(17), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    edit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                           px(53), px(82), px(width - 81), px(23), window, nullptr, inst, nullptr);
    if (!edit || !editBrush || !font) {
        hide();
        return false;
    }
    nativeEdit = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(edit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(editProc)));
    if (!nativeEdit) {
        hide();
        return false;
    }
    SendMessageW(edit, WM_SETFONT, reinterpret_cast<WPARAM>(font), FALSE);
    SendMessageW(edit, EM_SETLIMITTEXT, 128, 0);
    SendMessageW(edit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(tr(L"Поиск приложений", L"Search apps")));
    applyDarkFrame(window, true, p.light);
    showAll = pins.empty();
    loading = taskbar::tracker.requestLauncher();
    refreshPins();
    ShowWindow(window, SW_SHOWNOACTIVATE);
    SetForegroundWindow(window);
    if (visible()) SetFocus(edit);
    return visible();
}
} // namespace launcher
