// Interactive CLI. Commands (one per line):
//   BUY  <id> <price> <qty>       limit buy
//   SELL <id> <price> <qty>       limit sell
//   MBUY <id> <qty> / MSELL <id> <qty>   market orders
//   CANCEL <id>
//   MODIFY <id> <newQty>
//   TOP                           print best bid / ask
#include "orderbook/OrderBook.hpp"

#include <iostream>
#include <sstream>
#include <string>

int main() {
    ob::OrderBook book;
    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream in(line);
        std::string cmd;
        if (!(in >> cmd)) continue;
        try {
            ob::OrderId id{};
            ob::Price price{};
            ob::Quantity qty{};
            std::vector<ob::Trade> trades;

            if ((cmd == "BUY" || cmd == "SELL") && (in >> id >> price >> qty)) {
                trades = book.submit({id, cmd == "BUY" ? ob::Side::Buy : ob::Side::Sell,
                                      ob::OrderType::Limit, price, qty});
            } else if ((cmd == "MBUY" || cmd == "MSELL") && (in >> id >> qty)) {
                trades = book.submit({id, cmd == "MBUY" ? ob::Side::Buy : ob::Side::Sell,
                                      ob::OrderType::Market, 0, qty});
            } else if (cmd == "CANCEL" && (in >> id)) {
                std::cout << (book.cancel(id) ? "CANCELLED " : "UNKNOWN ") << id << "\n";
            } else if (cmd == "MODIFY" && (in >> id >> qty)) {
                std::cout << (book.modify(id, qty) ? "MODIFIED " : "UNKNOWN ") << id << "\n";
            } else if (cmd == "TOP") {
                auto bid = book.bestBid();
                auto ask = book.bestAsk();
                std::cout << "BID " << (bid ? std::to_string(*bid) : "-") << " | ASK "
                          << (ask ? std::to_string(*ask) : "-") << "\n";
            } else {
                std::cout << "ERROR bad command\n";
            }
            for (const auto& t : trades)
                std::cout << "TRADE buy=" << t.buyId << " sell=" << t.sellId
                          << " price=" << t.price << " qty=" << t.quantity << "\n";
        } catch (const std::exception& e) {
            std::cout << "ERROR " << e.what() << "\n";
        }
    }
}
