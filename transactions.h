#ifndef TRANSACTIONS_H
#define TRANSACTIONS_H

#include "dataTypes.h"

bool parseDate(const char* text, Date& date);
int compareDates(const Date& first, const Date& second);
bool validateTransaction(const BankData& bank, const Transaction& transaction);
bool validateHistory(const BankData& bank);
void addTransfer(BankData& bank);
void editTransfer(BankData& bank);
void viewTransactions(const BankData& bank);

#endif
