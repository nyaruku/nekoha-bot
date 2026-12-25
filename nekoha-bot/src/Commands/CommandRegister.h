#pragma once
#include <vector>
#include "Command.h"
#include "Help.h"
#include "Link.h"
#include "Ping.h"
#include "Profile.h"

namespace Commands {
    inline const std::vector<Command> all = {
        Help,
        Ping,
        Link,
        Profile
    };
}