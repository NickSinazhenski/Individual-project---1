#ifndef STORAGE_H
#define STORAGE_H

#include "dataTypes.h"

bool loadAccounts(BankData& bank);
bool saveAccounts(const BankData& bank);
bool loadTransactions(BankData& bank);
bool saveTransactions(const BankData& bank);

#endif
