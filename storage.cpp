#include "storage.h"
#include "transactions.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <system_error>

namespace
{
    constexpr char ACCOUNTS_FILE[] = "accounts.txt";
    constexpr char TEMPORARY_FILE[] = "accounts.txt.tmp";
    constexpr char FILE_HEADER[] = "BANK_ACCOUNTS_V1";
    constexpr int MIN_OWNER_LENGTH = 2;

    bool validateOwner(const std::string& owner)
    {
        if (owner.size() < MIN_OWNER_LENGTH || owner.size() > MAX_OWNER_LENGTH
            || owner.front() == ' ' || owner.back() == ' ')
        {
            return false;
        }
        bool hasLetter = false;
        for (char character : owner)
        {
            if (character < ' ' || character > '~')
            {
                return false;
            }
            if ((character >= 'A' && character <= 'Z')
                || (character >= 'a' && character <= 'z'))
            {
                hasLetter = true;
            }
        }
        return hasLetter;
    }
}

bool loadAccounts(BankData& bank)
{
    std::error_code error;
    bool exists = std::filesystem::exists(ACCOUNTS_FILE, error);
    if (error)
    {
        std::cout << "Cannot check accounts.txt: " << error.message() << '\n';
        return false;
    }
    if (!exists)
    {
        bank.accountCount = 0;
        std::cout << "No accounts.txt yet. It will be created when an account is added.\n";
        return true;
    }

    std::ifstream input(ACCOUNTS_FILE);
    std::string line;
    if (!std::getline(input, line) || line != FILE_HEADER)
    {
        std::cout << "Cannot read accounts.txt or its format is invalid.\n";
        return false;
    }

    Account loadedAccounts[MAX_ACCOUNTS];
    int loadedCount = 0;
    int lineNumber = 1;
    while (std::getline(input, line))
    {
        ++lineNumber;
        if (loadedCount >= MAX_ACCOUNTS)
        {
            std::cout << "Too many accounts in accounts.txt.\n";
            return false;
        }

        std::istringstream record(line);
        Account account;
        int type = 0;
        std::string owner;
        char extra = '\0';
        bool valid = static_cast<bool>(record >> account.number >> type
            >> account.initialBalanceCents >> std::quoted(owner));
        if (!valid || (record >> extra) || account.number <= 0
            || (type != static_cast<int>(AccountType::Current)
                && type != static_cast<int>(AccountType::Savings))
            || account.initialBalanceCents < 0
            || account.initialBalanceCents > MAX_INITIAL_BALANCE_CENTS
            || !validateOwner(owner))
        {
            std::cout << "Invalid account at line " << lineNumber << ".\n";
            return false;
        }
        for (int index = 0; index < loadedCount; ++index)
        {
            if (loadedAccounts[index].number == account.number)
            {
                std::cout << "Duplicate account number at line " << lineNumber << ".\n";
                return false;
            }
        }
        account.type = static_cast<AccountType>(type);
        for (std::size_t index = 0; index < owner.size(); ++index)
        {
            account.owner[index] = owner[index];
        }
        loadedAccounts[loadedCount] = account;
        ++loadedCount;
    }
    if (!input.eof() || input.bad())
    {
        std::cout << "Error reading accounts.txt.\n";
        return false;
    }

    for (int index = 0; index < loadedCount; ++index)
    {
        bank.accounts[index] = loadedAccounts[index];
    }
    bank.accountCount = loadedCount;
    std::cout << "Loaded accounts: " << loadedCount << '\n';
    return true;
}

bool saveAccounts(const BankData& bank)
{
    std::ofstream output(TEMPORARY_FILE, std::ios::trunc);
    output << FILE_HEADER << '\n';
    for (int index = 0; index < bank.accountCount; ++index)
    {
        const Account& account = bank.accounts[index];
        output << account.number << ' ' << static_cast<int>(account.type) << ' '
               << account.initialBalanceCents << ' ' << std::quoted(account.owner) << '\n';
    }
    output.flush();
    bool written = static_cast<bool>(output);
    output.close();
    if (!written || output.fail())
    {
        std::cout << "Cannot write accounts.txt.tmp. Account was not saved.\n";
        return false;
    }

    std::error_code error;
    std::filesystem::copy_file(TEMPORARY_FILE, ACCOUNTS_FILE,
        std::filesystem::copy_options::overwrite_existing, error);
    if (error)
    {
        std::cout << "Cannot save accounts.txt: " << error.message()
                  << ". Completed data remains in accounts.txt.tmp.\n";
        return false;
    }
    std::filesystem::remove(TEMPORARY_FILE, error);
    return true;
}

bool loadTransactions(BankData& bank)
{
    constexpr char FILE_NAME[] = "transactions.txt";
    constexpr char HEADER[] = "BANK_TRANSACTIONS_V1";
    std::error_code error;
    bool exists = std::filesystem::exists(FILE_NAME, error);
    if (error)
    {
        std::cout << "Cannot check transactions.txt.\n";
        return false;
    }
    if (!exists)
    {
        bank.transactionCount = 0;
        std::cout << "No transactions.txt yet. No transfers loaded.\n";
        return true;
    }
    std::ifstream input(FILE_NAME);
    std::string line;
    if (!std::getline(input, line) || line != HEADER)
    {
        std::cout << "Cannot read transactions.txt or its format is invalid.\n";
        return false;
    }
    BankData loaded;
    loaded.accountCount = bank.accountCount;
    for (int index = 0; index < bank.accountCount; ++index)
    {
        loaded.accounts[index] = bank.accounts[index];
    }
    while (std::getline(input, line))
    {
        if (loaded.transactionCount >= MAX_TRANSACTIONS)
        {
            std::cout << "Too many transactions.\n";
            return false;
        }
        std::istringstream record(line);
        Transaction transaction;
        std::string dateText;
        std::string purpose;
        char extra = '\0';
        if (!(record >> transaction.id >> dateText >> transaction.senderAccountNumber
            >> transaction.recipientAccountNumber >> transaction.amountCents >> std::quoted(purpose))
            || (record >> extra) || purpose.size() > MAX_PURPOSE_LENGTH
            || !parseDate(dateText.c_str(), transaction.date))
        {
            std::cout << "Invalid transaction record.\n";
            return false;
        }
        for (std::size_t index = 0; index < purpose.size(); ++index)
        {
            transaction.purpose[index] = purpose[index];
        }
        loaded.transactions[loaded.transactionCount] = transaction;
        ++loaded.transactionCount;
    }
    if (input.bad() || !input.eof() || !validateHistory(loaded))
    {
        std::cout << "Invalid transaction history or read error.\n";
        return false;
    }
    for (int index = 0; index < loaded.transactionCount; ++index)
    {
        bank.transactions[index] = loaded.transactions[index];
    }
    bank.transactionCount = loaded.transactionCount;
    std::cout << "Loaded transactions: " << bank.transactionCount << '\n';
    return true;
}

bool saveTransactions(const BankData& bank)
{
    constexpr char FILE_NAME[] = "transactions.txt";
    constexpr char TEMP_FILE[] = "transactions.txt.tmp";
    std::ofstream output(TEMP_FILE, std::ios::trunc);
    output << "BANK_TRANSACTIONS_V1\n";
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        const Transaction& transaction = bank.transactions[index];
        output << transaction.id << ' ' << std::setfill('0')
               << std::setw(2) << transaction.date.day << '.'
               << std::setw(2) << transaction.date.month << '.'
               << std::setw(4) << transaction.date.year << std::setfill(' ') << ' '
               << transaction.senderAccountNumber << ' ' << transaction.recipientAccountNumber
               << ' ' << transaction.amountCents << ' ' << std::quoted(transaction.purpose) << '\n';
    }
    output.flush();
    bool written = static_cast<bool>(output);
    output.close();
    if (!written || output.fail())
    {
        std::cout << "Cannot write transactions.txt.tmp.\n";
        return false;
    }
    std::error_code error;
    std::filesystem::copy_file(TEMP_FILE, FILE_NAME,
        std::filesystem::copy_options::overwrite_existing, error);
    if (error)
    {
        std::cout << "Cannot save transactions.txt. Completed data remains in transactions.txt.tmp.\n";
        return false;
    }
    std::filesystem::remove(TEMP_FILE, error);
    return true;
}
