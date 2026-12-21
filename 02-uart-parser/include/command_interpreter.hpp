#ifndef COMMAND_INTERPRETER_HPP
#define COMMAND_INTERPRETER_HPP

#include <cstddef>
#include <cstdint>

#include "ring_buffer.hpp"
#include "line_assembler.hpp"
#include "parse_command.hpp"
#include "led_controller.hpp"
#include "response_formatter.hpp"

class ResponseSink {
public:
    virtual ~ResponseSink() = default;
    virtual void write(const char* message) = 0;
};
class CommandInterpreter {
public:
    template <std::size_t N>
    CommandInterpreter(
        RingBuffer<std::uint8_t, N>& rxBuffer,
        LedController& ledController,
        ResponseSink& responseSink
    )
        : ringBufferContext(&rxBuffer),
          pushByteFunction(&pushToRingBuffer<N>),
          popByteFunction(&popFromRingBuffer<N>),
          sizeFunction(&sizeOfRingBuffer<N>),
          ledController(ledController),
          responseSink(responseSink),
          overflowPending(false),
          bytesBeforeOverflow(0U),
          rxOverflowCount(0U),
          droppingRxLine(false) {
    }
    bool receiveByte(std::uint8_t byte);
    void process(std::uint32_t nowMs);
    std::uint32_t getRxOverflowCount() const;

private:
    using PushByteFunction = bool (*)(void*, std::uint8_t);
    using PopByteFunction = bool (*)(void*, std::uint8_t&);
    using SizeFunction = std::size_t (*)(const void*);

    void* ringBufferContext;
    PushByteFunction pushByteFunction;
    PopByteFunction popByteFunction;
    SizeFunction sizeFunction;

    LedController& ledController;
    ResponseSink& responseSink;

    LineAssembler lineAssembler;

    bool overflowPending;
    std::size_t bytesBeforeOverflow;
    std::uint32_t rxOverflowCount;
    bool droppingRxLine;

    template <std::size_t N>
    static bool pushToRingBuffer(void* context, std::uint8_t byte) {
        auto* buffer =
            static_cast<RingBuffer<std::uint8_t, N>*>(context);

        return buffer->push(byte);
    }

    template <std::size_t N>
    static bool popFromRingBuffer(
        void* context,
        std::uint8_t& byte
    ) {
        auto* buffer =
            static_cast<RingBuffer<std::uint8_t, N>*>(context);

        return buffer->pop(byte);
    }

    template <std::size_t N>
    static std::size_t sizeOfRingBuffer(const void* context) {
        const auto* buffer =
            static_cast<const RingBuffer<std::uint8_t, N>*>(context);

        return buffer->size();
    }

    void registerOverflow();
    void processByte(std::uint8_t byte, std::uint32_t nowMs);
    void processLine(std::uint32_t nowMs);
    void reportRxOverflow();
};

#endif
