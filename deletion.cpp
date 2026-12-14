#include "deletion.h"
#include "accounts.h"
#include "transactions.h"
#include "search.h"
#include "storage.h"
#include "menu.h"

#include <iostream>
#include <limits>

namespace
{
    constexpr int CRITERIA_COUNT = 3;

    bool confirmDeletion(int count)
    {
        std::cout << "Delete all " << count << " selected records?\n1. Delete\n0. Cancel\n";
        if (readMenuChoice(1) != 1)
        {
            std::cout << "Deletion cancelled.\n";
            return false;
        }
        return true;
    }
}

void deleteSelectedAccounts(BankData& bank, const BankData& selected)
{
    if (selected.accountCount == 0)
    {
        std::cout << "No matching accounts.\n";
        return;
    }
    std::cout << "\nSELECTED ACCOUNTS\n";
    viewAccounts(selected);
    bool remove[MAX_ACCOUNTS] = {};
    int selectedCount = 0;
    for (int index = 0; index < bank.accountCount; ++index)
    {
        for (int match = 0; match < selected.accountCount; ++match)
        {
            if (bank.accounts[index].number == selected.accounts[match].number)
            {
                remove[index] = true;
                ++selectedCount;
                break;
            }
        }
        if (!remove[index])
        {
            continue;
        }
        for (int transfer = 0; transfer < bank.transactionCount; ++transfer)
        {
            const Transaction& transaction = bank.transactions[transfer];
            if (transaction.senderAccountNumber == bank.accounts[index].number
                || transaction.recipientAccountNumber == bank.accounts[index].number)
            {
                std::cout << "Deletion rejected: account " << bank.accounts[index].number
                          << " has transfers. No accounts deleted.\n";
                return;
            }
        }
    }
    if (selectedCount == 0 || !confirmDeletion(selectedCount))
    {
        return;
    }
    BankData updated = bank;
    updated.accountCount = 0;
    for (int index = 0; index < bank.accountCount; ++index)
    {
        if (!remove[index])
        {
            updated.accounts[updated.accountCount] = bank.accounts[index];
            ++updated.accountCount;
        }
    }
    if (!saveAccounts(updated))
    {
        std::cout << "Deletion cancelled because saving failed.\n";
        return;
    }
    bank = updated;
    std::cout << "Deleted accounts: " << selectedCount << '\n';
}

void deleteSelectedTransfers(BankData& bank, const BankData& selected)
{
    if (selected.transactionCount == 0)
    {
        std::cout << "No matching transactions.\n";
        return;
    }
    std::cout << "\nSELECTED TRANSFERS\n";
    viewTransactions(selected);
    BankData updated = bank;
    updated.transactionCount = 0;
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        bool remove = false;
        for (int match = 0; match < selected.transactionCount; ++match)
        {
            if (bank.transactions[index].id == selected.transactions[match].id)
            {
                remove = true;
                break;
            }
        }
        if (!remove)
        {
            updated.transactions[updated.transactionCount] = bank.transactions[index];
            ++updated.transactionCount;
        }
    }
    int selectedCount = bank.transactionCount - updated.transactionCount;
    if (selectedCount == 0)
    {
        return;
    }
    if (!validateHistory(updated))
    {
        std::cout << "Deletion rejected: remaining history would have insufficient funds.\n";
        return;
    }
    if (!confirmDeletion(selectedCount))
    {
        return;
    }
    if (!saveTransactions(updated))
    {
        std::cout << "Deletion cancelled because saving failed.\n";
        return;
    }
    bank = updated;
    std::cout << "Deleted transfers: " << selectedCount << '\n';
}

void deleteAccounts(BankData& bank)
{
    if (bank.accountCount == 0)
    {
        std::cout << "No accounts to delete.\n";
        return;
    }
    std::cout << "\nDELETE ACCOUNTS\n1. Number\n2. Owner text\n3. Type\n0. Cancel\n";
    int criterion = readMenuChoice(CRITERIA_COUNT);
    if (criterion == 0)
    {
        return;
    }
    if (criterion == 2 || criterion == 3)
    {
        searchAccounts(bank, criterion == 2 ? 1 : 2);
        return;
    }
    viewAccounts(bank);
    std::cout << "Account number (0 = cancel):\n";
    int number = readMenuChoice(std::numeric_limits<int>::max());
    if (number == 0)
    {
        return;
    }
    BankData selected = bank;
    selected.accountCount = 0;
    for (int index = 0; index < bank.accountCount; ++index)
    {
        if (bank.accounts[index].number == number)
        {
            selected.accounts[selected.accountCount] = bank.accounts[index];
            ++selected.accountCount;
        }
    }
    deleteSelectedAccounts(bank, selected);
}

void deleteTransfers(BankData& bank)
{
    if (bank.transactionCount == 0)
    {
        std::cout << "No transfers to delete.\n";
        return;
    }
    std::cout << "\nDELETE TRANSFERS\n1. ID\n2. Date range\n3. Account number\n0. Cancel\n";
    int criterion = readMenuChoice(CRITERIA_COUNT);
    if (criterion == 0)
    {
        return;
    }
    if (criterion == 2)
    {
        searchTransactions(bank, 3);
        return;
    }
    std::cout << (criterion == 1 ? "Transfer ID (0 = cancel):\n" : "Account number (0 = cancel):\n");
    int number = readMenuChoice(std::numeric_limits<int>::max());
    if (number == 0)
    {
        return;
    }
    BankData selected = bank;
    selected.transactionCount = 0;
    for (int index = 0; index < bank.transactionCount; ++index)
    {
        const Transaction& transaction = bank.transactions[index];
        bool matches = criterion == 1 ? transaction.id == number
            : transaction.senderAccountNumber == number || transaction.recipientAccountNumber == number;
        if (matches)
        {
            selected.transactions[selected.transactionCount] = transaction;
            ++selected.transactionCount;
        }
    }
    deleteSelectedTransfers(bank, selected);
}
