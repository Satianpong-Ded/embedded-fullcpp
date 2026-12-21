#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

#include "check.hpp"
#include "ring_buffer.hpp"
#include "command_interpreter.hpp"
#include "led_controller.hpp"
#include "response_formatter.hpp"

class TestResponseSink : public ResponseSink {
public:
    static constexpr std::size_t MAX_MESSAGES = 16U;
    static constexpr std::size_t MESSAGE_SIZE = 128U;

    TestResponseSink() : messageCount(0U) {
        for (std::size_t i = 0U; i < MAX_MESSAGES; ++i) {
            messages[i][0] = '\0';
        }
    }

    void write(const char* message) override {
        CHECK(message != nullptr);
        CHECK(messageCount < MAX_MESSAGES);

        std::snprintf(
            messages[messageCount],
            MESSAGE_SIZE,
            "%s",
            message
        );

        ++messageCount;
    }

    std::size_t count() const {
        return messageCount;
    }

    const char* get(std::size_t index) const {
        CHECK(index < messageCount);
        return messages[index];
    }

private:
    char messages[MAX_MESSAGES][MESSAGE_SIZE];
    std::size_t messageCount;
};

// Sends text through receiveByte() and returns how many bytes were lost.
std::size_t feed(CommandInterpreter& interpreter, const char* text) {
    std::size_t lost = 0U;

    for (std::size_t i = 0U; text[i] != '\0'; ++i) {
        const auto byte = static_cast<std::uint8_t>(text[i]);

        if (!interpreter.receiveByte(byte)) {
            ++lost;
        }
    }

    return lost;
}

void testSingleCommandByteByByte() {
    RingBuffer<std::uint8_t, 32U> rxBuffer;
    LedController led;
    TestResponseSink sink;

    CommandInterpreter interpreter(rxBuffer, led, sink);

    const char* command = "LED ON\n";

    for (std::size_t i = 0U; command[i] != '\0'; ++i) {
        const auto byte = static_cast<std::uint8_t>(command[i]);

        CHECK(interpreter.receiveByte(byte));
        interpreter.process(100U);
    }

    CHECK(sink.count() == 1U);
    CHECK(std::strcmp(sink.get(0U), "OK LED ON") == 0);
    CHECK(led.isOn());
    CHECK(!led.isBlinking());
}

void testMultipleCommandsInOneBatch() {
    RingBuffer<std::uint8_t, 64U> rxBuffer;
    LedController led;
    TestResponseSink sink;

    CommandInterpreter interpreter(rxBuffer, led, sink);

    CHECK(feed(interpreter, "LED ON\nSTATUS\n") == 0U);
    interpreter.process(100U);

    CHECK(sink.count() == 2U);
    CHECK(std::strcmp(sink.get(0U), "OK LED ON") == 0);
    CHECK(
        std::strcmp(
            sink.get(1U),
            "STATUS LED=ON MODE=STEADY INTERVAL=0"
        ) == 0
    );
    CHECK(led.isOn());
}

void testCommandAcrossMultipleProcessCalls() {
    RingBuffer<std::uint8_t, 32U> rxBuffer;
    LedController led;
    TestResponseSink sink;

    CommandInterpreter interpreter(rxBuffer, led, sink);

    CHECK(feed(interpreter, "LED ") == 0U);
    interpreter.process(100U);

    CHECK(sink.count() == 0U);
    CHECK(!led.isOn());

    CHECK(feed(interpreter, "ON\n") == 0U);
    interpreter.process(200U);

    CHECK(sink.count() == 1U);
    CHECK(std::strcmp(sink.get(0U), "OK LED ON") == 0);
    CHECK(led.isOn());
}

void testEmptyLineProducesNoResponse() {
    RingBuffer<std::uint8_t, 16U> rxBuffer;
    LedController led;
    TestResponseSink sink;

    CommandInterpreter interpreter(rxBuffer, led, sink);

    CHECK(feed(interpreter, "\n\r\n") == 0U);
    interpreter.process(100U);

    CHECK(sink.count() == 0U);
}

void testLongLineThenValidCommand() {
    RingBuffer<std::uint8_t, 128U> rxBuffer;
    LedController led;
    TestResponseSink sink;

    CommandInterpreter interpreter(rxBuffer, led, sink);

    for (std::size_t i = 0U; i < 70U; ++i) {
        CHECK(interpreter.receiveByte(static_cast<std::uint8_t>('A')));
    }

    CHECK(interpreter.receiveByte(static_cast<std::uint8_t>('\n')));
    CHECK(feed(interpreter, "LED ON\n") == 0U);
    interpreter.process(100U);

    CHECK(sink.count() == 2U);
    CHECK(std::strcmp(sink.get(0U), "ERR LINE TOO LONG") == 0);
    CHECK(std::strcmp(sink.get(1U), "OK LED ON") == 0);
    CHECK(led.isOn());
}

void testReceiveByteReportsLoss() {
    RingBuffer<std::uint8_t, 2U> rxBuffer;
    LedController led;
    TestResponseSink sink;

    CommandInterpreter interpreter(rxBuffer, led, sink);

    CHECK(interpreter.receiveByte(1U));
    CHECK(interpreter.receiveByte(2U));
    CHECK(interpreter.getRxOverflowCount() == 0U);

    CHECK(!interpreter.receiveByte(3U));
    CHECK(interpreter.getRxOverflowCount() == 1U);
}

void testRingBufferOverflowThenResync() {
    RingBuffer<std::uint8_t, 8U> rxBuffer;
    LedController led;
    TestResponseSink sink;

    CommandInterpreter interpreter(rxBuffer, led, sink);

    // Fill the ring buffer with an incomplete command.
    CHECK(feed(interpreter, "LED ON X") == 0U);

    // This byte is rejected because the ring buffer is full.
    CHECK(!interpreter.receiveByte(static_cast<std::uint8_t>('Y')));
    CHECK(interpreter.getRxOverflowCount() == 1U);

    // The damaged (incomplete) line must be discarded.
    interpreter.process(100U);

    CHECK(sink.count() == 1U);
    CHECK(std::strcmp(sink.get(0U), "ERR RX OVERFLOW") == 0);
    CHECK(!led.isOn());

    // The newline ends the damaged line. The next command is valid.
    CHECK(feed(interpreter, "\nLED ON\n") == 0U);
    interpreter.process(200U);

    CHECK(sink.count() == 2U);
    CHECK(std::strcmp(sink.get(1U), "OK LED ON") == 0);
    CHECK(led.isOn());
}

void testCompleteLineBeforeOverflowIsExecuted() {
    RingBuffer<std::uint8_t, 10U> rxBuffer;
    LedController led;
    TestResponseSink sink;

    CommandInterpreter interpreter(rxBuffer, led, sink);

    // 11 bytes into a 10-byte buffer: the last 'T' is lost.
    CHECK(feed(interpreter, "LED ON\nSTAT") == 1U);
    interpreter.process(100U);

    // The complete line before the gap still runs; the partial one is dropped.
    CHECK(sink.count() == 2U);
    CHECK(std::strcmp(sink.get(0U), "OK LED ON") == 0);
    CHECK(std::strcmp(sink.get(1U), "ERR RX OVERFLOW") == 0);
    CHECK(led.isOn());

    // The rest of the damaged line is discarded silently.
    CHECK(feed(interpreter, "US\n") == 0U);
    interpreter.process(200U);
    CHECK(sink.count() == 2U);

    // Normal operation resumes with the next line.
    CHECK(feed(interpreter, "LED OFF\n") == 0U);
    interpreter.process(300U);

    CHECK(sink.count() == 3U);
    CHECK(std::strcmp(sink.get(2U), "OK LED OFF") == 0);
    CHECK(!led.isOn());
}

// Known limitation: if the lost byte is the '\n' itself, the receiver cannot
// tell, so it also discards the next line (silently) before resynchronising.
void testLostNewlineAlsoDiscardsNextLine() {
    RingBuffer<std::uint8_t, 9U> rxBuffer;
    LedController led;
    TestResponseSink sink;

    CommandInterpreter interpreter(rxBuffer, led, sink);

    CHECK(feed(interpreter, "LED ON\n") == 0U);
    interpreter.process(100U);

    CHECK(sink.count() == 1U);
    CHECK(led.isOn());

    // 10 bytes into a 9-byte buffer: the final '\n' is lost.
    CHECK(feed(interpreter, "  LED OFF\n") == 1U);
    interpreter.process(200U);

    CHECK(sink.count() == 2U);
    CHECK(std::strcmp(sink.get(1U), "ERR RX OVERFLOW") == 0);
    CHECK(led.isOn());

    // This valid line is swallowed as the tail of the damaged one.
    CHECK(feed(interpreter, "STATUS\n") == 0U);
    interpreter.process(300U);
    CHECK(sink.count() == 2U);

    CHECK(feed(interpreter, "LED OFF\n") == 0U);
    interpreter.process(400U);

    CHECK(sink.count() == 3U);
    CHECK(std::strcmp(sink.get(2U), "OK LED OFF") == 0);
    CHECK(!led.isOn());
}

void testMultipleLostBytesAreCounted() {
    RingBuffer<std::uint8_t, 4U> rxBuffer;
    LedController led;
    TestResponseSink sink;

    CommandInterpreter interpreter(rxBuffer, led, sink);

    CHECK(feed(interpreter, "ABCDEFGH") == 4U);
    CHECK(interpreter.getRxOverflowCount() == 4U);

    interpreter.process(100U);

    // Several lost bytes in one burst give a single report.
    CHECK(sink.count() == 1U);
    CHECK(std::strcmp(sink.get(0U), "ERR RX OVERFLOW") == 0);
}

void testOneReportPerDamagedLine() {
    RingBuffer<std::uint8_t, 4U> rxBuffer;
    LedController led;
    TestResponseSink sink;

    CommandInterpreter interpreter(rxBuffer, led, sink);

    CHECK(feed(interpreter, "ABCDE") == 1U);
    interpreter.process(100U);

    CHECK(sink.count() == 1U);
    CHECK(std::strcmp(sink.get(0U), "ERR RX OVERFLOW") == 0);

    // A second overflow inside the same damaged line is counted but
    // not reported again.
    CHECK(feed(interpreter, "FGHIJ") == 1U);
    CHECK(interpreter.getRxOverflowCount() == 2U);
    interpreter.process(200U);

    CHECK(sink.count() == 1U);

    // The newline ends the damaged line; the next command works.
    CHECK(feed(interpreter, "\nLED") == 0U);
    interpreter.process(300U);
    CHECK(sink.count() == 1U);

    CHECK(feed(interpreter, " ON\n") == 0U);
    interpreter.process(400U);

    CHECK(sink.count() == 2U);
    CHECK(std::strcmp(sink.get(1U), "OK LED ON") == 0);
    CHECK(led.isOn());
}

void testSecondDamagedLineIsReportedAgain() {
    RingBuffer<std::uint8_t, 4U> rxBuffer;
    LedController led;
    TestResponseSink sink;

    CommandInterpreter interpreter(rxBuffer, led, sink);

    CHECK(feed(interpreter, "ABCDE") == 1U);
    interpreter.process(100U);

    CHECK(sink.count() == 1U);

    // End the damaged line, then a short (unknown) command.
    CHECK(feed(interpreter, "\nAB\n") == 0U);
    interpreter.process(200U);

    CHECK(sink.count() == 2U);
    CHECK(std::strcmp(sink.get(1U), "ERR UNKNOWN COMMAND") == 0);

    // A new overflow in a later line is reported again.
    CHECK(feed(interpreter, "CDEFG") == 1U);
    interpreter.process(300U);

    CHECK(sink.count() == 3U);
    CHECK(std::strcmp(sink.get(2U), "ERR RX OVERFLOW") == 0);
}

void testBlinkTiming() {
    RingBuffer<std::uint8_t, 32U> rxBuffer;
    LedController led;
    TestResponseSink sink;

    CommandInterpreter interpreter(rxBuffer, led, sink);

    CHECK(feed(interpreter, "BLINK 200\n") == 0U);
    interpreter.process(100U);

    CHECK(sink.count() == 1U);
    CHECK(std::strcmp(sink.get(0U), "OK BLINK 200") == 0);
    CHECK(led.isBlinking());
    CHECK(led.isOn());

    interpreter.process(299U);
    CHECK(led.isOn());

    interpreter.process(300U);
    CHECK(!led.isOn());

    interpreter.process(500U);
    CHECK(led.isOn());
}

void testBlinkAcrossMillisWraparound() {
    RingBuffer<std::uint8_t, 32U> rxBuffer;
    LedController led;
    TestResponseSink sink;

    CommandInterpreter interpreter(rxBuffer, led, sink);

    const std::uint32_t startTime =
        std::numeric_limits<std::uint32_t>::max() - 100U;

    CHECK(feed(interpreter, "BLINK 200\n") == 0U);
    interpreter.process(startTime);

    CHECK(led.isBlinking());
    CHECK(led.isOn());

    interpreter.process(98U);
    CHECK(led.isOn());

    interpreter.process(99U);
    CHECK(!led.isOn());
}

void testFormatRxOverflow() {
    char buffer[RESPONSE_BUFFER_SIZE]{};

    CHECK(formatRxOverflow(buffer, sizeof(buffer)));
    CHECK(std::strcmp(buffer, "ERR RX OVERFLOW") == 0);

    // Buffer too small: truncated but still terminated.
    char smallBuffer[5]{};

    CHECK(!formatRxOverflow(smallBuffer, sizeof(smallBuffer)));
    CHECK(smallBuffer[4] == '\0');

    // Exact size: text length 15 plus terminator.
    char exactBuffer[16]{};

    CHECK(formatRxOverflow(exactBuffer, sizeof(exactBuffer)));
    CHECK(std::strcmp(exactBuffer, "ERR RX OVERFLOW") == 0);

    CHECK(!formatRxOverflow(nullptr, 10U));
    CHECK(!formatRxOverflow(buffer, 0U));
}

int main() {
    RUN_TEST(testSingleCommandByteByByte);
    RUN_TEST(testMultipleCommandsInOneBatch);
    RUN_TEST(testCommandAcrossMultipleProcessCalls);
    RUN_TEST(testEmptyLineProducesNoResponse);
    RUN_TEST(testLongLineThenValidCommand);
    RUN_TEST(testReceiveByteReportsLoss);
    RUN_TEST(testRingBufferOverflowThenResync);
    RUN_TEST(testCompleteLineBeforeOverflowIsExecuted);
    RUN_TEST(testLostNewlineAlsoDiscardsNextLine);
    RUN_TEST(testMultipleLostBytesAreCounted);
    RUN_TEST(testOneReportPerDamagedLine);
    RUN_TEST(testSecondDamagedLineIsReportedAgain);
    RUN_TEST(testBlinkTiming);
    RUN_TEST(testBlinkAcrossMillisWraparound);
    RUN_TEST(testFormatRxOverflow);

    std::puts("\nAll CommandInterpreter tests passed.");
    return EXIT_SUCCESS;
}
