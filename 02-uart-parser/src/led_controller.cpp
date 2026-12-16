#include "led_controller.hpp"

LedController::LedController()
    : ledOn(false),
      blinking(false),
      intervalMs(0),
      lastToggleMs(0){}

void LedController::stopBlinking(){
    blinking = false;
    intervalMs = 0;
}

void LedController::execute(const ParsedCommand& command, std::uint32_t nowMs){
    if (command.error != CommandError::None){
        return;
    }

    switch (command.type){
        case CommandType::LedOn:
            stopBlinking();
            ledOn = true;
            break;

        case CommandType::LedOff:
            stopBlinking();
            ledOn = false;
            break;

        case CommandType::LedToggle:
            stopBlinking();
            ledOn = !ledOn;
            break;

        case CommandType::Blink:
            if (command.argument < MIN_BLINK_MS ||
                command.argument > MAX_BLINK_MS){
                break;
            }

            intervalMs = command.argument;
            lastToggleMs = nowMs;
            blinking = true;
            ledOn = true;
            break;

        case CommandType::Status:
        case CommandType::Help:
        case CommandType::Invalid:
            break;
    }
}

bool LedController::update(std::uint32_t nowMs){
    if (blinking){
        if ((nowMs - lastToggleMs) >= intervalMs){
            ledOn = !ledOn;
            lastToggleMs = nowMs;
        }
    }

    return ledOn;
}

bool LedController::isOn() const{
    return ledOn;
}

bool LedController::isBlinking() const{
    return blinking;
}

std::uint32_t LedController::getInterval() const{
    return intervalMs;
}
