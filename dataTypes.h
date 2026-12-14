#ifndef DATA_TYPES_H
#define DATA_TYPES_H

#include <cstdint>

constexpr int MAX_ACCOUNTS = 100;
constexpr int MAX_TRANSACTIONS = 1000;
constexpr int MAX_OWNER_LENGTH = 80;
constexpr int MAX_PURPOSE_LENGTH = 120;
constexpr std::int64_t MAX_INITIAL_BALANCE_CENTS = 100000000;

enum class AccountType
{
    Current = 1,
    Savings = 2
};

struct Date
{
    int day = 1;
    int month = 1;
    int year = 2000;
};

struct Account
{
    int number = 0;
    char owner[MAX_OWNER_LENGTH + 1] = {};
    AccountType type = AccountType::Current;
    std::int64_t initialBalanceCents = 0;
};

struct Transaction
{
    int id = 0;
    Date date;
    int senderAccountNumber = 0;
    int recipientAccountNumber = 0;
    char purpose[MAX_PURPOSE_LENGTH + 1] = {};
    std::int64_t amountCents = 0;
};

struct BankData
{
    Account accounts[MAX_ACCOUNTS];
    int accountCount = 0;
    Transaction transactions[MAX_TRANSACTIONS];
    int transactionCount = 0;
};

#endif
