#include "h_error.hpp"

ErrorLog::ErrorLog() {
    first_capacity = 10;
    first_size = 0;
    first_error = new ErrorRecord[first_capacity];

    end_capacity = 10;
    end_size = 0;
    end_error = new ErrorRecord[end_capacity];
}

ErrorLog::~ErrorLog() {
    delete[] first_error;
    delete[] end_error;
}

void ErrorLog::increase(ErrorRecord*& arr, size_t& capacity, size_t size) {
    size_t new_capacity = capacity * 2;
    ErrorRecord* new_arr = new ErrorRecord[new_capacity];
    for (size_t i = 0; i < size; i++) {
        new_arr[i] = arr[i];
    }
    delete[] arr;
    arr = new_arr;
    capacity = new_capacity;
}

void ErrorLog::add_first_error(size_t line, const std::string& code) {
    if (first_size >= first_capacity) {
        increase(first_error, first_capacity, first_size);
    }
    first_error[first_size].line = line;
    first_error[first_size].error_message = code;
    first_size++;
}

void ErrorLog::add_end_error(size_t line, const std::string& code) {
    if (end_size >= end_capacity) {
        increase(end_error, end_capacity, end_size);
    }
    end_error[end_size].line = line;
    end_error[end_size].error_message = code;
    end_size++;
}

void ErrorLog::sort_end_error() {
    if (end_size < 2) return;
    for (size_t i = 1; i < end_size; ++i) {
        ErrorRecord key = end_error[i];

        long long j = static_cast<long long>(i) - 1;

        while (j >= 0 && end_error[j].line > key.line) {
            end_error[j + 1] = end_error[j];
            j--;
        }
        end_error[j + 1] = key;
    }
}

void ErrorLog::print_all_error(std::ostream& out) {
    for (size_t i = 0; i < first_size; i++) {
        out << "ERROR " << first_error[i].line << " " << first_error[i].error_message << "\n";
    }

    sort_end_error();


    
    for (size_t i = 0; i < end_size; i++) {
        out << "ERROR " << end_error[i].line << " " << end_error[i].error_message << "\n";
    }
}

void ErrorLog::base(const std::string& mes) {
    std::cerr << "Error base: " << mes << std::endl;
}
