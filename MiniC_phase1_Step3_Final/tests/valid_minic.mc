final int LIMIT = 10;
int data[3] = {1, 2, 3};
bool ready = true;
int fact(int n) {
    if (n <= 1) return 1;
    else return n * fact(n - 1);
}
int main() {
    int i = 0;
    int total = 0;
    for (i = 0; i < 3; i++) {
        total = total + data[i];
    }
    if (ready and total > 0) print fact(5);
    return 0;
}
