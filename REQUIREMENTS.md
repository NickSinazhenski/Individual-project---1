# Application requirements review

| Requirement | Implementation |
| --- | --- |
| Related object types in separate files | Account / Transaction; accounts.txt / transactions.txt |
| View combined data | Transfer history includes account owners |
| Add and edit | accounts.cpp / transactions.cpp |
| Delete using at least three criteria | Account: number, owner, type; transfer: ID, date, account |
| Delete displayed filtered data | Search offers deletion with confirmation |
| Search text, numbers, complex data | Owner/purpose, balances/amounts, Date range |
| Sort text, numbers, complex data | Owner/purpose, number/balance/amount, Date |
| Three calculations | Balance report, period turnover, per-account statistics |
| Native arrays | BankData and temporary index/result arrays |
| Structures, nesting, enumeration | Account, Transaction, Date, AccountType |
| Multiple source files and user functions | Separate modules for each responsibility |
| Own search, delete and sort algorithms | Linear scans, compaction, insertion sort |
| Menu and validation | Nested console menus, prompts, error messages |

## Remaining deliverables and validation

The formal course report, diagrams, screenshots, user manual and source appendix are
not created yet. The report must follow the supplied assignment formatting and contain
at least five documented test cases. Student details and personal reflection are needed.

Visual Studio solution targets C++17, v143 and Windows SDK 10.0; it has Debug/Release,
Win32/x64 configurations. Windows/MSVC build and an actual Visual Studio session must
still be verified on Windows. Local validation uses Clang on macOS.

Current limits: 100 accounts, 1000 transfers, printable ASCII text, EUR only,
no simultaneous program instances. File replacement uses a temporary file then a copy,
which is not crash-atomic. Data files belong in the working directory.
