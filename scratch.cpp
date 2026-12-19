#include <cstdio>
#include <vector>

// One function serves both calls.
// Returns 0 for success. The machine has 3 GPUs, numbered 10, 20, 30.
int getGpus(int *count, int* begin) {
    // 2: how does it know whether the caller is asking "how many?" or "fill it"?
    // 3: handle each case
    if (begin == nullptr)
    {
        *count = 3;
        return 0;
    } else
    {
        *count = std::min(*count, 3);
        for (int i = 0; i < *count; i++)
            begin[i] = (i + 1) * 10;
        if (*count < 3)
            return 1;
    }
    return 0;
}

int main() {
    int count;
    // 4: ask how many
    getGpus(&count, nullptr);
    // 5: make room
    std::vector<int> gpus(count);
    // 6: ask again to fill
    getGpus(&count, gpus.data());

    for (int g : gpus) {                  // visits each element of gpus
        std::printf("GPU %d\n", g);
    }
}
