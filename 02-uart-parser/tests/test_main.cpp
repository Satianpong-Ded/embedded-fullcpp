#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>

#define CHECK(cond)                                                      \
    do {                                                                 \
        if (!(cond)) {                                                   \
            std::cerr << "CHECK failed: " #cond " (" << __FILE__ << ":"  \
                      << __LINE__ << ")\n";                              \
            std::abort();                                                \
        }                                                                \
    } while (0)

#include "line_assembler.hpp"
#include "parse_command.hpp"
#include "led_controller.hpp"
#include "response_formatter.hpp"

void testLineAssembler(){
    LineAssembler assembler;
    const char* input = "LED ON\r\n";
    LineStatus status = LineStatus::None;

    for (std::size_t i = 0; input[i] != '\0'; ++i){
        status = assembler.push(input[i]);
    }

    CHECK(status == LineStatus::LineReady);
    CHECK(std::strcmp(assembler.getline(), "LED ON") == 0);

    CHECK(assembler.push('\n') == LineStatus::LineReady);
    CHECK(std::strcmp(assembler.getline(), "") == 0);

    for (int i = 0; i < 63; ++i){
        status = assembler.push('A');
    }

    CHECK(status == LineStatus::None);
    CHECK(assembler.push('\n') == LineStatus::LineReady);
    CHECK(std::strlen(assembler.getline()) == 63);

    for (int i = 0; i < 64; ++i){
        status = assembler.push('B');
    }

    CHECK(status == LineStatus::LineTooLong);
    CHECK(assembler.push('X') == LineStatus::None);
    CHECK(assembler.push('Y') == LineStatus::None);
    CHECK(assembler.push('\n') == LineStatus::None);

    assembler.push('O');
    assembler.push('K');

    CHECK(assembler.push('\n') == LineStatus::LineReady);
    CHECK(std::strcmp(assembler.getline(), "OK") == 0);

    // Reset partial input
    assembler.push('A');
    assembler.push('B');
    assembler.reset();

    assembler.push('O');
    assembler.push('K');

    CHECK(assembler.push('\n') == LineStatus::LineReady);
    CHECK(std::strcmp(assembler.getline(), "OK") == 0);

    // Reset while dropping
    for (int i = 0; i < 64; ++i){
        status = assembler.push('B');
    }

    CHECK(status == LineStatus::LineTooLong);

    assembler.reset();

    assembler.push('O');
    assembler.push('K');

    CHECK(assembler.push('\n') == LineStatus::LineReady);
    CHECK(std::strcmp(assembler.getline(), "OK") == 0);

    std::cout << "[PASS] LineAssembler\n";
}

void testCommandParser(){
    ParsedCommand result;

    result = parseCommand("LED ON");
    CHECK(result.type == CommandType::LedOn);
    CHECK(result.error == CommandError::None);

    result = parseCommand("LED OFF");
    CHECK(result.type == CommandType::LedOff);

    result = parseCommand("LED TOGGLE");
    CHECK(result.type == CommandType::LedToggle);

    result = parseCommand("STATUS");
    CHECK(result.type == CommandType::Status);

    result = parseCommand("HELP");
    CHECK(result.type == CommandType::Help);

    result = parseCommand("led on");
    CHECK(result.type == CommandType::LedOn);

    result = parseCommand("  LED   ON   ");
    CHECK(result.type == CommandType::LedOn);

    result = parseCommand("BLINK 50");
    CHECK(result.type == CommandType::Blink);
    CHECK(result.argument == MIN_BLINK_MS);

    result = parseCommand("BLINK 5000");
    CHECK(result.type == CommandType::Blink);
    CHECK(result.argument == MAX_BLINK_MS);

    result = parseCommand("BLINK 500");
    CHECK(result.type == CommandType::Blink);
    CHECK(result.argument == 500);

    // Positive sign
    result = parseCommand("BLINK +500");
    CHECK(result.type == CommandType::Blink);
    CHECK(result.error == CommandError::None);
    CHECK(result.argument == 500);

    // Leading zeros
    result = parseCommand("BLINK 0050");
    CHECK(result.type == CommandType::Blink);
    CHECK(result.error == CommandError::None);
    CHECK(result.argument == 50);

    const char* invalidCommands[] ={
        "BLINK",
        "BLINK abc",
        "BLINK -100",
        "BLINK 10x",
        "BLINK 5 5",
        "BLINK 49",
        "BLINK 5001",
        "BLINK 99999999999",
        "LED",
        "LED MAYBE",
        "STATUS 123",
        "HELP 123"
    };

    for (const char* command : invalidCommands){
        result = parseCommand(command);
        CHECK(result.error == CommandError::InvalidArguments);
    }

    result = parseCommand("FOO");
    CHECK(result.error == CommandError::UnknownCommand);

    result = parseCommand("");
    CHECK(result.error == CommandError::EmptyInput);

    result = parseCommand("   ");
    CHECK(result.error == CommandError::EmptyInput);

    result = parseCommand(nullptr);
    CHECK(result.error == CommandError::EmptyInput);

    std::cout << "[PASS] CommandParser\n";
}

void testLedController(){
    LedController controller;

    CHECK(!controller.isOn());
    CHECK(!controller.isBlinking());

    controller.execute(
        parseCommand("LED ON"), 100
    );

    CHECK(controller.isOn());
    CHECK(!controller.isBlinking());

    controller.execute(
        parseCommand("LED OFF"), 200
    );

    CHECK(!controller.isOn());

    controller.execute(
        parseCommand("LED TOGGLE"), 300
    );

    CHECK(controller.isOn());

    controller.execute(
        parseCommand("BLINK 500"), 1000
    );

    CHECK(controller.isOn());
    CHECK(controller.isBlinking());
    CHECK(controller.getInterval() == 500);
    CHECK(controller.update(1499));
    CHECK(!controller.update(1500));
    CHECK(controller.update(2000));

    controller.execute(
        parseCommand("LED OFF"), 2100
    );

    CHECK(!controller.isOn());
    CHECK(!controller.isBlinking());
    CHECK(controller.getInterval() == 0);
    CHECK(!controller.update(5000));

    // Error command must not change state
    controller.execute(
        parseCommand("BLINK 500"), 10000
    );

    CHECK(controller.isOn());
    CHECK(controller.isBlinking());

    controller.execute(
        parseCommand("BLINK abc"), 11000
    );

    CHECK(controller.isOn());
    CHECK(controller.isBlinking());
    CHECK(controller.getInterval() == 500);

    // BLINK again changes interval and restarts timer
    controller.execute(
        parseCommand("BLINK 2000"), 12000
    );

    CHECK(controller.isOn());
    CHECK(controller.isBlinking());
    CHECK(controller.getInterval() == 2000);
    CHECK(controller.update(13999));
    CHECK(!controller.update(14000));

    // LED TOGGLE while blinking
    controller.execute(
        parseCommand("BLINK 500"), 15000
    );

    CHECK(controller.isOn());
    CHECK(controller.isBlinking());

    controller.execute(
        parseCommand("LED TOGGLE"), 15100
    );

    CHECK(!controller.isOn());
    CHECK(!controller.isBlinking());
    CHECK(controller.getInterval() == 0);

    // BLINK zero must not change current state
    controller.execute(
        parseCommand("BLINK 500"), 16000
    );

    CHECK(controller.isOn());
    CHECK(controller.isBlinking());
    CHECK(controller.getInterval() == 500);

    ParsedCommand zeroBlink{
        CommandType::Blink,
        CommandError::None,
        0
    };

    controller.execute(zeroBlink, 17000);

    CHECK(controller.isOn());
    CHECK(controller.isBlinking());
    CHECK(controller.getInterval() == 500);

    std::cout << "[PASS] LedController\n";
}

void testMillisWraparound(){
    LedController controller;

    const std::uint32_t start =
        std::numeric_limits<std::uint32_t>::max() - 100U;

    controller.execute(
        parseCommand("BLINK 200"), start
    );

    CHECK(controller.isOn());
    CHECK(controller.update(98U));
    CHECK(!controller.update(99U));

    std::cout << "[PASS] Millis Wraparound\n";
}

void testResponseFormatter(){
    char buffer[RESPONSE_BUFFER_SIZE]{};

    LedState state{
        true,
        true,
        500
    };

    ParsedCommand command;

    // LED ON
    command = parseCommand("LED ON");

    CHECK(formatResponse(command, state, buffer, sizeof(buffer)));
    CHECK(std::strcmp(buffer, "OK LED ON") == 0);

    // LED OFF
    command = parseCommand("LED OFF");

    CHECK(formatResponse(command, state, buffer, sizeof(buffer)));
    CHECK(std::strcmp(buffer, "OK LED OFF") == 0);

    // LED TOGGLE
    command = parseCommand("LED TOGGLE");

    CHECK(formatResponse(command, state, buffer, sizeof(buffer)));
    CHECK(std::strcmp(buffer, "OK LED TOGGLE") == 0);

    // BLINK
    command = parseCommand("BLINK 500");

    CHECK(formatResponse(command, state, buffer, sizeof(buffer)));
    CHECK(std::strcmp(buffer, "OK BLINK 500") == 0);

    // HELP
    command = parseCommand("HELP");

    CHECK(formatResponse(command, state, buffer, sizeof(buffer)));
    CHECK(std::strcmp(
        buffer,
        "COMMANDS: LED ON|OFF|TOGGLE, BLINK 50-5000, STATUS, HELP"
    ) == 0);

    CHECK(std::strlen(buffer) == 56);

    // STATUS: LED ON + BLINK
    command = parseCommand("STATUS");
    state = {true, true, 500};

    CHECK(formatResponse(command, state, buffer, sizeof(buffer)));
    CHECK(std::strcmp(
        buffer,
        "STATUS LED=ON MODE=BLINK INTERVAL=500"
    ) == 0);

    // STATUS: LED OFF + BLINK
    state = {false, true, 500};

    CHECK(formatResponse(command, state, buffer, sizeof(buffer)));
    CHECK(std::strcmp(
        buffer,
        "STATUS LED=OFF MODE=BLINK INTERVAL=500"
    ) == 0);

    // STATUS: LED ON + STEADY
    state = {true, false, 0};

    CHECK(formatResponse(command, state, buffer, sizeof(buffer)));
    CHECK(std::strcmp(
        buffer,
        "STATUS LED=ON MODE=STEADY INTERVAL=0"
    ) == 0);

    // STATUS: LED OFF + STEADY
    state = {false, false, 0};

    CHECK(formatResponse(command, state, buffer, sizeof(buffer)));
    CHECK(std::strcmp(
        buffer,
        "STATUS LED=OFF MODE=STEADY INTERVAL=0"
    ) == 0);

    // STEADY must report INTERVAL=0
    state = {true, false, 500};

    CHECK(formatResponse(command, state, buffer, sizeof(buffer)));
    CHECK(std::strcmp(
        buffer,
        "STATUS LED=ON MODE=STEADY INTERVAL=0"
    ) == 0);

    // Unknown command
    command = parseCommand("FOO");

    CHECK(formatResponse(command, state, buffer, sizeof(buffer)));
    CHECK(std::strcmp(buffer, "ERR UNKNOWN COMMAND") == 0);

    // Invalid arguments
    command = parseCommand("BLINK abc");

    CHECK(formatResponse(command, state, buffer, sizeof(buffer)));
    CHECK(std::strcmp(buffer, "ERR INVALID ARGUMENTS") == 0);

    // Empty input
    command = parseCommand("");

    CHECK(formatResponse(command, state, buffer, sizeof(buffer)));
    CHECK(std::strcmp(buffer, "") == 0);

    // STATUS with 16-byte buffer
    command = parseCommand("STATUS");
    state = {true, true, 500};

    char smallBuffer[16]{};

    CHECK(!formatResponse(
        command, state, smallBuffer, sizeof(smallBuffer)
    ));

    CHECK(std::strcmp(smallBuffer, "STATUS LED=ON M") == 0);
    CHECK(smallBuffer[15] == '\0');

    // HELP with exact buffer size: 56 characters + '\0'
    char exactHelpBuffer[57]{};

    command = parseCommand("HELP");

    CHECK(formatResponse(
        command, state, exactHelpBuffer, sizeof(exactHelpBuffer)
    ));

    CHECK(std::strlen(exactHelpBuffer) == 56);

    // HELP with one byte less
    char shortHelpBuffer[56]{};

    CHECK(!formatResponse(
        command, state, shortHelpBuffer, sizeof(shortHelpBuffer)
    ));

    CHECK(shortHelpBuffer[55] == '\0');

    // STATUS with exact buffer size
    const char* expectedStatus =
        "STATUS LED=ON MODE=BLINK INTERVAL=500";

    const std::size_t statusBufferSize =
        std::strlen(expectedStatus) + 1;

    char exactStatusBuffer[64]{};

    CHECK(statusBufferSize <= sizeof(exactStatusBuffer));

    command = parseCommand("STATUS");

    CHECK(formatResponse(
        command,
        state,
        exactStatusBuffer,
        statusBufferSize
    ));

    CHECK(std::strcmp(exactStatusBuffer, expectedStatus) == 0);

    // Buffer smaller than one byte
    CHECK(!formatResponse(command, state, buffer, 0));

    // Null buffer
    CHECK(!formatResponse(command, state, nullptr, 10));

    // Line too long
    CHECK(formatLineTooLong(buffer, sizeof(buffer)));
    CHECK(std::strcmp(buffer, "ERR LINE TOO LONG") == 0);

    // Line too long with small buffer
    char smallErrorBuffer[5]{};

    CHECK(!formatLineTooLong(
        smallErrorBuffer, sizeof(smallErrorBuffer)
    ));

    CHECK(smallErrorBuffer[4] == '\0');

    // Line too long with null buffer
    CHECK(!formatLineTooLong(nullptr, 10));

    // Line too long with zero size
    CHECK(!formatLineTooLong(buffer, 0));

    std::cout << "[PASS] ResponseFormatter\n";
}

int main(){
    testLineAssembler();
    testCommandParser();
    testLedController();
    testMillisWraparound();
    testResponseFormatter();

    std::cout << "\nAll tests passed!\n";

    return 0;
}