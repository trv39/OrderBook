#pragma once

#include "order_book.hpp"

namespace ob {

struct Fill {
    Price price{};
    Quantity quantity{};
    double fee{};
};

class Account {
public:
    Account(double cash, double fee_rate);

    Fill buy(Price price, double fraction);
    Fill sell_all(Price price);

    double cash() const { return cash_; }
    Quantity units() const { return units_; }
    double equity(Price price) const;

private:
    Fill execute(Side side, Price price, Quantity quantity);

    OrderBook book_;
    OrderId next_id_{1};
    double cash_;
    double fee_rate_;
    Quantity units_{0};
};

}
