#pragma once
#include <string>

struct UserData {
    std::string name;
    size_t line;
    unsigned long long time;

    UserData* next;
    UserData* before;

    UserData(std::string getname, size_t getline, unsigned long long mytime) : name(getname), line(getline), time(mytime),
     next(nullptr), before(nullptr) {}
};
