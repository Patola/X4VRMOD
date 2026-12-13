// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// The launcher's core, without Steam, a headset or a game: Valve's text format,
// telling paths apart, discovery under a fake home, the ELF reader on a built
// file, children that hang, the probes' lines. Against the real X4 when there is
// one, every feature's check must fail when its own bytes are bent. Self-checking.
#include <fcntl.h>
#include <cerrno>
#include <limits.h>
#include <sys/wait.h>
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../common/x4vr_xr_asked.hpp"

#include <algorithm>
#include <chrono>
#include <clocale>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../common/x4vr_steer.hpp"
#include "../injector/x4vr_aimpick.hpp"
#include "../injector/x4vr_camwrite.hpp"
#include "../injector/x4vr_csmfit.hpp"
#include "../injector/x4vr_extview.hpp"
#include "../injector/x4vr_foot.hpp"
#include "../injector/x4vr_loadart.hpp"
#include "../injector/x4vr_menus.hpp"
#include "../injector/x4vr_ngx.hpp"
#include "../injector/x4vr_uimouse.hpp"
#include "../common/x4vr_field.hpp"
#include "x4vr_launcher.hpp"

using namespace x4vr::launcher;

static int g_fail = 0;
static void check(bool ok, const std::string &what) {
    printf("%s  %s\n", ok ? "ok   " : "FAIL ", what.c_str());
    if (!ok)
        g_fail++;
}

static std::string g_tmp;

static void mkdirs(const std::string &p) {
    std::string cur;
    size_t i = 0;
    while (i != std::string::npos) {
        i = p.find('/', i + 1);
        cur = p.substr(0, i);
        mkdir(cur.c_str(), 0755);
    }
}

static void put(const std::string &path, const std::string &bytes) {
    mkdirs(dir_name(path));
    FILE *f = fopen(path.c_str(), "wb");
    if (f) {
        fwrite(bytes.data(), 1, bytes.size(), f);
        fclose(f);
    }
}

template <class T> static void pod(std::string &s, size_t at, T v) {
    memcpy(&s[at], &v, sizeof v);
}

// A small but real ELF64: one LOAD over the whole file, one DYNAMIC naming `lib`.
// Enough for what the launcher reads: magic, segments and DT_NEEDED.
static std::string make_elf(const std::string &lib, uint64_t va = 0x400000) {
    const size_t ph = 64, dyn = ph + 2 * 56, str = dyn + 3 * 16;
    std::string s(str + 1 + lib.size() + 1 + 32, '\0');
    memcpy(&s[0], "\x7f" "ELF", 4);
    s[4] = 2, s[5] = 1, s[6] = 1;
    pod<uint16_t>(s, 16, 2);  // ET_EXEC
    pod<uint16_t>(s, 18, 62); // x86-64
    pod<uint64_t>(s, 0x20, ph);
    pod<uint16_t>(s, 0x36, 56);
    pod<uint16_t>(s, 0x38, 2);
    pod<uint32_t>(s, ph, 1); // PT_LOAD
    pod<uint64_t>(s, ph + 8, 0);
    pod<uint64_t>(s, ph + 16, va);
    pod<uint64_t>(s, ph + 32, s.size());
    pod<uint32_t>(s, ph + 56, 2); // PT_DYNAMIC
    pod<uint64_t>(s, ph + 56 + 8, dyn);
    pod<uint64_t>(s, ph + 56 + 16, va + dyn);
    pod<uint64_t>(s, ph + 56 + 32, 3 * 16);
    pod<uint64_t>(s, dyn, 1); // DT_NEEDED, offset 1 in the string table
    pod<uint64_t>(s, dyn + 8, 1);
    pod<uint64_t>(s, dyn + 16, 5); // DT_STRTAB
    pod<uint64_t>(s, dyn + 24, va + str);
    memcpy(&s[str + 1], lib.c_str(), lib.size());
    return s;
}

static void test_vdf() {
    VdfNode r;
    const char *libs = R"(// a comment
"libraryfolders"
{
	"0"
	{
		"path"		"/home/p/.local/share/Steam"
		"apps"
		{
			"228980"		"1"
		}
	}
	"1"
	{
		"PATH"		"/nvme/My \"Odd\" Library"
	}
}
)";
    check(parse_vdf(libs, &r), "vdf: libraryfolders parses");
    const VdfNode *lf = r.find("LibraryFolders");
    check(lf && lf->children.size() == 2, "vdf: two libraries, key case ignored");
    check(lf && lf->children[0].get("path") == "/home/p/.local/share/Steam",
          "vdf: a value");
    check(lf && lf->children[1].get("path") == "/nvme/My \"Odd\" Library",
          "vdf: an escaped quote, and a key in another case");
    check(lf && lf->children[0].get("apps").empty() && lf->children[0].find("apps"),
          "vdf: a block is not a value");
    check(!parse_vdf("\"a\" { \"b\" \"c\"", &r), "vdf: an unclosed block is refused");
    check(!parse_vdf("\"a\" \"unterminated", &r), "vdf: an unterminated string is refused");
    check(!parse_vdf("}", &r), "vdf: a stray brace is refused");
    check(parse_vdf("", &r) && r.children.empty(), "vdf: an empty file is empty");
}

static void test_classify() {
    const std::string d = g_tmp + "/classify";
    const std::string elf = make_elf("libc.so.6");
    put(d + "/plain/X4", elf);
    put(d + "/gog/game/X4", elf);
    put(d + "/both/X4", elf);
    put(d + "/both/X4.exe", "MZ\x90");
    put(d + "/proton/X4.exe", "MZ\x90");
    put(d + "/text/X4", "#!/bin/sh\n");
    put(d + "/other/mygame", elf);
    std::string elf32 = elf;
    elf32[4] = 1;
    put(d + "/bits/X4", elf32);
    mkdirs(d + "/empty");

    auto kind = [](const std::string &p) { return classify_game_path(p).kind; };
    check(kind(d + "/plain") == PathKind::Linux, "classify: a folder with X4");
    check(classify_game_path(d + "/gog").exe == d + "/gog/game/X4",
          "classify: a folder with game/X4");
    check(classify_game_path(d + "/gog").dir == d + "/gog/game",
          "classify: the game's folder is the binary's");
    check(kind(d + "/plain/X4") == PathKind::Linux, "classify: the program itself");
    check(kind(d + "/both") == PathKind::Linux, "classify: Linux wins when both are there");
    check(kind(d + "/proton") == PathKind::Windows, "classify: a folder with only X4.exe");
    check(kind(d + "/proton/X4.exe") == PathKind::Windows, "classify: X4.exe itself");
    check(kind(d + "/text") == PathKind::NotX4, "classify: a script called X4 is not X4");
    check(kind(d + "/bits") == PathKind::NotX4, "classify: a 32-bit X4 is not X4");
    check(kind(d + "/other/mygame") == PathKind::NotX4,
          "classify: an ELF with another name is not X4");
    check(kind(d + "/empty") == PathKind::NotX4, "classify: an empty folder");
    check(kind(d + "/nowhere") == PathKind::Missing, "classify: a missing path");
    check(kind("") == PathKind::Missing, "classify: no path");
}

static std::string library_vdf(const std::vector<std::string> &paths) {
    std::string s = "\"libraryfolders\"\n{\n";
    int i = 0;
    for (const std::string &p : paths)
        s += "\"" + std::to_string(i++) + "\" { \"path\" \"" + p + "\" }\n";
    return s + "}\n";
}

static std::string manifest(const std::string &dir, const std::string &build) {
    return "\"AppState\"\n{\n\"appid\" \"392160\"\n\"installdir\" \"" + dir +
           "\"\n\"buildid\" \"" + build + "\"\n}\n";
}

static void test_discover() {
    const std::string elf = make_elf("libsteam_api.so");
    {
        const std::string h = g_tmp + "/h1";
        const std::string root = h + "/.local/share/Steam";
        const std::string lib = h + "/drive/SteamLibrary";
        const std::string other = h + "/other/SteamLibrary";
        put(root + "/steamapps/libraryfolders.vdf", library_vdf({root, other, lib}));
        mkdirs(other + "/steamapps");
        put(lib + "/steamapps/appmanifest_392160.acf", manifest("X4 Foundations", "23660954"));
        put(lib + "/steamapps/common/X4 Foundations/X4", elf);
        const auto all = discover_steam(h);
        check(all.size() == 1, "steam: found once, in the second of three libraries");
        if (!all.empty()) {
            check(all[0].exe == lib + "/steamapps/common/X4 Foundations/X4", "steam: the path");
            check(all[0].store == Store::Steam && all[0].kind == PathKind::Linux,
                  "steam: a Linux Steam copy");
            check(all[0].buildid == "23660954", "steam: the build id");
        }
    }
    {
        const std::string h = g_tmp + "/h2";
        const std::string root = h + "/.local/share/Steam";
        mkdirs(root + "/steamapps");
        put(root + "/steamapps/appmanifest_392160.acf", manifest("X4 Foundations", "1"));
        check(discover_steam(h).empty(), "steam: a manifest with no game is ignored");
        put(root + "/steamapps/common/X4 Foundations/X4.exe", "MZ");
        const auto all = discover_steam(h);
        check(all.size() == 1 && all[0].kind == PathKind::Windows,
              "steam: forced Proton is reported, not ignored");
        check(preferred_install(all) == &all[0],
              "preferred: a Windows copy is offered when it's all there is");
    }
    check(discover_steam(g_tmp + "/nobody").empty(), "steam: no Steam at all");
    {
        const std::string h = g_tmp + "/h3";
        put(h + "/.var/app/com.valvesoftware.Steam/.local/share/Steam/steamapps/"
                "appmanifest_392160.acf",
            manifest("X4", "7"));
        put(h + "/.var/app/com.valvesoftware.Steam/.local/share/Steam/steamapps/common/X4/X4", elf);
        const auto all = discover_steam(h);
        check(all.size() == 1, "steam: Flatpak Steam");
        check(!all.empty() && all[0].flatpak_steam, "steam: ...and its copy is known as Flatpak's");
        check(install_from_path(h + "/.var/app/com.valvesoftware.Steam/.local/share/Steam/steamapps/"
                                    "common/X4")
                  .flatpak_steam,
              "steam: a path inside Flatpak's folder is Flatpak's too");
    }
    {
        // A library both Steams list is the native one's, which can run it; one only
        // Flatpak's lists is Flatpak's, wherever it is.
        const std::string h = g_tmp + "/h3b";
        const std::string native = h + "/.local/share/Steam";
        const std::string flat = h + "/.var/app/com.valvesoftware.Steam/.local/share/Steam";
        const std::string shared = h + "/mnt/shared", only = h + "/mnt/flatpak-only";
        put(native + "/steamapps/libraryfolders.vdf", library_vdf({native, shared}));
        put(flat + "/steamapps/libraryfolders.vdf", library_vdf({flat, shared, only}));
        put(shared + "/steamapps/appmanifest_392160.acf", manifest("X4 Shared", "1"));
        put(shared + "/steamapps/common/X4 Shared/X4", elf);
        put(only + "/steamapps/appmanifest_392160.acf", manifest("X4 Only", "2"));
        put(only + "/steamapps/common/X4 Only/X4", elf);
        const auto all = discover_steam(h);
        const Install *s = nullptr, *o = nullptr;
        for (const Install &in : all)
            (in.dir.find("X4 Shared") != std::string::npos ? s : o) = &in;
        check(all.size() == 2 && s && o, "steam: both copies, each once");
        check(s && !s->flatpak_steam, "steam: the shared library is native Steam's");
        check(o && o->flatpak_steam, "steam: the one only Flatpak lists is Flatpak's, outside its folder too");
    }
    {
        const std::string h = g_tmp + "/h4";
        put(h + "/GOG Games/X4 Foundations/game/X4", make_elf("libc.so.6"));
        put(h + "/GOG Games/Other Game/X4", make_elf("libc.so.6"));
        const std::string where = h + "/lutris/x4";
        put(where + "/X4", make_elf("libc.so.6"));
        put(h + "/.config/heroic/gog_store/installed.json",
            "{\"installed\":[{\"install_path\": \"" + where +
                "\"},{\"install_path\": \"/nonexistent\"}]}");
        const auto all = discover_gog(h);
        check(all.size() == 2, "gog: the usual folder and Heroic's list, nothing else");
        bool store = true;
        for (const Install &i : all)
            store = store && i.store == Store::Gog;
        check(store, "gog: marked GOG");
    }
    {
        const std::string h = g_tmp + "/h5";
        std::vector<Install> v;
        Install w, l;
        w.kind = PathKind::Windows;
        l.kind = PathKind::Linux;
        v.push_back(w);
        v.push_back(l);
        check(preferred_install(v) == &v[1], "preferred: Linux over an earlier Windows copy");
        v.clear();
        check(preferred_install(v) == nullptr, "preferred: nothing found");
    }
}

static void test_version() {
    const std::string d = g_tmp + "/ver";
    put(d + "/a/version.dat", "900\r\n");
    put(d + "/b/version.dat", "not a number");
    check(read_x4_version(d + "/a") == 900, "version: version.dat");
    check(read_x4_version(d + "/b") == -1, "version: garbage");
    check(read_x4_version(d + "/c") == -1, "version: missing");
    check(format_x4_version(900) == "9.00", "version: 900 is 9.00");
    check(format_x4_version(1105) == "11.05", "version: 1105 is 11.05");
    check(format_x4_version(-1) == "unknown", "version: unknown");
}

static void test_elf() {
    const std::string d = g_tmp + "/elf";
    put(d + "/steam", make_elf("libsteam_api.so"));
    put(d + "/plain", make_elf("libSDL3.so.0"));
    put(d + "/text", std::string(200, 'x'));
    put(d + "/short", "\x7f" "ELF");
    check(binary_needs_steam(d + "/steam"), "elf: a binary linking libsteam_api needs Steam");
    check(!binary_needs_steam(d + "/plain"), "elf: one that doesn't, doesn't");
    check(!binary_needs_steam(d + "/text"), "elf: not an ELF");
    check(!binary_needs_steam(d + "/short"), "elf: a truncated file");
    check(!binary_needs_steam(d + "/missing"), "elf: no file");

    ElfFile e;
    check(e.open(d + "/plain"), "elf: opens");
    const auto n = e.needed();
    check(n.size() == 1 && n[0] == "libSDL3.so.0", "elf: DT_NEEDED");
    uint8_t b[4] = {};
    check(e.read(0x400000, b, 4) && memcmp(b, "\x7f" "ELF", 4) == 0, "elf: a VA maps to its bytes");
    check(!e.read(0x3fffff, b, 1), "elf: below the segment");
    const size_t size = make_elf("libSDL3.so.0").size();
    check(e.read(0x400000 + size - 1, b, 1), "elf: the last byte");
    check(!e.read(0x400000 + size - 1, b, 2), "elf: a read running off the end");
    check(!e.read(0x400000 + size, b, 1), "elf: past the end");

    // Headers that point outside the file must not crash the launcher: the
    // player can point Browse at anything.
    std::string bad = make_elf("libc.so.6");
    pod<uint64_t>(bad, 0x20, 0xffffffffffffff00ull);
    put(d + "/badph", bad);
    ElfFile b1;
    check(b1.open(d + "/badph") && !b1.read(0x400000, b, 1) && b1.needed().empty(),
          "elf: a program-header offset past the file");
    bad = make_elf("libc.so.6");
    pod<uint16_t>(bad, 0x38, 0xffff);
    put(d + "/manyph", bad);
    ElfFile b2;
    check(b2.open(d + "/manyph") && b2.read(0x400000, b, 1), "elf: an absurd header count");
    bad = make_elf("libc.so.6");
    pod<uint64_t>(bad, 64 + 56 + 8, 0xfffffffffffffff0ull);
    put(d + "/baddyn", bad);
    ElfFile b3;
    check(b3.open(d + "/baddyn") && b3.needed().empty(), "elf: a dynamic section past the file");
    bad = make_elf("libc.so.6");
    pod<uint64_t>(bad, 64 + 8, 0xfffffffffffffff0ull);
    put(d + "/badload", bad);
    ElfFile b4;
    check(b4.open(d + "/badload") && !b4.read(0x400000, b, 1), "elf: a segment offset past the file");
}

static void test_child() {
    ChildResult r = run_child({"/bin/sh", "-c", "echo out; echo err >&2; exit 3"}, 5000);
    check(r.started && !r.timed_out && r.exit_code == 3, "child: exit code");
    check(r.out == "out\n", "child: stdout only");
    r = run_child({"/bin/sh", "-c", "echo out; echo err >&2"}, 5000, true);
    check(r.out.find("err") != std::string::npos, "child: stderr when asked");
    r = run_child({"/bin/sh", "-c", "echo $X4VRMOD_T"}, 5000, false, {"X4VRMOD_T=hello"});
    check(r.out == "hello\n", "child: extra environment");
    r = run_child({g_tmp + "/no-such-program"}, 5000);
    check(r.exit_code == 127, "child: a missing program");

    const auto t0 = std::chrono::steady_clock::now();
    r = run_child({"/bin/sh", "-c", "sleep 30 & wait"}, 150);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - t0).count();
    check(r.timed_out, "child: a hang times out");
    check(ms < 5000, "child: and doesn't wait for it");
    // The pipe stays open in a grandchild when the group isn't killed: the read
    // would then block. Closing stdout and hanging must time out as well.
    const auto t1 = std::chrono::steady_clock::now();
    r = run_child({"/bin/sh", "-c", "exec >&- 2>&-; sleep 30"}, 150);
    const auto ms1 = std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::steady_clock::now() - t1).count();
    check(r.timed_out && ms1 < 5000, "child: closing stdout and hanging also times out");
}

// Issue #7: the lists `x4vrmod run` hands to the layer, and the loader that needs them.
static void test_asked_lists() {
    namespace xr = x4vr::xr;
    unsetenv(xr::kAskedOfEnv);
    unsetenv(xr::kAskedInstanceEnv);
    unsetenv(xr::kAskedDeviceEnv);
    check(!xr::asked_lists_from_env().present, "asked: none handed over");
    setenv(xr::kAskedOfEnv, "SteamVR/OpenXR", 1);
    setenv(xr::kAskedInstanceEnv, "VK_KHR_a  VK_KHR_b", 1);
    check(!xr::asked_lists_from_env().present, "asked: the device list missing, so none");
    setenv(xr::kAskedDeviceEnv, "", 1);
    xr::AskedLists a = xr::asked_lists_from_env();
    check(a.present && a.from == "SteamVR/OpenXR" && a.instance.size() == 2 &&
              a.instance[1] == "VK_KHR_b" && a.device.empty(),
          "asked: the runtime, a list split as OpenXR's, an empty list as an answer");
    setenv(xr::kAskedOfEnv, "", 1);
    check(!xr::asked_lists_from_env().present, "asked: no runtime named, so none");
    unsetenv(xr::kAskedOfEnv);
    unsetenv(xr::kAskedInstanceEnv);
    unsetenv(xr::kAskedDeviceEnv);
    check(xr::join_names({"VK_KHR_a", "VK_KHR_b"}) == "VK_KHR_a VK_KHR_b" &&
              xr::join_names({}).empty(),
          "asked: joined as OpenXR gives them");
    // The fix is 5ee27b30c0, first released in 1.4.345; Debian 13 has 1.4.309.
    check(!xr::loader_lock_reentrant(VK_MAKE_API_VERSION(0, 1, 4, 309)) &&
              !xr::loader_lock_reentrant(VK_MAKE_API_VERSION(0, 1, 4, 344)) &&
              !xr::loader_lock_reentrant(VK_MAKE_API_VERSION(0, 1, 3, 999)) &&
              xr::loader_lock_reentrant(VK_MAKE_API_VERSION(0, 1, 4, 345)) &&
              xr::loader_lock_reentrant(VK_MAKE_API_VERSION(0, 1, 4, 363)) &&
              xr::loader_lock_reentrant(VK_MAKE_API_VERSION(0, 1, 5, 0)),
          "asked: the loader's lock is re-entrant from 1.4.345");
}

static void test_probes_format() {
    XrProbe p;
    p.status = XrStatus::Ready;
    p.runtime = "WiVRn";
    p.system = "Quest 3";
    p.eye_w = 3096;
    p.eye_h = 3243;
    XrProbe q = xr_probe_parse("noise a runtime printed\n" + xr_probe_format(p) + "more noise\n");
    check(q.status == XrStatus::Ready && q.runtime == "WiVRn" && q.system == "Quest 3" &&
              q.eye_w == 3096 && q.eye_h == 3243,
          "xr: the lines survive a runtime printing around them");
    for (XrStatus s : {XrStatus::NoLoader, XrStatus::NoRuntime, XrStatus::NoHeadset})
        check((p.status = s, xr_probe_parse(xr_probe_format(p)).status == s),
              std::string("xr: status ") + xr_status_name(s));
    p.fov_mutable = 0;
    check(xr_probe_parse(xr_probe_format(p)).fov_mutable == 0, "xr: fovMutable survives");
    check(xr_probe_parse("X4VRMOD_XR_STATUS=ready\n").fov_mutable == -1, "xr: ...unsaid is -1");
    q = xr_probe_parse("");
    check(q.status == XrStatus::Failed && !q.detail.empty(),
          "xr: a probe that died says so, and isn't taken for ready");
    p.detail = "two\nlines";
    check(xr_probe_parse(xr_probe_format(p)).detail == "two lines", "xr: a value stays one line");
    // Issue #7: the runtime's Vulkan lists, only when asked, and both or neither.
    check(!xr_probe_parse(xr_probe_format(p)).vk_asked, "xr: no Vulkan lists unless asked");
    p.vk_asked = true;
    p.vk_instance = "VK_KHR_external_memory_capabilities VK_KHR_external_fence_capabilities";
    p.vk_device = "";
    q = xr_probe_parse(xr_probe_format(p));
    check(q.vk_asked && q.vk_instance == p.vk_instance && q.vk_device.empty(),
          "xr: the Vulkan lists survive, an empty one as an answer");
    check(!xr_probe_parse("X4VRMOD_XR_STATUS=ready\nX4VRMOD_XR_VK_INSTANCE=VK_KHR_a\n").vk_asked,
          "xr: one Vulkan list without the other is a probe that stopped, not an answer");

    VulkanProbe v;
    v.ok = true;
    GpuInfo g;
    g.name = "AMD Radeon RX 7900 XTX (RADV NAVI31)";
    g.api_major = 1, g.api_minor = 4, g.max_sets = 32, g.multiview = true, g.discrete = true;
    g.heap_mb = 24560, g.budget_mb = 18555;
    v.gpus.push_back(g);
    const VulkanProbe w = vulkan_probe_parse(vulkan_probe_format(v));
    check(w.ok && w.gpus.size() == 1 && w.gpus[0].name == g.name && w.gpus[0].max_sets == 32 &&
              w.gpus[0].multiview && w.gpus[0].discrete && w.gpus[0].heap_mb == 24560 &&
              w.gpus[0].budget_mb == 18555,
          "vulkan: the lines, its memory, and a name with spaces");
    check(g.capable(), "gpu: this one can");
    GpuInfo h = g;
    h.multiview = false;
    check(!h.capable(), "gpu: not without multiview");
    h = g;
    h.max_sets = 6;
    check(!h.capable(), "gpu: not with X4's own 6 sets and none for the layer");
    h.max_sets = 7;
    check(h.capable(), "gpu: 7 sets are enough");
    h = g;
    h.api_minor = 1;
    check(!h.capable(), "gpu: not on Vulkan 1.1");
}

static void test_runtime_file() {
    const std::string h = g_tmp + "/xr";
    const std::string none = g_tmp + "/xr-none";
    setenv("XDG_CONFIG_DIRS", none.c_str(), 1);
    unsetenv("XDG_CONFIG_HOME");
    unsetenv("XR_RUNTIME_JSON");
    if (!is_file("/etc/openxr/1/active_runtime.json"))
        check(active_runtime(h, false).path.empty(),
              "runtime: none (WiVRn off: the file is gone)");
    // SteamVR not made the default: its manifest beside the running vrserver.
    put(h + "/SteamVR/steamxr_linux64.json",
        "{\"runtime\": {\"name\": \"SteamVR\", \"library_path\": \"bin/linux64/vrclient.so\"}}");
    check(steamvr_manifest_for(h + "/SteamVR/bin/linux64/vrserver") ==
              h + "/SteamVR/steamxr_linux64.json",
          "runtime: SteamVR's own manifest, from its vrserver");
    check(steamvr_manifest_for(h + "/SteamVR/bin/linux64/vrmonitor").empty(),
          "runtime: ...only from vrserver");
    check(steamvr_manifest_for(h + "/Other/bin/linux64/vrserver").empty(),
          "runtime: ...and only where the manifest is");
    // Monado never writes the loader's file either: its manifest beside the running
    // monado-service, in the same prefix (2026-11-18).
    put(h + "/mnd/share/openxr/1/openxr_monado.json",
        "{\"runtime\": {\"name\": \"Monado\", \"library_path\": \"../../../lib/libopenxr_monado.so\"}}");
    check(monado_manifest_for(h + "/mnd/bin/monado-service") ==
              h + "/mnd/share/openxr/1/openxr_monado.json",
          "runtime: Monado's own manifest, from its monado-service");
    check(monado_manifest_for(h + "/mnd/bin/monado-cli").empty(),
          "runtime: ...only from monado-service");
    check(monado_manifest_for(h + "/other/bin/monado-service").empty(),
          "runtime: ...and only where the manifest is");
    setenv("XR_RUNTIME_JSON", (h + "/mnd/share/openxr/1/openxr_monado.json").c_str(), 1);
    {
        const ActiveRuntime m = active_runtime(h, false);
        check(m.monado && !m.steamvr && m.name == "Monado", "runtime: Monado known as Monado");
    }
    unsetenv("XR_RUNTIME_JSON");
    // Its user unit, by systemd's search path: the player's own folder first.
    put(h + "/units/systemd/user/monado.service", "[Service]\n");
    setenv("XDG_CONFIG_HOME", (h + "/units").c_str(), 1);
    check(monado_unit(h) == h + "/units/systemd/user/monado.service",
          "runtime: Monado's unit in the player's systemd folder comes first");
    unsetenv("XDG_CONFIG_HOME");
    put(h + "/.config/openxr/1/active_runtime.json",
        "{\"file_format_version\": \"1.0.0\", \"runtime\": {\"name\": \"WiVRn\", "
        "\"library_path\": \"/usr/lib/wivrn/libopenxr_wivrn.so\"}}");
    ActiveRuntime rt = active_runtime(h);
    check(rt.name == "WiVRn" && rt.library == "/usr/lib/wivrn/libopenxr_wivrn.so",
          "runtime: name and library");
    check(!rt.steamvr && !rt.monado, "runtime: WiVRn isn't SteamVR or Monado");
    const std::string steam = h + "/steamxr_linux64.json";
    put(steam, "{\"runtime\": {\"name\": \"SteamVR\", \"library_path\": "
               "\"../linux64/vrclient.so\"}}");
    setenv("XR_RUNTIME_JSON", steam.c_str(), 1);
    rt = active_runtime(h);
    check(rt.path == steam && rt.steamvr, "runtime: XR_RUNTIME_JSON comes first; SteamVR known");
    unsetenv("XR_RUNTIME_JSON");
    setenv("XDG_CONFIG_HOME", (h + "/elsewhere").c_str(), 1);
    setenv("XDG_CONFIG_DIRS", (h + "/.config").c_str(), 1);
    check(active_runtime(h).name == "WiVRn", "runtime: XDG_CONFIG_DIRS is searched");
    unsetenv("XDG_CONFIG_HOME");
    unsetenv("XDG_CONFIG_DIRS");
}

static void test_library_version() {
    const std::string d = g_tmp + "/lib";
    put(d + "/good.so", std::string("\0stuff\0X4VRMOD_VERSION=v0.9.9\0more", 33));
    put(d + "/none.so", "no marker here");
    put(d + "/cut.so", "X4VRMOD_VERSION=v0.9");
    check(library_version(d + "/good.so") == "v0.9.9", "library: the version from the file");
    check(library_version(d + "/none.so").empty(), "library: no marker");
    check(library_version(d + "/cut.so").empty(), "library: a cut-off marker");
    check(library_version(d + "/missing.so").empty(), "library: no file");
    check(strlen(own_version()) > 0, "library: this program knows its own");
}

static void test_layout() {
    const std::string zip = g_tmp + "/zipdata";
    put(zip + "/manifest", "x");
    setenv("X4VRMOD_DATA", zip.c_str(), 1);
    Layout l = detect_layout("/home/p");
    check(l.kind == LayoutKind::Zip, "layout: a data folder with a manifest is the zip");
    check(l.extension_dir == zip + "/extension/x4vrmod", "layout: the zip's extension");
    check(l.layer_manifest ==
              "/home/p/.local/share/vulkan/explicit_layer.d/VK_LAYER_X4VR_core.json",
          "layout: the zip's layer goes in the user's folder");
    setenv("X4VRMOD_DATA", (g_tmp + "/nothing").c_str(), 1);
    l = detect_layout("/home/p");
    check(l.kind == LayoutKind::Dev, "layout: without one, this test runs from the build tree");
    unsetenv("X4VRMOD_DATA");
}

static const Check *row(const std::vector<Check> &v, const char *id) {
    for (const Check &c : v)
        if (c.id == id)
            return &c;
    return nullptr;
}

// Frame generators and overlays that would load into X4: from the manifests, the
// environment and X4's launch options in Steam. Under a fake home whose XDG folders
// are the only ones looked in, besides /etc/vulkan, which holds none of these here.
// Whatever lsfg-vk variables this test was started with, gone.
static void unset_lsfg_variables() {
    std::vector<std::string> names;
    for (char **e = environ; e && *e; e++) {
        std::string n(*e);
        n = n.substr(0, n.find('='));
        std::string l = n;
        for (char &c : l)
            c = (char)std::tolower((unsigned char)c);
        if (l.find("lsfg") != std::string::npos)
            names.push_back(n);
    }
    for (const std::string &n : names)
        unsetenv(n.c_str());
}

// Any variable naming lsfg-vk, from the environment or X4's launch line, turned off or on
// (Patola, 2026-11-18).
static void test_lsfg_variables() {
    unset_lsfg_variables();
    check(lsfg_variables({}).empty(), "lsfg: none set, none found");
    setenv("DISABLE_LSFGVK", "1", 1);
    std::vector<LsfgVariable> v = lsfg_variables({});
    check(v.size() == 1 && v[0].name == "DISABLE_LSFGVK" && !v[0].launch_options,
          "lsfg: DISABLE_LSFGVK in the environment counts, though it turns lsfg-vk off");
    unsetenv("DISABLE_LSFGVK");
    v = lsfg_variables({"LSFG_PROCESS=x4 DISABLE_LSFG=1 lsfg_legacy=1 x4vrmod run %command%"});
    check(v.size() == 3 && v[0].name == "LSFG_PROCESS" && v[1].name == "DISABLE_LSFG" &&
              v[2].name == "lsfg_legacy" && v[0].launch_options,
          "lsfg: each one on X4's launch line, in any case, from the launch options");
    setenv("SELF_GRAPH", "1", 1);
    setenv("LSF_LIMIT", "1", 1);
    check(lsfg_variables({"lsfg-vk-wrapper %command%", "MANGOHUD=1 %command%"}).empty(),
          "lsfg: control: other names, and a command with lsfg in it, aren't variables naming it");
    unsetenv("SELF_GRAPH");
    unsetenv("LSF_LIMIT");
}

static void test_overlays() {
    const std::string h = g_tmp + "/overlays";
    const std::string data = h + "/.local/share/vulkan/implicit_layer.d";
    const std::string sys = h + "/usr/share/vulkan/implicit_layer.d";
    setenv("XDG_DATA_HOME", (h + "/.local/share").c_str(), 1);
    setenv("XDG_DATA_DIRS", (h + "/usr/share").c_str(), 1);
    setenv("XDG_CONFIG_HOME", (h + "/.config").c_str(), 1);
    setenv("XDG_CONFIG_DIRS", (h + "/etc/xdg").c_str(), 1);
    for (const char *v : {"MANGOHUD", "DISABLE_MANGOHUD", "ENABLE_VKBASALT", "VK_INSTANCE_LAYERS",
                          "VK_LOADER_LAYERS_ENABLE", "VK_ADD_IMPLICIT_LAYER_PATH"})
        unsetenv(v);
    unset_lsfg_variables(); // a machine that has lsfg-vk set up would change every row below
    auto tools = [](const std::vector<UnwantedLayer> &u) {
        std::string s;
        for (const UnwantedLayer &x : u)
            s += (s.empty() ? "" : ",") + x.tool;
        return s;
    };
    mkdirs(data);
    mkdirs(sys);
    check(unwanted_layers(h, {}).empty(), "overlays: none installed, nothing said");
    // MangoHud's own manifest: only with MANGOHUD=1.
    put(sys + "/MangoHud.x86_64.json",
        "{\n  \"file_format_version\" : \"1.0.0\",\n  \"layer\" : {\n"
        "    \"name\": \"VK_LAYER_MANGOHUD_overlay_x86_64\",\n    \"type\": \"GLOBAL\",\n"
        "    \"library_path\": \"/usr/lib/mangohud/libMangoHud.so\",\n"
        "    \"enable_environment\": {\n      \"MANGOHUD\": \"1\"\n    },\n"
        "    \"disable_environment\": {\n      \"DISABLE_MANGOHUD\": \"1\"\n    }\n  }\n}\n");
    check(unwanted_layers(h, {}).empty(), "overlays: MangoHud installed, not turned on: nothing said");
    setenv("MANGOHUD", "1", 1);
    auto u = unwanted_layers(h, {});
    check(tools(u) == "MangoHud" && u[0].why.find("environment") != std::string::npos &&
              u[0].where == "MANGOHUD=1",
          "overlays: MANGOHUD=1 in the environment: MangoHud, and why");
    setenv("DISABLE_MANGOHUD", "1", 1);
    check(unwanted_layers(h, {}).empty(), "overlays: ...and DISABLE_MANGOHUD=1 wins");
    unsetenv("DISABLE_MANGOHUD");
    unsetenv("MANGOHUD");
    u = unwanted_layers(h, {"mangohud x4vrmod run %command%"});
    check(tools(u) == "MangoHud" && u[0].why.find("launch options") != std::string::npos,
          "overlays: mangohud in X4's launch options: MangoHud, from there");
    check(unwanted_layers(h, {"DISABLE_MANGOHUD=1 x4vrmod run %command%"}).empty(),
          "overlays: DISABLE_MANGOHUD=1 in the launch options isn't turning it on");
    // lsfg-vk names no variable: it loads into everything.
    put(data + "/VkLayer_LS_frame_generation.json",
        "{\"file_format_version\":\"1.0.0\",\"layer\":{\"name\":\"VK_LAYER_LS_frame_generation\","
        "\"type\":\"GLOBAL\",\"library_path\":\"../../../lib/liblsfg-vk.so\","
        "\"api_version\":\"1.4.313\",\"implementation_version\":\"1\"}}");
    u = unwanted_layers(h, {});
    check(tools(u) == "lsfg-vk" && u[0].why.find("every Vulkan program") != std::string::npos &&
              u[0].where == data + "/VkLayer_LS_frame_generation.json",
          "overlays: lsfg-vk, which loads into every Vulkan program, and where its manifest is");
    setenv("VK_INSTANCE_LAYERS", "VK_LAYER_MESA_overlay", 1);
    check(tools(unwanted_layers(h, {"ENABLE_VKBASALT=1 %command%"})) ==
              "lsfg-vk,vkBasalt,Mesa's overlay",
          "overlays: several at once, each named once");
    unsetenv("VK_INSTANCE_LAYERS");
    // The row: amber, with the help's section, only when there is something.
    CheckOptions o;
    o.home = h;
    o.skip_vr = o.skip_gpu = true;
    const std::vector<Check> v = run_checks(o);
    // lsfg-vk installed for the whole system: a row of its own, asking to disable it for
    // the whole system (Patola, 2026-11-18), and never in the overlays row.
    const Check *l = row(v, "lsfg");
    check(l && l->status == Status::Warn && l->fix == "help-overlays" &&
              l->title == "lsfg-vk is installed for the whole system" &&
              l->detail.find("lsfg-vk: it loads into every Vulkan program.") == 0 &&
              l->detail.find("disable it for the whole system") != std::string::npos,
          "lsfg: installed for the whole system: its own amber row, why, asking to disable it");
    check(!row(v, "overlays"), "lsfg: ...and the overlays row doesn't say it again");
    setenv("MANGOHUD", "1", 1);
    {
        const std::vector<Check> vm = run_checks(o); // kept: row() points into it
        const Check *r = row(vm, "overlays");
        check(r && r->title.find("MangoHud") != std::string::npos &&
                  r->title.find("lsfg-vk") == std::string::npos,
              "overlays: another tool keeps the overlays row, without lsfg-vk in it");
    }
    unsetenv("MANGOHUD");
    // Its variables as well: one row, saying both.
    setenv("LSFG_PROCESS", "x4", 1);
    l = nullptr;
    {
        const std::vector<Check> v2 = run_checks(o);
        l = row(v2, "lsfg");
        check(l && l->detail.find("lsfg-vk: it loads into every Vulkan program; LSFG_PROCESS is "
                                  "set. It can keep the mod from working") == 0,
              "lsfg: installed and a variable set: one row, both said");
    }
    remove((data + "/VkLayer_LS_frame_generation.json").c_str());
    {
        const std::vector<Check> v2 = run_checks(o);
        l = row(v2, "lsfg");
        check(l && l->title == "lsfg-vk is set up on this computer" &&
                  l->detail.find("lsfg-vk: LSFG_PROCESS is set.") == 0,
              "lsfg: a variable alone: set up, not installed for the whole system");
    }
    // DISABLE_LSFGVK=1 in the environment has done what the row asks: silent (Patola,
    // 2026-11-18). Only 1, and only the environment: X4's launch options turn it off for
    // X4 alone.
    setenv("DISABLE_LSFGVK", "1", 1);
    check(!row(run_checks(o), "lsfg"), "lsfg: DISABLE_LSFGVK=1 in the environment: silent");
    setenv("DISABLE_LSFGVK", "0", 1);
    {
        const std::vector<Check> v2 = run_checks(o);
        check(row(v2, "lsfg") != nullptr, "lsfg: control: DISABLE_LSFGVK=0 isn't turning it off");
    }
    unsetenv("DISABLE_LSFGVK");
    {
        bool found = false;
        for (const LsfgVariable &x : lsfg_variables({"DISABLE_LSFGVK=1 %command%"}))
            found = found || (x.name == "DISABLE_LSFGVK" && x.launch_options);
        check(found, "lsfg: DISABLE_LSFGVK=1 in X4's launch options is still a variable naming it");
    }
    unsetenv("LSFG_PROCESS");
    check(!row(run_checks(o), "lsfg"), "lsfg: neither: no row");
    check(!row(run_checks(o), "overlays"), "overlays: with none, no row at all");
    // X4's launch options, from Steam's own file.
    put(h + "/.local/share/Steam/userdata/12345/config/localconfig.vdf",
        "\"UserLocalConfigStore\"\n{\n\t\"Software\"\n\t{\n\t\t\"Valve\"\n\t\t{\n"
        "\t\t\t\"Steam\"\n\t\t\t{\n\t\t\t\t\"apps\"\n\t\t\t\t{\n"
        "\t\t\t\t\t\"863550\"\n\t\t\t\t\t{\n\t\t\t\t\t\t\"LaunchOptions\"\t\t\"not X4's\"\n\t\t\t\t\t}\n"
        "\t\t\t\t\t\"392160\"\n\t\t\t\t\t{\n"
        "\t\t\t\t\t\t\"LaunchOptions\"\t\t\"mangohud x4vrmod run %command%\"\n"
        "\t\t\t\t\t}\n\t\t\t\t}\n\t\t\t}\n\t\t}\n\t}\n}\n");
    const std::vector<std::string> lo = x4_steam_launch_options(h);
    check(lo.size() == 1 && lo[0] == "mangohud x4vrmod run %command%",
          "overlays: X4's launch options read from Steam, and nobody else's");
    for (const char *v2 : {"XDG_DATA_HOME", "XDG_DATA_DIRS", "XDG_CONFIG_HOME", "XDG_CONFIG_DIRS"})
        unsetenv(v2);
}

static void test_checks() {
    const std::string d = g_tmp + "/chk";
    put(d + "/gog/X4", make_elf("libc.so.6"));
    put(d + "/gog/version.dat", "900\n");
    put(d + "/steam/X4", make_elf("libsteam_api.so"));
    put(d + "/proton/X4.exe", "MZ");
    CheckOptions o;
    o.home = g_tmp + "/nobody";
    o.skip_vr = true;

    o.game = d + "/gog";
    auto v = run_checks(o);
    check(row(v, "x4") && row(v, "x4")->status == Status::Ok, "checks: a Linux X4 is found");
    check(!row(v, "steam"), "checks: no Steam row without libsteam_api");
    const Check *p = row(v, "patches");
    check(p && p->status == Status::Warn, "checks: code that doesn't match is amber, not grey");
    check(p && p->detail.find("Head tracking in the cockpit") != std::string::npos,
          "checks: and names what turns off");
    check(!row(v, "vr"), "checks: --no-vr skips the VR row");

    o.game = d + "/steam";
    v = run_checks(o);
    check(row(v, "steam") != nullptr, "checks: libsteam_api brings the Steam row");

    o.game = d + "/proton";
    v = run_checks(o);
    check(row(v, "x4") && row(v, "x4")->status == Status::Block &&
              row(v, "x4")->detail == proton_explanation(),
          "checks: the Windows version blocks and explains");
    check(!row(v, "patches") && !row(v, "steam") && !row(v, "mod"),
          "checks: nothing is asked of a copy that can't run");

    // Steam's Flatpak's copy: not supported, and it says so with the help's section.
    {
        CheckOptions f;
        f.home = g_tmp + "/chk-flatpak";
        f.skip_vr = f.skip_gpu = true;
        const std::string fr = f.home + "/.var/app/com.valvesoftware.Steam/.local/share/Steam";
        put(fr + "/steamapps/appmanifest_392160.acf", manifest("X4 Foundations", "3"));
        put(fr + "/steamapps/common/X4 Foundations/X4", make_elf("libsteam_api.so"));
        v = run_checks(f);
        const Check *x = row(v, "x4");
        check(x && x->status == Status::Block && x->fix == "help-flatpak" &&
                  x->title.find("Flatpak") != std::string::npos,
              "checks: Steam's Flatpak's copy blocks, naming it, with the help's section");
        f.game = d + "/steam";
        v = run_checks(f);
        check(row(v, "x4") && row(v, "x4")->status == Status::Ok,
              "checks: a copy that isn't Flatpak's is unaffected, with Flatpak Steam there too");
    }

    o.game = d + "/nothing-here";
    v = run_checks(o);
    check(row(v, "x4") && row(v, "x4")->status == Status::Block && row(v, "x4")->fix == "browse",
          "checks: a bad path offers Browse");
    o.game.clear();
    v = run_checks(o);
    check(row(v, "x4") && row(v, "x4")->fix == "browse", "checks: nothing found offers Browse");

    std::vector<Check> w(2);
    check(worst(w) == Status::Ok, "worst: all ok is green");
    w[1].status = Status::Warn;
    check(worst(w) == Status::Warn, "worst: a warning is amber");
    w[0].status = Status::Block;
    check(worst(w) == Status::Block, "worst: a block is grey, over a warning");
}

// Each feature's check must see its own bytes bent. A group that kept passing
// would turn a broken patch into a green Play button.
// Decision 6: the rule only acts on crossing 3200, and never undoes a choice the
// player made.
static void test_eye_rule() {
    EyeSettings s;
    check(s.eye == 2816 && s.upscaler == "none" && !s.upscaler_auto, "the default: 2816, no upscaler");
    check(set_eye(s, 3200).empty() && s.upscaler == "none", "3200 is still native");
    std::string note = set_eye(s, 3201);
    check(!note.empty() && s.upscaler == kAutoUpscaler && s.upscaler_auto,
          "3201 selects FSR 1 Quality and says so");
    check(set_eye(s, 4224).empty() && s.upscaler == kAutoUpscaler && s.upscaler_auto,
          "between larger sizes nothing changes");
    set_eye(s, 3000);
    check(s.upscaler == "none" && !s.upscaler_auto, "back under 3200 an automatic choice returns to None");

    EyeSettings m;
    set_upscaler(m, "fsr3_balanced");
    set_eye(m, 4224);
    check(m.upscaler == "fsr3_balanced" && !m.upscaler_auto, "a chosen upscaler survives going large");
    set_eye(m, 2816);
    check(m.upscaler == "fsr3_balanced", "...and coming back");

    EyeSettings u;
    set_eye(u, 4224);
    set_upscaler(u, "none");
    check(u.upscaler == "none" && !u.upscaler_auto, "the player can unselect it");
    check(set_eye(u, 4000).empty() && u.upscaler == "none", "...and moving between larger sizes respects that");
    set_eye(u, 2816);
    check(u.upscaler == "none", "...and coming back");

    check(render_size(4224, "fsr_quality") == 2816, "FSR 1 Quality at 4224 renders 2816 (measured)");
    check(render_size(4224, "fsr3_balanced") == 2485, "FSR 3 Balanced at 4224 renders about 2484 (measured)");
    check(render_size(2816, "none") == 2816, "None renders the eye size");
    check(kAutoUpscaleAbove == 3200, "the threshold is Patola's 3200");
}

static void test_profile() {
    const std::string path = g_tmp + "/profile/x4vrmod/profile.toml";
    Profile p;
    check(load_profile(path).values.empty(), "no profile file reads as empty");
    check(profile_set(p, "eye", "3072").empty(), "eye 3072 is accepted");
    const std::string game = g_tmp + "/profile/where with spaces/X4";
    put(game, make_elf("libc.so.6"));
    check(profile_set(p, "game", game).empty(), "a path with spaces is accepted");
    check(profile_set(p, "game", g_tmp + "/nowhere/X4").rfind("error: ", 0) == 0,
          "a game that isn't there is refused");
    check(p.get("game") == game, "...and the one set stays");
    check(profile_set(p, "env.X4VR_FOO", "bar baz").empty(), "an extra variable is accepted");
    check(profile_set(p, "eye", "12").rfind("error: ", 0) == 0, "eye 12 is refused");
    check(profile_set(p, "eye", "4224x").rfind("error: ", 0) == 0, "eye 4224x is refused");
    check(profile_set(p, "eye", "3e3").rfind("error: ", 0) == 0, "eye 3e3 is refused");
    check(p.get("eye") == "3072", "a refusal changes nothing");
    check(profile_set(p, "upscaler", "dlss").rfind("error: ", 0) == 0, "an unknown upscaler is refused");
    check(profile_set(p, "nonsense", "1").rfind("error: ", 0) == 0, "an unknown setting is refused");
    check(profile_set(p, "lean", "0").rfind("error: ", 0) == 0, "lean is no longer a setting");
    check(profile_set(p, "env.NOT A NAME", "1").rfind("error: ", 0) == 0, "a bad variable name is refused");
    check(profile_set(p, "env.1A", "1").rfind("error: ", 0) == 0, "a name can't start with a digit");
    check(profile_set(p, "env.A=B", "1").rfind("error: ", 0) == 0, "a name can't hold an =");
    check(p.get("env.A=B").empty(), "a refused variable isn't kept");

    check(save_profile(path, p), "saving makes the folder");
    const Profile back = load_profile(path);
    check(back.get("eye") == "3072", "the eye reads back");
    check(back.get("game") == game, "a path with spaces reads back");
    check(back.get("env.X4VR_FOO") == "bar baz", "the variable reads back");

    bool h = false, foo = false, named = false;
    for (const auto &[k, v] : profile_env(back)) {
        h = h || (k == "X4VR_H" && v == "3072");
        foo = foo || (k == "X4VR_FOO" && v == "bar baz");
        named = named || k == "game" || k == "X4VR_GAME";
    }
    check(h && foo, "the profile becomes the launch script's variables");
    check(!named, "the game isn't a variable: run decides it");

    Profile q;
    profile_set(q, "eye", "4224");
    check(q.get("upscaler") == kAutoUpscaler, "through the profile, the rule applies");
    profile_set(q, "upscaler", "none");
    check(q.get("upscaler") == "none", "through the profile, it can be unselected");
    profile_set(q, "eye", "4000");
    check(q.get("upscaler") == "none", "through the profile, that choice stays");

    put(path, "# a comment\n\neye = 2816\nnot a setting\n");
    check(load_profile(path).get("eye") == "2816", "a stray line doesn't lose the rest");
}

// The row each answer gives. WiVRn's silence means no headset, anyone else's doesn't.
static void test_vr_row() {
    ActiveRuntime wivrn;
    wivrn.name = "WiVRn";
    XrProbe p;
    p.status = XrStatus::TimedOut;
    Check c = vr_row(wivrn, p);
    check(c.title == "Headset not connected" && c.status == Status::Block && c.fix == "retry",
          "WiVRn's silence reads as no headset");
    ActiveRuntime other;
    other.name = "Monado";
    c = vr_row(other, p);
    check(c.title == "VR runtime not answering", "another runtime's silence doesn't");
    p.status = XrStatus::NoHeadset;
    p.runtime = "Monado";
    c = vr_row(other, p);
    check(c.title == "Headset not connected", "the runtime saying so reads the same");
    p.status = XrStatus::Ready;
    p.system = "A Headset";
    p.eye_w = 2889;
    p.eye_h = 3026;
    c = vr_row(other, p);
    check(c.status == Status::Ok && c.detail.find("2889 x 3026") != std::string::npos,
          "ready names what the headset asks for");
    check(c.detail.find("A Headset") != std::string::npos, "...and the headset WiVRn names");
    // SteamVR through Steam Link (2026-11-08): its names, then waiting for the headset.
    ActiveRuntime steam;
    steam.name = "SteamVR";
    steam.steamvr = true;
    steam.fallback = true;
    p.runtime = "SteamVR/OpenXR in Meta compatibility mode";
    p.system = "SteamVR/OpenXR : oculus";
    p.eye_w = 2888;
    p.eye_h = 3088;
    c = vr_row(steam, p);
    check(c.detail == "SteamVR, headset connected. It recommends 2888 x 3088 per eye.",
          "SteamVR ready reads plainly");
    p.status = XrStatus::Failed;
    p.runtime.clear();
    p.system.clear();
    p.detail = "xrCreateInstance: XR_ERROR_RUNTIME_FAILURE";
    c = vr_row(steam, p);
    check(c.title == "Headset not connected" && c.fix == "retry" &&
              c.detail.find("SteamVR is running") != std::string::npos,
          "SteamVR waiting for its headset reads as no headset");
    c = vr_row(other, p);
    check(c.title == "VR runtime not answering", "...another runtime's failure doesn't");
    // Monado with no headset runs a simulated one (2026-11-18): not a headset to play in.
    ActiveRuntime monado;
    monado.name = "Monado";
    monado.monado = true;
    p.status = XrStatus::Ready;
    p.detail.clear();
    p.runtime = "Monado(XRT) by Collabora et al 'v25.1.0-1137-gcfe34f7b2'";
    p.system = "Monado: Simulated HMD";
    p.eye_w = 896;
    p.eye_h = 1007;
    c = vr_row(monado, p);
    check(c.status == Status::Block && c.title == "Headset not connected" &&
              c.detail.find("simulated") != std::string::npos,
          "Monado's simulated headset reads as no headset");
    p.system = "Monado: Valve Index";
    c = vr_row(monado, p);
    check(c.status == Status::Ok && c.detail.find("Monado, Monado: Valve Index") == 0,
          "...a real one Monado found is ready");
    p.system = "Simulated HMD";
    p.runtime = "WiVRn";
    c = vr_row(wivrn, p);
    check(c.status == Status::Ok, "...and another runtime's \"Simulated HMD\" isn't judged");
}

// X4 asks XDG_CONFIG_HOME, then HOME. The folder inside is the player's own.
static void test_profile_dirs() {
    const std::string home = g_tmp + "/pd/home", xdg = g_tmp + "/pd/xdg";
    put(home + "/.config/EgoSoft/X4/1234567/config.xml", "x");
    put(home + "/.config/EgoSoft/X4/gog-someone/config.xml", "x");
    put(home + "/.config/EgoSoft/X4/.hidden/config.xml", "x");
    put(xdg + "/EgoSoft/X4/7654321/config.xml", "x");
    auto has = [](const std::vector<std::string> &v, const std::string &s) {
        for (const std::string &e : v)
            if (e == s)
                return true;
        return false;
    };
    const char *saved = getenv("XDG_CONFIG_HOME");
    const std::string keep = saved ? saved : "";
    unsetenv("XDG_CONFIG_HOME");
    std::vector<std::string> d = x4_profile_dirs(home);
    check(has(d, home + "/.config/EgoSoft/X4/1234567"), "any number counts");
    check(has(d, home + "/.config/EgoSoft/X4/gog-someone"), "any name counts");
    check(has(d, home + "/.config/EgoSoft/X4"), "X4's own folder counts");
    check(!has(d, home + "/.config/EgoSoft/X4/.hidden"), "a hidden folder doesn't");
    setenv("XDG_CONFIG_HOME", xdg.c_str(), 1);
    d = x4_profile_dirs(home);
    check(has(d, xdg + "/EgoSoft/X4/7654321"), "XDG_CONFIG_HOME's folders count");
    check(has(d, home + "/.config/EgoSoft/X4/1234567"), "...and HOME's still do");
    setenv("XDG_CONFIG_HOME", (home + "/.config").c_str(), 1);
    size_t n = 0;
    for (const std::string &e : x4_profile_dirs(home))
        n += e == home + "/.config/EgoSoft/X4/1234567";
    check(n == 1, "the same folder by both routes is listed once");
    if (saved)
        setenv("XDG_CONFIG_HOME", keep.c_str(), 1);
    else
        unsetenv("XDG_CONFIG_HOME");
    check(x4_profile_dirs(g_tmp + "/pd/nobody").empty(), "no X4 folder, no list");
}

// The child's environment is built before fork now: both halves must still arrive.
static void test_child_env() {
    setenv("X4VR_TEST_KEEP", "kept", 1);
    setenv("X4VR_TEST_OVER", "old", 1);
    const ChildResult r = run_child({"sh", "-c", "echo $X4VR_TEST_KEEP $X4VR_TEST_OVER $X4VR_TEST_NEW"},
                                    5000, false, {"X4VR_TEST_OVER=new", "X4VR_TEST_NEW=added"});
    check(r.out == "kept new added\n", "a child gets the environment, replaced and added: " + r.out);
    const ChildResult e = run_child({"sh", "-c", "echo out; echo err >&2"}, 5000, false);
    check(e.out == "out\n", "stderr goes nowhere unless asked: " + e.out);
    const ChildResult m = run_child({"sh", "-c", "echo out; echo err >&2"}, 5000, true);
    check(m.out == "out\nerr\n", "...and comes along when asked: " + m.out);
    unsetenv("X4VR_TEST_KEEP");
    unsetenv("X4VR_TEST_OVER");
}

static void test_offered() {
    const auto note = [](int eye, bool steamvr) {
        GpuInfo g;
        g.discrete = true;
        g.heap_mb = 24560;
        EyeSettings s;
        s.eye = eye;
        return eye_note(s, steamvr, g, {});
    };
    check(note(4000, false).empty(), "4000 keeps the map in depth on a 24 GB card");
    check(note(4096, false).find("flat") != std::string::npos, "4096 says the map is flat");
    check(note(3200, true).empty(), "SteamVR at 3200 has no warning");
    check(note(3600, true).find("SteamVR") != std::string::npos, "SteamVR above 3200 has one");
    check(note(3600, false).empty(), "WiVRn at 3600 doesn't");
    bool have_default = false, sorted = true;
    int last = 0;
    for (int e : eye_sizes()) {
        have_default = have_default || e == EyeSettings{}.eye;
        sorted = sorted && e > last;
        last = e;
    }
    check(have_default && sorted, "the sizes offered include the default, in order");
    bool all_valid = !upscalers().empty();
    for (const Upscaler &u : upscalers())
        all_valid = all_valid && valid_upscaler(u.mode) && u.label && *u.label;
    check(all_valid && upscalers()[0].mode == std::string("none"), "None comes first, all labelled");
    check(valid_upscaler(kAutoUpscaler), "the rule's choice is on the list");
    check(!is_dlss(kAutoUpscaler), "the rule never chooses DLSS, which only RTX cards have");
    int dlss = 0;
    for (const Upscaler &u : upscalers())
        if (u.dlss) {
            dlss++;
            check(is_dlss(u.mode), std::string(u.mode) + " is DLSS");
        } else {
            check(!is_dlss(u.mode), std::string(u.mode) + " isn't DLSS");
        }
    check(dlss == 6, "DLSS's six modes are listed");
    check(render_size(3000, "dlss_quality") == 2000 && render_size(3000, "dlss_dlaa") == 3000,
          "DLSS Quality renders at 1/1.5, DLAA at full size");

    // GameMode's setting, and that it reaches the launch script.
    {
        Profile g;
        check(profile_set(g, "gamemode", "2").rfind("error: ", 0) == 0, "gamemode is 0 or 1");
        check(profile_set(g, "gamemode", "1").empty(), "gamemode 1 is accepted");
        bool passed = false;
        for (const auto &[k, v] : profile_env(g))
            passed = passed || (k == "X4VR_GAMEMODE" && v == "1");
        check(passed, "...and reaches the launch script");
    }

    // Who's offered DLSS: an NVIDIA card named RTX.
    auto gpu = [](uint32_t vendor, const char *name) {
        GpuInfo g;
        g.vendor = vendor;
        g.name = name;
        return g;
    };
    check(gpu(0x10de, "NVIDIA GeForce RTX 3070 Laptop GPU").rtx(), "an RTX 3070 is");
    check(gpu(0x10de, "NVIDIA GeForce RTX 5090").rtx(), "an RTX 5090 is");
    check(gpu(0x10de, "NVIDIA RTX A4000").rtx(), "a workstation RTX is");
    check(!gpu(0x10de, "NVIDIA GeForce GTX 1660 SUPER").rtx(), "a GTX isn't");
    check(!gpu(0x1002, "AMD Radeon RX 7900 XTX (RADV NAVI31)").rtx(), "an AMD card isn't");
    check(!gpu(0x1002, "RTX lookalike").rtx(), "...whatever it's called");
    VulkanProbe vp;
    vp.ok = true;
    GpuInfo a = gpu(0x8086, "Intel(R) UHD Graphics");
    a.api_major = 1, a.api_minor = 3, a.max_sets = 8, a.multiview = true;
    GpuInfo b = gpu(0x10de, "NVIDIA GeForce RTX 3070 Laptop GPU");
    b.api_major = 1, b.api_minor = 4, b.max_sets = 32, b.multiview = b.discrete = true;
    vp.gpus = {a, b};
    const VulkanProbe back = vulkan_probe_parse(vulkan_probe_format(vp));
    check(back.gpus.size() == 2 && back.gpus[1].vendor == 0x10de &&
              back.gpus[1].name == b.name && back.gpus[1].discrete,
          "the vendor and the name survive the child process's output");
    const GpuInfo *best = best_gpu(back);
    check(best && best->rtx(), "a laptop's discrete RTX is the one chosen over its Intel");
}

// The card's memory. Every number is a run's: the steady use before the start menu, as the
// layer's vram lines gave it (docs/known-good-runs.md, takes 457 and 458).
static void test_memory() {
    struct Run {
        const char *take;
        int eye;
        bool steamvr;
        int measured;
    };
    for (const Run &r : {Run{"458b", 2016, false, 1159}, {"457z", 2816, false, 2040},
                         {"457f", 3200, false, 2550}, {"457e", 3600, false, 3235},
                         {"457d", 4000, false, 3884}, {"457a", 2816, true, 2232},
                         {"457g", 3200, true, 2796}, {"457b", 3600, true, 3547},
                         {"457c", 4000, true, 4268}}) {
        const int est = images_mb(r.eye, r.eye, true, r.steamvr);
        check(std::abs(est - r.measured) <= 60, std::string("images, take ") + r.take + ": " +
                                                    std::to_string(est) + " for " +
                                                    std::to_string(r.measured));
    }
    check(std::abs(images_mb(3600, 2400, true, false) - 2907) <= 60,
          "images, take 460 (3600, FSR 1 Quality): " +
              std::to_string(images_mb(3600, 2400, true, false)) + " for 2907");

    // The map: 8 GB keeps its depth at 2816 (121.0 MiB in 128) and not at 3072 or 3200; it is
    // drawn at 4000 and not at 4224. 24 GB: depth at 4000, not at 4224.
    check(map_depth_up_to(8192) >= 2816 && map_depth_up_to(8192) < 3072, "map: 8 GB");
    check(map_drawn_up_to(8192) >= 4000 && map_drawn_up_to(8192) < 4224, "map: 8 GB, drawn");
    check(map_depth_up_to(24560) >= 4000 && map_depth_up_to(24560) < 4224, "map: 24 GB");
    check(map_drawn_up_to(24560) >= 4224, "map: 24 GB draws it at every size");
    check(map_depth_up_to(16368) >= 3200 && map_depth_up_to(16368) < 3600, "map: 16 GB");
    check(map_depth_up_to(32607) >= 4224, "map: 32 GB keeps its depth at every size listed");
    check(map_depth_up_to(12282) >= 2816 && map_depth_up_to(12282) < 3072 &&
              map_drawn_up_to(12282) < 4224, "map: 12 GB as 8 GB, both blocks are 128 MiB");
    check(map_depth_up_to(0) == 0, "map: a card not asked says nothing");

    // The estimate, with what the launcher's own probe found on that laptop: 6409 MB through
    // WiVRn, 5061 through SteamVR (Patola, 2026-11-25).
    const auto warn = [](int eye, bool steamvr, uint32_t budget, const char *up = "none",
                         const std::vector<SessionMemory> &past = {}) {
        GpuInfo g;
        g.vendor = 0x10de, g.discrete = true, g.heap_mb = 8192, g.budget_mb = budget;
        EyeSettings s;
        s.eye = eye;
        s.upscaler = up;
        return memory_note(s, steamvr, g, past);
    };
    constexpr uint32_t kWivrn = 6409, kSteamvr = 5061;
    check(warn(4000, true, kSteamvr).find("textures") != std::string::npos, "457c: textures missing");
    check(!warn(3600, true, kSteamvr).empty(), "457b: out of memory from the start menu on");
    for (int eye : {2016, 2816, 3200, 3600, 4000})
        check(warn(eye, false, kWivrn).empty(), "no false alarm at " + std::to_string(eye));
    for (int eye : {2816, 3200})
        check(warn(eye, true, kSteamvr).empty(),
              "no false alarm at " + std::to_string(eye) + " through SteamVR");
    check(warn(4000, true, kSteamvr).find("3200 or less") != std::string::npos,
          "...it names the largest that fits: " + warn(4000, true, kSteamvr));
    check(warn(4000, true, kSteamvr, "fsr_quality").find("3200 or less") != std::string::npos,
          "...with the upscaler it has, which saves about a tenth");
    check(warn(3600, true, 0).empty(), "nothing said without the driver's answer");
    check(warn(1600, true, 900).find("Close other programs") != std::string::npos,
          "with no size that fits, the card is full of something else");
    {
        GpuInfo g;
        g.heap_mb = 2048, g.budget_mb = 1500;
        EyeSettings s;
        check(memory_note(s, false, g, {}).empty(), "an integrated GPU shares the system's memory");
    }

    // What a session's log says. Written as the layer and the injector write it.
    const auto log = [](const char *h, const char *up, const char *rt,
                        std::vector<std::pair<int, std::pair<int, int>>> use, int armed) {
        std::string t = "[     0.500] inject  env: run = X4VR_TAKE=1 X4VR_H=" + std::string(h) +
                        " X4VR_W=8000 X4VR_UPSCALE=" + up + " X4VR_VR=1 ./launch/x4vr-launch.sh\n";
        for (const auto &[at, ub] : use) {
            char b[256];
            if (armed && at > armed) {
                snprintf(b, sizeof b, "[ %8d.000] inject  headlook write: ARMED at frame 1\n", armed);
                t += b;
                armed = 0;
            }
            snprintf(b, sizeof b,
                     "[ %8d.000] layer   vram (periodic): the card's 8192 MB — X4 uses %d, its "
                     "budget %d, so %d free for it; at most 1 used, at least 1 free\n"
                     "[ %8d.000] layer   vr summary (periodic): runtime=%s session=1\n",
                     at, ub.first, ub.second, ub.second - ub.first, at, rt);
            t += b;
        }
        return t;
    };
    SessionMemory m;
    // 457b's and 457g's shapes, shortened.
    check(session_memory(log("3600", "none", "SteamVR/OpenXR",
                             {{5, {3547, 4854}}, {10, {3547, 4854}}, {15, {4353, 4514}},
                              {20, {4438, 4514}}, {25, {4438, 4514}}, {30, {4438, 4514}},
                              {35, {4438, 4514}}, {40, {4438, 4514}}, {95, {4438, 4514}}}, 92),
                         &m) &&
              m.eye == 3600 && m.steamvr && m.card_mb == 8192 && m.ran_out(),
          "457b: X4 had nothing left in the start menu");
    const SessionMemory bad = m;
    check(session_memory(log("3200", "none", "SteamVR/OpenXR",
                             {{5, {2796, 4861}}, {10, {3601, 4597}}, {15, {3601, 4597}},
                              {20, {3729, 4597}}, {25, {3729, 4597}}, {30, {4420, 4597}},
                              {95, {4505, 4597}}, {99, {4505, 4595}}}, 89), &m) && !m.ran_out(),
          "457g: at its ceiling in the save, not before: no shortage");
    check(session_memory(log("3200", "fsr_quality", "WiVRn",
                             {{5, {2000, 6000}}, {10, {3000, 6000}}}, 0), &m) &&
              m.upscaler == "fsr_quality" && !m.steamvr && !m.ran_out(),
          "WiVRn, an upscaler, and no save loaded");
    check(!session_memory("[ 1.0] layer   nothing of the sort\n", &m), "a log without them says nothing");

    // What happened beats the estimate, both ways.
    check(warn(3600, true, 6100, "none", {bad}).find("earlier session at 3600") != std::string::npos,
          "a session that ran out is said, whatever the estimate");
    check(warn(4000, true, 6100, "none", {bad}).find("earlier session") != std::string::npos,
          "...at any size needing more");
    check(warn(3200, true, kSteamvr, "none", {bad}).empty(), "...and not at one needing less");
    check(warn(3600, false, kWivrn, "none", {bad}).empty(), "...nor with another runtime");
    SessionMemory good = bad;
    good.menu_free = 500;
    check(warn(3600, true, kSteamvr, "none", {good}).empty(),
          "a session that had room silences the estimate");
    check(!warn(4000, true, kSteamvr, "none", {good}).empty(), "...up to its own size");
    good.card_mb = 24560;
    check(!warn(3600, true, kSteamvr, "none", {good}).empty(), "...on the same card");
    check(warn(3600, true, kSteamvr, "none", {bad, good}).find("earlier") != std::string::npos,
          "the newest session decides");
}

static void test_menu_entry() {
    const std::string home = g_tmp + "/menu";
    mkdirs(home);
    check(!menu_entry_possible(home), "no menu entry outside the zip");
    check(!add_menu_entry(home).ok, "...and asking for one says so");
    put(menu_entry_path(home), "x");
    bool listed = false;
    for (const std::string &p : uninstall_plan(home, false).mod)
        listed = listed || p == menu_entry_path(home);
    check(listed, "uninstall takes the menu entry with it");

    // As the zip: the entry is for the copy that stays, so only once that's there.
    const std::string data = g_tmp + "/menu-zip/x4vrmod-data";
    put(data + "/manifest", "version=1\n");
    setenv("X4VRMOD_DATA", data.c_str(), 1);
    remove(menu_entry_path(home).c_str());
    check(!menu_entry_possible(home), "the zip, not installed yet: no entry");
    put(home + "/.local/share/x4vrmod/x4vrmod-launcher", "x");
    check(menu_entry_possible(home), "installed: it can have one");
    const ActionReport made = add_menu_entry(home);
    check(made.ok, "...and it's written");
    const std::string entry = read_text_file(menu_entry_path(home));
    check(entry.find("Exec=\"" + home + "/.local/share/x4vrmod/x4vrmod-launcher\"") !=
              std::string::npos, "...naming the installed copy, quoted");
    check(entry.find("Name=X4 VR Mod") != std::string::npos, "...and the mod's name");
    unsetenv("X4VRMOD_DATA");
}

// What must not leave the machine, and what must survive being scrubbed.
static void test_scrub() {
    ScrubNames n;
    n.home = "/home/pat";
    n.user = "pat";
    n.host = "mybox";
    n.profile_ids = {"1234567"};
    auto s = [&n](const std::string &t) { return scrub_text(t, n); };
    check(s("open /home/pat/.config/x") == "open ~/.config/x", "the home folder becomes ~");
    check(s("/home/pat") == "~", "...at the very end of a line too");
    check(s("/home/pat2/x") == "/home/pat2/x", "another user's folder isn't ours");
    check(s("user pat on mybox") == "user <user> on <host>", "user and computer names go");
    check(s("a pattern in myboxes") == "a pattern in myboxes", "words that merely hold them stay");
    check(s("/x/EgoSoft/X4/96679891/config.xml") == "/x/EgoSoft/X4/<profile>/config.xml",
          "a numbered profile folder goes, whichever account");
    check(s("/x/EgoSoft/X4/gog/config.xml") == "/x/EgoSoft/X4/gog/config.xml", "a named one stays");
    check(s("account 1234567 here") == "account <profile> here", "a known account number goes alone");
    check(s("id 76561198056945619 ok") == "id <steamid> ok", "a SteamID64 goes");
    check(s("id 7656119805694561900 ok") == "id 7656119805694561900 ok", "a longer number stays");
    check(s("frame 1234568 at 0x1234567a") == "frame 1234568 at 0x1234567a", "other numbers stay");
    ScrubNames shortName = n;
    shortName.user = "me";
    check(scrub_text("the frame", shortName) == "the frame", "a very short name isn't hunted");
}

static void test_log_excerpt() {
    const std::string p = g_tmp + "/excerpt.log";
    std::string big(1000, 'a');
    std::fill(big.begin() + 900, big.end(), 'z');
    put(p, big);
    check(log_excerpt(p, 2000, 0) == big, "a short log is kept whole");
    const std::string e = log_excerpt(p, 10, 20);
    check(e.rfind(std::string(10, 'a'), 0) == 0, "a long one keeps its start");
    check(e.size() >= 20 && e.compare(e.size() - 20, 20, std::string(20, 'z')) == 0, "...and its end");
    check(e.find("left out") != std::string::npos, "...and says so");
    check(log_excerpt(g_tmp + "/nothing.log", 10, 10).empty(), "no log, nothing");
}

static void test_report() {
    const std::string home = g_tmp + "/report";
    const char *saved = getenv("XDG_STATE_HOME");
    const std::string keep = saved ? saved : "";
    unsetenv("XDG_STATE_HOME");
    check(session_logs(home).empty(), "no sessions yet");
    const ScrubNames names = scrub_names(home);
    const std::string logs = home + "/.local/state/x4vrmod/logs";
    const std::string normal = logs + "/x4vrmod-20260101-100000.log";
    const std::string debug = logs + "/x4vrmod-20260102-100000-debug.log";
    const std::string secret = home + "/.config/EgoSoft/X4/96679891/config.xml";
    put(normal, "old\n");
    put(debug, "opened " + secret + " on " + names.host + " as " + names.user +
                   " id 76561198056945619\n");
    put(logs + "/launch-output.txt", "x4vr-launch: said " + home + "\n");
    put(logs + "/other.log", "not ours\n");
    {
        const std::string t1 = normal;
        struct stat st;
        check(stat(t1.c_str(), &st) == 0, "the logs are there");
        struct timespec ts[2] = {{1000000, 0}, {1000000, 0}};
        utimensat(AT_FDCWD, t1.c_str(), ts, 0);
    }
    const std::vector<SessionLog> ls = session_logs(home);
    check(ls.size() == 2 && ls[0].path == debug && ls[0].debug && !ls[1].debug,
          "sessions: newest first, debug ones marked, nothing else listed");

    // SteamVR's logs: its own from the last two days, scrubbed; not the settings
    // window's, not an old one, not anything else in the folder.
    const std::string vrlogs = home + "/.local/share/Steam/logs";
    put(vrlogs + "/vrserver.txt", "Loaded driver from " + home + "/.local/share/Steam for " +
                                      names.user + " 76561198056945619\n");
    put(vrlogs + "/vrclient_Main().txt", "client of X4\n");
    put(vrlogs + "/driver_vrlink.txt", "the headset's driver\n");
    put(vrlogs + "/vrwebhelper_main.txt", "the settings window\n");
    put(vrlogs + "/vrcompositor.previous.txt", "last week\n");
    put(vrlogs + "/content_log.txt", "not SteamVR's\n");
    {
        struct timespec old[2] = {{time(nullptr) - 10 * 24 * 3600, 0},
                                  {time(nullptr) - 10 * 24 * 3600, 0}};
        utimensat(AT_FDCWD, (vrlogs + "/vrcompositor.previous.txt").c_str(), old, 0);
    }
    put(home + "/.local/share/vulkan/implicit_layer.d/VkLayer_LSFGVK_frame_generation.json",
        "{\"layer\": {\"name\": \"VK_LAYER_LSFGVK_frame_generation\", \"library_path\": \"" + home +
            "/lib/liblsfg-vk-layer.so\", \"disable_environment\": {\"DISABLE_LSFGVK\": \"1\"}}}\n");
    const std::vector<std::string> vl = steamvr_logs(home);
    check(vl.size() == 3, "SteamVR's logs: the server's, a client's and a driver's, from these two "
                          "days, not the settings window's, an old one or another program's (" +
                              std::to_string(vl.size()) + ")");

    ReportOptions o;
    o.home = home;
    o.log = debug;
    o.note = "It broke at " + home + "\nSecond line";
    const ReportResult r = make_report(o);
    check(r.ok, "a report is made: " + r.error);
    auto file = [&r](const char *n) { return read_text_file(r.dir + "/" + n); };
    check(file("session.log").find("opened ~/.config/EgoSoft/X4/<profile>/config.xml") !=
              std::string::npos, "the log is there, scrubbed");
    check(file("steamvr/vrserver.txt").find("from ~/.local/share/Steam for <user> <steamid>") !=
              std::string::npos || names.user.size() < 3,
          "SteamVR's server log is in it, scrubbed");
    check(!file("steamvr/vrclient_Main().txt").empty() && !file("steamvr/driver_vrlink.txt").empty(),
          "...and the client's and the driver's");
    check(!is_file(r.dir + "/steamvr/vrwebhelper_main.txt") &&
              !is_file(r.dir + "/steamvr/vrcompositor.previous.txt") &&
              !is_file(r.dir + "/steamvr/content_log.txt"),
          "...and nothing else from Steam's logs");
    check(file("summary.txt").find("SteamVR's logs: 3 from the last two days, in steamvr/") !=
              std::string::npos, "the summary counts them");
    check(!file("kernel-gpu.txt").empty() &&
              file("summary.txt").find("Kernel log: ") != std::string::npos,
          "the kernel's GPU lines are in it, and the summary says what was found");
    {
        const std::string k = gpu_kernel_lines(
            "Nov 14 18:13:06 host kernel: NVRM: Xid (PCI:0000:01:00): 109, pid=129656, name=X4\n"
            "Nov 14 18:13:06 host kernel: usb 1-2: new device\n"
            "Nov 14 18:13:07 host kernel: amdgpu 0000:03:00.0: ring gfx_0.0.0 timeout\n");
        check(k.find("Xid") != std::string::npos && k.find("ring gfx") != std::string::npos &&
                  k.find("usb") == std::string::npos,
              "kernel lines: NVIDIA's Xid and AMD's ring timeout kept, the rest left out");
        std::string many;
        for (int i = 0; i < 400; i++)
            many += "NVRM: line " + std::to_string(i) + "\n";
        const std::string last = gpu_kernel_lines(many, 300);
        check(std::count(last.begin(), last.end(), '\n') == 300 &&
                  last.find("line 399") != std::string::npos && last.find("line 99\n") == std::string::npos,
              "...the last 300 of them");
    }
    check(file("vulkan-layers.txt").find("VkLayer_LSFGVK_frame_generation.json: "
                                         "VK_LAYER_LSFGVK_frame_generation, library "
                                         "~/lib/liblsfg-vk-layer.so, on with nothing (always), "
                                         "off with DISABLE_LSFGVK") != std::string::npos,
          "the implicit layers are listed, with what turns each on and off, scrubbed");
    for (const char *f : {"session.log", "summary.txt", "what-happened.txt", "launch-output.txt",
                          "steamvr/vrserver.txt", "vulkan-layers.txt", "kernel-gpu.txt"}) {
        const std::string t = file(f);
        check(!t.empty(), std::string(f) + " is in it");
        check(t.find(home) == std::string::npos && t.find("96679891") == std::string::npos &&
                  t.find("76561198056945619") == std::string::npos &&
                  (names.host.size() < 3 || t.find(names.host + " ") == std::string::npos),
              std::string(f) + " holds nothing private");
    }
    check(file("summary.txt").find(own_version()) != std::string::npos, "the summary has the version");
    check(file("summary.txt").find("debug session") != std::string::npos, "...and says it's a debug log");
    check(file("summary.txt").find("not during the session") != std::string::npos,
          "...and that its checklist is from now");
    check(is_file(r.archive) && r.archive_size > 0 && !r.too_big, "the archive is there, and fits");
    check(r.archive.size() > 7 && r.archive.compare(r.archive.size() - 7, 7, ".tar.gz") == 0,
          "...in a format GitHub takes");
    const ChildResult l = run_child({"tar", "tzf", r.archive}, 20000);
    check(l.out.find("session.log") != std::string::npos && l.out.find("summary.txt") != std::string::npos &&
              l.out.find("steamvr/vrserver.txt") != std::string::npos,
          "...holding the files, SteamVR's too");
    check(r.issue_url.find("template=bug_report.yml") != std::string::npos, "the issue uses the form");
    check(r.issue_url.find("title=It%20broke") != std::string::npos, "...titled from the note's first line");
    check(r.issue_url.find("Second") == r.issue_url.find("what=") + 5 + r.issue_url.substr(r.issue_url.find("what=") + 5).find("Second"),
          "...with the whole note in its field");
    check(r.issue_url.find("report/.local") == std::string::npos && r.issue_url.size() < 8000,
          "...with nothing private, and short enough for a URL");

    ReportOptions none;
    none.home = home;
    none.log = "";
    const ReportResult nr = make_report(none);
    check(nr.ok && !is_file(nr.dir + "/session.log"), "no log yet: a report can still be made");
    check(read_text_file(nr.dir + "/summary.txt").find("Log: none") != std::string::npos, "...and says so");

    // A flat session, which only notes that it started (2026-11-18: with no log of its
    // own, a report took the last VR session's log for it, with the flat game's launch
    // output beside it, and called it a debug session).
    const std::string flat = logs + "/x4vrmod-20260103-100000-flat.log";
    put(flat, "x4vrmod v0: a flatscreen session, X4 started by itself without the mod\n");
    {
        struct timespec later[2] = {{time(nullptr) + 60, 0}, {time(nullptr) + 60, 0}};
        utimensat(AT_FDCWD, flat.c_str(), later, 0);
    }
    put(logs + "/launch-output.txt", "Loading saved game 'save_001', first pass\n");
    const std::vector<SessionLog> fl = session_logs(home);
    check(!fl.empty() && fl[0].path == flat && fl[0].flat && !fl[0].debug,
          "sessions: a flat one listed, newest, marked flat");
    check(fl.size() > 1 && !fl[1].flat, "...and the others aren't");
    ReportOptions fo;
    fo.home = home;
    fo.log = flat;
    const ReportResult fr = make_report(fo);
    check(fr.ok && read_text_file(fr.dir + "/summary.txt").find("Log: flat session: X4 without the mod") !=
                       std::string::npos,
          "flat: the report says the session was flat");
    check(read_text_file(fr.dir + "/session.log").find("flatscreen session") != std::string::npos &&
              read_text_file(fr.dir + "/launch-output.txt").find("save_001") != std::string::npos,
          "flat: its own log, with the flat game's launch output");
    ReportOptions vo;
    vo.home = home;
    vo.log = debug;
    const ReportResult vr = make_report(vo);
    check(vr.ok && read_text_file(vr.dir + "/summary.txt").find("Log: debug session") != std::string::npos &&
              !is_file(vr.dir + "/launch-output.txt"),
          "flat: the VR session before it keeps its own name, without the flat game's output");
    // The control: without the flat session's log, that report takes the flat game's
    // output as its own -- what the RTX 5090 player's report did.
    remove(flat.c_str());
    const ReportResult cr = make_report(vo);
    check(cr.ok && read_text_file(cr.dir + "/launch-output.txt").find("save_001") != std::string::npos,
          "flat: control: with no flat log, the VR session's report takes the flat game's output");
    if (saved)
        setenv("XDG_STATE_HOME", keep.c_str(), 1);
}

// WiVRn is what we suggest: with it installed, nothing should point at SteamVR first.
static void test_suggests_wivrn() {
    if (steamvr_is_running()) {
        printf("skip   SteamVR is running here: the row can't be told apart\n");
        return;
    }
    const std::string home = g_tmp + "/suggest";
    const std::string bin = g_tmp + "/suggest-bin";
    put(home + "/.config/openxr/1/active_runtime.json",
        "{\"file_format_version\":\"1.0.0\",\"runtime\":{\"name\":\"SteamVR\","
        "\"VALVE_runtime_is_steamvr\":true,\"library_path\":\"x\"}}");
    put(bin + "/wivrn-dashboard", "#!/bin/sh\n");
    chmod((bin + "/wivrn-dashboard").c_str(), 0755);
    const std::string keepPath = getenv("PATH") ? getenv("PATH") : "";
    const char *xr = getenv("XR_RUNTIME_JSON");
    const std::string keepXr = xr ? xr : "";
    unsetenv("XR_RUNTIME_JSON");
    auto vr = [&home] {
        CheckOptions o;
        o.home = home;
        o.skip_gpu = true;
        for (const Check &c : run_checks(o))
            if (c.id == "vr")
                return c;
        return Check{};
    };
    setenv("PATH", (bin + ":" + keepPath).c_str(), 1);
    check(wivrn_program() == bin + "/wivrn-dashboard", "the dashboard is what starts WiVRn");
    Check c = vr();
    check(c.fix == "start-vr", "SteamVR active but stopped: the row offers to start a runtime");
    check(c.title == "No VR runtime running", "...the title doesn't send you to SteamVR");
    check(c.detail.empty(), "...and the row has nothing more to say");
    setenv("PATH", "/nonexistent", 1);
    check(wivrn_program().empty(), "no WiVRn installed");
    c = vr();
    check(c.fix == "start-vr" && c.detail.empty(), "...the same row: the window offers what's there");
    remove((home + "/.config/openxr/1/active_runtime.json").c_str());
    c = vr();
    check(c.fix == "start-vr" && c.detail.empty(), "no runtime at all: the same row");
    setenv("PATH", keepPath.c_str(), 1);
    if (xr)
        setenv("XR_RUNTIME_JSON", keepXr.c_str(), 1);
}

static void test_real_x4() {
    const char *e = getenv("X4VR_GAME");
    const auto all = discover_all(home_dir());
    const Install *in = preferred_install(all);
    const std::string exe = e && *e ? e : in ? in->exe : "";
    ElfFile elf;
    if (exe.empty() || !elf.open(exe)) {
        printf("skip  patch groups — no X4 here\n");
        return;
    }
    const auto plain = [&elf](uintptr_t va, void *o, size_t n) { return elf.read(va, o, n); };
    const auto base = check_patches(plain);
    bool good = !base.empty();
    for (const PatchResult &r : base)
        good = good && r.ok;
    if (!good) {
        printf("skip  patch groups — this X4 isn't the analysed build\n");
        return;
    }
    check(true, "patches: every group fits the real X4");

    using namespace x4vr;
    const std::map<std::string, uintptr_t> sites = {
        {"headlook", camwrite::kWriteSites[0].va},
        {"foot", foot::kNullExit.va},
        {"extview", extview::kDispatch.va},
        {"uimouse", uimouse::kEntry.va},
        {"steer", steer::kSites[0].va},
        {"aimpick", aimpick::kLive.va},
        {"menus", menus::kConversation.va},
        {"shadows", csmfit::kSites[0].site.va},
        {"loadart", loadart::kCall.va},
        {"dlss", ngx::kEvaluate.va},
    };
    check(sites.size() == base.size(), "patches: this test covers every group");
    for (const PatchResult &r : base) {
        const auto it = sites.find(r.id);
        if (it == sites.end()) {
            check(false, std::string("patches: no site known for ") + r.id);
            continue;
        }
        const uintptr_t at = it->second;
        const auto bent = [&elf, at](uintptr_t va, void *o, size_t n) {
            if (!elf.read(va, o, n))
                return false;
            if (at >= va && at < va + n)
                ((uint8_t *)o)[at - va] ^= 0xff;
            return true;
        };
        bool mine = false;
        for (const PatchResult &q : check_patches(bent))
            if (!strcmp(q.id, r.id))
                mine = !q.ok && q.bad != 0;
        check(mine, std::string("patches: one bent byte fails ") + r.id);
    }
    const auto none = [](uintptr_t, void *, size_t) { return false; };
    bool allbad = true;
    for (const PatchResult &r : check_patches(none))
        allbad = allbad && !r.ok;
    check(allbad, "patches: a file with none of the code fails every group");
}

// A runtime started with file capabilities isn't dumpable, so its /proc/<pid>/exe is
// closed even to its own user: Monado's monado-service (cap_sys_nice) read as not
// running, and the launcher said "No VR runtime running" beside it (2026-11-18). A copy
// of a program that closes its own files the same way, named monado-service, must be
// found -- and its link must really be closed, or this proves nothing.
static void test_closed_process() {
    if (monado_is_running()) {
        printf("SKIP   a monado-service is running here: can't tell ours from it\n");
        return;
    }
    char self[PATH_MAX];
    const ssize_t n = readlink("/proc/self/exe", self, sizeof self - 1);
    if (n <= 0)
        return;
    const std::string helper = dir_name(std::string(self, (size_t)n)) + "/x4vr_nondumpable";
    const std::string copy = g_tmp + "/closed/bin/monado-service";
    put(copy, read_text_file(helper, 1 << 24));
    chmod(copy.c_str(), 0755);
    const pid_t pid = fork();
    if (pid == 0) {
        execl(copy.c_str(), copy.c_str(), (char *)nullptr);
        _exit(127);
    }
    char link[PATH_MAX];
    const std::string exe = "/proc/" + std::to_string(pid) + "/exe";
    bool closed = false;
    for (int i = 0; i < 200 && !closed; i++) {
        usleep(10000);
        closed = readlink(exe.c_str(), link, sizeof link) < 0 && errno == EACCES;
    }
    check(closed, "closed process: its exe link really is closed to us");
    check(monado_is_running(), "closed process: a monado-service with its exe closed is found");
    kill(pid, SIGKILL);
    waitpid(pid, nullptr, 0);
    check(!monado_is_running(), "closed process: ...and once it's gone, it isn't");
}

// X4's field fitted to the headset (core/field.cpp): the fields as the layer logged them.
static std::string field_log(const char *system, const char *fov) {
    return std::string("[  217.3] layer   xr: runtime \"Whatever 'v1'\" 1.0.0, instance at api 1.0\n"
                       "[  217.3] layer   xr: system \"") +
           system + "\" \xe2\x80\x94 max swapchain 8192x8192, 16 layer(s), orientation=1 position=1\n" +
           "[  217.6] layer   vr fov: runtime reports " + fov +
           " deg \xe2\x80\x94 latched as the off-axis target for this run\n";
}
static void test_field() {
    struct Seen {
        const char *who, *system, *fov;
        double want; // X4VR_FOV; kDefaultFov = unchanged
    };
    const Seen seen[] = {
        {"Quest 3 through WiVRn (502 sessions)", "Meta Quest 3 on WiVRn",
         "eye0 l=-54.00 r=40.00 u=44.00 d=-55.00, eye1 l=-40.00 r=54.00 u=44.00 d=-55.00",
         kDefaultFov},
        {"Quest 3 through Steam Link (take 499)", "SteamVR/OpenXR : oculus",
         "eye0 l=-54.00 r=40.00 u=44.00 d=-55.00, eye1 l=-40.00 r=54.00 u=44.00 d=-55.00",
         kDefaultFov},
        {"Steam Frame through SteamVR (take 498)", "SteamVR/OpenXR : cv",
         "eye0 l=-59.08 r=50.48 u=49.84 d=-59.74, eye1 l=-50.38 r=59.08 u=49.95 d=-59.48",
         kDefaultFov},
        {"Steam Frame through WiVRn", "SteamVR/OpenXR : cv on WiVRn",
         "eye0 l=-58.98 r=50.46 u=49.10 d=-60.35, eye1 l=-50.49 r=58.98 u=49.73 d=-59.73",
         kDefaultFov},
        {"Reverb G2 through SteamVR (issue #3)",
         "SteamVR/OpenXR : Windows Mixed Reality (holographic)",
         "eye0 l=-52.67 r=41.47 u=46.32 d=-46.28, eye1 l=-41.47 r=52.67 u=46.32 d=-46.28", 1.4313},
        {"Reverb G2 through Monado (issue #4)", "Monado: HP Reverb Virtual Reality Headset G2",
         "eye0 l=-51.46 r=41.76 u=46.41 d=-46.35, eye1 l=-41.62 r=51.57 u=46.62 d=-46.04", 1.4015},
        {"Quest 2 through WiVRn (issue #4)", "Oculus Quest2 on WiVRn",
         "eye0 l=-43.00 r=45.00 u=48.00 d=-50.00, eye1 l=-45.00 r=43.00 u=48.00 d=-50.00", 1.3589},
    };
    std::vector<HeadsetField> mains, all;
    for (const Seen &x : seen) {
        HeadsetField h;
        const bool ok = session_field(field_log(x.system, x.fov), &h);
        check(ok && h.system == x.system, std::string("field: read from a log, ") + x.who);
        if (!ok)
            continue;
        const double f = fitted_fov(h);
        char got[64];
        snprintf(got, sizeof got, " (%.4f, %.1f deg)", f, fov_degrees(f));
        if (x.want == kDefaultFov)
            check(f == kDefaultFov, std::string("...X4's 110 exactly: ") + x.who + got);
        else
            check(std::fabs(f - x.want) < 5e-5, std::string("...narrowed: ") + x.who + got);
        // Its field inside X4's, both eyes, so SteamVR still gets its own declared (issue #3).
        const float half = (float)(fov_degrees(f) * 0.5 * 0.01745329251994330);
        bool covered = true;
        for (int e = 0; e < 2; e++) {
            float v[4];
            for (int i = 0; i < 4; i++)
                v[i] = h.deg[e][i] * 0.01745329251994330f;
            covered = covered && x4vr::field_rect(half, 2816, 2816, v).ok;
        }
        if (x.want != kDefaultFov)
            check(covered, std::string("...and its field still inside X4's: ") + x.who);
        (x.want == kDefaultFov ? mains : all).push_back(h);
    }
    check(!any_narrower(mains), "field: Patola's headsets and the Frame: nothing to ask the runtime");
    for (const HeadsetField &h : mains)
        all.push_back(h);
    check(any_narrower(all), "...one narrower among them: the runtime is asked which it is");
    FovChoice c = choose_fov(all, "Oculus Quest2 on WiVRn");
    check(c.system == "Oculus Quest2 on WiVRn" && std::fabs(c.fov - 1.3589) < 5e-5 &&
              std::fabs(c.widest - 50.0) < 1e-3,
          "field: the headset named gets its own");
    c = choose_fov(all, "Meta Quest 3 on WiVRn");
    check(c.system == "Meta Quest 3 on WiVRn" && c.fov == kDefaultFov,
          "...a Quest 3 after a Quest 2 is back at 110");
    c = choose_fov(all, "Valve Index");
    check(c.system.empty() && c.fov == kDefaultFov, "...one never seen: 110, until its first session");
    check(choose_fov(all, "").system.empty(), "...no name: 110");
    // The newest session of a headset wins.
    HeadsetField older, newer;
    session_field(field_log("X", "eye0 l=-45.00 r=40.00 u=40.00 d=-45.00, eye1 l=-40.00 r=45.00 u=40.00 d=-45.00"), &newer);
    session_field(field_log("X", "eye0 l=-50.00 r=40.00 u=40.00 d=-45.00, eye1 l=-40.00 r=50.00 u=40.00 d=-45.00"), &older);
    check(std::fabs(choose_fov({newer, older}, "X").widest - 45.0) < 1e-3, "...its newest session's");
    // Less than half a degree a side isn't worth a change; past it, it is.
    HeadsetField near, past;
    session_field(field_log("N", "eye0 l=-54.60 r=40.00 u=44.00 d=-54.60, eye1 l=-40.00 r=54.60 u=44.00 d=-54.60"), &near);
    session_field(field_log("P", "eye0 l=-54.30 r=40.00 u=44.00 d=-54.30, eye1 l=-40.00 r=54.30 u=44.00 d=-54.30"), &past);
    check(fitted_fov(near) == kDefaultFov && fitted_fov(past) < kDefaultFov,
          "field: 0.4 degree narrower keeps 110, 0.7 narrows");
    HeadsetField tiny;
    session_field(field_log("T", "eye0 l=-10.00 r=10.00 u=10.00 d=-10.00, eye1 l=-10.00 r=10.00 u=10.00 d=-10.00"), &tiny);
    check(fitted_fov(tiny) == kFitFloorFov, "...and never under 80 degrees, whatever a runtime says");
    {
        // Self-reprojection (issue #3): the G2's field through SteamVR, as ShotBotv13's sessions
        // gave it. With the usual 0.1 degree X4 narrows to it; where the mod turns each picture
        // itself the margin is 5 degrees, past X4's own 55, so X4 keeps its 110 -- it narrows
        // less, and never widens.
        HeadsetField g2s;
        g2s.system = "SteamVR/OpenXR : Windows Mixed Reality (holographic)";
        const float e0[4] = {-52.67f, 41.49f, 46.32f, -46.28f}, e1[4] = {-41.49f, 52.67f, 46.32f, -46.28f};
        for (int k = 0; k < 4; k++)
            g2s.deg[0][k] = e0[k], g2s.deg[1][k] = e1[k];
        check(fitted_fov(g2s) < kDefaultFov && fitted_fov(g2s, kReprojectMarginDeg) == kDefaultFov,
              "fit: the G2 through SteamVR narrows X4 at 0.1 deg, keeps X4's 110 at the "
              "reprojection margin");
        check(choose_fov({g2s}, g2s.system, kReprojectMarginDeg).fov == kDefaultFov &&
                  choose_fov({g2s}, g2s.system).fov == fitted_fov(g2s),
              "fit: choose_fov passes the margin on, and without it is what it was");
    }
    HeadsetField h;
    check(!session_field("[ 1.0] layer   nothing of the sort\n", &h), "field: a log without it says nothing");
    check(!session_field(field_log("S", "eye0 l=-40.00 r=40.00 u=40.00 d=-40.00").substr(0, 120), &h),
          "...nor one with the name and no field");
    check(!session_field(field_log("S", "eye0 l=40.00 r=-40.00 u=40.00 d=-40.00, eye1 l=-40.00 r=40.00 u=40.00 d=-40.00"), &h),
          "...nor a field inside out");
    check(!session_field(field_log("S", "eye0 l=-95.00 r=40.00 u=40.00 d=-40.00, eye1 l=-40.00 r=40.00 u=40.00 d=-40.00"), &h),
          "...nor one past 89 degrees");
    // The first of each line: the session's start, not a later headset.
    check(session_field(field_log("First", "eye0 l=-45.00 r=40.00 u=40.00 d=-45.00, eye1 l=-40.00 r=45.00 u=40.00 d=-45.00") +
                            field_log("Second", "eye0 l=-55.00 r=40.00 u=40.00 d=-55.00, eye1 l=-40.00 r=55.00 u=40.00 d=-55.00"),
                        &h) &&
              h.system == "First" && std::fabs(widest_deg(h) - 45.0) < 1e-3,
          "...and the first of each, the session's start");
}

// The launcher window under the player's locale (2026-12-13): Qt puts the C library in it, and
// there strtod, atof, sscanf("%f") and printf("%f") take a comma in German, French, Russian,
// Brazilian Portuguese and Polish. The profile, the logs and the X4VR_* variables write numbers
// with a dot whatever the locale, so the launcher reads and writes them that way. Skipped, and
// said, where no such locale is installed.
static void test_comma_locale() {
    const char *tried[] = {"de_DE.UTF-8", "fr_FR.UTF-8", "ru_RU.UTF-8", "pt_BR.UTF-8",
                           "pl_PL.UTF-8", "de_DE.utf8",  "fr_FR.utf8",  "ru_RU.utf8",
                           "pt_BR.utf8",  "pl_PL.utf8"};
    const char *got = nullptr;
    for (const char *l : tried)
        if (setlocale(LC_NUMERIC, l) && localeconv()->decimal_point[0] == ',') {
            got = l;
            break;
        }
    if (!got) {
        setlocale(LC_NUMERIC, "C");
        printf("skip   numbers under a decimal-comma locale: none is installed (locale -a)\n");
        return;
    }
    const std::string in = std::string(" (") + got + ")";
    // The control: this locale does stop strtod at the dot, so what follows can fail.
    check(strtod("1.8", nullptr) != 1.8, "the C library here stops at the dot" + in);

    Profile p;
    check(profile_set(p, "fov", "1.8000").empty() && p.get("fov") == "1.8000",
          "a field of view set by hand is taken" + in);
    check(profile_set(p, "ipd", "0.0635").empty() && p.get("ipd") == "0.0635",
          "an eye distance set by hand is taken" + in);
    check(!profile_set(p, "fov", "1,8").empty() && p.get("fov") == "1.8000",
          "...and the profile's numbers stay the dot's: 1,8 is refused" + in);
    check(!profile_set(p, "eye", "3e3").empty(), "eye 3e3 is still refused" + in);

    // ShotBotv13's G2, as the layer wrote it (report 20261209-220703).
    HeadsetField h;
    check(session_field(field_log("SteamVR/OpenXR : Windows Mixed Reality (holographic)",
                                  "eye0 l=-52.67 r=41.47 u=46.32 d=-46.28, eye1 l=-41.47 "
                                  "r=52.67 u=46.32 d=-46.28"),
                        &h) &&
              h.deg[0][0] == -52.67f && h.deg[0][1] == 41.47f && h.deg[1][3] == -46.28f,
          "a headset's field is read from its log" + in);

    // A sample 0.2 s before head-look arms is the start menu's: read to the second, both
    // would be 100 and it would be lost.
    const std::string mem =
        "[     0.500] inject  env: run = X4VR_TAKE=1 X4VR_H=3200 X4VR_W=6400 "
        "X4VR_UPSCALE=none X4VR_VR=1 ./launch/x4vr-launch.sh\n"
        "[   100.400] layer   vram (periodic): the card's 8192 MB \xe2\x80\x94 X4 uses 4000, its "
        "budget 6000, so 2000 free for it; at most 1 used, at least 1 free\n"
        "[   100.600] inject  headlook write: ARMED at frame 1\n";
    SessionMemory m;
    check(session_memory(mem, &m) && m.menu_free == 2000,
          "a log's times keep their fractions" + in);

    // X4VR_NUMBER_HELPERS_BEGIN (the helpers this fix added; cut for the old code's control)
    double d = 0.0;
    size_t used = 0;
    check(parse_number("  7905.680]", &d, &used) && d == 7905.68 && used == 10,
          "parse_number reads a dot, after spaces, and says where it stopped" + in);
    check(parse_number("+1.5", &d) && d == 1.5 && !parse_number("", &d) && !parse_number("x", &d),
          "...a '+' too, and nothing from nothing" + in);
    check(format_fixed(1.4313, 4) == "1.4313" && format_fixed(52.666, 2) == "52.67" &&
              format_fixed(110.0, 1) == "110.0",
          "format_fixed writes a dot, as X4VR_FOV must have it" + in);
    // X4VR_NUMBER_HELPERS_END
    setlocale(LC_NUMERIC, "C");
}

int main() {
    char tmpl[] = "/tmp/x4vrmod-test-XXXXXX";
    if (!mkdtemp(tmpl)) {
        printf("FAIL  no temp directory\n");
        return 1;
    }
    g_tmp = tmpl;
    test_vdf();
    test_classify();
    test_discover();
    test_version();
    test_elf();
    test_child();
    test_probes_format();
    test_asked_lists();
    test_runtime_file();
    test_library_version();
    test_layout();
    test_checks();
    test_overlays();
    test_eye_rule();
    test_profile();
    test_vr_row();
    test_lsfg_variables();
    test_closed_process();
    test_profile_dirs();
    test_child_env();
    test_offered();
    test_memory();
    test_field();
    test_comma_locale();
    test_menu_entry();
    test_scrub();
    test_log_excerpt();
    test_report();
    test_suggests_wivrn();
    test_real_x4();
    run_child({"rm", "-rf", g_tmp}, 10000);
    if (g_fail) {
        printf("%d check(s) failed\n", g_fail);
        return 1;
    }
    printf("all checks passed\n");
    return 0;
}
