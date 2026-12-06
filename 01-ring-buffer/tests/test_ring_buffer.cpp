#include <cassert>
#include <cstdint>
#include <iostream>
#include "ring_buffer.hpp"

struct SensorData{
    int id;
    float temperature;
};
void testEmptyFull(){
    RingBuffer<int, 3> buffer;
    assert(buffer.empty());
    assert(!buffer.full());
    assert(buffer.size() == 0);
    assert(buffer.capacity() == 3);
    assert(buffer.push(10));
    assert(buffer.push(20));
    assert(buffer.push(30));
    assert(!buffer.empty());
    assert(buffer.full());
    assert(buffer.size() == 3);
    std::cout << "[PASS] Empty, Full, and Capacity\n";
}
void testPushPopBoundary(){
    RingBuffer<int, 2> buffer;
    int value = 0;
    assert(!buffer.pop(value));
    assert(buffer.push(10));
    assert(buffer.push(20));
    assert(!buffer.push(30));
    assert(buffer.size() == 2);
    assert(buffer.pop(value) && value == 10);
    assert(buffer.pop(value) && value == 20);
    assert(!buffer.pop(value));
    std::cout << "[PASS] Push Full / Pop Empty\n";
}
void testRejectPreservesData(){
    RingBuffer<int, 2> buffer;
    int value = 0;
    assert(buffer.push(11));
    assert(buffer.push(22));
    assert(!buffer.push(33));
    assert(buffer.size() == 2);
    assert(buffer.getOverrunCount() == 0);
    assert(buffer.pop(value) && value == 11);
    assert(buffer.pop(value) && value == 22);
    std::cout << "[PASS] Reject Preserves Existing Data\n";
}
void testFIFO(){
    RingBuffer<int, 5> buffer;
    int value = 0;
    assert(buffer.push(10));
    assert(buffer.push(20));
    assert(buffer.push(30));
    assert(buffer.pop(value) && value == 10);
    assert(buffer.pop(value) && value == 20);
    assert(buffer.pop(value) && value == 30);
    std::cout << "[PASS] FIFO\n";
}
void testWrapAround(){
    RingBuffer<int, 3> buffer;
    int value = 0;
    for (int i = 0; i < 10; ++i) {
        assert(buffer.push(i));
        assert(buffer.pop(value));
        assert(value == i);
    }
    std::cout << "[PASS] Repeated Wrap-around\n";
}
void testWrapAroundWithPendingData(){
    RingBuffer<int, 4> buffer;
    int value = 0;
    assert(buffer.push(1));
    assert(buffer.push(2));
    assert(buffer.push(3));
    assert(buffer.pop(value) && value == 1);
    assert(buffer.pop(value) && value == 2);
    assert(buffer.push(4));
    assert(buffer.push(5));
    assert(buffer.push(6));
    assert(buffer.full());
    const int expected[] = {3, 4, 5, 6};
    for (int item : expected) {
        assert(buffer.pop(value));
        assert(value == item);
    }
    std::cout << "[PASS] Wrap-around With Pending Data\n";
}
void testOverwriteMultipleRounds(){
    RingBuffer<int, 3, FullPolicy::Overwrite> buffer;
    int value = 0;
    for (int i = 1; i <= 10; ++i){
        assert(buffer.push(i));
    }
    assert(buffer.full());
    assert(buffer.size() == 3);
    assert(buffer.getOverrunCount() == 7);
    assert(buffer.pop(value) && value == 8);
    assert(buffer.pop(value) && value == 9);
    assert(buffer.pop(value) && value == 10);
    assert(buffer.empty());
    std::cout << "[PASS] Overwrite Multiple Rounds\n";
}
void testPeek(){
    RingBuffer<int, 3> buffer;
    int value = 0;
    assert(!buffer.peek(value));
    assert(buffer.push(42));
    assert(buffer.push(84));
    assert(buffer.peek(value) && value == 42);
    assert(buffer.size() == 2);
    assert(buffer.peek(value) && value == 42);
    assert(buffer.pop(value) && value == 42);
    assert(buffer.pop(value) && value == 84);
    std::cout << "[PASS] Peek Does Not Remove Data\n";
}
void testClearResetsOverrunCount(){
    RingBuffer<int, 2, FullPolicy::Overwrite> buffer;
    assert(buffer.push(1));
    assert(buffer.push(2));
    assert(buffer.push(3));
    assert(buffer.getOverrunCount() == 1);
    buffer.clear();
    assert(buffer.empty());
    assert(!buffer.full());
    assert(buffer.size() == 0);
    assert(buffer.getOverrunCount() == 0);
    std::cout << "[PASS] Clear Resets Buffer and Overrun Count\n";
}
void testUint8(){
    RingBuffer<std::uint8_t, 4> buffer;
    std::uint8_t value = 0;
    assert(buffer.push(100));
    assert(buffer.push(200));
    assert(buffer.pop(value) && value == 100);
    assert(buffer.pop(value) && value == 200);
    std::cout << "[PASS] uint8_t\n";
}
void testInt32(){
    RingBuffer<std::int32_t, 4> buffer;
    std::int32_t value = 0;
    assert(buffer.push(-100000));
    assert(buffer.push(200000));
    assert(buffer.pop(value) && value == -100000);
    assert(buffer.pop(value) && value == 200000);
    std::cout << "[PASS] int32_t\n";
}
void testStruct(){
    RingBuffer<SensorData, 3> buffer;
    const SensorData first{1, 25.5F};
    const SensorData second{2, 30.5F};
    SensorData result{};
    assert(buffer.push(first));
    assert(buffer.push(second));
    assert(buffer.pop(result));
    assert(result.id == 1 && result.temperature == 25.5F);
    assert(buffer.pop(result));
    assert(result.id == 2 && result.temperature == 30.5F);
    std::cout << "[PASS] Struct Data\n";
}
int main(){
    testEmptyFull();
    testPushPopBoundary();
    testRejectPreservesData();
    testFIFO();
    testWrapAround();
    testWrapAroundWithPendingData();
    testOverwriteMultipleRounds();
    testPeek();
    testClearResetsOverrunCount();
    testUint8();
    testInt32();
    testStruct();
    std::cout << "\nAll tests passed!\n";
    return 0;
}
