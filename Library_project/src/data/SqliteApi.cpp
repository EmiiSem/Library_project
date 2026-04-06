#include "SqliteApi.h"

#include <cstring>

namespace
{
SqliteApi g_sqlite;
}

SqliteApi& GlobalSqlite()
{
    return g_sqlite;
}

template <typename Fn>
static bool LoadFn(HMODULE dll, Fn& out, const char* name)
{
    FARPROC p = GetProcAddress(dll, name);
    if (!p)
    {
        return false;
    }
    out = reinterpret_cast<Fn>(p);
    return true;
}

bool SqliteApi::Load()
{
    if (dll)
    {
        return true;
    }

    dll = LoadLibraryW(L"winsqlite3.dll");
    if (!dll)
    {
        dll = LoadLibraryW(L"sqlite3.dll");
    }
    if (!dll)
    {
        return false;
    }

    using OpenV2 = int (*)(const char*, sqlite3**, int, const char*);
    using Close = int (*)(sqlite3*);
    using Exec = int (*)(sqlite3*, const char*, int (*)(void*, int, char**, char**), void*, char**);
    using Errmsg = const char* (*)(sqlite3*);
    using PrepareV2 = int (*)(sqlite3*, const char*, int, sqlite3_stmt**, const char**);
    using Finalize = int (*)(sqlite3_stmt*);
    using Step = int (*)(sqlite3_stmt*);
    using Reset = int (*)(sqlite3_stmt*);
    using BindInt64 = int (*)(sqlite3_stmt*, int, SqliteInt64);
    using BindText = int (*)(sqlite3_stmt*, int, const char*, int, void (*)(void*));
    using ColumnInt64 = SqliteInt64 (*)(sqlite3_stmt*, int);
    using ColumnText = const unsigned char* (*)(sqlite3_stmt*, int);
    using LastInsertRowid = SqliteInt64 (*)(sqlite3*);
    using Changes = int (*)(sqlite3*);

    OpenV2 open_v2_fn{};
    Close close_fn{};
    Exec exec_fn{};
    Errmsg errmsg_fn{};
    PrepareV2 prepare_fn{};
    Finalize finalize_fn{};
    Step step_fn{};
    Reset reset_fn{};
    BindInt64 bind_int64_fn{};
    BindText bind_text_fn{};
    ColumnInt64 column_int64_fn{};
    ColumnText column_text_fn{};
    LastInsertRowid last_row_fn{};
    Changes changes_fn{};

    if (!LoadFn(dll, open_v2_fn, "sqlite3_open_v2") || !LoadFn(dll, close_fn, "sqlite3_close") ||
        !LoadFn(dll, exec_fn, "sqlite3_exec") || !LoadFn(dll, errmsg_fn, "sqlite3_errmsg") ||
        !LoadFn(dll, prepare_fn, "sqlite3_prepare_v2") || !LoadFn(dll, finalize_fn, "sqlite3_finalize") ||
        !LoadFn(dll, step_fn, "sqlite3_step") || !LoadFn(dll, reset_fn, "sqlite3_reset") ||
        !LoadFn(dll, bind_int64_fn, "sqlite3_bind_int64") || !LoadFn(dll, bind_text_fn, "sqlite3_bind_text") ||
        !LoadFn(dll, column_int64_fn, "sqlite3_column_int64") || !LoadFn(dll, column_text_fn, "sqlite3_column_text") ||
        !LoadFn(dll, last_row_fn, "sqlite3_last_insert_rowid") || !LoadFn(dll, changes_fn, "sqlite3_changes"))
    {
        Unload();
        return false;
    }

    open_v2 = open_v2_fn;
    close = close_fn;
    exec = exec_fn;
    errmsg = errmsg_fn;
    prepare_v2 = prepare_fn;
    finalize = finalize_fn;
    step = step_fn;
    reset = reset_fn;
    bind_int64 = bind_int64_fn;
    bind_text = bind_text_fn;
    column_int64 = column_int64_fn;
    column_text = column_text_fn;
    last_insert_rowid = last_row_fn;
    changes = changes_fn;

    return true;
}

void SqliteApi::Unload()
{
    if (dll)
    {
        FreeLibrary(dll);
        dll = nullptr;
    }
    open_v2 = nullptr;
    close = nullptr;
    exec = nullptr;
    errmsg = nullptr;
    prepare_v2 = nullptr;
    finalize = nullptr;
    step = nullptr;
    reset = nullptr;
    bind_int64 = nullptr;
    bind_text = nullptr;
    column_int64 = nullptr;
    column_text = nullptr;
    last_insert_rowid = nullptr;
    changes = nullptr;
}
