/*
 *
 * Copyright Marc Ketel
 * SPDX-License-Identifier: Apache-2.0
 *
 */

#pragma once

#include "ConfigStore.h"

#include <cstdio>
#include <cstring>

namespace config {

    /*
     * Register the core configuration commands on any CLI whose
     * registerCommand() accepts a {name, handler, help} aggregate.
     */
    template <typename Cli>
    void registerConfigCommands(Cli &cli, ConfigStore &store) {
        cli.registerCommand({"hostname", [&cli, &store](int argc, char **argv) {
                                 if (argc < 2) {
                                     cli.writef("HOSTNAME: %s\r\n", store.hostname());
                                     return;
                                 }
                                 if (!store.setHostname(argv[1])) {
                                     cli.write("ERROR: invalid hostname\r\n");
                                     return;
                                 }
                                 cli.writef("HOSTNAME: %s\r\n", store.hostname());
                             },
                             "Show or set the hostname: hostname [name]"});

        cli.registerCommand({"wifi", [&cli, &store](int argc, char **argv) {
                                 (void)argc;
                                 (void)argv;
                                 for (size_t i = 0; i < store.wifiNetworkCount(); ++i) {
                                     cli.writef("WIFI %zu: %s\r\n", i, store.wifiNetwork(i).ssid);
                                 }
                             },
                             "List configured WiFi networks"});

        cli.registerCommand({"time", [&cli, &store](int argc, char **argv) {
                                 (void)argc;
                                 (void)argv;
                                 cli.writef("TIMEZONE: %s\r\n", store.timeConfig().timezone);
                             },
                             "Show the configured timezone"});

        cli.registerCommand({"factoryreset", [&cli, &store](int argc, char **argv) {
                                 if (argc < 2 || std::strcmp(argv[1], "confirm") != 0) {
                                     cli.write("usage: factoryreset confirm\r\n");
                                     return;
                                 }
                                 cli.writef("FACTORY RESET: %s\r\n", store.factoryReset() ? "OK" : "FAILED");
                             },
                             "Erase all stored configuration: factoryreset confirm"});
    }
}
