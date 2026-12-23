// SPDX-License-Identifier: AGPL-3.0-or-later
// A generated part of a documentation file: what stands between "<!-- generated:NAME -->" and "<!-- /generated:NAME -->"
// must be what the code says now. With WRITE_DOCS set in the environment, the test writes it instead of comparing.
#pragma once
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

inline bool documented(const std::string& path, const std::string& name, const std::string& now)
{
    std::stringstream read;
    { std::ifstream f(path, std::ios::binary); read << f.rdbuf(); }
    std::string text = read.str();
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end()); // a Windows checkout
    const std::string open = "<!-- generated:" + name + " -->\n", close = "<!-- /generated:" + name + " -->";
    const auto a = text.find(open), b = text.find(close);
    if (a == std::string::npos || b == std::string::npos || b < a) { std::fprintf(stderr, "FAIL: %s has no part %s\n", path.c_str(), name.c_str()); return false; }
    const auto from = a + open.size();
    if (std::getenv("WRITE_DOCS"))
    {
        text.replace(from, b - from, now);
        std::ofstream(path, std::ios::binary) << text;
        return true;
    }
    if (text.compare(from, b - from, now) == 0) return true;
    std::fprintf(stderr, "FAIL: %s, part %s, differs from the code; run the docs test with WRITE_DOCS=1 and commit the file\n", path.c_str(), name.c_str());
    return false;
}
