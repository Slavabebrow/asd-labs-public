class MyFindList {
    private:
    UserData *head;
    UserData *leg;
    size_t session = 0;

    unordered_multimap<string, UserData*> hachMap;
// line не нужен + добавить время  + метод незавершенных сессий
    public:
    MyFindList() : head(nullptr), leg(nullptr) {}
    UserData* findUser(string name);
    void addUser(string name, int line );
    void deleteUser(string name);
    void sessionInc(){
        session ++;
    }
    size_t sessionPut(){
        return session;
    }

}