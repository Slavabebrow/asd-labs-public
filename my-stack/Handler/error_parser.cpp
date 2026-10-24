#include "h_error.hpp"
#include <iostream>

ErrorLog::ErrorLog(){
    first_capasity = 10;
    first_size = 0;
    first_error = new ErrorRecord[first_capasity];

    end_capasity = 10;
    end_size = 0;
    end_error = new ErrorRecord[end_capasity];
}

ErrorLog::~ErrorLog(){
    delete[] first_error;
    delete[] end_error;
}

void ErrorLog::increase(ErrorRecord* &arr, size_t &capasity, size_t & size){
    size_t new_capasity = capasity * 2;
    capasity = new_capasity;
    ErrorRecord* new_arr = new ErrorRecord[new_capasity];

    for (size_t i=0; i<size; i++){
        new_arr[i]=arr[i];
    }
    delete[] arr;
    arr = new_arr;

}

void ErrorLog::add_first_error(size_t line, const std::string& code) {
    if (first_size >= first_capasity) {
        increase(first_error, first_capasity, first_size);
    }
    
    first_error[first_size].line = line;
    first_error[first_size].error_message = code;
    first_size++;
}

void ErrorLog::add_end_error(size_t line, const std::string& code) {
    if (end_size >= end_capasity) {
        increase(end_error, end_capasity, end_size);
    }
    end_error[end_size].line = line;
    end_error[end_size].error_message = code;
    end_size++;
}

void ErrorLog::sort_end_error() {
    if (end_size < 2) return;

    for (size_t i = 1; i < end_size; i++) {
        ErrorRecord key = end_error[i];
        ptrdiff_t j = static_cast<ptrdiff_t>(i) - 1;

        while (j >= 0 && end_error[j].line > key.line) {
            end_error[j + 1] = end_error[j];
            j--;
        }
        end_error[j + 1] = key;
    }
}


void ErrorLog::print_all_error(std::ostream& out) const {
    for (size_t i = 0; i < first_size; i++) {
        out << "ERROR " << first_error[i].line << " " << first_error[i].error_message << "\n";
    }
    sort_end_error();
    for (size_t i = 0; i < end_size; i++) {
        out << "ERROR " << end_error[i].line << " " << end_error[i].error_message << "\n";
    }
}

void ErrorLog::base(const string mes ){
    cout << "Error base: " << mes << endl;
}

