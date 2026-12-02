// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// x4_path.hpp -- the X4 program a test checks the patch sites against, on whoever's
// machine it runs: X4_BINARY or X4VR_GAME when set, else what `x4vrmod locate` finds
// from the same build tree. "" when there's none, and the test skips those checks.
//
// The sites are written at the addresses of Steam's 9.00 build 23660954, and these tests read
// them there, byte for byte. A build whose code has moved -- Steam's hotfix of 2026-12-02
// (27093066), or GOG's -- is "" here too: the mod finds its code through the relocation
// (common/x4vr_reloc.hpp), and tests/run-launcher-x4-bytes.sh checks that. A copy of build
// 23660954 as X4_BINARY checks the sites themselves.
#pragma once

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <string>

// Tests are in build/tests, the tool in build/launcher.
inline std::string x4_test_cli() {
    char self[PATH_MAX];
    const ssize_t n = readlink("/proc/self/exe", self, sizeof self - 1);
    if (n <= 0)
        return std::string();
    std::string build(self, (size_t)n);
    build.resize(build.rfind('/'));
    build.resize(build.rfind('/'));
    return build + "/launcher/x4vrmod";
}

// How many of the relocation's blocks sit elsewhere in this X4 than in build 23660954
// (`x4vrmod probe x4 PATH --map`); -1 when it can't say.
inline int x4_test_moved_blocks(const std::string &cli, const std::string &x4) {
    FILE *p = popen(("'" + cli + "' probe x4 '" + x4 + "' --map 2>/dev/null").c_str(), "r");
    if (!p)
        return -1;
    char line[512];
    int blocks = 0, moved = 0;
    while (fgets(line, sizeof line, p)) {
        char kind[8];
        unsigned long long at;
        long long delta;
        if (sscanf(line, "%7s %llx %lld", kind, &at, &delta) == 3 &&
            (!strcmp(kind, "code") || !strcmp(kind, "data"))) {
            blocks++;
            moved += delta != 0;
        }
    }
    pclose(p);
    return blocks ? moved : -1;
}

inline const char *x4_test_binary() {
    static const std::string path = [] {
        std::string x4;
        for (const char *name : {"X4_BINARY", "X4VR_GAME"}) {
            const char *e = getenv(name);
            if (e && *e && x4.empty())
                x4 = e;
        }
        const std::string cli = x4_test_cli();
        if (x4.empty() && !cli.empty()) {
            FILE *p = popen(("'" + cli + "' locate 2>/dev/null").c_str(), "r");
            if (!p)
                return std::string();
            char line[PATH_MAX] = "";
            const bool got = fgets(line, sizeof line, p) != nullptr;
            pclose(p);
            if (!got)
                return std::string();
            line[strcspn(line, "\n")] = 0;
            x4 = line;
        }
        if (x4.empty())
            return x4;
        const int moved = x4_test_moved_blocks(cli, x4);
        if (moved > 0) {
            printf("skip  %s: %d of its code's blocks moved since build 23660954, whose "
                   "addresses these checks read (X4_BINARY=<a copy of it> runs them; "
                   "run-launcher-x4-bytes.sh checks this one through the relocation)\n",
                   x4.c_str(), moved);
            return std::string();
        }
        return x4;
    }();
    return path.c_str();
}
