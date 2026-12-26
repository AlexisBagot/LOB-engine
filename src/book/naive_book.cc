#include "book/naive_book.hh"

#include <iostream>

#include "parser/parser.hh"

void NaiveBook::add(uint16_t locate, uint64_t ref, char side, uint32_t shares, uint32_t price) {
    SymbolBook &sb = books_[locate];
    Level &lvl = (side == 'B') ? sb.bids[price] : sb.asks[price];
    lvl.push_back(Order{ref, shares, price, locate, side});
    index_[ref] = OrderLoc{locate, price, side, std::prev(lvl.end())};
}

void NaiveBook::remove(uint64_t ref) {
    auto found = index_.find(ref);
    if (found == index_.end()) {
        ++orphans_;
        return;
    }

    const OrderLoc &loc = found->second;
    SymbolBook &sb = books_[loc.stock_locate];

    if (loc.side == 'B') {
        auto lvl = sb.bids.find(loc.price);
        lvl->second.erase(loc.it);
        if (lvl->second.empty())
            sb.bids.erase(lvl);
    } else {
        auto lvl = sb.asks.find(loc.price);
        lvl->second.erase(loc.it);
        if (lvl->second.empty())
            sb.asks.erase(lvl);
    }

    index_.erase(found);
}

void NaiveBook::reduce(uint64_t ref, uint32_t qty) {
    auto found = index_.find(ref);
    if (found == index_.end()) {
        ++orphans_;
        return;
    }

    Order &o = *found->second.it;
    if (qty >= o.shares)
        remove(ref);
    else
        o.shares -= qty;
}

void NaiveBook::on_message(std::span<const std::byte> m) {
    switch (std::to_integer<uint8_t>(m[0])) {
    case 'A':
    case 'F': {
        uint16_t locate = read_be(m, 1, 2);
        uint64_t ref = read_be(m, 11, 8);
        char side = static_cast<char>(std::to_integer<uint8_t>(m[19]));
        uint32_t shares = read_be(m, 20, 4);
        uint32_t price = read_be(m, 32, 4);
        add(locate, ref, side, shares, price);
        ++adds_;
        break;
    }
    case 'D':
        remove(read_be(m, 11, 8));
        ++deletes_;
        break;

    case 'X':
        reduce(read_be(m, 11, 8), read_be(m, 19, 4));
        ++cancels_;
        break;

    case 'E':
    case 'C':
        reduce(read_be(m, 11, 8), read_be(m, 19, 4));
        ++executes_;
        break;

    case 'U': {
        uint64_t old_ref = read_be(m, 11, 8);
        uint64_t new_ref = read_be(m, 19, 8);
        uint32_t shares = read_be(m, 27, 4);
        uint32_t price = read_be(m, 31, 4);

        auto found = index_.find(old_ref);
        if (found == index_.end()) {
            ++orphans_;
            break;
        }
        uint16_t locate = found->second.stock_locate;
        char side = found->second.side;

        remove(old_ref);
        add(locate, new_ref, side, shares, price);
        ++replaces_;
        break;
    }
    default:
        break;
    }
}

void NaiveBook::report() const {
    std::cout << "adds        : " << adds_ << "\n";
    std::cout << "deletes     : " << deletes_ << "\n";
    std::cout << "cancels     : " << cancels_ << "\n";
    std::cout << "executes    : " << executes_ << "\n";
    std::cout << "replaces    : " << replaces_ << "\n";
    std::cout << "orphans     : " << orphans_ << "\n";
    std::cout << "live orders : " << index_.size() << "\n";

    std::map<uint16_t, const SymbolBook *> sorted;
    for (const auto &entry : books_)
        sorted[entry.first] = &entry.second;

    for (const auto &entry : sorted) {
        const SymbolBook *sb = entry.second;
        if (sb->bids.empty() && sb->asks.empty())
            continue;

        std::cout << entry.first << " : ";
        if (sb->bids.empty())
            std::cout << "-";
        else
            std::cout << sb->bids.begin()->first;
        std::cout << " / ";
        if (sb->asks.empty())
            std::cout << "-";
        else
            std::cout << sb->asks.begin()->first;
        std::cout << "\n";
    }
}
