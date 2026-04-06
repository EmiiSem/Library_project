#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "IMainView.h"
#include "data/ILibraryRepository.h"

class MainPresenter
{
public:
    explicit MainPresenter(std::shared_ptr<ILibraryRepository> repository);

    void AttachView(IMainView* view);
    void DetachView();

    void SetSearchQuery(std::wstring query);
    void RefreshAll();

    bool AddBook(const std::wstring& title, const std::wstring& author, const std::wstring& isbn, int copies,
                 std::wstring& error);
    bool DeleteBook(std::int64_t id, std::wstring& error);

    bool AddReader(const std::wstring& full_name, const std::wstring& phone, const std::wstring& email,
                   std::wstring& error);
    bool DeleteReader(std::int64_t id, std::wstring& error);

    bool IssueLoan(std::int64_t book_id, std::int64_t reader_id, const std::wstring& due_at, std::wstring& error);
    bool ReturnLoan(std::int64_t loan_id, std::wstring& error);

    std::vector<std::pair<std::int64_t, std::wstring>> BookOptions() const;
    std::vector<std::pair<std::int64_t, std::wstring>> ReaderOptions() const;

private:
    static bool ContainsInsensitive(std::wstring_view haystack, std::wstring_view needle);
    std::vector<Book> FilterBooks(const std::vector<Book>& in) const;
    std::vector<Reader> FilterReaders(const std::vector<Reader>& in) const;
    std::vector<Loan> FilterLoans(const std::vector<Loan>& in) const;

    std::shared_ptr<ILibraryRepository> repo_;
    IMainView* view_ = nullptr;
    std::wstring search_;
};
