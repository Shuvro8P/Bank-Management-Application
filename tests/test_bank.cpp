#include "bank.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>

namespace {

std::filesystem::path test_file(const std::string& name) {
    const auto directory = std::filesystem::temp_directory_path() / "bank-management-tests";
    std::filesystem::create_directories(directory);
    const auto file = directory / name;
    std::error_code error;
    std::filesystem::remove(file, error);
    return file;
}

template <typename Exception, typename Function>
void expect_throw(Function function) {
    bool thrown = false;
    try {
        function();
    } catch (const Exception&) {
        thrown = true;
    }
    assert(thrown);
}

void money_parsing() {
    assert(bank::parse_amount_cents("12") == 1200);
    assert(bank::parse_amount_cents("12.3") == 1230);
    assert(bank::parse_amount_cents("12.34") == 1234);
    assert(bank::format_amount(1234) == "$12.34");
    assert(bank::format_amount(std::numeric_limits<long long>::min()) ==
           "-$92233720368547758.08");
    expect_throw<bank::InvalidInput>([] { bank::parse_amount_cents("1.234"); });
    expect_throw<bank::InvalidInput>([] { bank::parse_amount_cents("-2"); });
    expect_throw<bank::InvalidInput>([] { bank::parse_amount_cents("0.00"); });
}

void account_operations_and_persistence() {
    const auto file = test_file("accounts.db");
    {
        bank::Bank application(file);
        application.open_account("A-1", "Ada Lovelace");
        application.deposit("A-1", 2500);
        application.withdraw("A-1", 400);
        assert(application.get_account("A-1").balance_cents() == 2100);
        expect_throw<bank::DuplicateAccount>([&] {
            application.open_account("A-1", "Duplicate");
        });
        expect_throw<bank::InvalidInput>([&] {
            application.withdraw("A-1", 2200);
        });
        expect_throw<bank::AccountNotFound>([&] {
            application.get_account("missing");
        });
    }

    bank::Bank reloaded(file);
    assert(reloaded.get_account("A-1").name() == "Ada Lovelace");
    assert(reloaded.get_account("A-1").balance_cents() == 2100);
    const auto permissions = std::filesystem::status(file).permissions();
    assert((permissions & std::filesystem::perms::group_read) == std::filesystem::perms::none);
    assert((permissions & std::filesystem::perms::others_read) == std::filesystem::perms::none);
    std::filesystem::remove(file);
}

void malformed_storage_is_rejected() {
    const auto file = test_file("malformed.db");
    {
        std::ofstream output(file);
        output << "not a valid record\n";
    }
    expect_throw<bank::BankError>([&] {
        bank::Bank application(file);
    });
    std::filesystem::remove(file);
}

}  // namespace

int main() {
    money_parsing();
    account_operations_and_persistence();
    malformed_storage_is_rejected();
}
