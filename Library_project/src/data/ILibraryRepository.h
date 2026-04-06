#pragma once

#include <string>
#include <vector>

#include "model/Entities.h"

class ILibraryRepository
{
public:
    virtual ~ILibraryRepository() = default;

    virtual std::vector<Book> GetAllBooks() = 0;
    virtual std::vector<Reader> GetAllReaders() = 0;
    virtual std::vector<Loan> GetAllLoans() = 0;

    virtual bool AddBook(const std::wstring& title, const std::wstring& author, const std::wstring& isbn, int copies,
                         std::wstring& error) = 0;
    virtual bool DeleteBook(std::int64_t id, std::wstring& error) = 0;

    virtual bool AddReader(const std::wstring& full_name, const std::wstring& phone, const std::wstring& email,
                           std::wstring& error) = 0;
    virtual bool DeleteReader(std::int64_t id, std::wstring& error) = 0;

    virtual bool IssueLoan(std::int64_t book_id, std::int64_t reader_id, const std::wstring& due_at,
                           std::wstring& error) = 0;
    virtual bool ReturnLoan(std::int64_t loan_id, std::wstring& error) = 0;
};
