# 02 - UART Command Parser (work in progress)

Line-based command interpreter for a UART console (LED control over serial),
structured so the logic builds and is unit-tested on a PC without any hardware.

Status:
- [x] Line assembler, command parser, non-blocking LED controller, response formatter
- [x] Unit tests (`make test`, `make sanitize`)
- [ ] Pipeline using the ring buffer from project 01
- [ ] ESP32 sketch and Wokwi simulation
- [ ] Full documentation

```bash
make test       # build and run unit tests
make sanitize   # run tests with AddressSanitizer and UBSan
```
