#include "h_hach.hpp"

MyFindList::MyFindList() : head(nullptr), leg(nullptr) {}





MyFindList::~MyFindList() {
    while (head != nullptr) {
        UserData* next = head->next;
        delete head;
        head = next;
    }
}






UserData* MyFindList::findUser(const std::string& name) {
    auto range = hachMap.equal_range(name);
    if (range.first == range.second) return nullptr;

    UserData* lastUserData = nullptr;
    for (auto it = range.first; it != range.second; ++it) {
        if (!lastUserData || it->second->line > lastUserData->line) {
            lastUserData = it->second;
        }
    }
    return lastUserData;
}

void MyFindList::addUser(const std::string& name, size_t line, unsigned long long time) {
    UserData* newUserData = new UserData(name, line, time);
    hachMap.insert({name, newUserData});

    if (head == nullptr) {
        head = leg = newUserData;
    } else {
        leg->next = newUserData;
        newUserData->before = leg;
        leg = newUserData;
    }
}

bool MyFindList::deleteUser(const std::string& name, size_t line, unsigned long long time, ErrorLog& logger) {
    UserData* delUser = findUser(name);
    if (!delUser) {
        logger.add_first_error(line, "logout_without_login");
        return false;
    }




    completed_sessions++;
    if (time >= delUser->time) {
        total_duration += (time - delUser->time);
    }
    else{
        std::cerr << "Line " << line << ": Warning! LOGOUT time (" << time 
              << ") is less than LOGIN time (" << delUser->time << ")\n";
    }




    if (head == delUser && leg == delUser) {
        head = nullptr;
        leg = nullptr;
    } 
    else if (head == delUser) {
        head = delUser->next;
        if (head) head->before = nullptr;
    } 
    else if (leg == delUser) {
        leg = delUser->before;
        if (leg) leg->next = nullptr;
    } 
    else {
        UserData* nextUser = delUser->next;
        UserData* beforeUser = delUser->before;
        if (beforeUser) beforeUser->next = nextUser;
        if (nextUser) nextUser->before = beforeUser;
    }


    auto range = hachMap.equal_range(name);
    for (auto it = range.first; it != range.second; ++it) {
        if (it->second == delUser) {
            hachMap.erase(it);
            break;
        }
    }
    delete delUser;
    return true;
}

void MyFindList::remainingSession(ErrorLog& logger) {
    UserData* current = head;
    while (current != nullptr) {
        logger.add_end_error(current->line, "session_not_closed");
        current = current->next;
    }
}
