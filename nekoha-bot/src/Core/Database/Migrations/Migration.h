#pragma once
#include <string>

namespace Database {
    struct Migration {
        int version;
        std::string sql;
    };
}