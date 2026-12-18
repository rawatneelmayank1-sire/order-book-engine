#include "order_book.hpp"
#include <cassert>
#include <cstdio>

int main() {
    {   // resting orders, no cross
        OrderBook b;
        assert(b.add(1, Side::Buy, 100, 10).empty());
        assert(b.add(2, Side::Sell, 105, 10).empty());
        assert(b.best_bid() == 100 && b.best_ask() == 105);
    }
    {   // simple full match at maker price
        OrderBook b;
        b.add(1, Side::Sell, 100, 5);
        auto t = b.add(2, Side::Buy, 102, 5);
        assert(t.size() == 1 && t[0].price == 100 && t[0].qty == 5);
        assert(t[0].taker_id == 2 && t[0].maker_id == 1);
        assert(b.order_count() == 0);
    }
    {   // partial fill: remainder rests
        OrderBook b;
        b.add(1, Side::Sell, 100, 5);
        auto t = b.add(2, Side::Buy, 100, 8);
        assert(t.size() == 1 && t[0].qty == 5);
        assert(b.best_bid() == 100 && b.best_ask() == -1);
        assert(b.order_count() == 1);
    }
    {   // time priority: older order at same price fills first
        OrderBook b;
        b.add(1, Side::Sell, 100, 5);
        b.add(2, Side::Sell, 100, 5);
        auto t = b.add(3, Side::Buy, 100, 5);
        assert(t.size() == 1 && t[0].maker_id == 1);
    }
    {   // price priority: better price fills first
        OrderBook b;
        b.add(1, Side::Sell, 101, 5);
        b.add(2, Side::Sell, 100, 5);
        auto t = b.add(3, Side::Buy, 101, 5);
        assert(t.size() == 1 && t[0].maker_id == 2 && t[0].price == 100);
    }
    {   // sweep several levels
        OrderBook b;
        b.add(1, Side::Sell, 100, 3);
        b.add(2, Side::Sell, 101, 3);
        auto t = b.add(3, Side::Buy, 101, 5);
        assert(t.size() == 2 && t[0].qty == 3 && t[1].qty == 2);
        assert(b.best_ask() == 101);
    }
    {   // cancel
        OrderBook b;
        b.add(1, Side::Buy, 100, 5);
        assert(b.cancel(1));
        assert(!b.cancel(1));
        assert(b.best_bid() == -1 && b.order_count() == 0);
    }
    std::puts("ALL TESTS PASSED");
    return 0;
}
