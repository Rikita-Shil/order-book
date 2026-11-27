#include "orderbook/OrderBook.hpp"

#include <gtest/gtest.h>

using namespace ob;

namespace {
Order limit(OrderId id, Side side, Price price, Quantity qty) {
    return Order{id, side, OrderType::Limit, price, qty};
}
Order market(OrderId id, Side side, Quantity qty) {
    return Order{id, side, OrderType::Market, 0, qty};
}
} // namespace

TEST(OrderBook, EmptyBookHasNoPrices) {
    OrderBook book;
    EXPECT_FALSE(book.bestBid());
    EXPECT_FALSE(book.bestAsk());
}

TEST(OrderBook, NonCrossingOrdersRest) {
    OrderBook book;
    EXPECT_TRUE(book.submit(limit(1, Side::Buy, 100, 10)).empty());
    EXPECT_TRUE(book.submit(limit(2, Side::Sell, 101, 5)).empty());
    EXPECT_EQ(book.bestBid(), 100);
    EXPECT_EQ(book.bestAsk(), 101);
    EXPECT_EQ(book.restingOrderCount(), 2u);
}

TEST(OrderBook, FullMatchAtRestingPrice) {
    OrderBook book;
    book.submit(limit(1, Side::Sell, 100, 10));
    auto trades = book.submit(limit(2, Side::Buy, 105, 10));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0], (Trade{2, 1, 100, 10}));   // trades at resting price, not 105
    EXPECT_EQ(book.restingOrderCount(), 0u);
}

TEST(OrderBook, PartialFillLeavesRemainderResting) {
    OrderBook book;
    book.submit(limit(1, Side::Sell, 100, 4));
    auto trades = book.submit(limit(2, Side::Buy, 100, 10));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].quantity, 4u);
    EXPECT_EQ(book.bestBid(), 100);
    EXPECT_EQ(book.volumeAt(Side::Buy, 100), 6u);
}

TEST(OrderBook, TimePriorityWithinLevel) {
    OrderBook book;
    book.submit(limit(1, Side::Sell, 100, 5));
    book.submit(limit(2, Side::Sell, 100, 5));
    auto trades = book.submit(limit(3, Side::Buy, 100, 5));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].sellId, 1u);                // first in, first filled
}

TEST(OrderBook, PricePriorityWalksTheBook) {
    OrderBook book;
    book.submit(limit(1, Side::Sell, 102, 5));
    book.submit(limit(2, Side::Sell, 101, 5));
    auto trades = book.submit(limit(3, Side::Buy, 102, 8));
    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[0], (Trade{3, 2, 101, 5}));    // cheaper ask first
    EXPECT_EQ(trades[1], (Trade{3, 1, 102, 3}));
    EXPECT_EQ(book.volumeAt(Side::Sell, 102), 2u);
}

TEST(OrderBook, MarketOrderNeverRests) {
    OrderBook book;
    book.submit(limit(1, Side::Buy, 99, 3));
    auto trades = book.submit(market(2, Side::Sell, 10));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].quantity, 3u);
    EXPECT_FALSE(book.bestAsk());                   // unfilled 7 discarded
    EXPECT_FALSE(book.bestBid());
}

TEST(OrderBook, CancelRemovesOrder) {
    OrderBook book;
    book.submit(limit(1, Side::Buy, 100, 10));
    EXPECT_TRUE(book.cancel(1));
    EXPECT_FALSE(book.bestBid());
    EXPECT_FALSE(book.cancel(1));                   // second cancel fails
}

TEST(OrderBook, ModifyDownKeepsPriorityModifyUpLosesIt) {
    OrderBook book;
    book.submit(limit(1, Side::Sell, 100, 5));
    book.submit(limit(2, Side::Sell, 100, 5));
    book.modify(1, 3);                              // still first
    auto t1 = book.submit(limit(3, Side::Buy, 100, 1));
    EXPECT_EQ(t1[0].sellId, 1u);

    book.modify(1, 50);                             // now behind order 2
    auto t2 = book.submit(limit(4, Side::Buy, 100, 1));
    EXPECT_EQ(t2[0].sellId, 2u);
}

TEST(OrderBook, RejectsInvalidOrders) {
    OrderBook book;
    EXPECT_THROW(book.submit(limit(1, Side::Buy, 100, 0)), std::invalid_argument);
    EXPECT_THROW(book.submit(limit(2, Side::Buy, 0, 5)), std::invalid_argument);
    book.submit(limit(3, Side::Buy, 100, 5));
    EXPECT_THROW(book.submit(limit(3, Side::Buy, 100, 5)), std::invalid_argument);
}
