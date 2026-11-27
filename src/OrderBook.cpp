#include "orderbook/OrderBook.hpp"

#include <algorithm>
#include <stdexcept>

namespace ob {

namespace {

bool crosses(const Order& incoming, Price restingPrice) {
    if (incoming.type == OrderType::Market) return true;
    return incoming.side == Side::Buy ? incoming.price >= restingPrice
                                      : incoming.price <= restingPrice;
}

} // namespace

std::vector<Trade> OrderBook::submit(const Order& order) {
    if (order.quantity == 0) throw std::invalid_argument("quantity must be > 0");
    if (order.type == OrderType::Limit && order.price <= 0)
        throw std::invalid_argument("limit price must be > 0");
    if (index_.contains(order.id)) throw std::invalid_argument("duplicate order id");

    Order incoming = order;
    std::vector<Trade> trades;

    if (incoming.side == Side::Buy) match(incoming, asks_, trades);
    else                            match(incoming, bids_, trades);

    if (incoming.quantity > 0 && incoming.type == OrderType::Limit) rest(incoming);
    return trades;
}

template <typename OppositeBook>
void OrderBook::match(Order& incoming, OppositeBook& opposite, std::vector<Trade>& trades) {
    while (incoming.quantity > 0 && !opposite.empty()) {
        auto levelIt = opposite.begin();              // best opposite price
        if (!crosses(incoming, levelIt->first)) break;

        Level& level = levelIt->second;
        while (incoming.quantity > 0 && !level.empty()) {
            Order& resting = level.front();           // oldest order at this price
            const Quantity fill = std::min(incoming.quantity, resting.quantity);

            const bool incomingIsBuy = incoming.side == Side::Buy;
            trades.push_back(Trade{
                incomingIsBuy ? incoming.id : resting.id,
                incomingIsBuy ? resting.id : incoming.id,
                resting.price,                        // trade at the resting order's price
                fill});

            incoming.quantity -= fill;
            resting.quantity -= fill;
            if (resting.quantity == 0) {
                index_.erase(resting.id);
                level.pop_front();
            }
        }
        if (level.empty()) opposite.erase(levelIt);
    }
}

void OrderBook::rest(const Order& order) {
    Level::iterator it;
    if (order.side == Side::Buy) {
        auto& level = bids_[order.price];
        it = level.insert(level.end(), order);
    } else {
        auto& level = asks_[order.price];
        it = level.insert(level.end(), order);
    }
    index_.emplace(order.id, Location{order.side, order.price, it});
}

void OrderBook::eraseLocation(const Location& loc) {
    if (loc.side == Side::Buy) {
        auto levelIt = bids_.find(loc.price);
        levelIt->second.erase(loc.it);
        if (levelIt->second.empty()) bids_.erase(levelIt);
    } else {
        auto levelIt = asks_.find(loc.price);
        levelIt->second.erase(loc.it);
        if (levelIt->second.empty()) asks_.erase(levelIt);
    }
}

bool OrderBook::cancel(OrderId id) {
    auto found = index_.find(id);
    if (found == index_.end()) return false;
    eraseLocation(found->second);
    index_.erase(found);
    return true;
}

bool OrderBook::modify(OrderId id, Quantity newQuantity) {
    auto found = index_.find(id);
    if (found == index_.end()) return false;
    if (newQuantity == 0) return cancel(id);

    Order& current = *found->second.it;
    if (newQuantity <= current.quantity) {
        current.quantity = newQuantity;              // keep time priority
        return true;
    }
    Order updated = current;                         // increase -> lose priority
    updated.quantity = newQuantity;
    cancel(id);
    rest(updated);
    return true;
}

std::optional<Price> OrderBook::bestBid() const {
    if (bids_.empty()) return std::nullopt;
    return bids_.begin()->first;
}

std::optional<Price> OrderBook::bestAsk() const {
    if (asks_.empty()) return std::nullopt;
    return asks_.begin()->first;
}

Quantity OrderBook::volumeAt(Side side, Price price) const {
    auto sum = [](const Level& level) {
        Quantity total = 0;
        for (const auto& o : level) total += o.quantity;
        return total;
    };
    if (side == Side::Buy) {
        auto it = bids_.find(price);
        return it == bids_.end() ? 0 : sum(it->second);
    }
    auto it = asks_.find(price);
    return it == asks_.end() ? 0 : sum(it->second);
}

} // namespace ob
