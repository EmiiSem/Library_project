#include "MainPresenter.h"

#include <algorithm>
#include <cwctype>

MainPresenter::MainPresenter(std::shared_ptr<ILibraryRepository> repository)
    : repo_(std::move(repository))
{
}

void MainPresenter::AttachView(IMainView* view)
{
    view_ = view;
}

void MainPresenter::DetachView()
{
    view_ = nullptr;
}

void MainPresenter::SetSearchQuery(std::wstring query)
{
    search_.swap(query);
    search_.erase(std::remove_if(search_.begin(), search_.end(),
                                 [](wchar_t c) { return c == L'\r' || c == L'\n'; }),
                  search_.end());
}

void MainPresenter::RefreshAll()
{
    if (!view_)
    {
        return;
    }
    view_->RenderBooks(FilterBooks(repo_->GetAllBooks()));
    view_->RenderReaders(FilterReaders(repo_->GetAllReaders()));

    const std::vector<Loan> all_loans = repo_->GetAllLoans();
    std::vector<Loan> active;
    std::vector<Loan> history;
    active.reserve(all_loans.size());
    history.reserve(all_loans.size());
    for (const Loan& l : all_loans)
    {
        if (l.returned_at.empty())
        {
            active.push_back(l);
        }
        else
        {
            history.push_back(l);
        }
    }
    std::sort(active.begin(), active.end(), [](const Loan& a, const Loan& b) {
        if (a.due_at != b.due_at)
        {
            return a.due_at < b.due_at;
        }
        return a.id > b.id;
    });
    std::sort(history.begin(), history.end(), [](const Loan& a, const Loan& b) {
        if (a.returned_at != b.returned_at)
        {
            return a.returned_at > b.returned_at;
        }
        return a.id > b.id;
    });
    view_->RenderActiveLoans(FilterLoans(active));
    view_->RenderLoanHistory(FilterLoans(history));
}

bool MainPresenter::AddBook(const std::wstring& title, const std::wstring& author, const std::wstring& isbn,
                            int copies, std::wstring& error)
{
    if (!repo_->AddBook(title, author, isbn, copies, error))
    {
        return false;
    }
    RefreshAll();
    return true;
}

bool MainPresenter::DeleteBook(std::int64_t id, std::wstring& error)
{
    if (!repo_->DeleteBook(id, error))
    {
        return false;
    }
    RefreshAll();
    return true;
}

bool MainPresenter::AddReader(const std::wstring& full_name, const std::wstring& phone, const std::wstring& email,
                              std::wstring& error)
{
    if (!repo_->AddReader(full_name, phone, email, error))
    {
        return false;
    }
    RefreshAll();
    return true;
}

bool MainPresenter::DeleteReader(std::int64_t id, std::wstring& error)
{
    if (!repo_->DeleteReader(id, error))
    {
        return false;
    }
    RefreshAll();
    return true;
}

bool MainPresenter::IssueLoan(std::int64_t book_id, std::int64_t reader_id, const std::wstring& due_at,
                              std::wstring& error)
{
    if (!repo_->IssueLoan(book_id, reader_id, due_at, error))
    {
        return false;
    }
    RefreshAll();
    return true;
}

bool MainPresenter::ReturnLoan(std::int64_t loan_id, std::wstring& error)
{
    if (!repo_->ReturnLoan(loan_id, error))
    {
        return false;
    }
    RefreshAll();
    return true;
}

std::vector<std::pair<std::int64_t, std::wstring>> MainPresenter::BookOptions() const
{
    std::vector<std::pair<std::int64_t, std::wstring>> out;
    for (const Book& b : repo_->GetAllBooks())
    {
        if (b.copies_available > 0)
        {
            out.push_back({b.id, b.title + L" — " + b.author + L" (дост.: " + std::to_wstring(b.copies_available) + L")"});
        }
    }
    return out;
}

std::vector<std::pair<std::int64_t, std::wstring>> MainPresenter::ReaderOptions() const
{
    std::vector<std::pair<std::int64_t, std::wstring>> out;
    for (const Reader& r : repo_->GetAllReaders())
    {
        out.push_back({r.id, r.full_name});
    }
    return out;
}

bool MainPresenter::ContainsInsensitive(std::wstring_view haystack, std::wstring_view needle)
{
    if (needle.empty())
    {
        return true;
    }
    std::wstring h(haystack.begin(), haystack.end());
    std::wstring n(needle.begin(), needle.end());
    const auto lower = [](wchar_t ch) {
        return static_cast<wchar_t>(std::towlower(static_cast<wint_t>(ch)));
    };
    std::transform(h.begin(), h.end(), h.begin(), lower);
    std::transform(n.begin(), n.end(), n.begin(), lower);
    return h.find(n) != std::wstring::npos;
}

std::vector<Book> MainPresenter::FilterBooks(const std::vector<Book>& in) const
{
    if (search_.empty())
    {
        return in;
    }
    std::vector<Book> out;
    for (const Book& b : in)
    {
        if (ContainsInsensitive(b.title, search_) || ContainsInsensitive(b.author, search_) ||
            ContainsInsensitive(b.isbn, search_))
        {
            out.push_back(b);
        }
    }
    return out;
}

std::vector<Reader> MainPresenter::FilterReaders(const std::vector<Reader>& in) const
{
    if (search_.empty())
    {
        return in;
    }
    std::vector<Reader> out;
    for (const Reader& r : in)
    {
        if (ContainsInsensitive(r.full_name, search_) || ContainsInsensitive(r.phone, search_) ||
            ContainsInsensitive(r.email, search_))
        {
            out.push_back(r);
        }
    }
    return out;
}

std::vector<Loan> MainPresenter::FilterLoans(const std::vector<Loan>& in) const
{
    if (search_.empty())
    {
        return in;
    }
    std::vector<Loan> out;
    for (const Loan& l : in)
    {
        if (ContainsInsensitive(l.book_title, search_) || ContainsInsensitive(l.reader_name, search_) ||
            ContainsInsensitive(l.loaned_at, search_) || ContainsInsensitive(l.due_at, search_) ||
            ContainsInsensitive(l.returned_at, search_))
        {
            out.push_back(l);
        }
    }
    return out;
}
