#include "CachedLibraryRepository.h"

CachedLibraryRepository::CachedLibraryRepository(std::shared_ptr<ILibraryRepository> inner)
    : inner_(std::move(inner))
{
}

void CachedLibraryRepository::InvalidateBooks()
{
    books_.reset();
}

void CachedLibraryRepository::InvalidateReaders()
{
    readers_.reset();
}

void CachedLibraryRepository::InvalidateLoans()
{
    loans_.reset();
}

void CachedLibraryRepository::InvalidateAll()
{
    books_.reset();
    readers_.reset();
    loans_.reset();
}

std::vector<Book> CachedLibraryRepository::GetAllBooks()
{
    if (!books_)
    {
        books_ = inner_->GetAllBooks();
    }
    return *books_;
}

std::vector<Reader> CachedLibraryRepository::GetAllReaders()
{
    if (!readers_)
    {
        readers_ = inner_->GetAllReaders();
    }
    return *readers_;
}

std::vector<Loan> CachedLibraryRepository::GetAllLoans()
{
    if (!loans_)
    {
        loans_ = inner_->GetAllLoans();
    }
    return *loans_;
}

bool CachedLibraryRepository::AddBook(const std::wstring& title, const std::wstring& author, const std::wstring& isbn,
                                      int copies, std::wstring& error)
{
    if (!inner_->AddBook(title, author, isbn, copies, error))
    {
        return false;
    }
    InvalidateBooks();
    return true;
}

bool CachedLibraryRepository::DeleteBook(std::int64_t id, std::wstring& error)
{
    if (!inner_->DeleteBook(id, error))
    {
        return false;
    }
    InvalidateBooks();
    InvalidateLoans();
    return true;
}

bool CachedLibraryRepository::AddReader(const std::wstring& full_name, const std::wstring& phone,
                                      const std::wstring& email, std::wstring& error)
{
    if (!inner_->AddReader(full_name, phone, email, error))
    {
        return false;
    }
    InvalidateReaders();
    return true;
}

bool CachedLibraryRepository::DeleteReader(std::int64_t id, std::wstring& error)
{
    if (!inner_->DeleteReader(id, error))
    {
        return false;
    }
    InvalidateReaders();
    InvalidateLoans();
    return true;
}

bool CachedLibraryRepository::IssueLoan(std::int64_t book_id, std::int64_t reader_id, const std::wstring& due_at,
                                      std::wstring& error)
{
    if (!inner_->IssueLoan(book_id, reader_id, due_at, error))
    {
        return false;
    }
    InvalidateBooks();
    InvalidateLoans();
    return true;
}

bool CachedLibraryRepository::ReturnLoan(std::int64_t loan_id, std::wstring& error)
{
    if (!inner_->ReturnLoan(loan_id, error))
    {
        return false;
    }
    InvalidateBooks();
    InvalidateLoans();
    return true;
}
