#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <iomanip>

#include "../handler/h_error.hpp"
#include "../handler/h_output.hpp"
#include "../structure/h_hach.hpp"



int main(int argc, char* argv[]) {
     if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <input_file> <output_file>" << std::endl;
        return 1;
    }

    std::ifstream file(argv[1]);
    ErrorLog logger;

    if (!file.is_open()) {
        std::cerr << "File is not open" << std::endl;
        return 1;
    }



    std::vector<std::string> lines;
    std::string current_line;
    while (std::getline(file, current_line)) {
        lines.push_back(current_line);
    }
    file.close();




    OutPutFile parser;
    MyFindList sessionManager;

    size_t current_active = 0;
    size_t peak_users = 0;
    size_t peak_line = 0;

    auto start_time = std::chrono::steady_clock::now();

    for (const auto& line : lines) {
        IO_Name mypair = parser.inputArg(line, logger);
        size_t current_line_num = parser.getLineCount();

        if (mypair.arg != -1) { 
            if (mypair.arg == 1) { // LOGIN
                sessionManager.addUser(mypair.name, current_line_num, mypair.time);
                current_active++;
                
                if (current_active > peak_users) {
                    peak_users = current_active;
                    peak_line = current_line_num;
                }
            } 
            else if (mypair.arg == 0) { // LOGOUT
                
                if (sessionManager.deleteUser(mypair.name, current_line_num, mypair.time, logger)) {
                    if (current_active > 0) current_active--;
                }
            }
        }
    }
    sessionManager.remainingSession(logger);

    auto end_time = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time).count();

    





   std::ofstream outfile(argv[2]);
    if (!outfile.is_open()) {
        std::cerr << "Cannot open output file: " << argv[2] << std::endl;
        return 1;
    }

    logger.print_all_error(outfile); 

    outfile << "SESSIONS " << sessionManager.getSessions() << "\n";
    outfile << "PEAK " << peak_users << " " << peak_line << "\n";
    
    if (sessionManager.getSessions() > 0) {
        double avg_duration = static_cast<double>(sessionManager.getTotalDuration()) / sessionManager.getSessions();
        outfile << "MEAN_DURATION " << std::fixed << std::setprecision(2) << avg_duration << "\n";
    } 
    else {
        outfile << "MEAN_DURATION 0.00\n"; 
    }
    
    outfile.close(); 
    std::cerr << "Pure parsing time: " << duration << " mks" << std::endl;


    return 0;
}
