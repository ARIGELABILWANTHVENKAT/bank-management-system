# Bank Management Application

A console-based Bank Management Application in C++ that simulates core banking operations using object-oriented programming and file handling.

## Features

- Create Savings or Current accounts
- Deposit, withdraw and check balance
- PIN-protected login (3 attempts allowed)
- PINs are stored as salted hashes, never as plain text
- Minimum-balance rule enforced per account type
- Persistent customer records in `accounts.dat`
- Money stored in paise (integers), so there are no floating-point rounding errors

## OOP Concepts Used

| Concept | Where |
|---|---|
| Encapsulation | `Account` keeps balance and PIN hash `protected`; access only through methods |
| Abstraction | `Account` is an abstract class with pure virtual `type()` and `minBalance()` |
| Inheritance | `SavingsAccount` and `CurrentAccount` derive from `Account` |
| Polymorphism | `withdraw()` enforces each subclass's `minBalance()` through virtual dispatch |
| Composition | `Bank` owns a collection of accounts and handles file load/save |

| Account type | Minimum balance |
|---|---|
| Savings | Rs. 500 |
| Current | Rs. 0 |

## Project Structure

```
bank-management-system/
├── src/
│   └── main.cpp
├── .gitignore
├── LICENSE
├── Makefile
└── README.md
```

## Getting Started

### Prerequisites

A C++ compiler with C++14 support (e.g. `g++`).

### Build and Run

```bash
make
./bms
```

Or compile directly:

```bash
g++ -std=c++14 -o bms src/main.cpp
./bms
```

On Windows, run `bms.exe` instead of `./bms`.

## Usage

```
===== Bank Management Application =====
1. Create Account
2. Login
3. Exit
```

After logging in:

```
1. Deposit
2. Withdraw
3. Check Balance
4. Logout
```

## Data Format

Accounts are stored one per line in `accounts.dat`:

```
TYPE|accNo|name|salt|pinHash|balanceInPaise
SAVINGS|1001|Asha Rao|3fa91c0b2d7e4a55|1234567890123456789|150000
```

## Security Note

This project is for learning. PINs are hashed with a salted, iterated FNV-1a hash and the data file is not encrypted. A production banking system would use a proper password-hashing algorithm (bcrypt or Argon2), encrypted storage and a real database.

## License

Released under the [MIT License](LICENSE).
