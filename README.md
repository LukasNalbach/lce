# Longest Common Extension (LCE)

This repository contains longest common extension (LCE) data structures based on string synchronizing sets [1],
together with tests.

- `lce::ds::lce_sss` answers LCE queries with the ranks of the substrings that start at the synchronizing positions,
  `lce::ds::lce_sss_noss` with fingerprints of these substrings, which do not have to be sorted.
- The data structures they consist of: string synchronizing sets ([include/sss/](include/sss/)), a predecessor and
  successor data structure ([include/pred/](include/pred/)), range minimum queries ([include/rmq/](include/rmq/)) and
  rolling hashes ([include/rolling_hash/](include/rolling_hash/)).

`lce_sss` takes a text as an array or as one of the text classes of
[compact-texts](https://github.com/LukasNalbach/compact-texts) (`direct_text`, `packed_text`, `split_text`).

## Contents

- [Build](#build)
- [C++ usage](#c-usage)
- [Tests](#tests)
- [References](#references)
- [License](#license)

## Build

Requirements: a C++20 compiler on a 64-bit x86 or ARM CPU, CMake 3.21 or later and OpenMP. Tested on Ubuntu 24.04 with GCC 12.
The library and the tests also build on Windows with Clang or MinGW-w64 and on macOS with Apple Clang.

```shell
git clone https://github.com/LukasNalbach/lce.git
cd lce
mkdir build
cd build
cmake ..
make
```

The tests are written to `build/tests/`. `cmake` downloads the submodules
[compact-texts](https://github.com/LukasNalbach/compact-texts) (the text classes),
[string-utils](https://github.com/LukasNalbach/string-utils) (build settings, memory helpers, ips4o, libsais and
googletest) and [modular_arithmetic](https://github.com/hurchalla/modular_arithmetic).

| Option | Description |
| --- | --- |
| `LCE_BUILD_TESTS` | build the tests (`ON` if lce is the top-level project) |
| `LCE_ENABLE_LTO` | link-time optimization of the executables (`OFF`) |

The other options (`LCE_MARCH_NATIVE`, `LCE_USE_MALLOC_COUNT`, ...) and the environment variables are described in
string-utils (with the prefix `LCE`).

### macOS

Apple Clang has no OpenMP runtime; install LLVM's `libomp` and the build tools with [Homebrew](https://brew.sh) (the
compiler comes with Xcode or the Command Line Tools, version 26 or later, `xcode-select --install`):

```shell
brew install cmake ninja libomp
```

Then build as above. CMake finds `libomp` in Homebrew or MacPorts, or in the prefix given with
`-DOpenMP_ROOT=<prefix>`; see [string-utils](https://github.com/LukasNalbach/string-utils#macos) for the details and the
differences from Linux. Tested on Apple silicon with Apple Clang 21 (macOS 26).

## C++ usage

Add lce to a CMake project and link the target `lce`:

```cmake
add_subdirectory(lce/ EXCLUDE_FROM_ALL)
target_link_libraries(<target> PRIVATE lce)
```

If the project uses string-utils or compact-texts itself, it adds them first; lce then uses these copies.

```c++
#include <iostream>
#include <string>
#include <ds/lce_sss.hpp>

int main() {
    // create a string
    std::string text = "This is a test string";

    // build the LCE data structure (set tau = 512)
    lce::ds::lce_sss<char> ds(text, 512);

    // perform some LCE queries
    std::cout << ds.lce(3, 6) << std::endl;
    std::cout << ds.lce(5, 11) << std::endl;
    std::cout << ds.lce(11, 17) << std::endl;
}
```

## Tests

```shell
build/tests/test-lce
```

The other tests in `build/tests/` check the predecessor data structure, the range minimum queries, the rolling
hashes, the string synchronizing sets and the text classes. They check random inputs: at most `LCE_TEST_SECONDS`
seconds (default 10) or `LCE_TEST_ITERATIONS` inputs (default 1000) per function. A failed test prints its seed;
`LCE_TEST_SEED=<seed>` repeats its inputs.

## References

[1] Dominik Kempa and Tomasz Kociumaka. String synchronizing sets: sublinear-time BWT construction and optimal LCE data
structure. In Proceedings of the 51st Annual ACM SIGACT Symposium on Theory of Computing (STOC) 2019, pages 756-767.
([arxiv.org](https://arxiv.org/abs/1904.04228))

## License

This project is licensed under the MIT License, see [LICENSE](LICENSE) and [AUTHORS](AUTHORS). The
submodules in [external/](external/) have their own licenses.
