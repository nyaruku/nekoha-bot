#pragma once
#include <vector>
#include "Command.h"
#include "Commands/Help.h"
#include "Commands/Alias.h"
#include "Commands/Link.h"
#include "Commands/Unlink.h"
#include "Commands/Ping.h"
#include "Commands/Profile.h"
#include "Commands/Info.h"
#include "Commands/Status.h"
#include "Commands/Osu.h"
#include "Commands/Taiko.h"
#include "Commands/Ctb.h"
#include "Commands/Mania.h"
#include "Commands/Map.h"
#include "Commands/MostPlayed.h"
#include "Commands/Prefix.h"
#include "Commands/Top.h"
#include "Commands/Recent.h"

namespace Commands {
    inline const std::vector<Command> all = {
        Help,
        Alias,
        Ping,
        Link,
        Unlink,
        Profile,
        Info,
        Status,
        Osu,
        Taiko,
        Ctb,
        Mania,
        Map,
        MostPlayed,
        Top,
        TopTaiko,
        TopCtb,
        TopMania,
        Recent,
        RecentTaiko,
        RecentCtb,
        RecentMania,
        Prefix
    };
}