#pragma once
#include <string>
#include <unordered_map>
#include "stack_structure.hpp" 
#include "../handler/h_error.hpp"

class MyFindList {
private:
    UserData* head;
    UserData* leg;
    size_t completed_sessions = 0;
    unsigned long long total_duration = 0;
    std::unordered_multimap<std::string, UserData*> hachMap;

public:
    MyFindList();
    ~MyFindList();

    UserData* findUser(const std::string& name);
    void addUser(const std::string& name, size_t line, unsigned long long time);
    bool deleteUser(const std::string& name, size_t line, unsigned long long time, ErrorLog& logger);
    void remainingSession(ErrorLog& logger);

    size_t getSessions() const { return completed_sessions; }
    unsigned long long getTotalDuration() const { return total_duration; }
};
