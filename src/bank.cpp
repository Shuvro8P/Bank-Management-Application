#include "bank.hpp"

#include <cstdio>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <system_error>
#include <utility>

namespace bank {
namespace {

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

}  // namespace

Account::Account(std::string id, std::string name, long long balance_cents)
    : id_(trim(id)), name_(trim(name)), balance_cents_(balance_cents) {
    if (id_.empty() || name_.empty()) {
        throw InvalidInput("Account ID and customer name must not be empty");
    }
    if (id_.find_first_of("\r\n") != std::string::npos ||
        name_.find_first_of("\r\n") != std::string::npos) {
        throw InvalidInput("Account ID and customer name cannot contain newlines");
    }
    if (balance_cents_ < 0) {
        throw InvalidInput("Account balance cannot be negative");
    }
}

const std::string& Account::id() const noexcept {
    return id_;
}

const std::string& Account::name() const noexcept {
    return name_;
}

long long Account::balance_cents() const noexcept {
    return balance_cents_;
}

void Account::deposit(long long amount_cents) {
    if (amount_cents <= 0) {
        throw InvalidInput("Deposit amount must be greater than zero");
    }
    if (balance_cents_ > std::numeric_limits<long long>::max() - amount_cents) {
        throw InvalidInput("Deposit would exceed the supported balance");
    }
    balance_cents_ += amount_cents;
}

void Account::withdraw(long long amount_cents) {
    if (amount_cents <= 0) {
        throw InvalidInput("Withdrawal amount must be greater than zero");
    }
    if (amount_cents > balance_cents_) {
        throw InvalidInput("Insufficient funds");
    }
    balance_cents_ -= amount_cents;
}

Bank::Bank(std::filesystem::path data_file) : data_file_(std::move(data_file)) {
    load();
}

void Bank::open_account(const std::string& id, const std::string& name) {
    Account account(id, name);
    const auto inserted = accounts_.emplace(account.id(), account);
    if (!inserted.second) {
        throw DuplicateAccount("Account " + account.id() + " already exists");
    }
    try {
        save();
    } catch (...) {
        accounts_.erase(account.id());
        throw;
    }
}

void Bank::deposit(const std::string& id, long long amount_cents) {
    Account& account = find_account(id);
    const auto previous_balance = account.balance_cents();
    account.deposit(amount_cents);
    try {
        save();
    } catch (...) {
        account.withdraw(account.balance_cents() - previous_balance);
        throw;
    }
}

void Bank::withdraw(const std::string& id, long long amount_cents) {
    Account& account = find_account(id);
    const auto previous_balance = account.balance_cents();
    account.withdraw(amount_cents);
    try {
        save();
    } catch (...) {
        account.deposit(previous_balance - account.balance_cents());
        throw;
    }
}

const Account& Bank::get_account(const std::string& id) const {
    const auto found = accounts_.find(id);
    if (found == accounts_.end()) {
        throw AccountNotFound("Account " + id + " was not found");
    }
    return found->second;
}

Account& Bank::find_account(const std::string& id) {
    const auto found = accounts_.find(id);
    if (found == accounts_.end()) {
        throw AccountNotFound("Account " + id + " was not found");
    }
    return found->second;
}

const std::map<std::string, Account>& Bank::accounts() const noexcept {
    return accounts_;
}

void Bank::load() {
    if (!std::filesystem::exists(data_file_)) {
        return;
    }
    std::ifstream input(data_file_);
    if (!input) {
        throw BankError("Cannot open account data file: " + data_file_.string());
    }

    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        if (trim(line).empty()) {
            continue;
        }
        std::istringstream row(line);
        std::string id;
        std::string name;
        long long balance_cents = 0;
        if (!(row >> std::quoted(id) >> std::quoted(name) >> balance_cents)) {
            throw BankError("Malformed account record at line " + std::to_string(line_number));
        }
        row >> std::ws;
        if (!row.eof()) {
            throw BankError("Unexpected data at line " + std::to_string(line_number));
        }
        Account account(id, name, balance_cents);
        if (!accounts_.emplace(account.id(), account).second) {
            throw BankError("Duplicate account in data file: " + account.id());
        }
    }
    if (input.bad()) {
        throw BankError("Error reading account data file: " + data_file_.string());
    }
}

void Bank::save() const {
    if (!data_file_.parent_path().empty()) {
        std::error_code directory_error;
        std::filesystem::create_directories(data_file_.parent_path(), directory_error);
        if (directory_error) {
            throw BankError("Cannot create data directory: " + directory_error.message());
        }
    }

    const std::filesystem::path temporary_file = data_file_.string() + ".tmp";
    {
        std::ofstream output(temporary_file, std::ios::trunc);
        if (!output) {
            throw BankError("Cannot write temporary account data file: " + temporary_file.string());
        }
        for (const auto& entry : accounts_) {
            const auto& account = entry.second;
            output << std::quoted(account.id()) << ' ' << std::quoted(account.name()) << ' '
                   << account.balance_cents() << '\n';
        }
        output.flush();
        if (!output) {
            throw BankError("Failed while writing account data file");
        }
    }

    std::error_code permission_error;
    std::filesystem::permissions(
        temporary_file,
        std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
        std::filesystem::perm_options::replace,
        permission_error);
    if (permission_error) {
        std::error_code remove_error;
        std::filesystem::remove(temporary_file, remove_error);
        throw BankError("Cannot restrict temporary account data file permissions: " +
                        permission_error.message());
    }

    std::error_code rename_error;
    std::filesystem::rename(temporary_file, data_file_, rename_error);
    if (rename_error) {
        std::error_code remove_error;
        std::filesystem::remove(temporary_file, remove_error);
        throw BankError("Cannot replace account data file: " + rename_error.message());
    }
}

long long parse_amount_cents(const std::string& amount) {
    const std::string value = trim(amount);
    if (value.empty() || value.front() == '-' || value.front() == '+') {
        throw InvalidInput("Enter a positive amount with up to two decimal places");
    }

    const auto decimal = value.find('.');
    if (decimal != std::string::npos && value.find('.', decimal + 1) != std::string::npos) {
        throw InvalidInput("Amount contains more than one decimal point");
    }

    const std::string whole = decimal == std::string::npos ? value : value.substr(0, decimal);
    const std::string fraction = decimal == std::string::npos ? "" : value.substr(decimal + 1);
    if (whole.empty() || fraction.size() > 2 ||
        (decimal != std::string::npos && fraction.empty())) {
        throw InvalidInput("Enter an amount with up to two decimal places");
    }

    long long whole_units = 0;
    for (const char digit : whole) {
        if (digit < '0' || digit > '9') {
            throw InvalidInput("Amount must contain digits only");
        }
        const int value_digit = digit - '0';
        if (whole_units > (std::numeric_limits<long long>::max() / 100 - value_digit) / 10) {
            throw InvalidInput("Amount is too large");
        }
        whole_units = whole_units * 10 + value_digit;
    }
    if (whole_units > std::numeric_limits<long long>::max() / 100) {
        throw InvalidInput("Amount is too large");
    }

    long long cents = whole_units * 100;
    int fractional_cents = 0;
    for (const char digit : fraction) {
        if (digit < '0' || digit > '9') {
            throw InvalidInput("Amount must contain digits only");
        }
        fractional_cents = fractional_cents * 10 + (digit - '0');
    }
    if (fraction.size() == 1) {
        fractional_cents *= 10;
    }
    if (cents > std::numeric_limits<long long>::max() - fractional_cents) {
        throw InvalidInput("Amount is too large");
    }
    cents += fractional_cents;
    if (cents == 0) {
        throw InvalidInput("Amount must be greater than zero");
    }
    return cents;
}

std::string format_amount(long long amount_cents) {
    const auto magnitude = amount_cents < 0
        ? static_cast<unsigned long long>(-(amount_cents + 1)) + 1
        : static_cast<unsigned long long>(amount_cents);
    std::ostringstream result;
    result << (amount_cents < 0 ? "-" : "") << '$' << magnitude / 100
           << '.' << std::setw(2) << std::setfill('0') << magnitude % 100;
    return result.str();
}

}  // namespace bank
