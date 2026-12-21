#include "command_interpreter.hpp"

#include <limits>

bool CommandInterpreter::receiveByte(std::uint8_t byte) {
    if (pushByteFunction(ringBufferContext, byte)) {
        return true;
    }

    registerOverflow();
    return false;
}

void CommandInterpreter::registerOverflow() {
    // The first lost byte of an overflow fixes the boundary: everything
    // already in the buffer arrived before the gap. Later losses before
    // process() runs do not move it.
    if (!overflowPending) {
        overflowPending = true;
        bytesBeforeOverflow = sizeFunction(ringBufferContext);
    }

    if (rxOverflowCount != std::numeric_limits<std::uint32_t>::max()) {
        ++rxOverflowCount;
    }
}

std::uint32_t CommandInterpreter::getRxOverflowCount() const {
    return rxOverflowCount;
}

void CommandInterpreter::process(std::uint32_t nowMs) {
    std::uint8_t byte = 0U;

    if (overflowPending) {
        // Bytes received before the gap are processed normally.
        while (bytesBeforeOverflow > 0U &&
               popByteFunction(ringBufferContext, byte)) {
            processByte(byte, nowMs);
            --bytesBeforeOverflow;
        }

        if (bytesBeforeOverflow == 0U) {
            overflowPending = false;

            // Report once per damaged line: if we are already discarding
            // a damaged line, this loss belongs to the same line.
            if (!droppingRxLine) {
                droppingRxLine = true;
                reportRxOverflow();
            }
        }
    }

    while (!overflowPending &&
           popByteFunction(ringBufferContext, byte)) {
        processByte(byte, nowMs);
    }

    ledController.update(nowMs);
}

void CommandInterpreter::processByte(
    std::uint8_t byte,
    std::uint32_t nowMs
) {
    const char ch = static_cast<char>(byte);

    if (droppingRxLine) {
        if (ch == '\n') {
            droppingRxLine = false;
            lineAssembler.reset();
        }
        return;
    }

    const LineStatus status = lineAssembler.push(ch);

    if (status == LineStatus::LineReady) {
        processLine(nowMs);
    } else if (status == LineStatus::LineTooLong) {
        char response[RESPONSE_BUFFER_SIZE];

        if (formatLineTooLong(response, sizeof(response))) {
            responseSink.write(response);
        }
    }
}

void CommandInterpreter::processLine(std::uint32_t nowMs) {
    const ParsedCommand command =
        parseCommand(lineAssembler.getline());

    if (command.error == CommandError::EmptyInput) {
        return;
    }

    ledController.execute(command, nowMs);

    const LedState state = {
        ledController.isOn(),
        ledController.isBlinking(),
        ledController.getInterval()
    };

    char response[RESPONSE_BUFFER_SIZE];

    if (formatResponse(command, state, response, sizeof(response))) {
        responseSink.write(response);
    }
}

void CommandInterpreter::reportRxOverflow() {
    char response[RESPONSE_BUFFER_SIZE];

    if (formatRxOverflow(response, sizeof(response))) {
        responseSink.write(response);
    }
}
