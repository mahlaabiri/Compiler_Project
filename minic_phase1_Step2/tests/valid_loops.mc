int main() {
    int i = 0;
    int count = 0;
    while (i < 10) {
        i++;
        if (i == 5) continue;
        if (i == 8) break;
        count = count + 1;
    }
    print count;
    return 0;
}
