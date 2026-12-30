
#include <Arduino.h>
#include <cstddef>
#include <cstdint>

#include "ring_buffer.hpp"
#include "led_controller.hpp"
#include "command_interpreter.hpp"

constexpr std::uint8_t LED_PIN = 4U;
constexpr std::size_t RX_BUFFER_SIZE = 128U;

class SerialResponseSink : public ResponseSink {
public:
    void write(const char* text) override {
        Serial.println(text);
    }
};

RingBuffer<std::uint8_t, RX_BUFFER_SIZE> rxBuffer;
LedController led;
SerialResponseSink responseSink;

CommandInterpreter interpreter(
    rxBuffer,
    led,
    responseSink
);

void setup() {
    Serial.begin(115200);

    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    Serial.println("READY");
    Serial.println("Type HELP for commands.");
}

void loop() {
    while (Serial.available() > 0) {
        const int received = Serial.read();

        if (received >= 0) {
            // Overflow is recorded and reported by the interpreter.
            interpreter.receiveByte(
                static_cast<std::uint8_t>(received)
            );
        }
    }

    interpreter.process(
        static_cast<std::uint32_t>(millis())
    );

    digitalWrite(
        LED_PIN,
        led.isOn() ? HIGH : LOW
    );
}
