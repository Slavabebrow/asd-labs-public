#pragma one 
#include <iostream>
#include <string>
using namespace std;


class UserData {
    private:
    string name;
    size_t line;
    usigned long long time;


    UserData *next;
    UserData *before;

    public:
    UserData(string getname, size_t getline,usigned long long mytime ) : name(getname), line(getline),  next(nullptr), before(nullptr), time(mytime){}
    ~UserData{}


};