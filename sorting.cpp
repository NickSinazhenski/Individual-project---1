#include "sorting.h"
#include "accounts.h"
#include "transactions.h"
#include "menu.h"

#include <iostream>

namespace
{
    constexpr int CRITERIA_COUNT = 3;
    constexpr int DIRECTION_COUNT = 2;
    constexpr int DESCENDING = 2;

    char lowerAscii(char character)
    {
        if (character >= 'A' && character <= 'Z')
        {
            return character + ('a' - 'A');
        }
        return character;
    }

    int compareText(const char* first, const char* second)
    {
        int index = 0;
        while (first[index] != '\0' && second[index] != '\0')
        {
            char left = lowerAscii(first[index]);
            char right = lowerAscii(second[index]);
            if (left != right)
            {
                return left < right ? -1 : 1;
            }
            ++index;
        }
        if (first[index] == second[index])
        {
            return 0;
        }
        return first[index] == '\0' ? -1 : 1;
    }

    int compareNumbers(std::int64_t first, std::int64_t second)
    {
        if (first == second)
        {
            return 0;
        }
        return first < second ? -1 : 1;
    }

    int readDirection()
    {
        std::cout << "1. Ascending\n2. Descending\n0. Cancel\n";
        return readMenuChoice(DIRECTION_COUNT);
    }
}

void sortAccounts(const BankData& bank)
{
    if (bank.accountCount == 0)
    {
        std::cout << "No accounts to sort.\n";
        return;
    }
    std::cout << "\nSORT ACCOUNTS\n1. Owner\n2. Number\n3. Current balance\n0. Cancel\n";
    int criterion = readMenuChoice(CRITERIA_COUNT);
    if (criterion == 0)
    {
        return;
    }
    int direction = readDirection();
    if (direction == 0)
    {
        return;
    }

    int order[MAX_ACCOUNTS];
    std::int64_t balances[MAX_ACCOUNTS];
    for (int index = 0; index < bank.accountCount; ++index)
    {
        balances[index] = calculateBalance(bank, index);
    }
    for (int index = 0; index < bank.accountCount; ++index)
    {
        int position = index;
        while (position > 0)
        {
            int previous = order[position - 1];
            int comparison = 0;
            if (criterion == 1)
            {
                comparison = compareText(bank.accounts[previous].owner, bank.accounts[index].owner);
            }
            else if (criterion == 2)
            {
                comparison = compareNumbers(bank.accounts[previous].number, bank.accounts[index].number);
            }
            else
            {
                comparison = compareNumbers(balances[previous], balances[index]);
            }
            if (direction == DESCENDING)
            {
                comparison = -comparison;
            }
            if (comparison <= 0)
            {
                break;
            }
            order[position] = previous;
            --position;
        }
        order[position] = index;
    }

    BankData results = bank;
    for (int index = 0; index < bank.accountCount; ++index)
    {
        results.accounts[index] = bank.accounts[order[index]];
    }
    std::cout << "\nSORTED ACCOUNTS\n";
    viewAccounts(results);
}

void sortTransactions(const BankData& bank)
{
    if (bank.transactionCount == 0)
    {
        std::cout << "No transactions to sort.\n";
        return;
    }
    std::cout << "\nSORT TRANSACTIONS\n1. Purpose\n2. Amount\n3. Date\n0. Cancel\n";
    int criterion = readMenuChoice(CRITERIA_COUNT);
    if (criterion == 0)
    {
        return;
    }
    int direction = readDirection();
    if (direction == 0)
    {
        return;
    }

    int order[MAX_TRANSACTIONS];
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        int position = index;
        while (position > 0)
        {
            int previous = order[position - 1];
            int comparison = 0;
            if (criterion == 1)
            {
                comparison = compareText(bank.transactions[previous].purpose,
                    bank.transactions[index].purpose);
            }
            else if (criterion == 2)
            {
                comparison = compareNumbers(bank.transactions[previous].amountCents,
                    bank.transactions[index].amountCents);
            }
            else
            {
                comparison = compareDates(bank.transactions[previous].date,
                    bank.transactions[index].date);
            }
            if (direction == DESCENDING)
            {
                comparison = -comparison;
            }
            if (comparison <= 0)
            {
                break;
            }
            order[position] = previous;
            --position;
        }
        order[position] = index;
    }

    BankData results = bank;
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        results.transactions[index] = bank.transactions[order[index]];
    }
    std::cout << "\nSORTED TRANSACTIONS\n";
    viewTransactions(results);
}
