#pragma once

#include <memory>
#include <optional>

#include "ILibraryRepository.h"

class CachedLibraryRepository final : public ILibraryRepository
{
public:
    explicit CachedLibraryRepository(std::shared_ptr<ILibraryRepository> inner);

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

    void InvalidateAll();

private:
    void InvalidateBooks();
    void InvalidateReaders();
    void InvalidateLoans();

    std::shared_ptr<ILibraryRepository> inner_;
    std::optional<std::vector<Book>> books_;
    std::optional<std::vector<Reader>> readers_;
    std::optional<std::vector<Loan>> loans_;
};
