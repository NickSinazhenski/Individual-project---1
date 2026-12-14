# Bank Account Manager - Stage 9

C++17 console application. Currency: EUR, represented in integer cents.

Implemented: native arrays of structures; account creation and viewing; menu validation;
account loading at startup and saving after each successful addition.
Transfers and transaction viewing are implemented. Editing is implemented. Searching is implemented. Sorting is implemented. Deletion is implemented. All three reports are implemented.
Owner names use 2-80 printable ASCII characters including a letter, without edge spaces.

## Visual Studio

Open BankManager.sln. Install the Desktop development with C++ workload if needed.
Choose Debug or Release and x64 (or Win32), then Build Solution and run with Ctrl+F5.
The project includes all source files and selects C++17; no external libraries are required.
The debugger working directory is the project folder. The solution targets toolset v143
and Windows SDK 10.0. Windows/MSVC compilation still requires verification on Windows.

## Command line

```sh
clang++ -std=c++17 -Wall -Wextra -Wpedantic main.cpp menu.cpp accounts.cpp storage.cpp transactions.cpp search.cpp sorting.cpp deletion.cpp reports.cpp -o bank
./bank
```

## Storage

accounts.txt is located in the current working directory, which may differ from
the source folder in Visual Studio. Start from the same directory to reuse saved data.
A missing file means a new database. An unreadable or invalid file stops startup;
no partial data is loaded and no automatic save is performed.

Format: first line BANK_ACCOUNTS_V1, then one account per line:

```text
BANK_ACCOUNTS_V1
1 1 12550 "Alice Smith"
2 2 0 "Bob Jones"
```

Fields: account number, type (1 Current / 2 Savings), initial balance in cents,
and quoted owner (quotes and backslashes are escaped using standard quoted strings).
Numbers must be unique and positive. At most 100 accounts can be loaded.

Saving first writes accounts.txt.tmp, then copies the completed file over accounts.txt.
A failed save cancels the new account in memory and displays an error.
The copy step is not crash-atomic: keep manual backups of important data.

## Transfers

Transfers use existing different accounts, positive amounts up to 1000000 EUR,
printable ASCII purpose text and real dates from 01.01.1900 through the local system date.
History is replayed by date, then ID, using a custom insertion sort of native-array indices.
Every historical balance must remain nonnegative, including for backdated transfers.
The history is saved after each accepted transfer and fully validated on startup.
Viewing joins transfers with account owners. Current account balances include transfers.

transactions.txt starts with BANK_TRANSACTIONS_V1 and stores one transfer per line:

```text
BANK_TRANSACTIONS_V1
1 01.10.2026 1 2 2500 "Payment"
```

Fields: ID, date, sender number, recipient number, amount in cents, quoted purpose.
A missing file means empty history; malformed records, broken references, duplicate IDs
and invalid historical balances stop startup without overwriting files.
Keep both data files together. Saving uses a temporary file and a non-atomic copy,
as described above for accounts; manual backups are recommended for important data.


## Editing

Accounts > Edit account: select a number (0 cancels), then enter replacement owner
and type. Initial balance can be changed only if there are no related transfers.
Account numbers remain unchanged. Transfers > Edit transfer: select an ID (0 cancels)
and enter replacement sender, recipient, date, amount and purpose. IDs remain unchanged.
EOF cancels incomplete input. Invalid fields are requested again.
The entire transfer history is checked before accepting a transfer edit.
Failed validation or saving restores the previous record in memory.
All successful edits are saved immediately. The non-atomic file-copy limitation above still applies.

## Searching

Accounts > Search accounts: case-insensitive owner substring, exact account type,
or inclusive current-balance range. Transactions > Search transactions:
case-insensitive purpose substring, inclusive amount range, or inclusive date range.
Each search uses one selected criterion. Text matching is implemented manually.
Money bounds may be blank for no limit; explicit bounds support 0-1000000 EUR.
Blank bounds allow searches for balances above 1000000 EUR after incoming transfers.
Reversed ranges and malformed values are requested again. EOF cancels the search.
Results use native arrays and existing display functions; original data and files
are unchanged. Account results retain full history for correct current balances;
transaction results retain account data to display sender and recipient owners.

## Sorting

Accounts > Sort accounts: owner (case-insensitive), account number or current balance.
Transactions > Sort transactions: purpose (case-insensitive), amount or date.
Each criterion supports ascending and descending order. Equal keys retain their original
relative order. Sorting uses a manually implemented stable insertion sort of native-array
indices; current balances are calculated before sorting. Only the displayed copy is reordered.
Original records and saved files stay unchanged; transfer history validation always uses
its independent chronological order. Select 0 or send EOF to cancel either sorting prompt.

## Deletion

Accounts > Delete accounts: number, owner substring or type.
Transactions > Delete transfers: ID, inclusive date range or related account number.
Search results now offer Delete displayed records; selecting Return keeps data unchanged.
Every deletion displays the selection and requires explicit confirmation (1).
EOF or 0 cancels. Accounts with any related transfer block the entire selected deletion.
Transfer deletion is rejected if replaying the remaining history would cause an overdraft.
Deletion uses manual native-array compaction. The updated copy is saved before replacing
in-memory data; failed saves leave memory unchanged. File-copy crash limitations still apply.

## Reports

1. Account balances: all balances, total initial/current funds and an account with the
highest current balance (first in storage order if tied). Internal transfers conserve funds.
2. Turnover for a period: inclusive date range, transfer count, total amount counted once
per transfer, average rounded to the nearest cent (half up), minimum and maximum.
Zero matches are reported without dividing by zero. Enter 0 at either date prompt to cancel.
3. Account statistics: incoming/outgoing counts and sums, signed net flow and current balance
for each account. Accounts without transfers are included. This report combines both types.
All reports are read-only and calculate with integer cents. No report files are created.

## Verification

Run `python3 tests/smoke_test.py /absolute/path/to/bank` after compiling.
The test uses a temporary directory and does not modify your database.
See REQUIREMENTS.md for the implementation checklist and remaining report deliverables.
