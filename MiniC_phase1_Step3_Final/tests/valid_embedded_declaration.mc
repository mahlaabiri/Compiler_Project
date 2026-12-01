int main() {
    int x = 1;
    if (x > 0) int a = 2;
    else int a = 3;
    while (false) bool b = true;
    for (int i = 0; i < 2; i++) final int k = 5;
    if (x > 0) int x = 9;      // shadowing in its own scope
    print x;
    return 0;
}
