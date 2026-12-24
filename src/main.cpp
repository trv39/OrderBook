#include <iostream>

#include "types.hpp"

int main() {
    ob::Order buy{1, ob::Side::Buy, ob::OrderType::Limit, 10025, 10};
    ob::Trade trade{1, 2, 10025, 6};

    std::cout << "order " << buy.id << " price " << buy.price << " qty " << buy.quantity << '\n';
    std::cout << "trade " << trade.buy_order_id << " with " << trade.sell_order_id << " qty " << trade.quantity << '\n';
}
