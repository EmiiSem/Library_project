#pragma once

#include <string>
#include <vector>

#include "model/Entities.h"

class IMainView
{
public:
    virtual ~IMainView() = default;

    virtual void ShowError(const wchar_t* message) = 0;
    virtual void RenderBooks(const std::vector<Book>& items) = 0;
    virtual void RenderReaders(const std::vector<Reader>& items) = 0;
    virtual void RenderActiveLoans(const std::vector<Loan>& items) = 0;
    virtual void RenderLoanHistory(const std::vector<Loan>& items) = 0;
    virtual int GetSelectedTabIndex() const = 0;
};
