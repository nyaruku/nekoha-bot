#pragma once
#include <ctime>
#include <iostream>
#include <string>

namespace Logger {
    struct Style {
        std::string name;
        int r;
        int g;
        int b;
    };

    namespace Category {
        inline const Style Database = {"Database", 120, 200, 120};
        inline const Style Discord = {"Discord", 88, 101, 242};
        inline const Style Fluxer = {"Fluxer", 200, 130, 255};
        inline const Style Osu = {"osu!", 255, 102, 170};
        inline const Style Error = {"Error", 255, 80, 80};
    }

    inline const std::string RESET = "\033[0m";

    inline std::string get_color(int r, int g, int b) {
        return "\033[38;2;" + std::to_string(r) + ";" + std::to_string(g) + ";" + std::to_string(b) + "m";
    }

    inline std::string get_time() {
        const std::time_t now = std::time(nullptr);
        std::tm time_info;
        localtime_r(&now, &time_info);
        char buffer[20];
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &time_info);
        return buffer;
    }

    inline void log(const Style& category, const std::string& text) {
        const std::string gray = get_color(100, 100, 100);
        const std::string color = get_color(category.r, category.g, category.b);

        std::string line = gray + get_time() + RESET;
        line += " [" + gray + category.name + RESET + "] ";
        line += color + text + RESET + "\n";
        std::cout << line << std::flush;
    }
}