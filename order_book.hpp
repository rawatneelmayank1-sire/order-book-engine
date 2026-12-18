#pragma once
#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <unordered_map>
#include <vector>

enum class Side : uint8_t { Buy, Sell };

struct Order {
    uint64_t id;
    Side side;
    int64_t price;     // integer ticks (never use float for prices)
    int64_t qty;       // remaining quantity
};

struct Trade {
    uint64_t taker_id;
    uint64_t maker_id;
    int64_t price;
    int64_t qty;
};

// Price-time priority limit order book.
//  - bids: highest price first, asks: lowest price first
//  - inside one price level orders are in a FIFO list (time priority)
class OrderBook {
public:
    // Add a limit order. Matches immediately against the opposite side if prices cross.
    // Whatever is left rests in the book. Returns trades produced.
    std::vector<Trade> add(uint64_t id, Side side, int64_t price, int64_t qty) {
        std::vector<Trade> trades;
        if (side == Side::Buy) match(asks_, id, price, qty, trades, /*buy=*/true);
        else                   match(bids_, id, price, qty, trades, /*buy=*/false);
        if (qty > 0) rest(id, side, price, qty);
        return trades;
    }

    bool cancel(uint64_t id) {
        auto it = index_.find(id);
        if (it == index_.end()) return false;
        Loc& loc = it->second;
        if (loc.side == Side::Buy) erase_from(bids_, loc);
        else                       erase_from(asks_, loc);
        index_.erase(it);
        return true;
    }

    int64_t best_bid() const { return bids_.empty() ? -1 : bids_.begin()->first; }
    int64_t best_ask() const { return asks_.empty() ? -1 : asks_.begin()->first; }
    size_t order_count() const { return index_.size(); }

private:
    using Level = std::list<Order>;
    using Bids = std::map<int64_t, Level, std::greater<int64_t>>;
    using Asks = std::map<int64_t, Level, std::less<int64_t>>;
    struct Loc { Side side; int64_t price; Level::iterator it; };

    Bids bids_;
    Asks asks_;
    std::unordered_map<uint64_t, Loc> index_;

    template <class BookSide>
    void match(BookSide& book, uint64_t id, int64_t price, int64_t& qty,
               std::vector<Trade>& trades, bool buy) {
        while (qty > 0 && !book.empty()) {
            auto lvl_it = book.begin();
            int64_t lvl_price = lvl_it->first;
            bool crosses = buy ? (lvl_price <= price) : (lvl_price >= price);
            if (!crosses) break;
            Level& level = lvl_it->second;
            while (qty > 0 && !level.empty()) {
                Order& maker = level.front();
                int64_t fill = qty < maker.qty ? qty : maker.qty;
                trades.push_back({id, maker.id, lvl_price, fill});
                qty -= fill;
                maker.qty -= fill;
                if (maker.qty == 0) {
                    index_.erase(maker.id);
                    level.pop_front();
                }
            }
            if (level.empty()) book.erase(lvl_it);
        }
    }

    void rest(uint64_t id, Side side, int64_t price, int64_t qty) {
        if (side == Side::Buy) {
            Level& lv = bids_[price];
            lv.push_back({id, side, price, qty});
            index_[id] = {side, price, std::prev(lv.end())};
        } else {
            Level& lv = asks_[price];
            lv.push_back({id, side, price, qty});
            index_[id] = {side, price, std::prev(lv.end())};
        }
    }

    template <class BookSide>
    void erase_from(BookSide& book, Loc& loc) {
        auto lvl = book.find(loc.price);
        lvl->second.erase(loc.it);
        if (lvl->second.empty()) book.erase(lvl);
    }
};
