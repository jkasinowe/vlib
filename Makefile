DEBUG = -O0 -g -fsanitize=address -fno-omit-frame-pointer
RELEASE = -O3

EFLAGS = -Wall -Wextra -Werror -Wno-unused-parameter -Wno-unused-variable -pedantic

MODE = $(DEBUG)

BUILD = ./build/

build:
	mkdir -p $(BUILD)

vmath: tests/vmath_test.c build
	cc tests/vmath_test.c $(EFLAGS) $(MODE) -I./include -lm -o $(BUILD)vmath_test


vmesh: tests/vmesh_test.c build
	cc tests/vmesh_test.c $(EFLAGS) $(MODE) -I./include -lm -o $(BUILD)vmesh_test


vvox: tests/vvox_test.c build
	cc tests/vvox_test.c $(EFLAGS) $(MODE) -I./include -lm -o $(BUILD)vvox_test

vshape: tests/vshape_test.c build
	cc tests/vshape_test.c $(EFLAGS) $(MODE) -I./include -lm -o $(BUILD)vshape_test

vstruct: tests/vstruct_test.c build
	cc tests/vstruct_test.c $(EFLAGS) $(MODE) -I./include -lm -o $(BUILD)vstruct_test

vmem: tests/vmem_test.c build
	cc tests/vmem_test.c $(EFLAGS) $(MODE) -I./include -lm -o $(BUILD)vmem_test

vector_cpp: include/vector.cpp
	cc include/vector.cpp $(EFLAGS) $(MODE) -I./include -c -o lib/vector_dep.o -fPIC

vsys: tests/vsys_test.c build vector_cpp
	cc tests/vsys_test.c $(EFLAGS) $(MODE) -I./include -lm -o $(BUILD)vsys_test -lSDL3 -lvolk lib/vector_dep.o -lstdc++ -lshaderc

vfs: tests/vfs_test.c build
	cc tests/vfs_test.c $(EFLAGS) $(MODE) -I./include -lm -o $(BUILD)vfs_test -lSDL3 -lvolk

vcalc: tests/vcalc_test.c build
	cc tests/vcalc_test.c $(EFLAGS) $(MODE) -I./include -lm -o $(BUILD)vcalc_test -lSDL3 -lvolk

vsl: tests/vsl_test.c build
	cc tests/vsl_test.c $(EFLAGS) $(MODE) -I./include -lm -o $(BUILD)vsl_test -lSDL3 -lvolk


tests: vmem vmath vmesh vshape vstruct vcalc vsl
	$(BUILD)vmem_test
	$(BUILD)vmath_test
	$(BUILD)vmesh_test
	$(BUILD)vshape_test
	$(BUILD)vstruct_test
	$(BUILD)vcalc_test
	$(BUILD)vsl_test
