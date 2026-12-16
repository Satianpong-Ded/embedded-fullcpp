
CXX = g++

CXXFLAGS = -Wall -Wextra -Werror -Wpedantic -std=c++17

CPPFLAGS = -Iinclude

SOURCES = \
	src/line_assembler.cpp \
	src/parse_command.cpp \
	src/led_controller.cpp \
	src/response_formatter.cpp \
	tests/test_main.cpp

HEADERS = $(wildcard include/*.hpp)

TARGET = build/test
SANITIZE_TARGET = build/test_sanitize

.PHONY: all test sanitize clean

all: test

$(TARGET): $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

test: $(TARGET)
	./$(TARGET)

$(SANITIZE_TARGET): $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) \
		-fsanitize=address,undefined \
		-fno-omit-frame-pointer \
		-g -O1 \
		$(SOURCES) -o $(SANITIZE_TARGET)

sanitize: $(SANITIZE_TARGET)
	./$(SANITIZE_TARGET)

clean:
	rm -rf build/*
