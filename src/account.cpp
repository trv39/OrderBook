#include "account.hpp"

#include <cmath>
#include <stdexcept>

namespace ob {

namespace {

constexpr double kUsdtPerTick = 0.01;
constexpr double kUnitsPerCoin = 1000000.0;

double value_of(Price price, Quantity quantity) {
    return static_cast<double>(price) * kUsdtPerTick * (static_cast<double>(quantity) / kUnitsPerCoin);
}

void require_price(Price price) {
    if (price <= 0) {
        throw std::invalid_argument("price must be above 0");
    }
}

}

Account::Account(double cash, double fee_rate) : cash_(cash), fee_rate_(fee_rate) {
    if (!(cash >= 0.0) || !(fee_rate >= 0.0 && fee_rate < 1.0)) {
        throw std::invalid_argument("bad cash or fee rate");
    }
}

Fill Account::buy(Price price, double fraction) {
    require_price(price);
    if (!(fraction > 0.0 && fraction <= 1.0)) {
        throw std::invalid_argument("fraction must be above 0 and at most 1");
    }
    const double cost_per_coin = static_cast<double>(price) * kUsdtPerTick * (1.0 + fee_rate_);
    const auto quantity = static_cast<Quantity>(std::floor(cash_ * fraction / cost_per_coin * kUnitsPerCoin));
    if (quantity == 0) {
        return {price, 0, 0.0};
    }
    const Fill fill = execute(Side::Buy, price, quantity);
    cash_ -= value_of(fill.price, fill.quantity) + fill.fee;
    units_ += fill.quantity;
    return fill;
}

Fill Account::sell_all(Price price) {
    require_price(price);
    if (units_ == 0) {
        return {price, 0, 0.0};
    }
    const Fill fill = execute(Side::Sell, price, units_);
    cash_ += value_of(fill.price, fill.quantity) - fill.fee;
    units_ -= fill.quantity;
    return fill;
}

double Account::equity(Price price) const {
    return cash_ + value_of(price, units_);
}

Fill Account::execute(Side side, Price price, Quantity quantity) {
    const Side other = side == Side::Buy ? Side::Sell : Side::Buy;
    book_.add_limit({next_id_++, other, OrderType::Limit, price, quantity});
    const auto trades = book_.add_market({next_id_++, side, OrderType::Market, 0, quantity});

    Quantity filled = 0;
    for (const Trade& trade : trades) {
        if (trade.price != price) {
            throw std::logic_error("unexpected fill price");
        }
        filled += trade.quantity;
    }
    if (filled != quantity) {
        throw std::logic_error("order not fully filled");
    }
    return {price, filled, value_of(price, filled) * fee_rate_};
}

}
