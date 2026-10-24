#pragma once 
#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
using namespace std;

struct IO_Name{
    int arg;
    string name;


};

class OutPutFile{
    private:
    size_t line_count = 0;

    public:
    OutPutFile();
    ~OutPutFile();

    IO_Name inputArg(const string& line);
    void increaseLineCount(){
        line_count ++;
    }
    size_t  getLineCount(){
        return line_count;
    }

};
