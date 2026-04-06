#include "MainWindow.h"

#include <commctrl.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <windowsx.h>

#include <string>
#include <vector>

#include "Resource.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "dwmapi.lib")

#ifndef LVS_EX_AUTOSIZECOLUMNS
#define LVS_EX_AUTOSIZECOLUMNS 0x10000000
#endif

#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#define DWMWA_CAPTION_COLOR 35
#define DWMWA_TEXT_COLOR 36
#endif
#ifndef DWMWCP_ROUND
#define DWMWCP_ROUND 2
#endif

namespace
{
constexpr wchar_t kWindowClass[] = L"LibraryAppMainWindowClass";
constexpr unsigned kMargin = 16;
constexpr unsigned kHeadlineH = 40;
constexpr unsigned kGapAfterHeadline = 20;
constexpr unsigned kSearchBlockH = 100;
constexpr unsigned kBtnBarH = 50;
constexpr unsigned kGap = 12;
constexpr unsigned kBtnH = 36;
constexpr LPARAM kPlaceholderRowParam = -1;

void SetListCell(HWND list, int row, int sub_item, const std::wstring& text)
{
    wchar_t buf[1024]{};
    wcsncpy_s(buf, text.c_str(), _TRUNCATE);
    ListView_SetItemText(list, row, sub_item, buf);
}

void AddListColumn(HWND list, int index, int width_px, const wchar_t* title)
{
    wchar_t title_buf[256]{};
    wcsncpy_s(title_buf, title, _TRUNCATE);

    LVCOLUMNW col{};
    col.mask = LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM;
    col.cx = width_px;
    col.pszText = title_buf;
    col.iSubItem = index;
    ListView_InsertColumn(list, index, &col);
}

void FillIdCombo(HWND combo, const std::vector<std::pair<std::int64_t, std::wstring>>& rows)
{
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    for (const auto& row : rows)
    {
        const int idx = static_cast<int>(SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(row.second.c_str())));
        if (idx >= 0)
        {
            SendMessageW(combo, CB_SETITEMDATA, static_cast<WPARAM>(idx), static_cast<LPARAM>(row.first));
        }
    }
}

LRESULT CALLBACK ToolbarButtonSubclassProc(const HWND hwnd, const UINT message, const WPARAM wParam, const LPARAM lParam,
                                           const UINT_PTR, const DWORD_PTR)
{
    switch (message)
    {
    case WM_MOUSEMOVE: {
        if (!GetPropW(hwnd, L"LibHotTrack"))
        {
            TRACKMOUSEEVENT tme{};
            tme.cbSize = sizeof(tme);
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hwnd;
            TrackMouseEvent(&tme);
            SetPropW(hwnd, L"LibHotTrack", reinterpret_cast<HANDLE>(1));
        }
        if (!GetPropW(hwnd, L"LibHot"))
        {
            SetPropW(hwnd, L"LibHot", reinterpret_cast<HANDLE>(1));
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        break;
    }
    case WM_MOUSELEAVE:
        RemovePropW(hwnd, L"LibHotTrack");
        RemovePropW(hwnd, L"LibHot");
        InvalidateRect(hwnd, nullptr, FALSE);
        break;
    case WM_DESTROY:
        RemovePropW(hwnd, L"LibHotTrack");
        RemovePropW(hwnd, L"LibHot");
        break;
    default:
        break;
    }
    return DefSubclassProc(hwnd, message, wParam, lParam);
}

std::int64_t SelectedComboId(HWND combo)
{
    const LRESULT sel = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (sel == CB_ERR)
    {
        return 0;
    }
    const LRESULT data = SendMessageW(combo, CB_GETITEMDATA, static_cast<WPARAM>(sel), 0);
    if (data == CB_ERR)
    {
        return 0;
    }
    return static_cast<std::int64_t>(data);
}
} // namespace

MainWindow::MainWindow(HINSTANCE instance, MainPresenter& presenter)
    : instance_(instance),
      presenter_(presenter)
{
}

void MainWindow::CreateUiResources()
{
    brush_app_ = CreateSolidBrush(RGB(238, 242, 250));
    brush_footer_ = CreateSolidBrush(RGB(224, 230, 244));
    brush_edit_ = CreateSolidBrush(RGB(255, 255, 255));
    font_ui_ = CreateFontW(-19, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    font_headline_ = CreateFontW(-26, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                 CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
}

void MainWindow::DestroyUiResources()
{
    if (brush_app_)
    {
        DeleteObject(brush_app_);
        brush_app_ = nullptr;
    }
    if (brush_footer_)
    {
        DeleteObject(brush_footer_);
        brush_footer_ = nullptr;
    }
    if (brush_edit_)
    {
        DeleteObject(brush_edit_);
        brush_edit_ = nullptr;
    }
    if (font_ui_)
    {
        DeleteObject(font_ui_);
        font_ui_ = nullptr;
    }
    if (font_headline_)
    {
        DeleteObject(font_headline_);
        font_headline_ = nullptr;
    }
}

void MainWindow::ApplyWindowChrome()
{
    if (!hwnd_)
    {
        return;
    }
    int corner_pref = DWMWCP_ROUND;
    DwmSetWindowAttribute(hwnd_, DWMWA_WINDOW_CORNER_PREFERENCE, &corner_pref, sizeof(corner_pref));
}

bool MainWindow::Create(const int nCmdShow)
{
    static bool registered = false;
    if (!registered)
    {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = StaticWndProc;
        wc.cbClsExtra = 0;
        wc.cbWndExtra = 0;
        wc.hInstance = instance_;
        wc.hIcon = LoadIconW(instance_, MAKEINTRESOURCEW(IDI_LIBRARYPROJECT));
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
        wc.lpszMenuName = MAKEINTRESOURCEW(IDC_LIBRARYPROJECT);
        wc.lpszClassName = kWindowClass;
        wc.hIconSm = LoadIconW(instance_, MAKEINTRESOURCEW(IDI_SMALL));
        if (RegisterClassExW(&wc) == 0)
        {
            return false;
        }
        registered = true;
    }

    wchar_t win_title[200]{};
    LoadStringW(instance_, IDS_APP_TITLE, win_title, static_cast<int>(std::size(win_title)));
    if (win_title[0] == L'\0')
    {
        wcscpy_s(win_title, L"Учёт библиотеки");
    }
    wcscat_s(win_title, L" — книги · читатели · выдачи · история");
    main_window_title_.assign(win_title);

    hwnd_ = CreateWindowExW(WS_EX_APPWINDOW, kWindowClass, main_window_title_.c_str(),
                            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, CW_USEDEFAULT, CW_USEDEFAULT, 1140,
                            780, nullptr, nullptr, instance_, this);
    if (!hwnd_)
    {
        return false;
    }

    ShowWindow(hwnd_, nCmdShow);
    UpdateWindow(hwnd_);
    return true;
}

LRESULT CALLBACK MainWindow::StaticWndProc(const HWND hwnd, const UINT message, const WPARAM wParam, const LPARAM lParam)
{
    MainWindow* self = nullptr;
    if (message == WM_NCCREATE)
    {
        const auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<MainWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
        return TRUE;
    }

    self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!self)
    {
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
    return self->OnMessage(message, wParam, lParam);
}

LRESULT MainWindow::OnMessage(const UINT message, const WPARAM wParam, const LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        OnCreate();
        return 0;
    case WM_DESTROY:
        OnDestroy();
        return 0;
    case WM_ERASEBKGND: {
        if (!brush_app_ || !brush_footer_)
        {
            break;
        }
        const HDC hdc = reinterpret_cast<HDC>(wParam);
        RECT cr{};
        GetClientRect(hwnd_, &cr);
        const LONG w = cr.right;
        const LONG h = cr.bottom;
        if (h < 80 || w < 100)
        {
            break;
        }
        const LONG sbh = static_cast<LONG>(status_bar_height_);
        LONG btn_y = h - sbh - static_cast<LONG>(kBtnBarH);
        if (btn_y < 1)
        {
            btn_y = 1;
        }
        RECT upper{0, 0, w, btn_y};
        FillRect(hdc, &upper, brush_app_);
        const LONG mid_bottom = h - sbh;
        if (mid_bottom > btn_y)
        {
            RECT mid{0, btn_y, w, mid_bottom};
            FillRect(hdc, &mid, brush_footer_);
        }
        return 1;
    }
    case WM_SIZE: {
        const unsigned w = static_cast<unsigned>(GET_X_LPARAM(lParam));
        const unsigned h = static_cast<unsigned>(GET_Y_LPARAM(lParam));
        if (w > 0 && h > 0)
        {
            LayoutChildren(w, h);
        }
        return 0;
    }
    case WM_COMMAND:
        OnCommand(wParam);
        return 0;
    case WM_NOTIFY:
        OnNotify(reinterpret_cast<LPNMHDR>(lParam));
        return 0;
    case WM_DRAWITEM: {
        const auto* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
        if (dis->CtlType == ODT_BUTTON)
        {
            const UINT id = dis->CtlID;
            if (id == IDC_BTN_ACTION1 || id == IDC_BTN_ACTION2 || id == IDC_BTN_ACTION3)
            {
                DrawToolbarActionButton(*dis);
                return TRUE;
            }
        }
        break;
    }
    case WM_CTLCOLORSTATIC: {
        const HDC hdc = reinterpret_cast<HDC>(wParam);
        const HWND who = reinterpret_cast<HWND>(lParam);
        SetBkMode(hdc, TRANSPARENT);
        if (who == headline_static_)
        {
            SetTextColor(hdc, RGB(12, 58, 118));
            return reinterpret_cast<LRESULT>(brush_app_);
        }
        if (who == search_hint_static_)
        {
            SetTextColor(hdc, RGB(76, 82, 94));
            return reinterpret_cast<LRESULT>(brush_app_);
        }
        SetTextColor(hdc, RGB(48, 52, 62));
        return reinterpret_cast<LRESULT>(brush_app_);
    }
    case WM_CTLCOLOREDIT: {
        const HDC hdc = reinterpret_cast<HDC>(wParam);
        SetBkColor(hdc, RGB(255, 255, 255));
        SetTextColor(hdc, RGB(30, 30, 36));
        return reinterpret_cast<LRESULT>(brush_edit_);
    }
    case WM_CTLCOLORBTN: {
        const HWND who = reinterpret_cast<HWND>(lParam);
        if (who == group_search_)
        {
            const HDC hdc = reinterpret_cast<HDC>(wParam);
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(36, 52, 92));
            return reinterpret_cast<LRESULT>(brush_app_);
        }
        break;
    }
    default:
        break;
    }
    return DefWindowProcW(hwnd_, message, wParam, lParam);
}

void MainWindow::ApplyUiFont(const HWND control)
{
    if (font_ui_ && control)
    {
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font_ui_), TRUE);
    }
}

void MainWindow::DrawToolbarActionButton(const DRAWITEMSTRUCT& dis) const
{
    COLORREF fill{};
    COLORREF border{};
    switch (dis.CtlID)
    {
    case IDC_BTN_ACTION1:
        fill = RGB(0, 118, 214);
        border = RGB(0, 82, 168);
        break;
    case IDC_BTN_ACTION2:
        fill = RGB(198, 54, 45);
        border = RGB(148, 38, 32);
        break;
    case IDC_BTN_ACTION3:
        fill = RGB(52, 132, 58);
        border = RGB(36, 98, 42);
        break;
    default:
        return;
    }

    if (dis.itemState & ODS_DISABLED)
    {
        fill = RGB(158, 162, 172);
        border = RGB(120, 124, 132);
    }
    else
    {
        if (dis.itemState & ODS_SELECTED)
        {
            auto dim = [](const COLORREF c) {
                auto d = [](const BYTE x) {
                    const int v = static_cast<int>(x) * 82 / 100;
                    return static_cast<BYTE>(v);
                };
                return RGB(d(GetRValue(c)), d(GetGValue(c)), d(GetBValue(c)));
            };
            fill = dim(fill);
            border = dim(border);
        }
        else if (GetPropW(dis.hwndItem, L"LibHot"))
        {
            auto bright = [](const COLORREF c) {
                auto b = [](const BYTE x) {
                    int v = static_cast<int>(x) * 108 / 100;
                    if (v > 255)
                    {
                        v = 255;
                    }
                    return static_cast<BYTE>(v);
                };
                return RGB(b(GetRValue(c)), b(GetGValue(c)), b(GetBValue(c)));
            };
            fill = bright(fill);
        }
    }

    RECT inner = dis.rcItem;
    InflateRect(&inner, -1, -1);

    const HDC dc = dis.hDC;
    HBRUSH br = CreateSolidBrush(fill);
    FillRect(dc, &inner, br);
    DeleteObject(br);

    HBRUSH frame = CreateSolidBrush(border);
    FrameRect(dc, &dis.rcItem, frame);
    DeleteObject(frame);

    wchar_t caption[160]{};
    GetWindowTextW(dis.hwndItem, caption, static_cast<int>(std::size(caption)));

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, dis.itemState & ODS_DISABLED ? RGB(235, 236, 240) : RGB(255, 255, 255));

    HFONT old_font = nullptr;
    if (font_ui_)
    {
        old_font = static_cast<HFONT>(SelectObject(dc, font_ui_));
    }

    RECT text_rc = dis.rcItem;
    DrawTextW(dc, caption, -1, &text_rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    if (old_font)
    {
        SelectObject(dc, old_font);
    }

    if ((dis.itemState & ODS_FOCUS) && !(dis.itemState & ODS_DISABLED))
    {
        RECT focus_rc = dis.rcItem;
        InflateRect(&focus_rc, -4, -4);
        DrawFocusRect(dc, &focus_rc);
    }
}

void MainWindow::OnCreate()
{
    CreateUiResources();
    ApplyWindowChrome();

    headline_static_ =
        CreateWindowExW(0, L"STATIC", L"Учёт библиотеки", WS_CHILD | WS_VISIBLE | SS_NOPREFIX, 0, 0, 100, kHeadlineH,
                        hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_STATIC_HEADLINE)), instance_, nullptr);
    SendMessageW(headline_static_, WM_SETFONT, reinterpret_cast<WPARAM>(font_headline_), FALSE);

    group_search_ = CreateWindowExW(0, L"BUTTON", L"Поиск и фильтр",
                                   WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | BS_GROUPBOX, 0, 0, 100,
                                   static_cast<int>(kSearchBlockH), hwnd_,
                                   reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GROUP_SEARCH)), instance_, nullptr);
    ApplyUiFont(group_search_);

    search_hint_static_ = CreateWindowExW(
        0, L"STATIC", L"Введите часть текста — фильтр по полям активной вкладки (без учёта регистра).", WS_CHILD | WS_VISIBLE | SS_NOPREFIX,
        0, 0, 100, 22, hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_STATIC_SEARCH_HINT)), instance_, nullptr);
    ApplyUiFont(search_hint_static_);

    edit_search_ =
        CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 100, 28, hwnd_,
                        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_EDIT_SEARCH)), instance_, nullptr);
    ApplyUiFont(edit_search_);

    tab_ = CreateWindowExW(0, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, 100, 100, hwnd_,
                           reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_TAB_MAIN)), instance_, nullptr);
    ApplyUiFont(tab_);
    SetWindowTheme(tab_, L"Explorer", nullptr);

    TCITEMW tie{};
    tie.mask = TCIF_TEXT;
    wchar_t t1[] = L"Книги";
    wchar_t t2[] = L"Читатели";
    wchar_t t3[] = L"Выдачи";
    wchar_t t4[] = L"История выдач";
    tie.pszText = t1;
    TabCtrl_InsertItem(tab_, 0, &tie);
    tie.pszText = t2;
    TabCtrl_InsertItem(tab_, 1, &tie);
    tie.pszText = t3;
    TabCtrl_InsertItem(tab_, 2, &tie);
    tie.pszText = t4;
    TabCtrl_InsertItem(tab_, 3, &tie);

    const DWORD lv_style = WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS;
    const DWORD lv_ex = WS_EX_CLIENTEDGE;
    list_books_ = CreateWindowExW(lv_ex, WC_LISTVIEWW, L"", lv_style, 0, 0, 100, 100, hwnd_,
                                  reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LIST_BOOKS)), instance_, nullptr);
    list_readers_ = CreateWindowExW(lv_ex, WC_LISTVIEWW, L"", lv_style, 0, 0, 100, 100, hwnd_,
                                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LIST_READERS)), instance_, nullptr);
    list_loans_ = CreateWindowExW(lv_ex, WC_LISTVIEWW, L"", lv_style, 0, 0, 100, 100, hwnd_,
                                  reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LIST_LOANS)), instance_, nullptr);
    list_loan_history_ = CreateWindowExW(lv_ex, WC_LISTVIEWW, L"", lv_style, 0, 0, 100, 100, hwnd_,
                                         reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LIST_LOAN_HISTORY)), instance_,
                                         nullptr);

    const DWORD lv_ext_style =
        LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_GRIDLINES | LVS_EX_AUTOSIZECOLUMNS;
    for (const HWND lv : {list_books_, list_readers_, list_loans_, list_loan_history_})
    {
        ApplyUiFont(lv);
        ListView_SetExtendedListViewStyle(lv, static_cast<DWORD>(lv_ext_style));
        SetWindowTheme(lv, L"Explorer", nullptr);
    }

    AddListColumn(list_books_, 0, 220, L"Название");
    AddListColumn(list_books_, 1, 160, L"Автор");
    AddListColumn(list_books_, 2, 120, L"ISBN");
    AddListColumn(list_books_, 3, 72, L"Всего");
    AddListColumn(list_books_, 4, 88, L"Доступно");

    AddListColumn(list_readers_, 0, 240, L"ФИО");
    AddListColumn(list_readers_, 1, 140, L"Телефон");
    AddListColumn(list_readers_, 2, 200, L"Эл. почта");

    AddListColumn(list_loans_, 0, 200, L"Книга");
    AddListColumn(list_loans_, 1, 160, L"Читатель");
    AddListColumn(list_loans_, 2, 88, L"Выдано");
    AddListColumn(list_loans_, 3, 88, L"Срок");
    AddListColumn(list_loans_, 4, 100, L"Возврат");

    AddListColumn(list_loan_history_, 0, 200, L"Книга");
    AddListColumn(list_loan_history_, 1, 160, L"Читатель");
    AddListColumn(list_loan_history_, 2, 88, L"Выдано");
    AddListColumn(list_loan_history_, 3, 88, L"Срок");
    AddListColumn(list_loan_history_, 4, 100, L"Возвращено");

    const DWORD btn_style = WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | WS_TABSTOP;
    btn_action1_ = CreateWindowExW(0, L"BUTTON", L"", btn_style, 0, 0, 152, kBtnH, hwnd_,
                                   reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_ACTION1)), instance_, nullptr);
    btn_action2_ = CreateWindowExW(0, L"BUTTON", L"", btn_style, 0, 0, 152, kBtnH, hwnd_,
                                   reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_ACTION2)), instance_, nullptr);
    btn_action3_ = CreateWindowExW(0, L"BUTTON", L"", btn_style, 0, 0, 120, kBtnH, hwnd_,
                                   reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_ACTION3)), instance_, nullptr);
    ApplyUiFont(btn_action1_);
    ApplyUiFont(btn_action2_);
    ApplyUiFont(btn_action3_);
    SetWindowSubclass(btn_action1_, ToolbarButtonSubclassProc, 1, 0);
    SetWindowSubclass(btn_action2_, ToolbarButtonSubclassProc, 2, 0);
    SetWindowSubclass(btn_action3_, ToolbarButtonSubclassProc, 3, 0);

    status_bar_ = CreateWindowExW(0, STATUSCLASSNAMEW, nullptr, WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, 0, 0, 0, 0,
                                  hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_STATUS_BAR)), instance_, nullptr);
    ApplyUiFont(status_bar_);

    presenter_.AttachView(this);
    UpdateTabUi();
    ShowTab(0);
    presenter_.RefreshAll();

    RECT rc{};
    GetClientRect(hwnd_, &rc);
    LayoutChildren(static_cast<unsigned>(rc.right), static_cast<unsigned>(rc.bottom));

    if (!main_window_title_.empty())
    {
        SetWindowTextW(hwnd_, main_window_title_.c_str());
    }
}

void MainWindow::OnDestroy()
{
    presenter_.DetachView();
    DestroyUiResources();
    PostQuitMessage(0);
}

void MainWindow::LayoutChildren(const unsigned width, const unsigned height)
{
    if (width < kMargin * 3 || height < 200)
    {
        return;
    }

    if (status_bar_)
    {
        SendMessageW(status_bar_, WM_SIZE, 0, 0);
        MoveWindow(status_bar_, 0, static_cast<int>(height - status_bar_height_), static_cast<int>(width),
                   static_cast<int>(status_bar_height_), TRUE);
        RECT sb{};
        GetClientRect(status_bar_, &sb);
        if (sb.bottom > 2)
        {
            status_bar_height_ = static_cast<unsigned>(sb.bottom);
        }
    }

    const unsigned content_bottom = height - status_bar_height_ - kBtnBarH - kMargin;
    unsigned y = kMargin;

    MoveWindow(headline_static_, static_cast<int>(kMargin), static_cast<int>(y),
                static_cast<int>(width - kMargin * 2), static_cast<int>(kHeadlineH), TRUE);
    y += kHeadlineH + kGapAfterHeadline;

    MoveWindow(group_search_, static_cast<int>(kMargin), static_cast<int>(y), static_cast<int>(width - kMargin * 2),
                static_cast<int>(kSearchBlockH), TRUE);
    constexpr int inner_pad = 22;
    const int inner_x = static_cast<int>(kMargin + inner_pad);
    const int inner_w = static_cast<int>(width - kMargin * 2 - inner_pad * 2);
    MoveWindow(search_hint_static_, inner_x, static_cast<int>(y + 30), inner_w, 24, TRUE);
    MoveWindow(edit_search_, inner_x, static_cast<int>(y + 58), inner_w, 30, TRUE);
    y += kSearchBlockH + kGap;

    if (content_bottom <= y + 80)
    {
        return;
    }

    MoveWindow(tab_, static_cast<int>(kMargin), static_cast<int>(y), static_cast<int>(width - kMargin * 2),
                static_cast<int>(content_bottom - y), TRUE);

    RECT tr{};
    GetClientRect(tab_, &tr);
    TabCtrl_AdjustRect(tab_, FALSE, &tr);
    const int ox = static_cast<int>(kMargin) + tr.left;
    const int oy = static_cast<int>(y) + tr.top;
    const int lw = static_cast<int>(tr.right - tr.left);
    const int lh = static_cast<int>(tr.bottom - tr.top);

    MoveWindow(list_books_, ox, oy, lw, lh, TRUE);
    MoveWindow(list_readers_, ox, oy, lw, lh, TRUE);
    MoveWindow(list_loans_, ox, oy, lw, lh, TRUE);
    MoveWindow(list_loan_history_, ox, oy, lw, lh, TRUE);

    const unsigned btn_y = height - status_bar_height_ - kBtnBarH;
    const unsigned btn_gap = 12;
    const unsigned row_inner = width - 2 * kMargin;
    unsigned btn_w = (row_inner > 2 * btn_gap) ? (row_inner - 2 * btn_gap) / 3 : 100;
    if (btn_w < 130)
    {
        btn_w = 130;
    }
    if (3 * btn_w + 2 * btn_gap > row_inner)
    {
        btn_w = (row_inner > 2 * btn_gap) ? (row_inner - 2 * btn_gap) / 3 : 96;
    }
    unsigned x = kMargin;
    MoveWindow(btn_action1_, static_cast<int>(x), static_cast<int>(btn_y), static_cast<int>(btn_w),
               static_cast<int>(kBtnH), TRUE);
    x += btn_w + btn_gap;
    MoveWindow(btn_action2_, static_cast<int>(x), static_cast<int>(btn_y), static_cast<int>(btn_w),
               static_cast<int>(kBtnH), TRUE);
    x += btn_w + btn_gap;
    MoveWindow(btn_action3_, static_cast<int>(x), static_cast<int>(btn_y), static_cast<int>(btn_w),
               static_cast<int>(kBtnH), TRUE);
}

void MainWindow::UpdateStatusBar()
{
    if (!status_bar_)
    {
        return;
    }
    const int tab = TabCtrl_GetCurSel(tab_);
    const wchar_t* hint = L"Готово.";
    switch (tab)
    {
    case 0:
        hint = L"Книги — добавление, удаление выбранной строки или обновление таблицы.";
        break;
    case 1:
        hint = L"Читатели — справочник; удаление, если нет активной выдачи.";
        break;
    case 2:
        hint = L"Выдачи — оформление выдачи и возврат по выбранной записи.";
        break;
    case 3:
        hint = L"История — завершённые выдачи (только просмотр). Поиск по тем же полям.";
        break;
    default:
        break;
    }
    SendMessageW(status_bar_, SB_SETTEXT, 0, reinterpret_cast<LPARAM>(hint));
}

void MainWindow::UpdateTabUi()
{
    const int tab = TabCtrl_GetCurSel(tab_);
    switch (tab)
    {
    case 0:
        SetWindowTextW(btn_action1_, L"Добавить книгу");
        SetWindowTextW(btn_action2_, L"Удалить книгу");
        SetWindowTextW(btn_action3_, L"Обновить список");
        EnableWindow(btn_action1_, TRUE);
        EnableWindow(btn_action2_, TRUE);
        EnableWindow(btn_action3_, TRUE);
        break;
    case 1:
        SetWindowTextW(btn_action1_, L"Добавить читателя");
        SetWindowTextW(btn_action2_, L"Удалить читателя");
        SetWindowTextW(btn_action3_, L"Обновить список");
        EnableWindow(btn_action1_, TRUE);
        EnableWindow(btn_action2_, TRUE);
        EnableWindow(btn_action3_, TRUE);
        break;
    case 2:
        SetWindowTextW(btn_action1_, L"Выдать книгу");
        SetWindowTextW(btn_action2_, L"Принять возврат");
        SetWindowTextW(btn_action3_, L"Обновить список");
        EnableWindow(btn_action1_, TRUE);
        EnableWindow(btn_action2_, TRUE);
        EnableWindow(btn_action3_, TRUE);
        break;
    case 3:
        SetWindowTextW(btn_action1_, L"");
        SetWindowTextW(btn_action2_, L"");
        SetWindowTextW(btn_action3_, L"Обновить список");
        EnableWindow(btn_action1_, FALSE);
        EnableWindow(btn_action2_, FALSE);
        EnableWindow(btn_action3_, TRUE);
        break;
    default:
        break;
    }
    UpdateStatusBar();
}

void MainWindow::ShowTab(const int index)
{
    TabCtrl_SetCurSel(tab_, index);
    const int show_books = index == 0 ? SW_SHOW : SW_HIDE;
    const int show_readers = index == 1 ? SW_SHOW : SW_HIDE;
    const int show_loans = index == 2 ? SW_SHOW : SW_HIDE;
    const int show_history = index == 3 ? SW_SHOW : SW_HIDE;
    ShowWindow(list_books_, show_books);
    ShowWindow(list_readers_, show_readers);
    ShowWindow(list_loans_, show_loans);
    ShowWindow(list_loan_history_, show_history);
    UpdateTabUi();
}

void MainWindow::OnNotify(const LPNMHDR header)
{
    if (!header || header->hwndFrom != tab_)
    {
        return;
    }
    if (header->code == TCN_SELCHANGE)
    {
        const int i = TabCtrl_GetCurSel(tab_);
        ShowTab(i);
    }
}

void MainWindow::OnCommand(const WPARAM wParam)
{
    const int id = LOWORD(wParam);
    const int code = HIWORD(wParam);
    if (id == IDC_EDIT_SEARCH && code == EN_CHANGE)
    {
        wchar_t buf[512]{};
        GetWindowTextW(edit_search_, buf, static_cast<int>(std::size(buf)));
        presenter_.SetSearchQuery(buf);
        presenter_.RefreshAll();
        return;
    }

    switch (id)
    {
    case IDM_EXIT:
        DestroyWindow(hwnd_);
        break;
    case IDM_ABOUT:
        DialogBoxParamW(instance_, MAKEINTRESOURCEW(IDD_ABOUTBOX), hwnd_, DialogAbout, 0);
        break;
    case IDC_BTN_ACTION3:
        presenter_.RefreshAll();
        UpdateStatusBar();
        break;
    case IDC_BTN_ACTION1: {
        const int tab = TabCtrl_GetCurSel(tab_);
        if (tab == 0)
        {
            DialogBoxParamW(instance_, MAKEINTRESOURCEW(IDD_ADD_BOOK), hwnd_, DialogAddBook,
                            reinterpret_cast<LPARAM>(&presenter_));
        }
        else if (tab == 1)
        {
            DialogBoxParamW(instance_, MAKEINTRESOURCEW(IDD_ADD_READER), hwnd_, DialogAddReader,
                            reinterpret_cast<LPARAM>(&presenter_));
        }
        else if (tab == 2)
        {
            DialogBoxParamW(instance_, MAKEINTRESOURCEW(IDD_ISSUE_LOAN), hwnd_, DialogIssueLoan,
                            reinterpret_cast<LPARAM>(&presenter_));
        }
        break;
    }
    case IDC_BTN_ACTION2: {
        const int tab = TabCtrl_GetCurSel(tab_);
        std::wstring err;
        if (tab == 0)
        {
            const std::int64_t bid = ListViewSelectedId(list_books_);
            if (bid == 0)
            {
                ShowError(L"Выберите строку с книгой в таблице.");
                break;
            }
            if (!presenter_.DeleteBook(bid, err))
            {
                ShowError(err.c_str());
            }
        }
        else if (tab == 1)
        {
            const std::int64_t rid = ListViewSelectedId(list_readers_);
            if (rid == 0)
            {
                ShowError(L"Выберите строку с читателем в таблице.");
                break;
            }
            if (!presenter_.DeleteReader(rid, err))
            {
                ShowError(err.c_str());
            }
        }
        else if (tab == 2)
        {
            const std::int64_t lid = ListViewSelectedId(list_loans_);
            if (lid == 0)
            {
                ShowError(L"Выберите строку выдачи в таблице.");
                break;
            }
            if (!presenter_.ReturnLoan(lid, err))
            {
                ShowError(err.c_str());
            }
        }
        break;
    }
    default:
        break;
    }
}

std::int64_t MainWindow::ListViewSelectedId(const HWND list)
{
    const int sel = ListView_GetNextItem(list, -1, LVNI_SELECTED);
    if (sel < 0)
    {
        return 0;
    }
    LVITEMW it{};
    it.mask = LVIF_PARAM;
    it.iItem = sel;
    ListView_GetItem(list, &it);
    const std::int64_t id = static_cast<std::int64_t>(it.lParam);
    if (id == static_cast<std::int64_t>(kPlaceholderRowParam))
    {
        return 0;
    }
    return id;
}

void MainWindow::InsertListEmptyHint(const HWND list, const wchar_t* message)
{
    wchar_t buf[512]{};
    wcsncpy_s(buf, message, _TRUNCATE);
    LVITEMW it{};
    it.mask = LVIF_TEXT | LVIF_PARAM;
    it.iItem = 0;
    it.iSubItem = 0;
    it.pszText = buf;
    it.lParam = kPlaceholderRowParam;
    ListView_InsertItem(list, &it);
}

void MainWindow::ShowError(const wchar_t* message)
{
    MessageBoxW(hwnd_, message, L"Учёт библиотеки", MB_OK | MB_ICONWARNING);
}

int MainWindow::GetSelectedTabIndex() const
{
    return TabCtrl_GetCurSel(tab_);
}

void MainWindow::RenderBooks(const std::vector<Book>& items)
{
    ListView_DeleteAllItems(list_books_);
    if (items.empty())
    {
        InsertListEmptyHint(list_books_, L"Пока нет книг — нажмите «Добавить книгу».");
        return;
    }
    int row = 0;
    for (const Book& b : items)
    {
        wchar_t title_buf[512]{};
        wcsncpy_s(title_buf, b.title.c_str(), _TRUNCATE);
        LVITEMW it{};
        it.mask = LVIF_TEXT | LVIF_PARAM;
        it.iItem = row;
        it.iSubItem = 0;
        it.lParam = static_cast<LPARAM>(b.id);
        it.pszText = title_buf;
        ListView_InsertItem(list_books_, &it);
        SetListCell(list_books_, row, 1, b.author);
        SetListCell(list_books_, row, 2, b.isbn);
        SetListCell(list_books_, row, 3, std::to_wstring(b.copies_total));
        SetListCell(list_books_, row, 4, std::to_wstring(b.copies_available));
        ++row;
    }
}

void MainWindow::RenderReaders(const std::vector<Reader>& items)
{
    ListView_DeleteAllItems(list_readers_);
    if (items.empty())
    {
        InsertListEmptyHint(list_readers_, L"Нет читателей — нажмите «Добавить читателя».");
        return;
    }
    int row = 0;
    for (const Reader& r : items)
    {
        wchar_t name_buf[512]{};
        wcsncpy_s(name_buf, r.full_name.c_str(), _TRUNCATE);
        LVITEMW it{};
        it.mask = LVIF_TEXT | LVIF_PARAM;
        it.iItem = row;
        it.iSubItem = 0;
        it.lParam = static_cast<LPARAM>(r.id);
        it.pszText = name_buf;
        ListView_InsertItem(list_readers_, &it);
        SetListCell(list_readers_, row, 1, r.phone);
        SetListCell(list_readers_, row, 2, r.email);
        ++row;
    }
}

void MainWindow::RenderActiveLoans(const std::vector<Loan>& items)
{
    ListView_DeleteAllItems(list_loans_);
    if (items.empty())
    {
        InsertListEmptyHint(list_loans_, L"Нет активных выдач — нажмите «Выдать книгу».");
        return;
    }
    int row = 0;
    for (const Loan& l : items)
    {
        wchar_t book_buf[512]{};
        wcsncpy_s(book_buf, l.book_title.c_str(), _TRUNCATE);
        LVITEMW it{};
        it.mask = LVIF_TEXT | LVIF_PARAM;
        it.iItem = row;
        it.iSubItem = 0;
        it.lParam = static_cast<LPARAM>(l.id);
        it.pszText = book_buf;
        ListView_InsertItem(list_loans_, &it);
        SetListCell(list_loans_, row, 1, l.reader_name);
        SetListCell(list_loans_, row, 2, l.loaned_at);
        SetListCell(list_loans_, row, 3, l.due_at);
        SetListCell(list_loans_, row, 4, L"активна");
        ++row;
    }
}

void MainWindow::RenderLoanHistory(const std::vector<Loan>& items)
{
    ListView_DeleteAllItems(list_loan_history_);
    if (items.empty())
    {
        InsertListEmptyHint(list_loan_history_, L"История пуста — после возврата книги запись появится здесь.");
        return;
    }
    int row = 0;
    for (const Loan& l : items)
    {
        wchar_t book_buf[512]{};
        wcsncpy_s(book_buf, l.book_title.c_str(), _TRUNCATE);
        LVITEMW it{};
        it.mask = LVIF_TEXT | LVIF_PARAM;
        it.iItem = row;
        it.iSubItem = 0;
        it.lParam = static_cast<LPARAM>(l.id);
        it.pszText = book_buf;
        ListView_InsertItem(list_loan_history_, &it);
        SetListCell(list_loan_history_, row, 1, l.reader_name);
        SetListCell(list_loan_history_, row, 2, l.loaned_at);
        SetListCell(list_loan_history_, row, 3, l.due_at);
        SetListCell(list_loan_history_, row, 4, l.returned_at);
        ++row;
    }
}

INT_PTR CALLBACK MainWindow::DialogAddBook(const HWND dialog, const UINT message, const WPARAM wParam, const LPARAM lParam)
{
    switch (message)
    {
    case WM_INITDIALOG:
        SetWindowLongPtrW(dialog, GWLP_USERDATA, lParam);
        return TRUE;
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK)
        {
            auto* presenter = reinterpret_cast<MainPresenter*>(GetWindowLongPtrW(dialog, GWLP_USERDATA));
            wchar_t title[512]{};
            wchar_t author[512]{};
            wchar_t isbn[256]{};
            wchar_t copies[32]{};
            GetDlgItemTextW(dialog, IDC_EDIT_B_TITLE, title, static_cast<int>(std::size(title)));
            GetDlgItemTextW(dialog, IDC_EDIT_B_AUTHOR, author, static_cast<int>(std::size(author)));
            GetDlgItemTextW(dialog, IDC_EDIT_B_ISBN, isbn, static_cast<int>(std::size(isbn)));
            GetDlgItemTextW(dialog, IDC_EDIT_B_COPIES, copies, static_cast<int>(std::size(copies)));
            int n = _wtoi(copies);
            if (n <= 0)
            {
                n = 1;
            }
            std::wstring err;
            if (!presenter->AddBook(title, author, isbn, n, err))
            {
                MessageBoxW(dialog, err.c_str(), L"Учёт библиотеки", MB_ICONWARNING);
                return TRUE;
            }
            EndDialog(dialog, IDOK);
            return TRUE;
        }
        if (LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(dialog, IDCANCEL);
            return TRUE;
        }
        break;
    default:
        break;
    }
    return FALSE;
}

INT_PTR CALLBACK MainWindow::DialogAddReader(const HWND dialog, const UINT message, const WPARAM wParam,
                                               const LPARAM lParam)
{
    switch (message)
    {
    case WM_INITDIALOG:
        SetWindowLongPtrW(dialog, GWLP_USERDATA, lParam);
        return TRUE;
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK)
        {
            auto* presenter = reinterpret_cast<MainPresenter*>(GetWindowLongPtrW(dialog, GWLP_USERDATA));
            wchar_t name[512]{};
            wchar_t phone[128]{};
            wchar_t email[256]{};
            GetDlgItemTextW(dialog, IDC_EDIT_R_NAME, name, static_cast<int>(std::size(name)));
            GetDlgItemTextW(dialog, IDC_EDIT_R_PHONE, phone, static_cast<int>(std::size(phone)));
            GetDlgItemTextW(dialog, IDC_EDIT_R_EMAIL, email, static_cast<int>(std::size(email)));
            std::wstring err;
            if (!presenter->AddReader(name, phone, email, err))
            {
                MessageBoxW(dialog, err.c_str(), L"Учёт библиотеки", MB_ICONWARNING);
                return TRUE;
            }
            EndDialog(dialog, IDOK);
            return TRUE;
        }
        if (LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(dialog, IDCANCEL);
            return TRUE;
        }
        break;
    default:
        break;
    }
    return FALSE;
}

INT_PTR CALLBACK MainWindow::DialogIssueLoan(const HWND dialog, const UINT message, const WPARAM wParam,
                                             const LPARAM lParam)
{
    switch (message)
    {
    case WM_INITDIALOG: {
        SetWindowLongPtrW(dialog, GWLP_USERDATA, lParam);
        auto* presenter = reinterpret_cast<MainPresenter*>(lParam);
        FillIdCombo(GetDlgItem(dialog, IDC_COMBO_L_BOOK), presenter->BookOptions());
        FillIdCombo(GetDlgItem(dialog, IDC_COMBO_L_READER), presenter->ReaderOptions());
        const HWND dtp = GetDlgItem(dialog, IDC_DTP_LOAN_DUE);
        SendMessageW(dtp, DTM_SETFORMATW, 0, reinterpret_cast<LPARAM>(L"yyyy'-'MM'-'dd"));
        SendMessageW(dtp, DTM_SETSYSTEMTIME, GDT_NONE, 0);
        return TRUE;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK)
        {
            auto* presenter = reinterpret_cast<MainPresenter*>(GetWindowLongPtrW(dialog, GWLP_USERDATA));
            const std::int64_t book_id = SelectedComboId(GetDlgItem(dialog, IDC_COMBO_L_BOOK));
            const std::int64_t reader_id = SelectedComboId(GetDlgItem(dialog, IDC_COMBO_L_READER));
            if (book_id == 0 || reader_id == 0)
            {
                MessageBoxW(dialog, L"Выберите книгу и читателя в списках.", L"Учёт библиотеки", MB_ICONWARNING);
                return TRUE;
            }
            wchar_t due[32]{};
            due[0] = L'\0';
            const HWND dtp = GetDlgItem(dialog, IDC_DTP_LOAN_DUE);
            SYSTEMTIME st{};
            const LRESULT gdr = SendMessageW(dtp, DTM_GETSYSTEMTIME, 0, reinterpret_cast<LPARAM>(&st));
            if (gdr == GDT_VALID)
            {
                swprintf_s(due, L"%04u-%02u-%02u", static_cast<unsigned>(st.wYear), static_cast<unsigned>(st.wMonth),
                           static_cast<unsigned>(st.wDay));
            }
            std::wstring err;
            if (!presenter->IssueLoan(book_id, reader_id, due, err))
            {
                MessageBoxW(dialog, err.c_str(), L"Учёт библиотеки", MB_ICONWARNING);
                return TRUE;
            }
            EndDialog(dialog, IDOK);
            return TRUE;
        }
        if (LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(dialog, IDCANCEL);
            return TRUE;
        }
        break;
    default:
        break;
    }
    return FALSE;
}

INT_PTR CALLBACK MainWindow::DialogAbout(const HWND dialog, const UINT message, const WPARAM wParam, const LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return TRUE;
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(dialog, LOWORD(wParam));
            return TRUE;
        }
        break;
    default:
        break;
    }
    return FALSE;
}
