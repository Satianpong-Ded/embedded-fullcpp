#include "line_assembler.hpp"

LineAssembler::LineAssembler()
    : buffer{}, length(0), dropping(false) {}

LineStatus LineAssembler::push(char ch){
    if(ch == '\r'){
        return LineStatus::None;
    }
    if(ch == '\n'){
        if(dropping){
            dropping = false;
            length = 0;
            buffer[0] = '\0';
            return LineStatus::None;
        }
        buffer[length] = '\0';
        length = 0;
        return LineStatus::LineReady;
    }
    if(dropping){
        return LineStatus::None;
    }
    if(length >= BUFFER_SIZE - 1){
        dropping = true;
        length = 0;
        buffer[0] = '\0';
        return LineStatus::LineTooLong;
    }

    buffer[length] = ch;
    ++length;
    return LineStatus::None;
}
const char* LineAssembler::getline() const{
    return buffer;
}
void LineAssembler::reset(){
    length = 0;
    dropping = false;
    buffer[0] = '\0';
}
