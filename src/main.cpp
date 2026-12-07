#include "bank.hpp"

#include <iostream>
#include <string>

namespace {

std::string prompt(const std::string& label) {
    std::cout << label;
    std::string value;
    if (!std::getline(std::cin, value)) {
        throw bank::InvalidInput("Input ended unexpectedly");
    }
    return value;
}

void print_menu() {
    std::cout << "\nBank Management Application\n"
              << "1. Open account\n"
              << "2. Deposit\n"
              << "3. Withdraw\n"
              << "4. Check balance\n"
              << "5. List accounts\n"
              << "0. Exit\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    const std::string data_file = argc > 1 ? argv[1] : "data/accounts.db";
    try {
        bank::Bank application(data_file);
        std::cout << "Account data: " << data_file << '\n';
        while (true) {
            print_menu();
            const std::string choice = prompt("> ");
            try {
                if (choice == "0") {
                    std::cout << "Goodbye.\n";
                    return 0;
                }
                if (choice == "1") {
                    const auto id = prompt("Account ID: ");
                    const auto name = prompt("Customer name: ");
                    application.open_account(id, name);
                    std::cout << "Account opened.\n";
                } else if (choice == "2" || choice == "3") {
                    const auto id = prompt("Account ID: ");
                    const auto amount = bank::parse_amount_cents(prompt("Amount: "));
                    if (choice == "2") {
                        application.deposit(id, amount);
                        std::cout << "Deposit complete.\n";
                    } else {
                        application.withdraw(id, amount);
                        std::cout << "Withdrawal complete.\n";
                    }
                } else if (choice == "4") {
                    const auto& account = application.get_account(prompt("Account ID: "));
                    std::cout << account.name() << " balance: "
                              << bank::format_amount(account.balance_cents()) << '\n';
                } else if (choice == "5") {
                    if (application.accounts().empty()) {
                        std::cout << "No accounts found.\n";
                    }
                    for (const auto& entry : application.accounts()) {
                        const auto& account = entry.second;
                        std::cout << account.id() << " | " << account.name() << " | "
                                  << bank::format_amount(account.balance_cents()) << '\n';
                    }
                } else {
                    std::cout << "Choose one of the listed options.\n";
                }
            } catch (const bank::BankError& error) {
                std::cerr << "Error: " << error.what() << '\n';
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "Unable to start bank application: " << error.what() << '\n';
        return 1;
    }
}
