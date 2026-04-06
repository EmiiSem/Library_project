#pragma once

#include <cstdint>
#include <string>

struct Book
{
    std::int64_t id = 0;
    std::wstring title;
    std::wstring author;
    std::wstring isbn;
    int copies_total = 0;
    int copies_available = 0;
};

struct Reader
{
    std::int64_t id = 0;
    std::wstring full_name;
    std::wstring phone;
    std::wstring email;
};

struct Loan
{
    std::int64_t id = 0;
    std::int64_t book_id = 0;
    std::int64_t reader_id = 0;
    std::wstring book_title;
    std::wstring reader_name;
    std::wstring loaned_at;
    std::wstring due_at;
    std::wstring returned_at;
};
