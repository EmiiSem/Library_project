#include "SqliteLibraryRepository.h"

#include <cstdio>
#include <memory>
#include <shlobj.h>
#include <shlwapi.h>

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")

struct sqlite3_stmt;

namespace
{
constexpr int kSqliteOk = 0;
constexpr int kSqliteRow = 100;
constexpr int kSqliteDone = 101;
constexpr int kOpenReadWrite = 0x00000002;
constexpr int kOpenCreate = 0x00000004;

void (*const kSqliteTransient)(void*) = reinterpret_cast<void (*)(void*)>(-1);

struct StmtCloser
{
    SqliteApi* api = nullptr;
    void operator()(sqlite3_stmt* s) const
    {
        if (s && api)
        {
            api->finalize(s);
        }
    }
};

using StmtPtr = std::unique_ptr<sqlite3_stmt, StmtCloser>;

StmtPtr Prepare(SqliteApi& api, sqlite3* db, const char* sql, std::wstring& error)
{
    sqlite3_stmt* raw = nullptr;
    const int rc = api.prepare_v2(db, sql, -1, &raw, nullptr);
    StmtCloser closer{&api};
    if (rc != kSqliteOk)
    {
        error = SqliteLibraryRepository::Utf8ToWide(db ? api.errmsg(db) : "sqlite");
        return StmtPtr(nullptr, closer);
    }
    return StmtPtr(raw, closer);
}
} // namespace

std::wstring DefaultLibraryDatabasePath()
{
    wchar_t base[MAX_PATH]{};
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, base)))
    {
        return L"library.db";
    }
    PathAppendW(base, L"LibraryProject");
    CreateDirectoryW(base, nullptr);
    PathAppendW(base, L"library.db");
    return std::wstring(base);
}

std::string SqliteLibraryRepository::WideToUtf8(std::wstring_view w)
{
    if (w.empty())
    {
        return {};
    }
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0)
    {
        return {};
    }
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), n, nullptr, nullptr);
    return out;
}

std::wstring SqliteLibraryRepository::Utf8ToWide(const char* u8)
{
    if (!u8 || !*u8)
    {
        return {};
    }
    const int n = MultiByteToWideChar(CP_UTF8, 0, u8, -1, nullptr, 0);
    if (n <= 1)
    {
        return {};
    }
    std::wstring out(static_cast<size_t>(n - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, u8, -1, out.data(), n);
    return out;
}

SqliteLibraryRepository::SqliteLibraryRepository(std::wstring db_path)
    : api_(GlobalSqlite())
{
    if (!api_.Load())
    {
        return;
    }

    const std::string path_u8 = WideToUtf8(db_path);
    const int rc = api_.open_v2(path_u8.c_str(), &db_, kOpenReadWrite | kOpenCreate, nullptr);
    if (rc != kSqliteOk || !db_)
    {
        db_ = nullptr;
        return;
    }

    std::wstring err;
    static const char* kSchema = R"SQL(
PRAGMA journal_mode=WAL;
PRAGMA foreign_keys=ON;
CREATE TABLE IF NOT EXISTS books (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  title TEXT NOT NULL,
  author TEXT NOT NULL,
  isbn TEXT NOT NULL DEFAULT '',
  copies_total INTEGER NOT NULL DEFAULT 1,
  copies_available INTEGER NOT NULL DEFAULT 1
);
CREATE TABLE IF NOT EXISTS readers (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  full_name TEXT NOT NULL,
  phone TEXT NOT NULL DEFAULT '',
  email TEXT NOT NULL DEFAULT ''
);
CREATE TABLE IF NOT EXISTS loans (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  book_id INTEGER NOT NULL,
  reader_id INTEGER NOT NULL,
  loaned_at TEXT NOT NULL,
  due_at TEXT NOT NULL DEFAULT '',
  returned_at TEXT NOT NULL DEFAULT '',
  FOREIGN KEY(book_id) REFERENCES books(id) ON DELETE RESTRICT,
  FOREIGN KEY(reader_id) REFERENCES readers(id) ON DELETE RESTRICT
);
CREATE INDEX IF NOT EXISTS idx_loans_book ON loans(book_id);
CREATE INDEX IF NOT EXISTS idx_loans_reader ON loans(reader_id);
CREATE INDEX IF NOT EXISTS idx_loans_active ON loans(returned_at);
)SQL";

    if (!Exec(kSchema, err))
    {
        api_.close(db_);
        db_ = nullptr;
    }
}

SqliteLibraryRepository::~SqliteLibraryRepository()
{
    if (db_)
    {
        api_.close(db_);
        db_ = nullptr;
    }
}

bool SqliteLibraryRepository::Exec(const char* sql, std::wstring& error)
{
    char* msg = nullptr;
    const int rc = api_.exec(db_, sql, nullptr, nullptr, &msg);
    if (rc != kSqliteOk)
    {
        error = Utf8ToWide(msg ? msg : api_.errmsg(db_));
        if (msg)
        {
            // winsqlite3 may expose sqlite3_free; without it, small leak on error path only
        }
        return false;
    }
    return true;
}

std::vector<Book> SqliteLibraryRepository::GetAllBooks()
{
    std::vector<Book> out;
    std::wstring err;
    auto st = Prepare(api_, db_,
                      "SELECT id, title, author, isbn, copies_total, copies_available FROM books ORDER BY title;", err);
    if (!st)
    {
        return out;
    }
    while (api_.step(st.get()) == kSqliteRow)
    {
        Book b;
        b.id = api_.column_int64(st.get(), 0);
        b.title = Utf8ToWide(reinterpret_cast<const char*>(api_.column_text(st.get(), 1)));
        b.author = Utf8ToWide(reinterpret_cast<const char*>(api_.column_text(st.get(), 2)));
        b.isbn = Utf8ToWide(reinterpret_cast<const char*>(api_.column_text(st.get(), 3)));
        b.copies_total = static_cast<int>(api_.column_int64(st.get(), 4));
        b.copies_available = static_cast<int>(api_.column_int64(st.get(), 5));
        out.push_back(std::move(b));
    }
    return out;
}

std::vector<Reader> SqliteLibraryRepository::GetAllReaders()
{
    std::vector<Reader> out;
    std::wstring err;
    auto st = Prepare(api_, db_,
                      "SELECT id, full_name, phone, email FROM readers ORDER BY full_name;", err);
    if (!st)
    {
        return out;
    }
    while (api_.step(st.get()) == kSqliteRow)
    {
        Reader r;
        r.id = api_.column_int64(st.get(), 0);
        r.full_name = Utf8ToWide(reinterpret_cast<const char*>(api_.column_text(st.get(), 1)));
        r.phone = Utf8ToWide(reinterpret_cast<const char*>(api_.column_text(st.get(), 2)));
        r.email = Utf8ToWide(reinterpret_cast<const char*>(api_.column_text(st.get(), 3)));
        out.push_back(std::move(r));
    }
    return out;
}

std::vector<Loan> SqliteLibraryRepository::GetAllLoans()
{
    std::vector<Loan> out;
    std::wstring err;
    auto st = Prepare(api_, db_,
                      "SELECT l.id, l.book_id, l.reader_id, b.title, r.full_name, l.loaned_at, l.due_at, l.returned_at "
                      "FROM loans l "
                      "JOIN books b ON b.id = l.book_id "
                      "JOIN readers r ON r.id = l.reader_id "
                      "ORDER BY l.id DESC;",
                      err);
    if (!st)
    {
        return out;
    }
    while (api_.step(st.get()) == kSqliteRow)
    {
        Loan l;
        l.id = api_.column_int64(st.get(), 0);
        l.book_id = api_.column_int64(st.get(), 1);
        l.reader_id = api_.column_int64(st.get(), 2);
        l.book_title = Utf8ToWide(reinterpret_cast<const char*>(api_.column_text(st.get(), 3)));
        l.reader_name = Utf8ToWide(reinterpret_cast<const char*>(api_.column_text(st.get(), 4)));
        l.loaned_at = Utf8ToWide(reinterpret_cast<const char*>(api_.column_text(st.get(), 5)));
        l.due_at = Utf8ToWide(reinterpret_cast<const char*>(api_.column_text(st.get(), 6)));
        l.returned_at = Utf8ToWide(reinterpret_cast<const char*>(api_.column_text(st.get(), 7)));
        out.push_back(std::move(l));
    }
    return out;
}

bool SqliteLibraryRepository::AddBook(const std::wstring& title, const std::wstring& author, const std::wstring& isbn,
                                      int copies, std::wstring& error)
{
    if (!db_)
    {
        error = L"База данных недоступна.";
        return false;
    }
    if (title.empty() || author.empty())
    {
        error = L"Заполните название и автора.";
        return false;
    }
    if (copies < 1)
    {
        error = L"Количество экземпляров должно быть не меньше 1.";
        return false;
    }

    auto st = Prepare(api_, db_,
                      "INSERT INTO books(title, author, isbn, copies_total, copies_available) VALUES(?,?,?,?,?);", error);
    if (!st)
    {
        return false;
    }

    const std::string t = WideToUtf8(title);
    const std::string a = WideToUtf8(author);
    const std::string i = WideToUtf8(isbn);

    if (api_.bind_text(st.get(), 1, t.c_str(), static_cast<int>(t.size()), kSqliteTransient) != kSqliteOk ||
        api_.bind_text(st.get(), 2, a.c_str(), static_cast<int>(a.size()), kSqliteTransient) != kSqliteOk ||
        api_.bind_text(st.get(), 3, i.c_str(), static_cast<int>(i.size()), kSqliteTransient) != kSqliteOk ||
        api_.bind_int64(st.get(), 4, copies) != kSqliteOk || api_.bind_int64(st.get(), 5, copies) != kSqliteOk)
    {
        error = Utf8ToWide(api_.errmsg(db_));
        return false;
    }

    if (api_.step(st.get()) != kSqliteDone)
    {
        error = Utf8ToWide(api_.errmsg(db_));
        return false;
    }
    return true;
}

bool SqliteLibraryRepository::DeleteBook(std::int64_t id, std::wstring& error)
{
    if (!db_)
    {
        error = L"База данных недоступна.";
        return false;
    }
    auto st = Prepare(
        api_, db_,
        "SELECT COUNT(1) FROM loans WHERE book_id=? AND returned_at='';", error);
    if (!st)
    {
        return false;
    }
    if (api_.bind_int64(st.get(), 1, id) != kSqliteOk)
    {
        error = Utf8ToWide(api_.errmsg(db_));
        return false;
    }
    if (api_.step(st.get()) != kSqliteRow)
    {
        error = L"Не удалось проверить выдачи.";
        return false;
    }
    if (api_.column_int64(st.get(), 0) > 0)
    {
        error = L"Нельзя удалить книгу с активной выдачей.";
        return false;
    }

    if (!Exec("BEGIN IMMEDIATE;", error))
    {
        return false;
    }

    auto del_loans = Prepare(api_, db_, "DELETE FROM loans WHERE book_id=?;", error);
    if (!del_loans)
    {
        Exec("ROLLBACK;", error);
        return false;
    }
    if (api_.bind_int64(del_loans.get(), 1, id) != kSqliteOk ||
        api_.step(del_loans.get()) != kSqliteDone)
    {
        error = Utf8ToWide(api_.errmsg(db_));
        Exec("ROLLBACK;", error);
        return false;
    }

    auto del = Prepare(api_, db_, "DELETE FROM books WHERE id=?;", error);
    if (!del)
    {
        Exec("ROLLBACK;", error);
        return false;
    }
    if (api_.bind_int64(del.get(), 1, id) != kSqliteOk || api_.step(del.get()) != kSqliteDone)
    {
        error = Utf8ToWide(api_.errmsg(db_));
        Exec("ROLLBACK;", error);
        return false;
    }

    if (!Exec("COMMIT;", error))
    {
        return false;
    }
    return true;
}

bool SqliteLibraryRepository::AddReader(const std::wstring& full_name, const std::wstring& phone,
                                      const std::wstring& email, std::wstring& error)
{
    if (!db_)
    {
        error = L"База данных недоступна.";
        return false;
    }
    if (full_name.empty())
    {
        error = L"Укажите ФИО читателя.";
        return false;
    }

    auto st =
        Prepare(api_, db_, "INSERT INTO readers(full_name, phone, email) VALUES(?,?,?);",
                error);
    if (!st)
    {
        return false;
    }

    const std::string n = WideToUtf8(full_name);
    const std::string p = WideToUtf8(phone);
    const std::string e = WideToUtf8(email);

    if (api_.bind_text(st.get(), 1, n.c_str(), static_cast<int>(n.size()), kSqliteTransient) != kSqliteOk ||
        api_.bind_text(st.get(), 2, p.c_str(), static_cast<int>(p.size()), kSqliteTransient) != kSqliteOk ||
        api_.bind_text(st.get(), 3, e.c_str(), static_cast<int>(e.size()), kSqliteTransient) != kSqliteOk)
    {
        error = Utf8ToWide(api_.errmsg(db_));
        return false;
    }

    if (api_.step(st.get()) != kSqliteDone)
    {
        error = Utf8ToWide(api_.errmsg(db_));
        return false;
    }
    return true;
}

bool SqliteLibraryRepository::DeleteReader(std::int64_t id, std::wstring& error)
{
    if (!db_)
    {
        error = L"База данных недоступна.";
        return false;
    }
    auto st = Prepare(
        api_, db_,
        "SELECT COUNT(1) FROM loans WHERE reader_id=? AND returned_at='';", error);
    if (!st)
    {
        return false;
    }
    if (api_.bind_int64(st.get(), 1, id) != kSqliteOk)
    {
        error = Utf8ToWide(api_.errmsg(db_));
        return false;
    }
    if (api_.step(st.get()) != kSqliteRow)
    {
        error = L"Не удалось проверить выдачи.";
        return false;
    }
    if (api_.column_int64(st.get(), 0) > 0)
    {
        error = L"Нельзя удалить читателя с активной выдачей.";
        return false;
    }

    if (!Exec("BEGIN IMMEDIATE;", error))
    {
        return false;
    }

    auto del_loans = Prepare(api_, db_, "DELETE FROM loans WHERE reader_id=?;", error);
    if (!del_loans)
    {
        Exec("ROLLBACK;", error);
        return false;
    }
    if (api_.bind_int64(del_loans.get(), 1, id) != kSqliteOk ||
        api_.step(del_loans.get()) != kSqliteDone)
    {
        error = Utf8ToWide(api_.errmsg(db_));
        Exec("ROLLBACK;", error);
        return false;
    }

    auto del = Prepare(api_, db_, "DELETE FROM readers WHERE id=?;", error);
    if (!del)
    {
        Exec("ROLLBACK;", error);
        return false;
    }
    if (api_.bind_int64(del.get(), 1, id) != kSqliteOk || api_.step(del.get()) != kSqliteDone)
    {
        error = Utf8ToWide(api_.errmsg(db_));
        Exec("ROLLBACK;", error);
        return false;
    }

    if (!Exec("COMMIT;", error))
    {
        return false;
    }
    return true;
}

bool SqliteLibraryRepository::IssueLoan(std::int64_t book_id, std::int64_t reader_id, const std::wstring& due_at,
                                        std::wstring& error)
{
    if (!db_)
    {
        error = L"База данных недоступна.";
        return false;
    }

    if (!Exec("BEGIN IMMEDIATE;", error))
    {
        return false;
    }

    auto book = Prepare(api_, db_,
                        "SELECT copies_available FROM books WHERE id=?;", error);
    if (!book || api_.bind_int64(book.get(), 1, book_id) != kSqliteOk || api_.step(book.get()) != kSqliteRow)
    {
        error = L"Книга не найдена.";
        Exec("ROLLBACK;", error);
        return false;
    }
    const int available = static_cast<int>(api_.column_int64(book.get(), 0));
    if (available <= 0)
    {
        error = L"Нет доступных экземпляров.";
        Exec("ROLLBACK;", error);
        return false;
    }

    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t loaned[64]{};
    swprintf_s(loaned, L"%04u-%02u-%02u", static_cast<unsigned>(st.wYear), static_cast<unsigned>(st.wMonth),
               static_cast<unsigned>(st.wDay));

    auto ins = Prepare(
        api_, db_,
        "INSERT INTO loans(book_id, reader_id, loaned_at, due_at, returned_at) VALUES(?,?,?,?, '');", error);
    if (!ins)
    {
        Exec("ROLLBACK;", error);
        return false;
    }

    const std::string loaned_u8 = WideToUtf8(loaned);
    const std::string due_u8 = WideToUtf8(due_at);

    if (api_.bind_int64(ins.get(), 1, book_id) != kSqliteOk || api_.bind_int64(ins.get(), 2, reader_id) != kSqliteOk ||
        api_.bind_text(ins.get(), 3, loaned_u8.c_str(), static_cast<int>(loaned_u8.size()), kSqliteTransient) !=
            kSqliteOk ||
        api_.bind_text(ins.get(), 4, due_u8.c_str(), static_cast<int>(due_u8.size()), kSqliteTransient) != kSqliteOk)
    {
        error = Utf8ToWide(api_.errmsg(db_));
        Exec("ROLLBACK;", error);
        return false;
    }
    if (api_.step(ins.get()) != kSqliteDone)
    {
        error = Utf8ToWide(api_.errmsg(db_));
        Exec("ROLLBACK;", error);
        return false;
    }

    auto upd = Prepare(api_, db_,
                       "UPDATE books SET copies_available = copies_available - 1 WHERE id=? AND copies_available > 0;",
                       error);
    if (!upd || api_.bind_int64(upd.get(), 1, book_id) != kSqliteOk || api_.step(upd.get()) != kSqliteDone ||
        api_.changes(db_) != 1)
    {
        error = L"Не удалось обновить остаток книг.";
        Exec("ROLLBACK;", error);
        return false;
    }

    if (!Exec("COMMIT;", error))
    {
        return false;
    }
    return true;
}

bool SqliteLibraryRepository::ReturnLoan(std::int64_t loan_id, std::wstring& error)
{
    if (!db_)
    {
        error = L"База данных недоступна.";
        return false;
    }

    if (!Exec("BEGIN IMMEDIATE;", error))
    {
        return false;
    }

    auto q = Prepare(api_, db_,
                     "SELECT book_id, returned_at FROM loans WHERE id=?;", error);
    if (!q || api_.bind_int64(q.get(), 1, loan_id) != kSqliteOk || api_.step(q.get()) != kSqliteRow)
    {
        error = L"Выдача не найдена.";
        Exec("ROLLBACK;", error);
        return false;
    }
    const std::int64_t book_id = api_.column_int64(q.get(), 0);
    const std::wstring returned_existing = Utf8ToWide(reinterpret_cast<const char*>(api_.column_text(q.get(), 1)));
    if (!returned_existing.empty())
    {
        error = L"Книга уже возвращена по этой записи.";
        Exec("ROLLBACK;", error);
        return false;
    }

    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t ret[64]{};
    swprintf_s(ret, L"%04u-%02u-%02u", static_cast<unsigned>(st.wYear), static_cast<unsigned>(st.wMonth),
               static_cast<unsigned>(st.wDay));
    const std::string ret_u8 = WideToUtf8(ret);

    auto up = Prepare(api_, db_,
                      "UPDATE loans SET returned_at=? WHERE id=? AND returned_at='';", error);
    if (!up || api_.bind_text(up.get(), 1, ret_u8.c_str(), static_cast<int>(ret_u8.size()), kSqliteTransient) !=
                   kSqliteOk ||
        api_.bind_int64(up.get(), 2, loan_id) != kSqliteOk || api_.step(up.get()) != kSqliteDone ||
        api_.changes(db_) != 1)
    {
        error = L"Не удалось закрыть выдачу.";
        Exec("ROLLBACK;", error);
        return false;
    }

    auto inc = Prepare(api_, db_,
                       "UPDATE books SET copies_available = MIN(copies_total, copies_available + 1) WHERE id=?;", error);
    if (!inc || api_.bind_int64(inc.get(), 1, book_id) != kSqliteOk || api_.step(inc.get()) != kSqliteDone)
    {
        error = L"Не удалось вернуть экземпляр на склад.";
        Exec("ROLLBACK;", error);
        return false;
    }

    if (!Exec("COMMIT;", error))
    {
        return false;
    }
    return true;
}
