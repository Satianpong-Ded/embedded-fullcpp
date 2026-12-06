#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include "ring_buffer.hpp"

using RxBuffer = RingBuffer<std::uint8_t, 16>;
struct UartState{
    std::array<char, 32> line{};
    std::size_t lineLength = 0;
    std::size_t droppedBytes = 0;
    bool overflowed = false;
    bool discardUntilNewline = false;
    bool resyncComplete = false;
    bool lineTooLong = false;
};
void uartRxISR(RxBuffer& buffer, UartState& state,
               const char* data, std::size_t length){
    for (std::size_t i = 0; i < length; ++i) {
        const auto byte = static_cast<std::uint8_t>(data[i]);
        if (state.overflowed){
            if (state.discardUntilNewline && byte == '\n'){
                state.discardUntilNewline = false;
                state.resyncComplete = true;
            }
            ++state.droppedBytes;
            continue;
        }
        if (!buffer.push(byte)){
            state.overflowed = true;
            state.discardUntilNewline = true;
            ++state.droppedBytes;
        }
    }
}
void processUART(RxBuffer& buffer, UartState& state){
    std::uint8_t byte = 0;
    if (state.overflowed){
        while (buffer.pop(byte)){
        }
        state.lineLength = 0;
        state.lineTooLong = false;
        if (state.resyncComplete){
            state.overflowed = false;
            state.resyncComplete = false;
        }
        return;
    }
    while (buffer.pop(byte)){
        if (byte == '\n'){
            if (state.lineTooLong){
                std::cout << "UART line too long; discarded\n";
            } else{
                std::cout << "UART Received: ";
                std::cout.write(state.line.data(),
                                static_cast<std::streamsize>(state.lineLength));
                std::cout << '\n';
            }
            state.lineLength = 0;
            state.lineTooLong = false;
        } else if (byte != '\r' && !state.lineTooLong){
            if (state.lineLength < state.line.size()){
                state.line[state.lineLength] = static_cast<char>(byte);
                ++state.lineLength;
            } else{
                state.lineLength = 0;
                state.lineTooLong = true;
            }
        }
    }
}
int main(){
    RxBuffer rxBuffer;
    UartState uartState;
    std::cout << "=== Normal UART ===\n";
    const char* messagePart1 = "TEMP=";
    const char* messagePart2 = "25\n";
    uartRxISR(rxBuffer, uartState, messagePart1, std::strlen(messagePart1));
    processUART(rxBuffer, uartState);
    uartRxISR(rxBuffer, uartState, messagePart2, std::strlen(messagePart2));
    processUART(rxBuffer, uartState);
    std::cout << "\n=== Buffer Full Test ===\n";
    const char* overflowMessage = "0123456789ABCDEF-OVERFLOW\n";
    uartRxISR(rxBuffer, uartState, overflowMessage, std::strlen(overflowMessage));
    std::cout << "Buffer full: " << std::boolalpha << rxBuffer.full() << '\n';
    std::cout << "Dropped bytes: " << uartState.droppedBytes << '\n';
    processUART(rxBuffer, uartState);
    std::cout << "Resynchronized: " << !uartState.overflowed << '\n';
    std::cout << "\n=== Recovery ===\n";
    const char* recoveryMessage = "UART OK\n";
    uartRxISR(rxBuffer, uartState, recoveryMessage, std::strlen(recoveryMessage));
    processUART(rxBuffer, uartState);
    return 0;
}
