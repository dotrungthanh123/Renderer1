#include <cstdio>

int fakeCreate(int *handle) {
    *handle = 42;
    return 0;
}

void fakeDestroy(int handle) {
    std::printf("destroying %d", handle);
}

int main() {
    int handle = 0;
    int res = fakeCreate(&handle);
    if (res == 1) {
        std::puts("create failed");
        return 1;
    }
    std::printf("handle = %d\n", handle);
    fakeDestroy(handle);
}
