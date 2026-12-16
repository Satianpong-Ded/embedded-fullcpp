#ifndef LINE_ASSEMBLER_HPP
#define LINE_ASSEMBLER_HPP

#include <cstddef>

enum class LineStatus{
    None, LineReady, LineTooLong
};

class LineAssembler{
    public:
        static constexpr std::size_t BUFFER_SIZE = 64;
        LineAssembler();
        LineStatus push(char ch);
        const char* getline() const;
        void reset();
    private:
        char buffer[BUFFER_SIZE];
        std::size_t length;
        bool dropping;
};

#endif
