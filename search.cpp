#include "search.h"
#include "accounts.h"
#include "transactions.h"
#include "menu.h"
#include "deletion.h"

#include <iostream>
#include <string>

namespace
{
    constexpr int SEARCH_CRITERIA_COUNT = 3;

    char lowerAscii(char character)
    {
        if (character >= 'A' && character <= 'Z')
        {
            return character + ('a' - 'A');
        }
        return character;
    }

    bool readSearchLine(const char* prompt, std::string& line)
    {
        std::cout << prompt;
        if (!std::getline(std::cin, line))
        {
            std::cout << "\nSearch cancelled.\n";
            return false;
        }
        return true;
    }

    bool readQuery(int maximumLength, std::string& query)
    {
        while (readSearchLine("Text to find (case-insensitive): ", query))
        {
            bool valid = !query.empty() && query.size() <= static_cast<std::size_t>(maximumLength);
            bool hasVisibleCharacter = false;
            for (char character : query)
            {
                if (character < ' ' || character > '~')
                {
                    valid = false;
                }
                if (character != ' ')
                {
                    hasVisibleCharacter = true;
                }
            }
            if (valid && hasVisibleCharacter)
            {
                return true;
            }
            std::cout << "Enter 1-" << maximumLength
                      << " printable ASCII characters, including a non-space character.\n";
        }
        return false;
    }

    bool readMoneyBound(const char* prompt, std::int64_t& cents)
    {
        std::string line;
        while (readSearchLine(prompt, line))
        {
            if (line.empty())
            {
                cents = -1;
                return true;
            }
            if (parseMoney(line.c_str(), cents))
            {
                return true;
            }
            std::cout << "Enter 0-1000000 EUR with up to two decimal places,"
                      << " or leave blank for no limit.\n";
        }
        return false;
    }

    bool readMoneyRange(std::int64_t& minimum, std::int64_t& maximum)
    {
        while (true)
        {
            if (!readMoneyBound("Minimum EUR (blank = no limit): ", minimum)
                || !readMoneyBound("Maximum EUR (blank = no limit): ", maximum))
            {
                return false;
            }
            if (minimum < 0 || maximum < 0 || minimum <= maximum)
            {
                return true;
            }
            std::cout << "Minimum must not exceed maximum. Enter the range again.\n";
        }
    }

    bool readDateBound(const char* prompt, Date& date)
    {
        std::string line;
        while (readSearchLine(prompt, line))
        {
            if (parseDate(line.c_str(), date))
            {
                return true;
            }
            std::cout << "Enter a real date from 01.01.1900 through today.\n";
        }
        return false;
    }

    bool readDateRange(Date& first, Date& last)
    {
        while (true)
        {
            if (!readDateBound("From (DD.MM.YYYY): ", first)
                || !readDateBound("Through (DD.MM.YYYY): ", last))
            {
                return false;
            }
            if (compareDates(first, last) <= 0)
            {
                return true;
            }
            std::cout << "Start date must not follow end date. Enter the range again.\n";
        }
    }

    bool inMoneyRange(std::int64_t value, std::int64_t minimum, std::int64_t maximum)
    {
        return (minimum < 0 || value >= minimum) && (maximum < 0 || value <= maximum);
    }
}

bool containsText(const char* text, const char* query)
{
    for (int start = 0; text[start] != '\0'; ++start)
    {
        int offset = 0;
        while (query[offset] != '\0' && text[start + offset] != '\0'
            && lowerAscii(text[start + offset]) == lowerAscii(query[offset]))
        {
            ++offset;
        }
        if (query[offset] == '\0')
        {
            return true;
        }
    }
    return query[0] == '\0';
}

void searchAccounts(BankData& bank, int deletionCriterion)
{
    if (bank.accountCount == 0)
    {
        std::cout << "No accounts to search.\n";
        return;
    }
    int criterion = deletionCriterion;
    if (criterion == 0)
    {
        std::cout << "\nSEARCH ACCOUNTS\n1. Owner text\n2. Account type\n"
                  << "3. Current balance range\n0. Cancel\n";
        criterion = readMenuChoice(SEARCH_CRITERIA_COUNT);
    }
    if (criterion == 0)
    {
        return;
    }
    std::string query;
    int type = 0;
    std::int64_t minimum = -1;
    std::int64_t maximum = -1;
    if (criterion == 1 && !readQuery(MAX_OWNER_LENGTH, query))
    {
        return;
    }
    if (criterion == 2)
    {
        std::cout << "1. Current\n2. Savings\n0. Cancel\n";
        type = readMenuChoice(static_cast<int>(AccountType::Savings));
        if (type == 0)
        {
            return;
        }
    }
    if (criterion == 3 && !readMoneyRange(minimum, maximum))
    {
        return;
    }

    BankData results;
    for (int index = 0; index < bank.accountCount; ++index)
    {
        const Account& account = bank.accounts[index];
        std::int64_t balance = calculateBalance(bank, index);
        bool matches = (criterion == 1 && containsText(account.owner, query.c_str()))
            || (criterion == 2 && static_cast<int>(account.type) == type)
            || (criterion == 3 && inMoneyRange(balance, minimum, maximum));
        if (matches)
        {
            results.accounts[results.accountCount] = account;
            ++results.accountCount;
        }
    }
    if (results.accountCount == 0)
    {
        std::cout << "No matching accounts.\n";
        return;
    }
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        results.transactions[index] = bank.transactions[index];
    }
    results.transactionCount = bank.transactionCount;
    std::cout << "\nSEARCH RESULTS\n";
    viewAccounts(results);
    if (deletionCriterion == 0)
    {
        std::cout << "1. Delete displayed accounts\n0. Return\n";
        if (readMenuChoice(1) == 0)
        {
            return;
        }
    }
    deleteSelectedAccounts(bank, results);
}

void searchTransactions(BankData& bank, int deletionCriterion)
{
    if (bank.transactionCount == 0)
    {
        std::cout << "No transactions to search.\n";
        return;
    }
    int criterion = deletionCriterion;
    if (criterion == 0)
    {
        std::cout << "\nSEARCH TRANSACTIONS\n1. Purpose text\n2. Amount range\n"
                  << "3. Date range\n0. Cancel\n";
        criterion = readMenuChoice(SEARCH_CRITERIA_COUNT);
    }
    if (criterion == 0)
    {
        return;
    }
    std::string query;
    std::int64_t minimum = -1;
    std::int64_t maximum = -1;
    Date first;
    Date last;
    if (criterion == 1 && !readQuery(MAX_PURPOSE_LENGTH, query))
    {
        return;
    }
    if (criterion == 2 && !readMoneyRange(minimum, maximum))
    {
        return;
    }
    if (criterion == 3 && !readDateRange(first, last))
    {
        return;
    }

    BankData results;
    for (int index = 0; index < bank.accountCount; ++index)
    {
        results.accounts[index] = bank.accounts[index];
    }
    results.accountCount = bank.accountCount;
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        const Transaction& transaction = bank.transactions[index];
        bool matches = (criterion == 1 && containsText(transaction.purpose, query.c_str()))
            || (criterion == 2 && inMoneyRange(transaction.amountCents, minimum, maximum))
            || (criterion == 3 && compareDates(transaction.date, first) >= 0
                && compareDates(transaction.date, last) <= 0);
        if (matches)
        {
            results.transactions[results.transactionCount] = transaction;
            ++results.transactionCount;
        }
    }
    if (results.transactionCount == 0)
    {
        std::cout << "No matching transactions.\n";
        return;
    }
    std::cout << "\nSEARCH RESULTS\n";
    viewTransactions(results);
    if (deletionCriterion == 0)
    {
        std::cout << "1. Delete displayed transfers\n0. Return\n";
        if (readMenuChoice(1) == 0)
        {
            return;
        }
    }
    deleteSelectedTransfers(bank, results);
}
