#include "h_output.hpp"
#include <algorithm>
#include <cctype>
#include <sstream>

IO_Name OutPutFile::inputArg(const std::string& line, ErrorLog& logger) {
    increaseLineCount();

    if (line.empty() || std::all_of(line.begin(), line.end(), [](unsigned char c) { return std::isspace(c); })) {
        return {-1, "", 0};
    }

    std::stringstream ss(line);
    std::string entarg;
    std::string entname;
    if (!(ss >> entarg >> entname)) {
        logger.add_first_error(line_count, "bad_event");
        return {-1, "", 0};
    }

    std::transform(entarg.begin(), entarg.end(), entarg.begin(), [](unsigned char c) { return std::tolower(c); });
    int cmd = -1;
    if (entarg == "login") cmd = 1;
    else if (entarg == "logout") cmd = 0;
    else {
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
            if (i == 0 || i == entname.length() - 1 || entname[i - 1] == '-' || entname[i + 1] == '-') {
                logger.add_first_error(line_count, "bad_event");
                return {-1, "", 0};
            }
        } else if (!std::isalnum(static_cast<unsigned char>(c))) {
            logger.add_first_error(line_count, "bad_event");
            return {-1, "", 0};
        }
    }

    std::string time_tok;
    unsigned long long enttime = 0;
    if (ss >> time_tok) {
        std::string extra;
        if (ss >> extra) {
            logger.add_first_error(line_count, "bad_event");
            return {-1, "", 0};
        }
        if (time_tok.empty() || !std::all_of(time_tok.begin(), time_tok.end(), [](unsigned char c) { return std::isdigit(c); })) {
            logger.add_first_error(line_count, "bad_event");
            return {-1, "", 0};
        }
        try {
            enttime = std::stoull(time_tok);
        } catch (...) {
            logger.add_first_error(line_count, "bad_event");
            return {-1, "", 0};
        }
    }

    return {cmd, entname, enttime};
}
