#include "accounts.h"
#include "storage.h"
#include "menu.h"

#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

namespace
{
    constexpr int CENTS_PER_EURO = 100;
    constexpr int MAX_MONEY_DECIMALS = 2;
    constexpr int MIN_OWNER_LENGTH = 2;
    constexpr int NUMBER_WIDTH = 12;
    constexpr int OWNER_WIDTH = MAX_OWNER_LENGTH;
    constexpr int TYPE_WIDTH = 10;
    constexpr int MONEY_WIDTH = 16;

    bool readLine(const char* prompt, std::string& line)
    {
        std::cout << prompt;
        if (!std::getline(std::cin, line))
        {
            std::cout << "\nAccount input cancelled.\n";
            return false;
        }
        return true;
    }

    void printMoney(std::int64_t cents)
    {
        std::ostringstream output;
        output << cents / CENTS_PER_EURO << '.' << std::setfill('0')
               << std::setw(MAX_MONEY_DECIMALS) << cents % CENTS_PER_EURO;
        std::cout << std::right << std::setw(MONEY_WIDTH) << output.str();
    }
}

bool parseMoney(const char* text, std::int64_t& cents)
{
    std::int64_t euros = 0;
    int fraction = 0;
    int decimals = 0;
    bool hasPoint = false;
    bool hasWholeDigit = false;

    for (int index = 0; text[index] != '\0'; ++index)
    {
        char character = text[index];
        if (character == '.' && !hasPoint && hasWholeDigit)
        {
            hasPoint = true;
            continue;
        }
        if (character < '0' || character > '9')
        {
            return false;
        }

        int digit = character - '0';
        if (hasPoint)
        {
            if (++decimals > MAX_MONEY_DECIMALS)
            {
                return false;
            }
            fraction = fraction * 10 + digit;
        }
        else
        {
            hasWholeDigit = true;
            euros = euros * 10 + digit;
            if (euros > MAX_INITIAL_BALANCE_CENTS / CENTS_PER_EURO)
            {
                return false;
            }
        }
    }

    if (!hasWholeDigit || (hasPoint && decimals == 0))
    {
        return false;
    }
    if (decimals == 1)
    {
        fraction *= 10;
    }
    std::int64_t result = euros * CENTS_PER_EURO + fraction;
    if (result > MAX_INITIAL_BALANCE_CENTS)
    {
        return false;
    }
    cents = result;
    return true;
}

namespace
{
    bool readAccountDetails(Account& account, bool allowBalanceChange)
    {
        std::string line;
        while (true)
        {
            if (!readLine("Owner (2-80 printable ASCII characters): ", line))
            {
                return false;
            }
            bool valid = line.size() >= MIN_OWNER_LENGTH && line.size() <= MAX_OWNER_LENGTH;
            bool hasLetter = false;
            for (char character : line)
            {
                if (character < ' ' || character > '~')
                {
                    valid = false;
                }
                if ((character >= 'A' && character <= 'Z')
                    || (character >= 'a' && character <= 'z'))
                {
                    hasLetter = true;
                }
            }
            if (valid && hasLetter && line.front() != ' ' && line.back() != ' ')
            {
                break;
            }
            std::cout << "Use 2-80 printable ASCII characters, including a letter,"
                      << " without leading or trailing spaces.\n";
        }
        for (int index = 0; index <= MAX_OWNER_LENGTH; ++index)
        {
            account.owner[index] = '\0';
        }
        for (std::size_t index = 0; index < line.size(); ++index)
        {
            account.owner[index] = line[index];
        }

        while (true)
        {
            if (!readLine("Type (1 = Current, 2 = Savings): ", line))
            {
                return false;
            }
            if (line == "1" || line == "2")
            {
                account.type = line == "1" ? AccountType::Current : AccountType::Savings;
                break;
            }
            std::cout << "Enter 1 or 2.\n";
        }

        if (allowBalanceChange)
        {
            while (true)
            {
                if (!readLine("Initial balance EUR (0-1000000, e.g. 125.50): ", line))
                {
                    return false;
                }
                if (parseMoney(line.c_str(), account.initialBalanceCents))
                {
                    break;
                }
                std::cout << "Enter 0 to 1000000 EUR with up to two decimal places.\n";
            }
        }
        return true;
    }
}

void addAccount(BankData& bank)
{
    if (bank.accountCount >= MAX_ACCOUNTS)
    {
        std::cout << "Account storage is full.\n";
        return;
    }

    Account account;
    int largestNumber = 0;
    for (int index = 0; index < bank.accountCount; ++index)
    {
        if (bank.accounts[index].number > largestNumber)
        {
            largestNumber = bank.accounts[index].number;
        }
    }
    if (largestNumber == std::numeric_limits<int>::max())
    {
        std::cout << "No account numbers available.\n";
        return;
    }
    account.number = largestNumber + 1;

    if (!readAccountDetails(account, true))
    {
        return;
    }

    bank.accounts[bank.accountCount] = account;
    ++bank.accountCount;
    if (!saveAccounts(bank))
    {
        --bank.accountCount;
        std::cout << "Account creation cancelled.\n";
        return;
    }
    std::cout << "Account " << account.number << " created and saved.\n";
}

std::int64_t calculateBalance(const BankData& bank, int accountIndex)
{
    const Account& account = bank.accounts[accountIndex];
    std::int64_t balance = account.initialBalanceCents;
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        const Transaction& transaction = bank.transactions[index];
        if (transaction.senderAccountNumber == account.number)
        {
            balance -= transaction.amountCents;
        }
        if (transaction.recipientAccountNumber == account.number)
        {
            balance += transaction.amountCents;
        }
    }
    return balance;
}

void viewAccounts(const BankData& bank)
{
    if (bank.accountCount == 0)
    {
        std::cout << "No accounts yet. Select Add account to create one.\n";
        return;
    }

    std::cout << "\nACCOUNTS | All amounts in EUR\n"
              << std::left << std::setw(NUMBER_WIDTH) << "Number"
              << std::setw(OWNER_WIDTH + 1) << "Owner"
              << std::setw(TYPE_WIDTH) << "Type"
              << std::right << std::setw(MONEY_WIDTH) << "Initial"
              << std::setw(MONEY_WIDTH) << "Balance" << '\n';
    for (int index = 0; index < bank.accountCount; ++index)
    {
        const Account& account = bank.accounts[index];
        std::cout << std::left << std::setw(NUMBER_WIDTH) << account.number
                  << std::setw(OWNER_WIDTH + 1) << account.owner
                  << std::setw(TYPE_WIDTH)
                  << (account.type == AccountType::Current ? "Current" : "Savings");
        printMoney(account.initialBalanceCents);
        printMoney(calculateBalance(bank, index));
        std::cout << '\n';
    }
    std::cout << "Total accounts: " << bank.accountCount << '\n';
}

void editAccount(BankData& bank)
{
    if (bank.accountCount == 0)
    {
        std::cout << "No accounts to edit.\n";
        return;
    }
    viewAccounts(bank);
    std::cout << "Account number (0 = cancel):\n";
    int number = readMenuChoice(std::numeric_limits<int>::max());
    if (number == 0)
    {
        return;
    }
    int accountIndex = -1;
    for (int index = 0; index < bank.accountCount; ++index)
    {
        if (bank.accounts[index].number == number)
        {
            accountIndex = index;
            break;
        }
    }
    if (accountIndex < 0)
    {
        std::cout << "Account not found.\n";
        return;
    }
    bool hasTransfers = false;
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        const Transaction& transaction = bank.transactions[index];
        if (transaction.senderAccountNumber == number || transaction.recipientAccountNumber == number)
        {
            hasTransfers = true;
            break;
        }
    }
    if (hasTransfers)
    {
        std::cout << "Initial balance is locked because this account has transfers.\n";
    }
    Account original = bank.accounts[accountIndex];
    Account updated = original;
    std::cout << "Enter replacement details. The account number stays unchanged.\n";
    if (!readAccountDetails(updated, !hasTransfers))
    {
        return;
    }
    bank.accounts[accountIndex] = updated;
    if (!saveAccounts(bank))
    {
        bank.accounts[accountIndex] = original;
        std::cout << "Account edit cancelled because saving failed.\n";
        return;
    }
    std::cout << "Account " << number << " updated and saved.\n";
}
