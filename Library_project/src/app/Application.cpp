#include "Application.h"

#include <commctrl.h>

#include "Resource.h"
#include "data/CachedLibraryRepository.h"
#include "data/SqliteApi.h"
#include "data/SqliteLibraryRepository.h"
#include "presentation/MainPresenter.h"
#include "view/MainWindow.h"

#pragma comment(lib, "comctl32.lib")

int Application::Run(HINSTANCE instance, int nCmdShow)
{
    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC =
        ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES | ICC_BAR_CLASSES | ICC_DATE_CLASSES;
    InitCommonControlsEx(&icc);

    if (!GlobalSqlite().Load())
    {
        MessageBoxW(nullptr, L"Не удалось загрузить SQLite (winsqlite3.dll).", L"Учёт библиотеки", MB_ICONERROR);
        return 1;
    }

    const std::wstring db_path = DefaultLibraryDatabasePath();
    auto sqlite = std::make_shared<SqliteLibraryRepository>(db_path);
    if (!sqlite->IsOpen())
    {
        MessageBoxW(nullptr, L"Не удалось открыть базу данных. Проверьте права на запись в каталоге профиля.",
                    L"Учёт библиотеки", MB_ICONERROR);
        return 1;
    }

    auto repository = std::make_shared<CachedLibraryRepository>(sqlite);
    MainPresenter presenter(repository);
    MainWindow main_window(instance, presenter);
    if (!main_window.Create(nCmdShow))
    {
        return 1;
    }

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
