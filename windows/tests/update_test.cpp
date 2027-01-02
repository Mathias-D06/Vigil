// g++ -std=c++17 -Iinc -Isrc tests/update_test.cpp -o out/update_test && out/update_test   (run from windows/, after build.sh has copied nlohmann)
#include "update.hpp"
#include <cstdio>
static int bad = 0; static void ok(const char* n, bool x) { printf("%s %s\n", x ? "ok  " : "FAIL", n); bad += !x; }
int main() {
    using namespace update; using nlohmann::json;
    ok("a higher number is newer, in any place", newer("1.4.1", "1.4.0") && newer("v1.5.0", "1.4.9") && newer("2.0.0", "1.99.99") && newer("1.10.0", "1.9.0"));
    ok("the same or a lower one is not", !newer("1.4.0", "1.4.0") && !newer("1.3.9", "1.4.0") && !newer("v1.4.0", "1.4.0"));
    ok("anything else is not a version", !newer("", "1.4.0") && !newer("1.5", "1.4.0") && !newer("1.5.0-beta", "1.4.0") && !newer("latest", "1.4.0") && !newer("1.5.0.1", "1.4.0") && !newer("999999999999.0.0", "1.4.0") && !newer("-1.5.0", "1.4.0"));
    const std::string home = HOME, sha(64, 'a'); Release r;
    const json good = {{"tag_name", "v1.5.0"}, {"draft", false}, {"prerelease", false}, {"html_url", home + "tag/v1.5.0"}, {"assets", json::array({
        json{{"name", "Vigil.apk"}, {"digest", "sha256:" + std::string(64, 'b')}, {"browser_download_url", home + "download/v1.5.0/Vigil.apk"}},
        json{{"name", "Vigil.exe"}, {"digest", "sha256:" + sha}, {"browser_download_url", home + "download/v1.5.0/Vigil.exe"}}})}};
    ok("a release is read", read(good.dump(), home, r) && r.version == "1.5.0" && r.sha == sha && r.url == home + "download/v1.5.0/Vigil.exe" && r.page == home + "tag/v1.5.0");
    auto no = [&](const char* n, auto change) { json j = good; change(j); Release q; ok(n, !read(j.dump(), home, q) && q.version.empty()); };
    no("not without a checksum", [](json& j) { j["assets"][1].erase("digest"); });
    no("not with a checksum of null", [](json& j) { j["assets"][1]["digest"] = nullptr; });
    no("not with a checksum of another kind", [](json& j) { j["assets"][1]["digest"] = "sha512:" + std::string(64, 'a'); });
    no("not with half a checksum", [](json& j) { j["assets"][1]["digest"] = "sha256:abc"; });
    no("not without Vigil.exe", [](json& j) { j["assets"].erase(1); });
    no("not from another page", [](json& j) { j["assets"][1]["browser_download_url"] = "https://example.com/Vigil.exe"; });
    no("not from a page that only looks like it", [](json& j) { j["assets"][1]["browser_download_url"] = "https://github.com.example.com/Mathias-D06/Vigil/releases/download/v1.5.0/Vigil.exe"; });
    no("no notes on another page", [](json& j) { j["html_url"] = "file:///C:/Windows/notepad.exe"; });
    no("not a draft", [](json& j) { j["draft"] = true; });
    no("not a test release", [](json& j) { j["prerelease"] = true; });
    no("not with assets of the wrong kind", [](json& j) { j["assets"] = 5; });
    no("not with assets of odd things", [](json& j) { j["assets"] = json::array({1, nullptr, "x"}); });
    Release q; ok("nonsense is no release", !read("", home, q) && !read("<html>", home, q) && !read("[]", home, q) && !read(R"({"message":"API rate limit exceeded"})", home, q));
    printf("%d failed\n", bad); return bad != 0;
}
