#include "menu.h"
#include "accounts.h"
#include "storage.h"
#include "transactions.h"
#include "search.h"
#include "sorting.h"
#include "deletion.h"
#include "reports.h"

#include <iostream>
#include <sstream>
#include <string>

void showMainMenu()
{
    std::cout << "\nBANK ACCOUNT MANAGER | EUR\n"
              << "1. Accounts\n"
              << "2. Transactions\n"
              << "3. Reports\n"
              << "0. Exit\n";
}

void showAccountsMenu()
{
    std::cout << "\nACCOUNTS\n"
              << "1. View accounts\n2. Add account\n3. Edit account\n"
              << "4. Delete accounts\n5. Search accounts\n6. Sort accounts\n"
              << "0. Back\n";
}

void showTransactionsMenu()
{
    std::cout << "\nTRANSACTIONS\n"
              << "1. View transactions\n2. Add transfer\n3. Edit transfer\n"
              << "4. Delete transfers\n5. Search transactions\n6. Sort transactions\n"
              << "0. Back\n";
}

void showReportsMenu()
{
    std::cout << "\nREPORTS\n"
              << "1. Account balances\n2. Turnover for a period\n"
              << "3. Account statistics\n0. Back\n";
}

int readMenuChoice(int maximumChoice)
{
    while (true)
    {
        std::cout << "Your choice: ";
        std::string line;
        if (!std::getline(std::cin, line))
        {
            return 0;
        }

        std::istringstream input(line);
        int choice = 0;
        char extraCharacter = '\0';
        if ((input >> choice) && !(input >> extraCharacter)
            && choice >= 0 && choice <= maximumChoice)
        {
            return choice;
        }

        std::cout << "Enter a whole number from 0 to " << maximumChoice << ".\n";
    }
}

void runApplication()
{
    BankData bank;
    if (!loadAccounts(bank) || !loadTransactions(bank))
    {
        std::cout << "Startup stopped. Check accounts.txt and transactions.txt before restarting.\n";
        return;
    }

    constexpr int MAIN_MENU_MAX = 3;
    constexpr int DATA_MENU_MAX = 6;
    constexpr int REPORT_MENU_MAX = 3;

    while (true)
    {
        showMainMenu();
        int section = readMenuChoice(MAIN_MENU_MAX);
        if (section == 0)
        {
            std::cout << "Goodbye.\n";
            return;
        }

        while (true)
        {
            switch (section)
            {
                case 1 :
                    showAccountsMenu();
                    break;
                case 2 :
                    showTransactionsMenu();
                    break;
                case 3 :
                    showReportsMenu();
                    break;
            }

            int maximumChoice = section == 3 ? REPORT_MENU_MAX : DATA_MENU_MAX;
            int choice = readMenuChoice(maximumChoice);
            if (choice == 0)
            {
                break;
            }

            if (section == 1 && choice == 1)
            {
                viewAccounts(bank);
            }
            else if (section == 1 && choice == 2)
            {
                addAccount(bank);
            }
            else if (section == 1 && choice == 3)
            {
                editAccount(bank);
            }
            else if (section == 1 && choice == 4)
            {
                deleteAccounts(bank);
            }
            else if (section == 1 && choice == 5)
            {
                searchAccounts(bank);
            }
            else if (section == 1 && choice == 6)
            {
                sortAccounts(bank);
            }
            else if (section == 2 && choice == 1)
            {
                viewTransactions(bank);
            }
            else if (section == 2 && choice == 2)
            {
                addTransfer(bank);
            }
            else if (section == 2 && choice == 3)
            {
                editTransfer(bank);
            }
            else if (section == 2 && choice == 4)
            {
                deleteTransfers(bank);
            }
            else if (section == 2 && choice == 5)
            {
                searchTransactions(bank);
            }
            else if (section == 2 && choice == 6)
            {
                sortTransactions(bank);
            }
            else if (section == 3 && choice == 1)
            {
                showBalanceReport(bank);
            }
            else if (section == 3 && choice == 2)
            {
                showTurnoverReport(bank);
            }
            else if (section == 3 && choice == 3)
            {
                showAccountStatistics(bank);
            }
        }
    }
}
