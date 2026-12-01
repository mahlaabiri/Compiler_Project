#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <process.h>
#else
#include <sys/wait.h>
#endif

namespace fs = std::filesystem;

struct TestCase {
    std::string file;
    int expectedExit;
};

static int runCompiler(const fs::path& compiler, const fs::path& source) {
#ifdef _WIN32
    const std::string exe = fs::absolute(compiler).string();
    const std::string input = fs::absolute(source).string();
    const char* args[] = {exe.c_str(), input.c_str(), nullptr};
    return _spawnv(_P_WAIT, exe.c_str(), args);
#else
    const std::string command =
        "\"" + fs::absolute(compiler).string() + "\" \"" +
        fs::absolute(source).string() + "\"";
    const int status = std::system(command.c_str());
    if (status == -1) return -1;
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    return 128;
#endif
}

int main(int argc, char* argv[]) {
    const fs::path root = fs::current_path();
    const fs::path compiler = argc > 1 ? fs::path(argv[1]) : root / "minic.exe";
    const fs::path tests = root / "tests";

    if (!fs::exists(compiler)) {
        std::cerr << "Compiler executable not found: " << compiler << '\n';
        return 2;
    }

    const std::vector<TestCase> cases = {
        {"valid_basic.mc", 0},
        {"valid_minic.mc", 0},
        {"valid_recursion_array.mc", 0},
        {"valid_loops.mc", 0},
        {"valid_forward_call.mc", 0},
        {"valid_nested_shadowing.mc", 0},
        {"lexical_error.mc", 1},
        {"syntax_error.mc", 1},
        {"semantic_error.mc", 1},
        {"semantic_function_as_variable.mc", 1},
        {"semantic_array_index_type.mc", 1}
    };

    bool failed = false;
    for (const TestCase& test : cases) {
        const fs::path source = tests / test.file;
        if (!fs::exists(source)) {
            std::cout << "FAIL " << test.file << " (test file missing)\n";
            failed = true;
            continue;
        }

        const int actual = runCompiler(compiler, source);
        if (actual == test.expectedExit) {
            std::cout << "PASS " << test.file << '\n';
        } else {
            std::cout << "FAIL " << test.file << " (exit=" << actual
                      << ", expected=" << test.expectedExit << ")\n";
            failed = true;
        }
    }

    if (failed) {
        std::cout << "\nSome integration tests failed.\n";
        return 1;
    }

    std::cout << "\nAll integration tests passed!\n";
    return 0;
}
