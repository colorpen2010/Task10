#include <windows.h>
#include <vector>
#include <algorithm>
#include <random>
#include <string>

HWND windowHandle, sizeBox, kindBox, statusHandle;
HFONT font;
std::vector<HWND> controls;
std::vector<HWND> buttons;
std::vector<int> cards;
std::vector<bool> found;
int opened = -1, secondCard = -1, pairs = 0;
bool playing = false;
const wchar_t* symbols[] = { L"★", L"●", L"▲", L"■", L"◆", L"♥", L"☀", L"☂" };
COLORREF colors[] = { RGB(39, 82, 130), RGB(30, 113, 111), RGB(119, 70, 139), RGB(172, 83, 48) };

HWND addControl(const wchar_t* type, const std::wstring& label, DWORD style,
    int x, int y, int width, int height, int id = 0) {
    HWND control = CreateWindowW(type, label.c_str(), WS_CHILD | WS_VISIBLE | style,
        x, y, width, height, windowHandle, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
    SendMessageW(control, WM_SETFONT, (WPARAM)font, TRUE);
    controls.push_back(control);
    return control;
}

void clearControls() {
    KillTimer(windowHandle, 1);
    for (HWND control : controls) DestroyWindow(control);
    controls.clear();
    buttons.clear();
    opened = secondCard = -1;
    InvalidateRect(windowHandle, nullptr, TRUE);
}

void settings() {
    clearControls();
    playing = false;
    addControl(L"STATIC", L"Найди пару", 0, 30, 25, 340, 35);
    addControl(L"STATIC", L"Размер поля", 0, 30, 85, 170, 30);
    sizeBox = addControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 210, 82, 150, 150);
    SendMessageW(sizeBox, CB_ADDSTRING, 0, (LPARAM)L"2 × 4");
    SendMessageW(sizeBox, CB_ADDSTRING, 0, (LPARAM)L"4 × 4");
    SendMessageW(sizeBox, CB_ADDSTRING, 0, (LPARAM)L"4 × 6");
    SendMessageW(sizeBox, CB_SETCURSEL, 1, 0);
    addControl(L"STATIC", L"Виды картинок", 0, 30, 135, 170, 30);
    kindBox = addControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 210, 132, 150, 150);
    for (const wchar_t* number : { L"2", L"4", L"6", L"8" })
        SendMessageW(kindBox, CB_ADDSTRING, 0, (LPARAM)number);
    SendMessageW(kindBox, CB_SETCURSEL, 1, 0);
    addControl(L"BUTTON", L"Начать игру", BS_OWNERDRAW | WS_TABSTOP, 30, 195, 330, 45, 1);
}

void startGame() {
    int size = (int)SendMessageW(sizeBox, CB_GETCURSEL, 0, 0);
    int count = ((int)SendMessageW(kindBox, CB_GETCURSEL, 0, 0) + 1) * 2;
    if (size < 0 || count < 2) return;
    int rows = size == 0 ? 2 : 4;
    int cols = size == 2 ? 6 : 4;
    int total = rows * cols;
    if (count > total / 2) {
        MessageBoxW(windowHandle, L"Выберите меньше видов картинок для этого поля.", L"Настройки", MB_OK);
        return;
    }
    clearControls();
    playing = true;
    pairs = 0;
    cards.clear();
    found.assign(total, false);
    for (int i = 0; i < total / 2; i++) {
        cards.push_back(i % count);
        cards.push_back(i % count);
    }
    std::mt19937 random(std::random_device{}());
    std::shuffle(cards.begin(), cards.end(), random);
    addControl(L"BUTTON", L"Настройки", BS_OWNERDRAW | WS_TABSTOP, 20, 15, 115, 35, 2);
    statusHandle = addControl(L"STATIC", L"Пары: 0", 0, 150, 18, 230, 30);
    int width = 360 / cols;
    for (int i = 0; i < total; i++) {
        buttons.push_back(addControl(L"BUTTON", L"?", BS_OWNERDRAW | WS_TABSTOP,
            25 + i % cols * width, 65 + i / cols * 65, width - 6, 58, 100 + i));
    }
}

void flipCard(int i) {
    if (secondCard != -1 || found[i] || opened == i) return;
    SetWindowTextW(buttons[i], symbols[cards[i]]);
    InvalidateRect(buttons[i], nullptr, TRUE);
    if (opened == -1) {
        opened = i;
        return;
    }
    secondCard = i;
    if (cards[opened] == cards[i]) {
        found[opened] = found[i] = true;
        InvalidateRect(buttons[opened], nullptr, TRUE);
        InvalidateRect(buttons[i], nullptr, TRUE);
        pairs++;
        opened = secondCard = -1;
        std::wstring status = L"Пары: " + std::to_wstring(pairs) + L" / " + std::to_wstring(cards.size() / 2);
        if (pairs * 2 == (int)cards.size()) status += L"  Победа!";
        SetWindowTextW(statusHandle, status.c_str());
    } else {
        SetTimer(windowHandle, 1, 850, nullptr);
    }
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wp, LPARAM lp) {
    if (message == WM_COMMAND) {
        int id = LOWORD(wp);
        if (id == 1) startGame();
        else if (id == 2) settings();
        else if (playing && id >= 100 && id < 100 + (int)cards.size()) flipCard(id - 100);
        return 0;
    }
    if (message == WM_TIMER && wp == 1) {
        KillTimer(hwnd, 1);
        if (opened >= 0 && secondCard >= 0) {
            SetWindowTextW(buttons[opened], L"?");
            SetWindowTextW(buttons[secondCard], L"?");
            InvalidateRect(buttons[opened], nullptr, TRUE);
            InvalidateRect(buttons[secondCard], nullptr, TRUE);
        }
        opened = secondCard = -1;
        return 0;
    }
    if (message == WM_CTLCOLORSTATIC) {
        SetTextColor((HDC)wp, RGB(30, 48, 70));
        SetBkColor((HDC)wp, RGB(232, 240, 247));
        static HBRUSH brush = CreateSolidBrush(RGB(232, 240, 247));
        return (LRESULT)brush;
    }
    if (message == WM_DRAWITEM) {
        DRAWITEMSTRUCT* item = (DRAWITEMSTRUCT*)lp;
        int id = item->CtlID;
        COLORREF color = colors[id % 4];
        if (playing && id >= 100 && id < 100 + (int)found.size() && found[id - 100])
            color = RGB(31, 125, 74);
        HBRUSH brush = CreateSolidBrush(color);
        FillRect(item->hDC, &item->rcItem, brush);
        DeleteObject(brush);
        SetBkMode(item->hDC, TRANSPARENT);
        SetTextColor(item->hDC, RGB(255, 255, 255));
        SelectObject(item->hDC, font);
        wchar_t label[80];
        GetWindowTextW(item->hwndItem, label, 80);
        DrawTextW(item->hDC, label, -1, &item->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        return TRUE;
    }
    if (message == WM_DESTROY) {
        KillTimer(hwnd, 1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wp, lp);
}

int main() {
    SetConsoleCP(866);
    SetConsoleOutputCP(866);
    HINSTANCE instance = GetModuleHandleW(nullptr);
    font = CreateFontW(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    WNDCLASSW wc = {};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.lpszClassName = L"PairGame";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(232, 240, 247));
    RegisterClassW(&wc);
    windowHandle = CreateWindowW(wc.lpszClassName, L"Найди пару",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 420, 390, nullptr, nullptr, instance, nullptr);
    if (!windowHandle) return 1;
    settings();
    ShowWindow(windowHandle, SW_SHOW);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    DeleteObject(font);
    DeleteObject(wc.hbrBackground);
    return 0;
}
