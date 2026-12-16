#ifndef PARSE_COMMAND_HPP
#define PARSE_COMMAND_HPP

#include <cstdint>

constexpr std::uint32_t MIN_BLINK_MS = 50;
constexpr std::uint32_t MAX_BLINK_MS = 5000;

enum class CommandType{
    LedOn, LedOff, LedToggle, Status, Help, Blink, Invalid
};

enum class CommandError{
    None, EmptyInput, UnknownCommand, InvalidArguments
};

struct ParsedCommand{
    CommandType type;
    CommandError error;
    std::uint32_t argument;
};
ParsedCommand parseCommand(const char* input);

#endif
