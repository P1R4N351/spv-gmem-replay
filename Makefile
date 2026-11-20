CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Werror -Iinclude
ASAN_FLAGS := -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude

.PHONY: all test asan clean

all: libspvgmemreplay.a test_spv_gmem_replay

libspvgmemreplay.a: src/spv_gmem_replay.o
	ar rcs $@ $<

src/spv_gmem_replay.o: src/spv_gmem_replay.c include/spv_gmem_replay.h
	$(CC) $(CFLAGS) -c $< -o $@

test_spv_gmem_replay: tests/test_spv_gmem_replay.c src/spv_gmem_replay.c include/spv_gmem_replay.h
	$(CC) $(CFLAGS) tests/test_spv_gmem_replay.c src/spv_gmem_replay.c -o $@

test: test_spv_gmem_replay
	./test_spv_gmem_replay

asan: tests/test_spv_gmem_replay.c src/spv_gmem_replay.c include/spv_gmem_replay.h
	$(CC) $(ASAN_FLAGS) tests/test_spv_gmem_replay.c src/spv_gmem_replay.c -o test_spv_gmem_replay_asan
	./test_spv_gmem_replay_asan

clean:
	rm -f src/*.o libspvgmemreplay.a test_spv_gmem_replay test_spv_gmem_replay_asan
