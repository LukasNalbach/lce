# Longest Common Extension (LCE)

This repository contains data structures for longest common extension (LCE) queries on a text. An LCE query returns the
length of the longest common prefix of two suffixes of the text. The data structures are based on string synchronizing
sets [1].

There are two data structures for LCE queries:

- `lce::ds::lce_sss` uses the ranks of the substrings that start at the synchronizing positions.
- `lce::ds::lce_sss_noss` uses fingerprints of these substrings. Therefore, it does not have to sort them.

They consist of these data structures, which can also be used separately:

- string synchronizing sets ([include/sss/](include/sss/))
- a predecessor and successor data structure ([include/pred/](include/pred/))
- range minimum queries ([include/rmq/](include/rmq/))
- rolling hashes ([include/rolling_hash/](include/rolling_hash/))

`lce_sss` takes a text as an array or as one of the text classes of
[compact-texts](https://github.com/LukasNalbach/compact-texts) (`direct_text`, `packed_text`, `split_text`).

## Contents

- [Build](#build)
- [C++ usage](#c-usage)
- [Tests](#tests)
- [References](#references)
- [License](#license)

## Build

Requirements: a C++20 compiler on a 64-bit x86 or ARM CPU, CMake 3.21 or later and OpenMP. The build was tested on
Ubuntu 24.04 with GCC 12. The library and the tests also build on Windows with Clang or MinGW-w64 and on macOS with
Apple Clang.

```shell
git clone https://github.com/LukasNalbach/lce.git
cd lce
mkdir build
cd build
cmake ..
make
```

The tests are written to `build/tests/`. `cmake` downloads these submodules:

- [compact-texts](https://github.com/LukasNalbach/compact-texts) contains the text classes.
- [string-utils](https://github.com/LukasNalbach/string-utils) contains the build settings, helpers and further
  third-party libraries.
- [modular_arithmetic](https://github.com/hurchalla/modular_arithmetic) is used for the rolling hashes.

| Option | Default | Description |
| --- | --- | --- |
| `LCE_BUILD_TESTS` | `ON` if lce is the top-level project | build the tests |
| `LCE_ENABLE_LTO` | `OFF` | link-time optimization of the executables |

The [README of string-utils](https://github.com/LukasNalbach/string-utils#options-and-environment-variables) describes
further options and environment variables, e.g. `LCE_MARCH_NATIVE` and `LCE_USE_MALLOC_COUNT`.

### macOS

Apple Clang does not include an OpenMP runtime. Install LLVM's `libomp` and the build tools with
[Homebrew](https://brew.sh):

```shell
brew install cmake ninja libomp
```

The compiler is part of Xcode and of the Command Line Tools, which `xcode-select --install` installs. Version 26 or
later is required.

Then build as described above. CMake finds `libomp` if it was installed with Homebrew or MacPorts. For any other
installation, pass its directory with `-DOpenMP_ROOT=<prefix>`. The README of
[string-utils](https://github.com/LukasNalbach/string-utils#macos) describes the differences from Linux. The build was
tested on Apple silicon with Apple Clang 21 (macOS 26).

## C++ usage

Add lce to a CMake project and link the target `lce`:

```cmake
add_subdirectory(lce/ EXCLUDE_FROM_ALL)
target_link_libraries(<target> PRIVATE lce)
```

If the project uses string-utils or compact-texts itself, it has to add them before lce. Then lce uses these copies.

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

The other tests in `build/tests/` check the predecessor data structure, the range minimum queries, the rolling hashes,
the string synchronizing sets and the text classes. All tests use random inputs. These environment variables control
them:

- `LCE_TEST_SECONDS`: the maximum time per function in seconds (default: 10)
- `LCE_TEST_ITERATIONS`: the maximum number of inputs per function (default: 1000)
- `LCE_TEST_SEED`: the seed of the inputs. A failed test prints its seed; run the test with this seed to repeat its
  inputs.

## References

[1] Dominik Kempa and Tomasz Kociumaka. String synchronizing sets: sublinear-time BWT construction and optimal LCE data
structure. In Proceedings of the 51st Annual ACM SIGACT Symposium on Theory of Computing (STOC) 2019, pages 756-767.
([arxiv.org](https://arxiv.org/abs/1904.04228))

## License

This project is licensed under the MIT License, see [LICENSE](LICENSE) and [AUTHORS](AUTHORS). The
submodules in [external/](external/) have their own licenses.
