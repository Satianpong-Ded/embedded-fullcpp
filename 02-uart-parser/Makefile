CXX = g++
CXXFLAGS = -Wall -Wextra -Werror -Wpedantic -std=c++17
CPPFLAGS = -Iinclude

CORE_SOURCES = \
	src/line_assembler.cpp \
	src/parse_command.cpp \
	src/led_controller.cpp \
	src/response_formatter.cpp \
	src/command_interpreter.cpp

SOURCES = \
	$(CORE_SOURCES) \
	tests/test_main.cpp

PIPELINE_SOURCES = \
	$(CORE_SOURCES) \
	tests/test_command_interpreter.cpp

HEADERS = $(wildcard include/*.hpp) $(wildcard tests/*.hpp)

TARGET = build/test
PIPELINE_TARGET = build/test_pipeline

SANITIZE_TARGET = build/test_sanitize
PIPELINE_SANITIZE_TARGET = build/test_pipeline_sanitize

.PHONY: all test sanitize clean

all: test

$(TARGET): $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

$(PIPELINE_TARGET): $(PIPELINE_SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(PIPELINE_SOURCES) -o $(PIPELINE_TARGET)

test: $(TARGET) $(PIPELINE_TARGET)
	./$(TARGET)
	./$(PIPELINE_TARGET)

$(SANITIZE_TARGET): $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) \
		-fsanitize=address,undefined \
		-fno-omit-frame-pointer \
		-g -O1 \
		$(SOURCES) -o $(SANITIZE_TARGET)

$(PIPELINE_SANITIZE_TARGET): $(PIPELINE_SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) \
		-fsanitize=address,undefined \
		-fno-omit-frame-pointer \
		-g -O1 \
		$(PIPELINE_SOURCES) -o $(PIPELINE_SANITIZE_TARGET)

sanitize: $(SANITIZE_TARGET) $(PIPELINE_SANITIZE_TARGET)
	./$(SANITIZE_TARGET)
	./$(PIPELINE_SANITIZE_TARGET)

clean:
	rm -rf build/*
