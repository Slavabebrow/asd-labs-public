#include "h_output.hpp"
#include <sstream>
#include <algorithm>
#include <cctype>

IO_Name OutPutFile::inputArg(const std::string& line, ErrorLog& logger) {
    increaseLineCount();
    
    if (line.empty() || std::all_of(line.begin(), line.end(), [](unsigned char c) { return std::isspace(c); })) {
        logger.add_first_error(line_count, "bad_event");
        return {-1, "", 0};
    }

    std::stringstream ss(line);
    std::string entarg;
    std::string entname;
    unsigned long long enttime;



    if (ss >> entarg >> entname >> enttime) {


        std::string extra;
        if (ss >> extra) { 
            logger.add_first_error(line_count, "bad_event");
            return {-1, "", 0};
        }





        if (entname.empty()) {
            logger.add_first_error(line_count, "bad_event");
            return {-1, "", 0};
        }

        for (size_t i = 0; i < entname.length(); i++) {
            char c = entname[i];

            if (c == '-') {
                if (i == 0 || i == entname.length() - 1) {
                    logger.add_first_error(line_count, "bad_event");
                    return {-1, "", 0};
                }
                
                if (entname[i - 1] == '-' || entname[i + 1] == '-') {
                    logger.add_first_error(line_count, "bad_event");
                    return {-1, "", 0};
                }
            } 
            else if (!std::isalnum(static_cast<unsigned char>(c))) {
                logger.add_first_error(line_count, "bad_event");
                return {-1, "", 0};
            }
        }






        std::transform(entarg.begin(), entarg.end(), entarg.begin(), [](unsigned char c) { return std::tolower(c); });
        std::transform(entname.begin(), entname.end(), entname.begin(), [](unsigned char c) { return std::tolower(c); });
        if (!entname.empty()) {
            entname[0] = std::toupper(static_cast<unsigned char>(entname[0]));
        }

        if (entarg == "login") {
            return {1, entname, enttime};
        } else if (entarg == "logout") {
            return {0, entname, enttime};
        }
    }

    logger.add_first_error(line_count, "bad_event");
    return {-1, "", 0};
}
