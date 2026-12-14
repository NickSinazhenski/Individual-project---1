#include "transactions.h"
#include "accounts.h"
#include "storage.h"
#include "menu.h"

#include <ctime>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

namespace
{
    constexpr int MIN_YEAR = 1900;
    constexpr int MAX_YEAR = 9999;
    constexpr int DATE_LENGTH = 10;
    constexpr int CENTS_PER_EURO = 100;

    int findAccount(const BankData& bank, int number)
    {
        for (int index = 0; index < bank.accountCount; ++index)
        {
            if (bank.accounts[index].number == number)
            {
                return index;
            }
        }
        return -1;
    }

    bool readTransferLine(const char* prompt, std::string& line)
    {
        std::cout << prompt;
        if (!std::getline(std::cin, line))
        {
            std::cout << "\nTransfer cancelled.\n";
            return false;
        }
        return true;
    }

    bool readAccountNumber(const BankData& bank, const char* prompt, int& number)
    {
        std::string line;
        while (readTransferLine(prompt, line))
        {
            std::istringstream input(line);
            char extra = '\0';
            if ((input >> number) && !(input >> extra) && findAccount(bank, number) >= 0)
            {
                return true;
            }
            std::cout << "Enter an existing account number.\n";
        }
        return false;
    }

    bool validatePurpose(const char* purpose)
    {
        bool hasVisibleCharacter = false;
        int length = 0;
        while (length <= MAX_PURPOSE_LENGTH && purpose[length] != '\0')
        {
            if (purpose[length] < ' ' || purpose[length] > '~')
            {
                return false;
            }
            if (purpose[length] != ' ')
            {
                hasVisibleCharacter = true;
            }
            ++length;
        }
        return length <= MAX_PURPOSE_LENGTH && hasVisibleCharacter;
    }
}

int compareDates(const Date& first, const Date& second)
{
    if (first.year != second.year)
    {
        return first.year < second.year ? -1 : 1;
    }
    if (first.month != second.month)
    {
        return first.month < second.month ? -1 : 1;
    }
    if (first.day != second.day)
    {
        return first.day < second.day ? -1 : 1;
    }
    return 0;
}

bool parseDate(const char* text, Date& date)
{
    std::string value(text);
    if (value.size() != DATE_LENGTH || value[2] != '.' || value[5] != '.')
    {
        return false;
    }
    for (int index = 0; index < DATE_LENGTH; ++index)
    {
        if (index != 2 && index != 5 && (value[index] < '0' || value[index] > '9'))
        {
            return false;
        }
    }
    Date result;
    result.day = (value[0] - '0') * 10 + value[1] - '0';
    result.month = (value[3] - '0') * 10 + value[4] - '0';
    result.year = (value[6] - '0') * 1000 + (value[7] - '0') * 100
        + (value[8] - '0') * 10 + value[9] - '0';
    if (result.year < MIN_YEAR || result.year > MAX_YEAR
        || result.month < 1 || result.month > 12)
    {
        return false;
    }
    const int monthDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int days = monthDays[result.month - 1];
    bool leapYear = result.year % 400 == 0
        || (result.year % 4 == 0 && result.year % 100 != 0);
    if (result.month == 2 && leapYear)
    {
        ++days;
    }
    if (result.day < 1 || result.day > days)
    {
        return false;
    }
    std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    if (local == nullptr)
    {
        return false;
    }
    Date today;
    today.day = local->tm_mday;
    today.month = local->tm_mon + 1;
    today.year = local->tm_year + MIN_YEAR;
    if (compareDates(result, today) > 0)
    {
        return false;
    }
    date = result;
    return true;
}

bool validateTransaction(const BankData& bank, const Transaction& transaction)
{
    std::ostringstream dateText;
    dateText << std::setfill('0') << std::setw(2) << transaction.date.day << '.'
             << std::setw(2) << transaction.date.month << '.'
             << std::setw(4) << transaction.date.year;
    Date checkedDate;
    return transaction.id > 0 && transaction.amountCents > 0
        && transaction.amountCents <= MAX_INITIAL_BALANCE_CENTS
        && transaction.senderAccountNumber != transaction.recipientAccountNumber
        && findAccount(bank, transaction.senderAccountNumber) >= 0
        && findAccount(bank, transaction.recipientAccountNumber) >= 0
        && validatePurpose(transaction.purpose)
        && parseDate(dateText.str().c_str(), checkedDate);
}

bool validateHistory(const BankData& bank)
{
    int order[MAX_TRANSACTIONS];
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        if (!validateTransaction(bank, bank.transactions[index]))
        {
            return false;
        }
        for (int earlier = 0; earlier < index; ++earlier)
        {
            if (bank.transactions[earlier].id == bank.transactions[index].id)
            {
                return false;
            }
        }
        int position = index;
        while (position > 0)
        {
            const Transaction& previous = bank.transactions[order[position - 1]];
            const Transaction& current = bank.transactions[index];
            int comparison = compareDates(previous.date, current.date);
            if (comparison < 0 || (comparison == 0 && previous.id < current.id))
            {
                break;
            }
            order[position] = order[position - 1];
            --position;
        }
        order[position] = index;
    }

    std::int64_t balances[MAX_ACCOUNTS];
    for (int index = 0; index < bank.accountCount; ++index)
    {
        balances[index] = bank.accounts[index].initialBalanceCents;
    }
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        const Transaction& transaction = bank.transactions[order[index]];
        int sender = findAccount(bank, transaction.senderAccountNumber);
        int recipient = findAccount(bank, transaction.recipientAccountNumber);
        if (balances[sender] < transaction.amountCents)
        {
            return false;
        }
        balances[sender] -= transaction.amountCents;
        balances[recipient] += transaction.amountCents;
    }
    return true;
}

namespace
{
    bool readTransferDetails(const BankData& bank, Transaction& transaction)
    {
        viewAccounts(bank);
        if (!readAccountNumber(bank, "Sender account: ", transaction.senderAccountNumber)
            || !readAccountNumber(bank, "Recipient account: ", transaction.recipientAccountNumber))
        {
            return false;
        }
        if (transaction.senderAccountNumber == transaction.recipientAccountNumber)
        {
            std::cout << "Sender and recipient must differ. Transfer cancelled.\n";
            return false;
        }
        std::string line;
        while (true)
        {
            if (!readTransferLine("Date (DD.MM.YYYY, not in the future): ", line))
            {
                return false;
            }
            if (parseDate(line.c_str(), transaction.date))
            {
                break;
            }
            std::cout << "Enter a real date from 01.01.1900 through today.\n";
        }
        while (true)
        {
            if (!readTransferLine("Amount EUR (0.01-1000000): ", line))
            {
                return false;
            }
            if (parseMoney(line.c_str(), transaction.amountCents) && transaction.amountCents > 0)
            {
                break;
            }
            std::cout << "Enter a positive amount with up to two decimal places.\n";
        }
        while (true)
        {
            if (!readTransferLine("Purpose (1-120 printable ASCII characters): ", line))
            {
                return false;
            }
            if (line.empty() || line.size() > MAX_PURPOSE_LENGTH)
            {
                std::cout << "Purpose must contain 1-120 characters.\n";
                continue;
            }
            for (int index = 0; index <= MAX_PURPOSE_LENGTH; ++index)
            {
                transaction.purpose[index] = '\0';
            }
            for (std::size_t index = 0; index < line.size(); ++index)
            {
                transaction.purpose[index] = line[index];
            }
            if (validatePurpose(transaction.purpose))
            {
                break;
            }
            std::cout << "Use printable ASCII text containing a non-space character.\n";
        }
        return true;
    }
}

void addTransfer(BankData& bank)
{
    if (bank.accountCount < 2 || bank.transactionCount >= MAX_TRANSACTIONS)
    {
        std::cout << "A transfer needs two accounts and available transaction storage.\n";
        return;
    }
    Transaction transaction;
    int largestId = 0;
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        if (bank.transactions[index].id > largestId)
        {
            largestId = bank.transactions[index].id;
        }
    }
    if (largestId == std::numeric_limits<int>::max())
    {
        std::cout << "No transaction IDs available.\n";
        return;
    }
    transaction.id = largestId + 1;
    if (!readTransferDetails(bank, transaction))
    {
        return;
    }
    bank.transactions[bank.transactionCount] = transaction;
    ++bank.transactionCount;
    if (!validateHistory(bank))
    {
        --bank.transactionCount;
        std::cout << "Transfer rejected: insufficient funds at some point in the history.\n";
        return;
    }
    if (!saveTransactions(bank))
    {
        --bank.transactionCount;
        std::cout << "Transfer cancelled because saving failed.\n";
        return;
    }
    std::cout << "Transfer " << transaction.id << " created and saved.\n";
}

void viewTransactions(const BankData& bank)
{
    if (bank.transactionCount == 0)
    {
        std::cout << "No transactions yet.\n";
        return;
    }
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        const Transaction& transaction = bank.transactions[index];
        std::cout << "\nTransfer " << transaction.id << " | " << std::setfill('0')
                  << std::setw(2) << transaction.date.day << '.'
                  << std::setw(2) << transaction.date.month << '.'
                  << std::setw(4) << transaction.date.year << std::setfill(' ') << '\n';
        int sender = findAccount(bank, transaction.senderAccountNumber);
        int recipient = findAccount(bank, transaction.recipientAccountNumber);
        std::cout << "From: " << transaction.senderAccountNumber << " | "
                  << bank.accounts[sender].owner << "\nTo: "
                  << transaction.recipientAccountNumber << " | " << bank.accounts[recipient].owner
                  << "\nAmount: " << transaction.amountCents / CENTS_PER_EURO << '.'
                  << std::setfill('0') << std::setw(2)
                  << transaction.amountCents % CENTS_PER_EURO << std::setfill(' ')
                  << " EUR\nPurpose: " << transaction.purpose << '\n';
    }
    std::cout << "Total transactions: " << bank.transactionCount << '\n';
}

void editTransfer(BankData& bank)
{
    if (bank.transactionCount == 0)
    {
        std::cout << "No transfers to edit.\n";
        return;
    }
    viewTransactions(bank);
    std::cout << "Transfer ID (0 = cancel):\n";
    int id = readMenuChoice(std::numeric_limits<int>::max());
    if (id == 0)
    {
        return;
    }
    int transactionIndex = -1;
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        if (bank.transactions[index].id == id)
        {
            transactionIndex = index;
            break;
        }
    }
    if (transactionIndex < 0)
    {
        std::cout << "Transfer not found.\n";
        return;
    }
    Transaction original = bank.transactions[transactionIndex];
    Transaction updated = original;
    std::cout << "Enter replacement details. The transfer ID stays unchanged.\n";
    if (!readTransferDetails(bank, updated))
    {
        return;
    }
    bank.transactions[transactionIndex] = updated;
    if (!validateHistory(bank))
    {
        bank.transactions[transactionIndex] = original;
        std::cout << "Edit rejected: insufficient funds at some point in the history.\n";
        return;
    }
    if (!saveTransactions(bank))
    {
        bank.transactions[transactionIndex] = original;
        std::cout << "Transfer edit cancelled because saving failed.\n";
        return;
    }
    std::cout << "Transfer " << id << " updated and saved.\n";
}
