#pragma once 
#include <unordered_map>
#include <iostream>
#include <string>
#include <vector>
#include "h_hach.hpp"
#include "h_error.hpp"
#include "h_output.hpp"
using namespace std;


    UserData* MyFindList::findUser(string name){
       
        auto it = hachMap.find(name);
        if (it == hachMap.end()) return nullptr; 

        UserData *firstUserData = it->second;


        auto range = hachMap.equal_range(name);
        for( auto user=range.first ; user!=range.second; user++){
            UserData *newUserData = user->second;
            if (newUserData->line > firstUserData->line){
                firstUserData = newUserData;

            }
        }
        return firstUserData;
    }





    void MyFindList::addUser(string name, int line ){
        UserData *newUserData = new UserData(name, line);
        hachMap.insert ({name, newUserData});

        if (head==nullptr){
        head=leg=newUserData;
    }
        else {
        leg->next = newUserData;
        newUserData->before = leg;
        leg=newUserData;
    }
    newUserData = nullptr;
}





void MyFindList::deleteUser(string name){
         if (hachMap.find(name)!=hachMap.end()){
            UserData *delUser = findUser(name);
            if (!delUser){
                add_first_error(getLineCount(), "logout_without_login");
                return;
            }
            sessionInc();


            if ( head == delUser && leg == delUser){
                head=nullptr;
                leg=nullptr;
                
            }
            else if (head == delUser){
                head = delUser->next;
                if (head) head->before = nullptr;
                
            }
            else if (leg == delUser){
                leg = delUser->before;
                if (leg) leg->next = nullptr;
                
            }
            else{
                UserData *nextUser = delUser->next;
                UserData *beforeUser = delUser->before;
                beforeUser->next = nextUser;
                nextUser->before = beforeUser;
                
            }
            auto range = hachMap.equal_range(name);
            for (auto it = range.first; it != range.second; ++it) {
            if (it->second == delUser) {
                hachMap.erase(it); 
                break;
            }
        }
            delete delUser;
            delUser = nullptr;


         }
          else{
               
                add_first_error(getLineCount(),"logout_without_login");
             
            
        }

    }


