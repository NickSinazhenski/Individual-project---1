#include "reports.h"
#include "accounts.h"
#include "transactions.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace
{
    constexpr int CENTS_PER_EURO = 100;
    constexpr int MONEY_DECIMALS = 2;

    std::string formatMoney(std::int64_t cents)
    {
        std::ostringstream output;
        if (cents < 0)
        {
            output << '-';
            cents = -cents;
        }
        output << cents / CENTS_PER_EURO << '.' << std::setfill('0')
               << std::setw(MONEY_DECIMALS) << cents % CENTS_PER_EURO;
        return output.str();
    }

    bool readReportDate(const char* prompt, Date& date)
    {
        while (true)
        {
            std::cout << prompt;
            std::string line;
            if (!std::getline(std::cin, line) || line == "0")
            {
                std::cout << "Report cancelled.\n";
                return false;
            }
            if (parseDate(line.c_str(), date))
            {
                return true;
            }
            std::cout << "Enter a real date from 01.01.1900 through today.\n";
        }
    }
}

void showBalanceReport(const BankData& bank)
{
    if (bank.accountCount == 0)
    {
        std::cout << "No accounts for the balance report.\n";
        return;
    }
    std::cout << "\nBALANCE REPORT\n";
    viewAccounts(bank);
    std::int64_t initialTotal = 0;
    std::int64_t currentTotal = 0;
    int highestIndex = 0;
    std::int64_t highestBalance = calculateBalance(bank, highestIndex);
    for (int index = 0; index < bank.accountCount; ++index)
    {
        std::int64_t balance = calculateBalance(bank, index);
        initialTotal += bank.accounts[index].initialBalanceCents;
        currentTotal += balance;
        if (balance > highestBalance)
        {
            highestBalance = balance;
            highestIndex = index;
        }
    }
    std::cout << "Total initial funds: " << formatMoney(initialTotal) << " EUR\n"
              << "Total current funds: " << formatMoney(currentTotal) << " EUR\n"
              << "Highest balance: account " << bank.accounts[highestIndex].number
              << " | " << bank.accounts[highestIndex].owner << " | "
              << formatMoney(highestBalance) << " EUR\n"
              << "Internal transfers preserve the total funds.\n";
}

void showTurnoverReport(const BankData& bank)
{
    if (bank.transactionCount == 0)
    {
        std::cout << "No transactions for the turnover report.\n";
        return;
    }
    Date first;
    Date last;
    while (true)
    {
        if (!readReportDate("From (DD.MM.YYYY, 0 = cancel): ", first)
            || !readReportDate("Through (DD.MM.YYYY, 0 = cancel): ", last))
        {
            return;
        }
        if (compareDates(first, last) <= 0)
        {
            break;
        }
        std::cout << "Start date must not follow end date. Enter the range again.\n";
    }
    int count = 0;
    std::int64_t total = 0;
    std::int64_t minimum = 0;
    std::int64_t maximum = 0;
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        const Transaction& transaction = bank.transactions[index];
        if (compareDates(transaction.date, first) < 0 || compareDates(transaction.date, last) > 0)
        {
            continue;
        }
        if (count == 0 || transaction.amountCents < minimum)
        {
            minimum = transaction.amountCents;
        }
        if (count == 0 || transaction.amountCents > maximum)
        {
            maximum = transaction.amountCents;
        }
        total += transaction.amountCents;
        ++count;
    }
    std::cout << "\nTURNOVER REPORT | Inclusive date range\n"
              << "Transfer count: " << count << '\n'
              << "Turnover (each transfer counted once): " << formatMoney(total) << " EUR\n";
    if (count == 0)
    {
        std::cout << "No transfers in this period.\n";
        return;
    }
    std::int64_t roundedAverage = (total + count / 2) / count;
    std::cout << "Average transfer (rounded to cents): " << formatMoney(roundedAverage) << " EUR\n"
              << "Minimum transfer: " << formatMoney(minimum) << " EUR\n"
              << "Maximum transfer: " << formatMoney(maximum) << " EUR\n";
}

void showAccountStatistics(const BankData& bank)
{
    if (bank.accountCount == 0)
    {
        std::cout << "No accounts for statistics.\n";
        return;
    }
    std::cout << "\nACCOUNT STATISTICS | All recorded transfers | EUR\n";
    for (int accountIndex = 0; accountIndex < bank.accountCount; ++accountIndex)
    {
        const Account& account = bank.accounts[accountIndex];
        int incomingCount = 0;
        int outgoingCount = 0;
        std::int64_t incoming = 0;
        std::int64_t outgoing = 0;
        for (int index = 0; index < bank.transactionCount; ++index)
        {
            const Transaction& transaction = bank.transactions[index];
            if (transaction.senderAccountNumber == account.number)
            {
                outgoing += transaction.amountCents;
                ++outgoingCount;
            }
            if (transaction.recipientAccountNumber == account.number)
            {
                incoming += transaction.amountCents;
                ++incomingCount;
            }
        }
        std::cout << "\nAccount " << account.number << " | " << account.owner << '\n'
                  << "Incoming: " << incomingCount << " transfers | " << formatMoney(incoming) << " EUR\n"
                  << "Outgoing: " << outgoingCount << " transfers | " << formatMoney(outgoing) << " EUR\n"
                  << "Net flow: " << formatMoney(incoming - outgoing) << " EUR\n"
                  << "Current balance: " << formatMoney(account.initialBalanceCents + incoming - outgoing)
                  << " EUR\n";
    }
}
