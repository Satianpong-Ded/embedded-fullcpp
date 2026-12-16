#ifndef LED_CONTROLLER_HPP
#define LED_CONTROLLER_HPP

#include <cstdint>
#include "parse_command.hpp"

class LedController{
public:
    LedController();
    void execute(
        const ParsedCommand& command,
        std::uint32_t nowMs
    );
    bool update(std::uint32_t nowMs);
    bool isOn() const;
    bool isBlinking() const;
    std::uint32_t getInterval() const;
private:
    bool ledOn;
    bool blinking;
    std::uint32_t intervalMs;
    std::uint32_t lastToggleMs;
    void stopBlinking();
};

#endif
