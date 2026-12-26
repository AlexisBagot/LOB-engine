#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

template <typename C>
concept MessageConsumer = requires(C c, std::span<const std::byte> m) {
    { c.on_message(m) };
};

inline uint64_t read_be(std::span<const std::byte> data, size_t it, size_t length) {
    uint64_t value = 0;
    for (size_t i = 0; i < length; i++) {
        value = (value << 8) | std::to_integer<uint64_t>(data[it + i]);
    }
    return value;
}

template <MessageConsumer C> size_t parse(std::span<const std::byte> data, C &consumer) {
    size_t it = 0;
    while (it + 2 <= data.size()) {
        size_t len_message = read_be(data, it, 2);
        if (it + 2 + len_message > data.size())
            break;

        consumer.on_message(data.subspan(it + 2, len_message));

        it += len_message + 2;
    }
    return it;
}
