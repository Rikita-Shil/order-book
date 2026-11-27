#pragma once

#include "orderbook/Order.hpp"

#include <functional>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

namespace ob {

// A limit order book with price-time priority matching.
//
// Design:
//  - Each side is a std::map from price -> FIFO queue (std::list) of resting orders.
//    Bids are sorted high->low, asks low->high, so begin() is always the best price.
//  - An index from OrderId -> list iterator gives O(1) cancel after an O(log P) level lookup.
//  - std::list iterators stay valid when other elements are erased, which is why it is used.
class OrderBook {
public:
    // Submit an order. Returns the trades it produced (possibly empty).
    // Any unfilled Limit quantity rests on the book; unfilled Market quantity is discarded.
    // Throws std::invalid_argument for zero quantity, non-positive limit price or duplicate id.
    std::vector<Trade> submit(const Order& order);

    // Cancel a resting order. Returns false if the id is unknown (already filled or never existed).
    bool cancel(OrderId id);

    // Reduce or replace quantity of a resting order. Lowering quantity keeps time priority;
    // raising it loses priority (moves to back of the queue), like real exchanges.
    bool modify(OrderId id, Quantity newQuantity);

    std::optional<Price> bestBid() const;
    std::optional<Price> bestAsk() const;
    Quantity volumeAt(Side side, Price price) const;
    std::size_t restingOrderCount() const { return index_.size(); }

private:
    using Level = std::list<Order>;
    using Bids  = std::map<Price, Level, std::greater<Price>>;
    using Asks  = std::map<Price, Level, std::less<Price>>;

    struct Location {
        Side side;
        Price price;
        Level::iterator it;
    };

    template <typename OppositeBook>
    void match(Order& incoming, OppositeBook& opposite, std::vector<Trade>& trades);

    void rest(const Order& order);
    void eraseLocation(const Location& loc);

    Bids bids_;
    Asks asks_;
    std::unordered_map<OrderId, Location> index_;
};

} // namespace ob
