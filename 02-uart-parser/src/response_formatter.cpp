#include "response_formatter.hpp"
#include <cstdio>

bool formatResponse(
    const ParsedCommand& command,
    const LedState& state,
    char* buffer,
    std::size_t bufferSize)
{
    if (buffer == nullptr || bufferSize == 0){
        return false;
    }
    int written = -1;
    if (command.error != CommandError::None){
        switch (command.error){
            case CommandError::EmptyInput:
                buffer[0] = '\0';
                return true;
            case CommandError::UnknownCommand:
                written = std::snprintf(
                    buffer, bufferSize,
                    "ERR UNKNOWN COMMAND"
                );
                break;
            case CommandError::InvalidArguments:
                written = std::snprintf(
                    buffer, bufferSize,
                    "ERR INVALID ARGUMENTS"
                );
                break;
            case CommandError::None:
                break;
        }
    }
    else{
        switch (command.type){
            case CommandType::LedOn:
                written = std::snprintf(
                    buffer, bufferSize,
                    "OK LED ON"
                );
                break;
            case CommandType::LedOff:
                written = std::snprintf(
                    buffer, bufferSize,
                    "OK LED OFF"
                );
                break;
            case CommandType::LedToggle:
                written = std::snprintf(
                    buffer, bufferSize,
                    "OK LED TOGGLE"
                );
                break;
            case CommandType::Blink:
                written = std::snprintf(
                    buffer, bufferSize,
                    "OK BLINK %u",
                    static_cast<unsigned int>(command.argument)
                );
                break;
            case CommandType::Status:
                written = std::snprintf(
                    buffer, bufferSize,
                    "STATUS LED=%s MODE=%s INTERVAL=%u",
                    state.isOn ? "ON" : "OFF",
                    state.isBlinking ? "BLINK" : "STEADY",
                    static_cast<unsigned int>(
                        state.isBlinking ? state.intervalMs : 0U
                    )
                );
                break;
            case CommandType::Help:
                written = std::snprintf(
                    buffer, bufferSize,
                    "COMMANDS: LED ON|OFF|TOGGLE, BLINK %u-%u, STATUS, HELP",
                    static_cast<unsigned>(MIN_BLINK_MS),
                    static_cast<unsigned>(MAX_BLINK_MS)
                );
                break;
            case CommandType::Invalid:
                written = std::snprintf(
                    buffer, bufferSize,
                    "ERR INVALID COMMAND"
                );
                break;
        }
    }
    return written >= 0 &&
           static_cast<std::size_t>(written) < bufferSize;
}

bool formatLineTooLong(
    char* buffer,
    std::size_t bufferSize)
{
    if (buffer == nullptr || bufferSize == 0){
        return false;
    }
    const int written = std::snprintf(
        buffer,
        bufferSize,
        "ERR LINE TOO LONG"
    );
    return written >= 0 &&
           static_cast<std::size_t>(written) < bufferSize;
}

bool formatRxOverflow(
    char* buffer,
    std::size_t bufferSize)
{
    if (buffer == nullptr || bufferSize == 0){
        return false;
    }
    const int written = std::snprintf(
        buffer,
        bufferSize,
        "ERR RX OVERFLOW"
    );
    return written >= 0 &&
           static_cast<std::size_t>(written) < bufferSize;
}
