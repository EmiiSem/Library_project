#pragma once

#include <cstdint>
#include <string>
#include <windows.h>

#include "presentation/IMainView.h"
#include "presentation/MainPresenter.h"

class MainWindow final : public IMainView
{
public:
    MainWindow(HINSTANCE instance, MainPresenter& presenter);

    bool Create(int nCmdShow);
    HWND Hwnd() const { return hwnd_; }

    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

private:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam);
    void OnCreate();
    void OnDestroy();
    void OnCommand(WPARAM wParam);
    void OnNotify(LPNMHDR header);
    void LayoutChildren(unsigned width, unsigned height);
    void UpdateTabUi();
    void ShowTab(int index);
    void ApplyUiFont(HWND control);
    void ApplyWindowChrome();
    void UpdateStatusBar();
    void CreateUiResources();
    void DestroyUiResources();
    void DrawToolbarActionButton(const DRAWITEMSTRUCT& dis) const;

    static INT_PTR CALLBACK DialogAddBook(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
    static INT_PTR CALLBACK DialogAddReader(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
    static INT_PTR CALLBACK DialogIssueLoan(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
    static INT_PTR CALLBACK DialogAbout(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

    void ShowError(const wchar_t* message) override;
    void RenderBooks(const std::vector<Book>& items) override;
    void RenderReaders(const std::vector<Reader>& items) override;
    void RenderActiveLoans(const std::vector<Loan>& items) override;
    void RenderLoanHistory(const std::vector<Loan>& items) override;
    int GetSelectedTabIndex() const override;

    static std::int64_t ListViewSelectedId(HWND list);
    static void InsertListEmptyHint(HWND list, const wchar_t* message);

    HINSTANCE instance_;
    MainPresenter& presenter_;
    std::wstring main_window_title_;
    HWND hwnd_ = nullptr;
    HWND headline_static_ = nullptr;
    HWND group_search_ = nullptr;
    HWND search_hint_static_ = nullptr;
    HWND tab_ = nullptr;
    HWND list_books_ = nullptr;
    HWND list_readers_ = nullptr;
    HWND list_loans_ = nullptr;
    HWND list_loan_history_ = nullptr;
    HWND edit_search_ = nullptr;
    HWND btn_action1_ = nullptr;
    HWND btn_action2_ = nullptr;
    HWND btn_action3_ = nullptr;
    HWND status_bar_ = nullptr;

    HFONT font_ui_ = nullptr;
    HFONT font_headline_ = nullptr;
    HBRUSH brush_app_ = nullptr;
    HBRUSH brush_footer_ = nullptr;
    HBRUSH brush_edit_ = nullptr;

    unsigned status_bar_height_ = 24;
};
