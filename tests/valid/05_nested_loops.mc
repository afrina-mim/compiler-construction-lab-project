int i;
int j;
int total = 0;
i = 0;
while (i < 3) {
    j = 0;
    while (j < 3) {
        if (i != j) {
            total = total + 1;
        }
        j = j + 1;
    }
    i = i + 1;
}
print total;
