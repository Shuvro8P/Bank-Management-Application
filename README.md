# Bank Management Application

A C++17 console application demonstrating object-oriented account management and local file persistence.

## Features

- Open customer accounts and check balances
- Deposit and withdraw amounts using integer cents
- Reject invalid amounts, duplicate accounts, missing accounts, and overdrafts
- Persist records across restarts using a quoted, line-oriented data file
- Write changes through a temporary file before replacing the account file
- Restrict the data file to owner read/write permissions where supported
- Automated tests for money parsing, account operations, persistence, and invalid records

This is an educational example, not production banking software. The local data file is plaintext and has no authentication or encryption; do not use it to store real financial or personal information.

## Build and run

Requirements: a C++17 compiler and CMake 3.16 or newer.

```bash
cmake -S . -B build
cmake --build build
./build/bank_app
```

By default, the app stores data in `data/accounts.db`. Pass a different path as the first argument:

```bash
./build/bank_app ./accounts.db
```

## Run tests

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```
