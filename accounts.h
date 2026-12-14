#ifndef ACCOUNTS_H
#define ACCOUNTS_H

#include "dataTypes.h"

bool parseMoney(const char* text, std::int64_t& cents);
void addAccount(BankData& bank);
void editAccount(BankData& bank);
void viewAccounts(const BankData& bank);
std::int64_t calculateBalance(const BankData& bank, int accountIndex);

#endif
