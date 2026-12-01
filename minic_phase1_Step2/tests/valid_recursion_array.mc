int values[4] = {2, 4, 6, 8};
int sum(int n) {
    if (n <= 0) return 0;
    else return values[n - 1] + sum(n - 1);
}
int main() {
    print sum(4);
    return 0;
}
