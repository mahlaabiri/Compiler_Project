
#include <iostream>
#include <filesystem>
#include <vector>
#include <string>
#include <process.h>

using namespace std;
namespace fs = std::filesystem;

int main(int argc, char* argv[]) {

    // مسیر پوشه اصلی پروژه
    fs::path root = fs::current_path();

    // مسیر فایل اجرایی کامپایلر
    fs::path exe;

    if (argc > 1) {
        exe = fs::absolute(argv[1]);
    }
    else {
        exe = root / "minic.exe";
    }

    // بررسی وجود فایل اجرایی
    if (!fs::exists(exe)) {
        cerr << "Error: minic.exe not found!\n";
        return 1;
    }

    struct Test {
        string name;
        int expected;
    };

    vector<Test> cases = {
        {"valid_basic.mc", 0},
        {"valid_recursion_array.mc", 0},
        {"valid_loops.mc", 0},
        {"lexical_error.mc", 1},
        {"syntax_error.mc", 1},
        {"semantic_error.mc", 1}
    };

    bool failed = false;

    for (const auto& test : cases) {

        // مسیر فایل ورودی
        fs::path source = root / "tests" / test.name;

        if (!fs::exists(source)) {
            cout << "FAIL " << test.name
                 << " (file not found)\n";

            failed = true;
            continue;
        }

        // تبدیل مسیرها به رشته
        string exePath = exe.string();
        string sourcePath = fs::absolute(source).string();

        // آرگومان‌های اجرای برنامه
        const char* args[] = {
            exePath.c_str(),
            sourcePath.c_str(),
            nullptr
        };

        // اجرای مستقیم برنامه و دریافت کد خروج
        int result = _spawnv(
            _P_WAIT,
            exePath.c_str(),
            args
        );

        bool ok = (result == test.expected);

        if (ok) {
            cout << "PASS " << test.name << "\n";
        }
        else {
            cout << "FAIL " << test.name
                 << " (exit=" << result
                 << ", expected=" << test.expected << ")\n";

            failed = true;
        }
    }

    if (failed) {
        cout << "\nSome tests failed.\n";
        return 1;
    }

    cout << "\nAll integration tests passed!\n";
    return 0;
}