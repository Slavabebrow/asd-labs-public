#pragma once
#include <string>
#include "h_error.hpp"

struct IO_Name {
    int arg; // 1 - login;  0 - logout; -1 - bad
    std::string name;
    unsigned long long time;
};

class OutPutFile {
private:
    size_t line_count = 0;

public:
    OutPutFile() {}
    ~OutPutFile() {}

    IO_Name inputArg(const std::string& line, ErrorLog& logger);
    void increaseLineCount() { line_count++; }
    size_t getLineCount() const { return line_count; }
};
