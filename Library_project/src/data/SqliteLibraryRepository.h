#pragma once

#include <memory>
#include <string>

#include "ILibraryRepository.h"
#include "SqliteApi.h"

struct sqlite3;

class SqliteLibraryRepository final : public ILibraryRepository
{
public:
    explicit SqliteLibraryRepository(std::wstring db_path);
    ~SqliteLibraryRepository() override;

    bool IsOpen() const { return db_ != nullptr; }

    SqliteLibraryRepository(const SqliteLibraryRepository&) = delete;
    SqliteLibraryRepository& operator=(const SqliteLibraryRepository&) = delete;

    std::vector<Book> GetAllBooks() override;
    std::vector<Reader> GetAllReaders() override;
    std::vector<Loan> GetAllLoans() override;

    bool AddBook(const std::wstring& title, const std::wstring& author, const std::wstring& isbn, int copies,
                 std::wstring& error) override;
    bool DeleteBook(std::int64_t id, std::wstring& error) override;

    bool AddReader(const std::wstring& full_name, const std::wstring& phone, const std::wstring& email,
                   std::wstring& error) override;
    bool DeleteReader(std::int64_t id, std::wstring& error) override;

    bool IssueLoan(std::int64_t book_id, std::int64_t reader_id, const std::wstring& due_at,
                   std::wstring& error) override;
    bool ReturnLoan(std::int64_t loan_id, std::wstring& error) override;

    static std::wstring Utf8ToWide(const char* u8);

private:
    bool Exec(const char* sql, std::wstring& error);
    static std::string WideToUtf8(std::wstring_view w);

    SqliteApi& api_;
    sqlite3* db_ = nullptr;
};

std::wstring DefaultLibraryDatabasePath();
