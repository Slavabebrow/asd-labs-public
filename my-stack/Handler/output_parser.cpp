#include "h_output.hpp"
#include "h_error.hpp"

using namespace std;



IO_Name OutPutFile::inputArg(string line){
            increaseLineCount();
            stringstream ss(line);
            string entarg;
            string entname;
            if (ss >> entarg >> entname ){
                transform(entarg.begin(), entarg.end(), entarg.begin(),
                          [](usigned char c){return tolower(c);})

                transform(entname.begin(), entname.end(), entname.begin(),
                          [](usigned char c){return tolower(c);})
                entname[0]=toupper(statik_cast<usigned char>(entname[0]))
                if (entarg == "login"){
                    return {1,entname};
                }
                else if (entarg == "logout"){
                    return {0,entname};
                }
                
                
            }
    base("unidentified entry");
    return {-1,""};
}
  