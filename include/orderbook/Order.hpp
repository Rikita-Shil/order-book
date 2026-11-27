#pragma once

#include <cstdint>
#include <string>

namespace ob {

using OrderId  = std::uint64_t;
using Price    = std::int64_t;   // price in ticks (e.g. cents) - never use double for money
using Quantity = std::uint64_t;

enum class Side { Buy, Sell };
enum class OrderType { Limit, Market };

struct Order {
    OrderId   id{};
    Side      side{Side::Buy};
    OrderType type{OrderType::Limit};
    Price     price{};      // ignored for Market orders
    Quantity  quantity{};   // remaining quantity
};

struct Trade {
    OrderId  buyId{};
    OrderId  sellId{};
    Price    price{};
    Quantity quantity{};

    bool operator==(const Trade&) const = default;
};

inline std::string toString(Side s) { return s == Side::Buy ? "BUY" : "SELL"; }

} // namespace ob
