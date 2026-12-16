#include "parse_command.hpp"
#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <cstddef>

namespace{
bool isSpace(char ch){
    return std::isspace(static_cast<unsigned char>(ch)) != 0;
}

bool equalsIgnoreCase(const char* text, std::size_t length, const char* expected) {
    std::size_t i = 0;
    while (i < length && expected[i] != '\0'){
        const unsigned char a =
            static_cast<unsigned char>(text[i]);
        const unsigned char b =
            static_cast<unsigned char>(expected[i]);
        if (std::toupper(a) != std::toupper(b)){
            return false;
        }
        ++i;
    }
    return i == length && expected[i] == '\0';
}

ParsedCommand makeError(CommandError error){
    return {
        CommandType::Invalid,
        error,
        0
    };
}

ParsedCommand makeCommand(CommandType type, std::uint32_t argument = 0){
    return {
        type,
        CommandError::None,
        argument
    };
}
}

ParsedCommand parseCommand(const char* input){
    if (input == nullptr){
        return makeError(CommandError::EmptyInput);
    }
    const char* cursor = input;
    while (*cursor != '\0' && isSpace(*cursor)){
        ++cursor;
    }
    if (*cursor == '\0'){
        return makeError(CommandError::EmptyInput);
    }
    const char* commandStart = cursor;
    while (*cursor != '\0' && !isSpace(*cursor)){
        ++cursor;
    }
    const std::size_t commandLength =
        static_cast<std::size_t>(cursor - commandStart);
    while (*cursor != '\0' && isSpace(*cursor)){
        ++cursor;
    }
    const char* argumentStart = cursor;
    while (*cursor != '\0' && !isSpace(*cursor)){
        ++cursor;
    }
    const std::size_t argumentLength =
        static_cast<std::size_t>(cursor - argumentStart);
    while (*cursor != '\0' && isSpace(*cursor)){
        ++cursor;
    }
    const bool hasExtraArguments = (*cursor != '\0');
    if (equalsIgnoreCase(commandStart, commandLength, "LED")){
        if (hasExtraArguments || argumentLength == 0){
            return makeError(CommandError::InvalidArguments);
        }
        if (equalsIgnoreCase(argumentStart, argumentLength, "ON")){
            return makeCommand(CommandType::LedOn);
        }
        if (equalsIgnoreCase(argumentStart, argumentLength, "OFF")){
            return makeCommand(CommandType::LedOff);
        }
        if (equalsIgnoreCase(argumentStart, argumentLength, "TOGGLE")){
            return makeCommand(CommandType::LedToggle);
        }
        return makeError(CommandError::InvalidArguments);
    }
    if (equalsIgnoreCase(commandStart, commandLength, "STATUS")){
        if (argumentLength != 0){
            return makeError(CommandError::InvalidArguments);
        }
        return makeCommand(CommandType::Status);
    }
    if (equalsIgnoreCase(commandStart, commandLength, "HELP")){
        if (argumentLength != 0){
            return makeError(CommandError::InvalidArguments);
        }
        return makeCommand(CommandType::Help);
    }
    if (equalsIgnoreCase(commandStart, commandLength, "BLINK")){
        if (hasExtraArguments || argumentLength == 0){
            return makeError(CommandError::InvalidArguments);
        }
        constexpr std::size_t NUMBER_BUFFER_SIZE = 32;
        if (argumentLength >= NUMBER_BUFFER_SIZE){
            return makeError(CommandError::InvalidArguments);
        }
        char number[NUMBER_BUFFER_SIZE]{};
        for (std::size_t i = 0; i < argumentLength; ++i){
            number[i] = argumentStart[i];
        }
        errno = 0;
        char* end = nullptr;
        const long value = std::strtol(number, &end, 10);
        if (errno == ERANGE || end == number || *end != '\0'){
            return makeError(CommandError::InvalidArguments);
        }
        if (value < static_cast<long>(MIN_BLINK_MS) ||
            value > static_cast<long>(MAX_BLINK_MS)){
            return makeError(CommandError::InvalidArguments);
        }
        return makeCommand(
            CommandType::Blink,
            static_cast<std::uint32_t>(value)
        );
    }
    return makeError(CommandError::UnknownCommand);
}
