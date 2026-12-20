// Standalone race and memory checks, independent of Python's allocator and GIL.
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using Bytes = std::vector<uint8_t>;
int Kraken_Decompress(const uint8_t *, size_t, uint8_t *, size_t);

static Bytes read_file(const std::string &path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) std::abort();
    return Bytes(std::istreambuf_iterator<char>(stream), {});
}

int main(int argc, char **argv) {
    std::vector<std::pair<Bytes, Bytes>> cases = {
        {{0x8c, 6, 7, 0xff, 0xff, 'A'}, Bytes(262144, 'A')},
        {{0xcc, 6, 'a', 'b', 'c'}, {'a', 'b', 'c'}},
    };
    for (int i = 1; i < argc; ++i) {
        std::string stem(argv[i]);
        cases.emplace_back(read_file(stem + ".ooz"), read_file(stem + ".bin"));
    }
    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i) {
        threads.emplace_back([&cases, i] {
            for (size_t j = 0; j < 256; ++j) {
                const auto &test = cases[(i + j) % cases.size()];
                const Bytes &input = test.first, &expected = test.second;
                Bytes output(expected.size() + 64);
                int size = Kraken_Decompress(input.data(), input.size(), output.data(), expected.size());
                if (size < 0 || size_t(size) != expected.size()) std::abort();
                output.resize(expected.size());
                if (output != expected) std::abort();
            }
        });
    }
    for (auto &worker : threads) worker.join();
}
