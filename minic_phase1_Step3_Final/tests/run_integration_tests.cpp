// End-to-end tests: every tests/*.mc is compiled with minic and
//  (1) the exit code must be 0 for valid_*.mc and non-zero for the others,
//  (2) the compiler output (stdout+stderr) must equal tests/<name>.expected.
// Usage (from the project root):  run_integration_tests <path-to-minic> [--update]
//   --update rewrites every .expected file from the current output (review with git diff!).
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#ifndef _WIN32
#include <sys/wait.h>
#endif

namespace fs = std::filesystem;

static std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss; ss << in.rdbuf();
    std::string s = ss.str(), out;
    for (char c : s) if (c != '\r') out += c;          // normalise CRLF
    while (!out.empty() && (out.back() == '\n' || out.back() == ' ')) out.pop_back();
    return out;
}

static int run(const fs::path& compiler, const fs::path& src, const fs::path& outFile) {
    std::string cmd = "\"" + fs::absolute(compiler).string() + "\" \"" + fs::absolute(src).string() +
                      "\" > \"" + fs::absolute(outFile).string() + "\" 2>&1";
#ifdef _WIN32
    cmd = "\"" + cmd + "\"";                            // cmd.exe quoting rule
    return std::system(cmd.c_str());
#else
    int st = std::system(cmd.c_str());
    if (st == -1) return -1;
    return WIFEXITED(st) ? WEXITSTATUS(st) : 128;
#endif
}

int main(int argc, char* argv[]) {
    const fs::path root = fs::current_path();
    fs::path compiler = argc > 1 ? fs::path(argv[1]) : root / "minic.exe";
    const bool update = argc > 2 && std::string(argv[2]) == "--update";
    const fs::path tests = root / "tests";
    if (!fs::exists(compiler)) { std::cerr << "Compiler not found: " << compiler << "\nRun from the project root.\n"; return 2; }
    if (!fs::exists(tests))    { std::cerr << "tests/ folder not found. Run from the project root.\n"; return 2; }

    std::vector<fs::path> files;
    for (auto& e : fs::directory_iterator(tests)) if (e.path().extension() == ".mc") files.push_back(e.path());
    std::sort(files.begin(), files.end());

    const fs::path tmp = tests / ".actual_output.txt";
    int pass = 0, fail = 0;
    for (const auto& src : files) {
        const std::string name = src.filename().string();
        const bool shouldPass = name.rfind("valid_", 0) == 0;
        const int code = run(compiler, src, tmp);
        const std::string actual = readFile(tmp);
        const fs::path exp = fs::path(src).replace_extension(".expected");
        if (update) { std::ofstream(exp, std::ios::binary) << actual << "\n"; }
        const bool codeOk = shouldPass ? code == 0 : code == 1;
        const bool haveExp = fs::exists(exp);
        const bool outOk = haveExp && readFile(exp) == actual;
        if (codeOk && outOk) { ++pass; std::cout << "PASS " << name << "\n"; }
        else {
            ++fail; std::cout << "FAIL " << name;
            if (!codeOk) std::cout << "  (exit=" << code << ", expected " << (shouldPass ? "0" : "1") << ")";
            if (!haveExp) std::cout << "  (missing .expected file)";
            else if (!outOk) std::cout << "  (output differs from .expected)\n--- actual ---\n" << actual << "\n--------------";
            std::cout << "\n";
        }
    }
    std::error_code ec; fs::remove(tmp, ec);
    std::cout << "\n" << pass << " passed, " << fail << " failed, " << files.size() << " total\n";
    return fail ? 1 : 0;
}
