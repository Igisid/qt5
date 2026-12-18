// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0

#include "consumer_shared.hpp"

#include <cstdio>

int main()
{
    const int id = qRegisterMetaType<InstalledConsumerPayload>("InstalledConsumerPayload");
    const int result = installed_consumer_probe::run_checks("consumer_one", id);
    if (result <= 0)
        return 1;

    const QString banner("consumer_one");
    if (banner.size() != 12)
        return 1;

    std::printf("consumer_one: installed consumer checks passed (type id=%d)\n", result);
    return 0;
}
