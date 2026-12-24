#include "account.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

int failures = 0;

void check(bool ok, const std::string& name) {
    std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
    if (!ok) {
        ++failures;
    }
}

bool near(double a, double b) {
    return std::fabs(a - b) < 1e-6;
}

}

int main() {
    ob::Account account(10000.0, 0.001);
    const auto bought = account.buy(5000000, 1.0);
    check(bought.quantity == 199800 && near(bought.fee, 9.99), "full buy size and fee");
    check(near(account.cash(), 0.01) && account.units() == 199800, "cash and coins after buy");
    check(near(account.equity(5000000), 9990.01), "equity counts coins at given price");

    const auto sold = account.sell_all(6000000);
    check(sold.quantity == 199800 && near(sold.fee, 11.988), "sell all size and fee");
    check(near(account.cash(), 11976.022) && account.units() == 0, "cash and coins after sell");
    check(account.sell_all(6000000).quantity == 0, "selling with no coins does nothing");

    ob::Account half(10000.0, 0.001);
    half.buy(5000000, 0.5);
    check(half.units() == 99900 && near(half.cash(), 5000.005), "half buy uses half the cash");

    ob::Account poor(0.0, 0.001);
    check(poor.buy(5000000, 1.0).quantity == 0, "no cash means no buy");

    bool threw = false;
    try {
        half.buy(5000000, 1.5);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    check(threw, "fraction above 1 is rejected");

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
