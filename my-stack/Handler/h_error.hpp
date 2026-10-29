#pragma once
#include <string>
#include <iostream>

struct ErrorRecord {
    size_t line;
    std::string error_message;
};

class ErrorLog {
private:
    ErrorRecord* first_error;
    size_t first_capacity;
    size_t first_size;

    ErrorRecord* end_error;
    size_t end_capacity;
    size_t end_size;

    void increase(ErrorRecord*& arr, size_t& capacity, size_t size);
    void sort_end_error();

public:
    ErrorLog();
    ~ErrorLog();

    void add_first_error(size_t line, const std::string& error);
    void add_end_error(size_t line, const std::string& error);
    void print_all_error(std::ostream& out);
    void base(const std::string& mes);
};
