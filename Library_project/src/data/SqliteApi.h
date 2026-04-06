#pragma once

#include <cstdint>
#include <windows.h>

struct sqlite3;
struct sqlite3_stmt;

using SqliteInt64 = std::int64_t;

struct SqliteApi
{
    HMODULE dll = nullptr;

    int (*open_v2)(const char* filename, sqlite3** ppDb, int flags, const char* zVfs) = nullptr;
    int (*close)(sqlite3*) = nullptr;
    int (*exec)(sqlite3*, const char* sql, int (*callback)(void*, int, char**, char**), void*, char** errmsg) = nullptr;
    const char* (*errmsg)(sqlite3*) = nullptr;
    int (*prepare_v2)(sqlite3*, const char* zSql, int nByte, sqlite3_stmt** ppStmt, const char** pzTail) = nullptr;
    int (*finalize)(sqlite3_stmt* pStmt) = nullptr;
    int (*step)(sqlite3_stmt*) = nullptr;
    int (*reset)(sqlite3_stmt* pStmt) = nullptr;
    int (*bind_int64)(sqlite3_stmt*, int, SqliteInt64) = nullptr;
    int (*bind_text)(sqlite3_stmt*, int, const char*, int n, void (*xDel)(void*)) = nullptr;
    SqliteInt64 (*column_int64)(sqlite3_stmt*, int iCol) = nullptr;
    const unsigned char* (*column_text)(sqlite3_stmt*, int iCol) = nullptr;
    SqliteInt64 (*last_insert_rowid)(sqlite3*) = nullptr;
    int (*changes)(sqlite3*) = nullptr;

    bool Load();
    void Unload();
};

SqliteApi& GlobalSqlite();
