# STRATOS — Header-Only C++20 RAII Bindings (`bindings/cpp/stratos.hpp`)

Zero-dependency, single-header C++20 RAII wrapper over the STRATOS pure-Blood C11 ABI v1.2 (`stratos.h` / `stratos_blood.h`), covering **all 20 zero-`unsafe` exports** with `std::span`, `std::vector`, `std::filesystem::path`, strong enum types, exception safety, and `blood_last_trap_code()` diagnostics.

## Quick Example

```cpp
#include "stratos.hpp"
#include <iostream>
#include <string>

int main() {
    std::string msg = "Hello STRATOS from C++20! ";
    for (int i = 0; i < 10; ++i) msg += msg;

    std::span<const std::uint8_t> src(
        reinterpret_cast<const std::uint8_t*>(msg.data()), msg.size());

    // One-shot compression with O(1) STSK seek index
    auto wire = stratos::compress(src);
    auto info = stratos::inspect_frame(wire);
    auto slice = stratos::seek_read(wire, 128, 64);
    auto restored = stratos::decompress(wire);

    // 64-byte stack-owned RAII incremental streaming
    stratos::StreamEncoder enc(stratos::Profile::Fast);
    auto hdr = enc.init();
    auto blk = enc.write_block(src);
    auto tail = enc.finish();

    std::cout << "Compressed " << src.size() << " -> " << wire.size()
              << " bytes (content_size=" << info.content_size << ")\n";
}
```

## Compile & Run

```sh
# Linux
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -I. -Ibindings/cpp \
    bindings/cpp/tests/test_cpp20.cpp ./libstratos.so -Wl,-rpath,'$ORIGIN' -o test_cpp20
./test_cpp20

# macOS
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -I. -Ibindings/cpp \
    bindings/cpp/tests/test_cpp20.cpp ./libstratos.dylib -Wl,-rpath,@loader_path -o test_cpp20
./test_cpp20

# Windows (add -D_ALLOW_COMPILER_AND_STL_VERSION_MISMATCH if pairing Clang < 22 with VS 18 STL headers)
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -Iinclude -Ibindings/cpp \
    bindings/cpp/tests/test_cpp20.cpp build/stratos_blood.lib -o test_cpp20.exe
./test_cpp20.exe
```

## With CMake (`find_package(Stratos)`)

```cmake
find_package(Stratos REQUIRED)
target_link_libraries(my_app PRIVATE Stratos::stratos)
# Place bindings/cpp/stratos.hpp alongside stratos.h (pre-bundled in every GitHub Release archive!)
```
