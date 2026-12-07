#pragma once

#include <filesystem>
#include <map>
#include <stdexcept>
#include <string>

namespace bank {

class BankError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class InvalidInput : public BankError {
public:
    using BankError::BankError;
};

class AccountNotFound : public BankError {
public:
    using BankError::BankError;
};

class DuplicateAccount : public BankError {
public:
    using BankError::BankError;
};

class Account {
public:
    Account(std::string id, std::string name, long long balance_cents = 0);

    const std::string& id() const noexcept;
    const std::string& name() const noexcept;
    long long balance_cents() const noexcept;
    void deposit(long long amount_cents);
    void withdraw(long long amount_cents);

private:
    std::string id_;
    std::string name_;
    long long balance_cents_;
};

class Bank {
public:
    explicit Bank(std::filesystem::path data_file);

    void open_account(const std::string& id, const std::string& name);
    void deposit(const std::string& id, long long amount_cents);
    void withdraw(const std::string& id, long long amount_cents);
    const Account& get_account(const std::string& id) const;
    const std::map<std::string, Account>& accounts() const noexcept;

private:
    std::filesystem::path data_file_;
    std::map<std::string, Account> accounts_;

    Account& find_account(const std::string& id);
    void load();
    void save() const;
};

long long parse_amount_cents(const std::string& amount);
std::string format_amount(long long amount_cents);

}  // namespace bank
