#pragma once
#include <iostream>
#include <fstream>
#include <string>
using namespace std;


struct ErrorRecord{
    size_t  line;
    string  error_message;
};

class ErrorLog{
    private:
    ErrorRecord *first_error;
    size_t first_capasity;
    size_t first_size;

    ErrorRecord *end_error;
    size_t end_capasity;
    size_t end_size;

    void increase(ErrorRecord* &arr, size_t &capasity, size_t & size);


    public:
    ErrorLog();
    ~ErrorLog();

    void add_first_error( size_t line,const string & error);
    void add_end_error( size_t line,const string & error);
    void sort_end_error();


    void print_all_error(ostream & out ) const;

    void base(const string mes );

};

