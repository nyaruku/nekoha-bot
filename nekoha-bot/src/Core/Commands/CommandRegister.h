#pragma once
#include <vector>
#include "Command.h"
#include "Commands/Help.h"
#include "Commands/Link.h"
#include "Commands/Ping.h"
#include "Commands/Profile.h"
#include "Commands/Info.h"
#include "Commands/Status.h"

namespace Commands {
    inline const std::vector<Command> all = {
        Help,
        Ping,
        Link,
        Profile,
        Info,
        Status
    };
}