
# export PATH := ${HOME}/Project/skarupke:$(PATH)

# CXXFLAGS += -I$(HOME)/Project

# gedit test.log &
# make run_parser_tests > test.log

# -fsanitize=address
# -Wno-maybe-uninitialized

# TODO: Script for running tests and valgrind using -O0, -O1, -O2, -O3 individually
# Default behavior: Major compilers typically perform dynamic linking to the standard runtime library by default
# though you can force static linking using specific compiler flags (like -static-libstdc++).
# -static-libstdc++ -static-libgcc -static
# For more, see https://gcc.gnu.org/onlinedocs/gcc-7.3.0/gcc/Link-Options.html

# With valgrind -s ./out when using -static, we are getting various "Conditional jump or move depends on uninitialised value(s)" errors (from std::cout and libc startup, etc.) but these are considered false positives as long as our program doesn't cause memory leaks, and mostly importanly, - does not crash, resulting in UB (Undefined Behaviour) and similar.
# We also get these false positives with ska::detailv3::sherwood_v3_table and ::rehash(unsigned long), however, this is not an indication of a real bug in your program or of undefined behavior that will bite you in practice; the library is written this way deliberately for speed and is widely used.

# Runtime Diagnostics: -fsanitize=address,undefined
# -Wall -Wextra

# valgrind --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all ./out.out

# g++ -g -O0 -fno-omit-frame-pointer
# Adding -g generates symbol tables and metadata (typically in DWARF format on Linux) that allow debuggers like GDB or LLDB to map those machine instructions back to your original C or C++ source code.
# valgrind -q --leak-check=full --errors-for-leak-kinds=definite,indirect --error-exitcode=99 ./out.out

# -fsplit-stack # Very poor practice and not supported by valgrind and ASan (sanitizer)

# ulimit -s unlimited    # Remove stack size limit for the current shell
# ulimit -s 65536        # Or set to a specific size in KB (e.g., 64 MB)


# CXX      := g++
# INCLUDES := -I ~/Project -I./
# WARN     := -Wunreachable-code -Wold-style-cast -Wall
# STD      := --std=c++11

STATIC_COMPILE := -static-libstdc++ -static-libgcc -static

OP_LEVEL = -O1
SAN := -fsanitize=address,undefined,float-divide-by-zero,float-cast-overflow \
       -fno-sanitize-recover=all \
       -fno-omit-frame-pointer -fno-optimize-sibling-calls \
       -g $(OP_LEVEL) -D_GLIBCXX_ASSERTIONS

run_lexer_tests:
	g++ tests/lexer/main.cpp -o out.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast -Wall -Werror --std=c++11 -O1 && ./out.out

run_parser_tests:
	g++ tests/parser/main.cpp -o out.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast -Wall -Werror --std=c++11 -O0 && ./out.out
debug_parser_tests:
	g++ tests/parser/main.cpp -o out.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast -fsanitize=address,undefined -Wall -Werror --std=c++11 -O0 && ./out.out


run_api_tests:
	g++ tests/api/main.cpp -o out.out -I ~/Project -I./ -Wno-maybe-uninitialized -Wunreachable-code -Wold-style-cast -Wall --std=c++11 -O0 && ./out.out

debug_run_api_tests:
	g++ tests/api/main.cpp -o out.out -I ~/Project -I./ -Wno-maybe-uninitialized -fsanitize=address,undefined -Wunreachable-code -Wold-style-cast -Wall --std=c++11 -O0 && ./out.out


run_runtime_tests:
	g++ tests/astruntime/main.cpp -o out.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast -Wall -Werror --std=c++11 -O1 && ./out.out

run_bytecode_generator_tests:
	g++ tests/bytecodegenerator/main.cpp -o out.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast -Wall --std=c++11 -O0 && ./out.out

run_bytecode_vm_tests:
	g++ tests/bytecodevm/main.cpp -o out.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast -Wall -Wextra --std=c++11 -O0 && ./out.out

valgrind_debug_bytecode_vm_tests:
	g++ tests/bytecodevm/main.cpp -o out.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast -Wall -Wextra --std=c++11 -O0 && valgrind -s ./out.out

debug_bytecode_vm_tests:
	g++ tests/bytecodevm/main.cpp -o out.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast $(SAN) -Wall -Wextra --std=c++11 && ./out.out

depth_run_parser_tests:
	g++ tests/parser/main.cpp -o out.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast -Wall -Werror --std=c++11 -O3 && ./out.out

depth_run_api_tests:
	g++ tests/api/main.cpp -o out.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast -Wall -Werror --std=c++11 -O3 && ./out.out

depth_run_runtime_tests:
	g++ tests/astruntime/main.cpp -o out.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast -Wall -Werror --std=c++11 -O3 && ./out.out

depth_run_lexer_tests:
	g++ tests/lexer/main.cpp -o out.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast -Wall -Werror --std=c++11 -O3 && ./out.out

depth_run_bytecode_vm_tests:
	g++ tests/bytecodevm/main.cpp -o out.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast -Wall -Wextra --std=c++11 -O3 && ./out.out

check_leak:
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --verbose ./out.out


_decl:
	g++ decl.cpp -o decl.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast -Wall -Wextra --std=c++11 -O3 && valgrind -s ./decl.out program.decl

# Ship it with the sanitizer on so that we don't have to keep checking any UBs or memory leaks with valgrind
_san_decl:
	g++ -g decl.cpp -o decl.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast $(SAN) -Wall -Wextra --std=c++11 && ./decl.out program.decl

_prod_decl:
	g++ decl.cpp -o decl.out -I ~/Project -I./ -Wunreachable-code -Wold-style-cast -Wall -Wextra $(STATIC_COMPILE) --std=c++11 -O3 && valgrind -s ./decl.out program.decl


_main_self_reference_leak_valgrind:
	g++ tests/api/main_self_reference_leak.cpp -o out.out -I ~/Project -I./ -Wno-maybe-uninitialized -Wunreachable-code -Wold-style-cast -Wall --std=c++11 -O0 && valgrind -s ./out.out

_main_self_reference_leak_sanitizer:
	g++ tests/api/main_self_reference_leak.cpp -o out.out -I ~/Project -I./ -Wno-maybe-uninitialized -Wunreachable-code -Wold-style-cast -fsanitize=address,undefined -Wall --std=c++11 -O0 && ./out.out
