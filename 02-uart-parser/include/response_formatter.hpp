#ifndef RESPONSE_FORMATTER_HPP
#define RESPONSE_FORMATTER_HPP

#include <cstddef>
#include <cstdint>
#include "parse_command.hpp"

constexpr std::size_t RESPONSE_BUFFER_SIZE = 128;
struct LedState{
    bool isOn;
    bool isBlinking;
    std::uint32_t intervalMs;
};

bool formatResponse(
    const ParsedCommand& command,
    const LedState& state,
    char* buffer,
    std::size_t bufferSize
);

bool formatLineTooLong(
    char* buffer,
    std::size_t bufferSize
);

bool formatRxOverflow(
    char* buffer,
    std::size_t bufferSize
);

#endif
