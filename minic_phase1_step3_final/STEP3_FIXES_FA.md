# گزارش گام ۳ — MiniC Front End

## اصلاحات
1. `int x = x;` و `int a[2] = {a[0],0};` → خطای معنایی.
2. `int a[-1];` → Parser علامت منفی را مصرف می‌کند و Type Checker خطای بازه می‌دهد.
3. `a[1.5]` → اکنون **خطای معنایی** (توکن `FLOAT_LIT` + `Type::FLOAT_`)، مطابق مثال صفحه‌ی ۷ مشخصات.
4. **(اصلاح‌شده برای تطابق با PDF)** بدنه‌ی if/while/for یک `Statement` است؛ `if (c) int a = 2;` مجاز است و برای جلوگیری از نشت نام، هر بدنه‌ی غیر-Block حوزه‌ی جداگانه دارد.
4ب. **(اصلاح‌شده برای تطابق با PDF)** `Init` حلقه‌ی for آرایه را هم می‌پذیرد: `for (int a[3]; ...)`.
5. All-Path Return و `int main()`.
6. ران‌ر تست یکپارچه حالا علاوه بر کد خروج، **متن خروجی** را با `tests/<name>.expected` مقایسه می‌کند.
7. ران‌ر تست واحد از پوشه‌ی جاری (ریشه‌ی پروژه) کار می‌کند، نه از `__FILE__`.
8. تست قدیمی `semantic_embedded_declaration.mc` حذف و با `valid_embedded_declaration.mc`، `valid_for_array_init.mc` و `semantic_embedded_scope_leak.mc` جایگزین شد.
9. مستندات: ارجاع‌های اشتباه به `.py` اصلاح شد (`ll1_check.cpp`، فایل‌های `.bat`)؛ `grammar.md`، `first_follow.md` و `DECISIONS.md` با گرامر جدید هماهنگ شد.

## اجرای تست‌ها (از ریشه‌ی پروژه)
Windows: `tests\run_integration_tests.bat` و `tests\run_unit_tests.bat`
Linux/Mac: دستورهای README.
