CXX = g++
CXXFLAGS = -Wall -Wextra -Werror -Wpedantic -std=c++17
HEADERS = include/ring_buffer.hpp

.PHONY: all test run sanitize clean

all: build/demo build/test_ring_buffer

build:
	mkdir -p build

build/demo: src/main.cpp $(HEADERS) | build
	$(CXX) $(CXXFLAGS) -Iinclude -o $@ $<

build/test_ring_buffer: tests/test_ring_buffer.cpp $(HEADERS) | build
	$(CXX) $(CXXFLAGS) -Iinclude -o $@ $<

build/test_sanitize: tests/test_ring_buffer.cpp $(HEADERS) | build
	$(CXX) $(CXXFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude -o $@ $<

test: build/test_ring_buffer
	./build/test_ring_buffer

run: build/demo
	./build/demo

sanitize: build/test_sanitize
	./build/test_sanitize

clean:
	rm -rf build
