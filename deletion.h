#ifndef DELETION_H
#define DELETION_H

#include "dataTypes.h"

void deleteAccounts(BankData& bank);
void deleteTransfers(BankData& bank);
void deleteSelectedAccounts(BankData& bank, const BankData& selected);
void deleteSelectedTransfers(BankData& bank, const BankData& selected);

#endif
