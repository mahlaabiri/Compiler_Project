#include <iostream>
#include <filesystem>
#include <vector>
#include <string>
#include <cstdlib>

using namespace std;
namespace fs = std::filesystem;

int main(int argc, char* argv[]) {

    // مسیر اصلی پروژه
    fs::path root =
        fs::absolute(fs::path(__FILE__).parent_path().parent_path());

    // مسیر پوشه ذخیره فایل‌های اجرایی تست
    fs::path build = root / "tests" / ".unit_build";

    // اگر پوشه وجود نداشته باشد، آن را ایجاد می‌کنیم
    fs::create_directories(build);

    // نام کامپایلر
    string compiler = "g++";

    if (argc > 1) {
        compiler = argv[1];
    }

    // فایل‌های مورد نیاز هر تست
    struct Test {
        string name;
        vector<string> sources;
    };

    vector<Test> cases = {

        {
            "test_lexer",
            {
                "tests/test_lexer.cpp",
                "lexer/lexer.cpp",
                "lexer/tokens.cpp",
                "errors/compile_error.cpp",
                "errors/error_reporter.cpp"
            }
        },

        {
            "test_parser",
            {
                "tests/test_parser.cpp",
                "parser/parser.cpp",
                "lexer/tokens.cpp",
                "errors/compile_error.cpp",
                "errors/error_reporter.cpp"
            }
        },

        {
            "test_semantic",
            {
                "tests/test_semantic.cpp",
                "semantic/type_checker.cpp",
                "semantic/symbol_table.cpp",
                "errors/compile_error.cpp",
                "errors/error_reporter.cpp"
            }
        }
    };

    // اجرای تست‌ها
    for (const auto& test : cases) {

        // مسیر فایل اجرایی
        fs::path exe = build / test.name;

#ifdef _WIN32
        exe += ".exe";
#endif

        // ساخت دستور کامپایل
        string command = "\"" + compiler + "\"";

        command += " -std=c++17";

        command += " -I \"" + root.string() + "\"";

        // اضافه کردن فایل‌های cpp
        for (const string& source : test.sources) {

            fs::path sourcePath = root / source;

            command += " \"" + sourcePath.string() + "\"";
        }

        // تعیین نام فایل خروجی
        command += " -o \"" + exe.string() + "\"";

        cout << "\nBuilding " << test.name << "...\n";

        // کامپایل تست
        int compileResult = system(command.c_str());

        if (compileResult != 0) {

            cout << "FAIL " << test.name
                 << " (compilation failed)\n";

            return 1;
        }

        // اجرای تست کامپایل‌شده
        string runCommand = "\"" + exe.string() + "\"";

        int runResult = system(runCommand.c_str());

        if (runResult != 0) {

            cout << "FAIL " << test.name
                 << " (test execution failed)\n";

            return 1;
        }

        cout << "PASS " << test.name << "\n";
    }

    cout << "\nAll unit tests passed!\n";

    return 0;
}