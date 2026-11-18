#include "io.hpp"
#include "sort.hpp"
#include "types.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(path) _mkdir((path).c_str())
#else
#include <sys/stat.h>
#define MAKE_DIR(path) mkdir((path).c_str(), 0755)
#endif

struct CLIArgs {
    std::string bmpPath;
    std::string keysPath;
    std::string outPath;
    std::string animDir;
    int benchRuns = 0;
    bool stableMode = true; 

    uint64_t animStep = 3000;
};

bool parseArgs(int argc, char* argv[], CLIArgs& args) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--bmp" && i + 1 < argc) args.bmpPath = argv[++i];
        else if (arg == "--keys" && i + 1 < argc) args.keysPath = argv[++i];
        else if (arg == "--out" && i + 1 < argc) args.outPath = argv[++i];
        else if (arg == "--bench" && i + 1 < argc) args.benchRuns = std::stoi(argv[++i]);
        else if (arg == "--stable") args.stableMode = true;
        else if (arg == "--anim" && i + 1 < argc) args.animDir = argv[++i];
        else if (arg == "--anim-step" && i + 1 < argc) args.animStep = std::stoull(argv[++i]);
    }
    return !args.bmpPath.empty() && !args.keysPath.empty() && !args.outPath.empty();
}

int main(int argc, char* argv[]) {
    CLIArgs args;
    if (!parseArgs(argc, argv, args)) {
        std::cerr << "Использование: restore --bmp <in.bmp> --keys <keys.txt> --out <out.bmp> "
                  << "[--bench N] [--stable] [--anim dir --anim-step K]\n";
        return 1;
    }

    BMPImage img;
    std::string err;
    if (!loadBMP(args.bmpPath, img, err)) {
        std::cerr << "Ошибка BMP: " << err << "\n";
        return 0;
    }

    std::vector<int64_t> keys;
    if (!loadKeys(args.keysPath, keys, img.pixels.size(), err)) {
        std::cerr << "Ошибка ключей: " << err << "\n";
        return 1;
    }

    std::vector<Record> baseRecords(img.pixels.size());
    for (size_t i = 0; i < img.pixels.size(); ++i) {
        baseRecords[i] = {keys[i], static_cast<uint32_t>(i), img.pixels[i]};
    }

    if (args.benchRuns > 0) {
        std::vector<double> timesMs;
        timesMs.reserve(args.benchRuns);
        std::vector<Record> workCopy;
        SortOptions opts{args.stableMode, nullptr, "", 0};

        for (int r = 0; r < args.benchRuns; ++r) {
            workCopy = baseRecords;
            auto t1 = std::chrono::steady_clock::now();
            quickSortFirstPivot(workCopy, opts);
            auto t2 = std::chrono::steady_clock::now();
            timesMs.push_back(std::chrono::duration<double, std::milli>(t2 - t1).count());
        }

        std::sort(timesMs.begin(), timesMs.end());
        double median = (args.benchRuns % 2 == 1)
                        ? timesMs[args.benchRuns / 2]
                        : 0.5 * (timesMs[args.benchRuns / 2 - 1] + timesMs[args.benchRuns / 2]);

        std::cout << std::fixed << std::setprecision(3) << median << "\n";

        if (!saveBMP(args.outPath, img, workCopy, err)) {
            std::cerr << "Ошибка сохранения: " << err << "\n";
            return 1;
        }
    } else {
        SortOptions opts{args.stableMode, nullptr, "", 0};
        if (!args.animDir.empty()) {
            MAKE_DIR(args.animDir);
            opts.animImg = &img;
            opts.animDir = args.animDir;
            opts.animStep = args.animStep;
        }

        quickSortFirstPivot(baseRecords, opts);

        if (!saveBMP(args.outPath, img, baseRecords, err)) {
            std::cerr << "Ошибка сохранения: " << err << "\n";
            return 1;
        }
    }

    return 0;
}
