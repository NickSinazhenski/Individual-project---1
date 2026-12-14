#ifndef SEARCH_H
#define SEARCH_H

#include "dataTypes.h"

bool containsText(const char* text, const char* query);
void searchAccounts(BankData& bank, int deletionCriterion = 0);
void searchTransactions(BankData& bank, int deletionCriterion = 0);

#endif
