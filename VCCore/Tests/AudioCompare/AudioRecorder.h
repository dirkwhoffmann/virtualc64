// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#pragma once

#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

/* Steps a core frame by frame on the calling thread and records its audio
 * output. Because no emulator thread and no sound card are involved, two runs of
 * the same code produce the same samples.
 */
struct AudioRecorder {

    std::filesystem::path folder;
    std::vector<float> data;

    explicit AudioRecorder(const std::filesystem::path &folder) : folder(folder) {

        std::filesystem::create_directories(folder);
        std::filesystem::remove(folder / "hashes.txt");
    }

    template <class E> void frames(E &emu, int n) {

        for (int f = 0; f < n; f++) {

            try { emu.computeFrame(); } catch (...) { }

            auto &port = emu.main.audioPort;
            auto count = port.stream.count();
            std::vector<float> buffer(2 * count);
            if (count) port.copyInterleaved(buffer.data(), count);
            data.insert(data.end(), buffer.begin(), buffer.end());
        }
    }

    // Writes the recorded samples and adds a line to the list of hash values
    void save(const std::string &name) {

        unsigned long long hash = 1469598103934665603ULL;
        auto *bytes = (const unsigned char *)data.data();
        for (size_t i = 0; i < sizeof(float) * data.size(); i++) { hash ^= bytes[i]; hash *= 1099511628211ULL; }

        float peak = 0;
        for (float v : data) peak = std::max(peak, v < 0 ? -v : v);

        auto write = [&](const std::filesystem::path &path, const char *mode, auto func) {

            if (auto *file = fopen(path.string().c_str(), mode)) { func(file); fclose(file); }
        };

        char line[128];
        snprintf(line, sizeof(line), "%-24s samples %8zu  peak %.4f  hash %016llx\n",
                 name.c_str(), data.size() / 2, peak, hash);

        write(folder / (name + ".raw"), "wb", [&](FILE *f) { fwrite(data.data(), sizeof(float), data.size(), f); });
        write(folder / "hashes.txt", "a", [&](FILE *f) { fputs(line, f); });
        fputs(line, stdout);
        data.clear();
    }
};
