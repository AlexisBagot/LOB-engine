#pragma once

#include <cstddef>
#include <cstdint>
#include <list>
#include <map>
#include <span>
#include <unordered_map>

struct Order {
    uint64_t ref;
    uint32_t shares;
    uint32_t price;
    uint16_t stock_locate;
    char side;
};

using Level = std::list<Order>;

struct SymbolBook {
    std::map<uint32_t, Level, std::greater<uint32_t>> bids;
    std::map<uint32_t, Level> asks;
};

struct OrderLoc {
    uint16_t stock_locate;
    uint32_t price;
    char side;
    Level::iterator it;
};

class NaiveBook {
public:
    void on_message(std::span<const std::byte> m);
    void report() const;

private:
    void add(uint16_t locate, uint64_t ref, char side, uint32_t shares, uint32_t price);
    void remove(uint64_t ref);
    void reduce(uint64_t ref, uint32_t qty);

    std::unordered_map<uint16_t, SymbolBook> books_;
    std::unordered_map<uint64_t, OrderLoc> index_;

    uint64_t adds_ = 0;
    uint64_t deletes_ = 0;
    uint64_t cancels_ = 0;
    uint64_t executes_ = 0;
    uint64_t replaces_ = 0;
    uint64_t orphans_ = 0;
};
