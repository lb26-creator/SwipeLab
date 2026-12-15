CXX ?= c++
FLAGS = -std=c++17 -Wall -Wextra -Werror -pedantic -Icore
SANITIZE = -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined
HEADERS = core/context.h core/seeds.h
REFERENCE = tests/fixtures/seed-v1.tsv

.PHONY: test sanitize clean check-inputs check-reference regenerate-reference
test: check-inputs build/engine_tests build/rerank_tests
	./build/engine_tests
	./build/rerank_tests

check-inputs:
	python3 tools/verify_inputs.py
	python3 -B -m unittest discover -s tests -p 'test_inputs.py'

build/engine_tests build/engine_sanitize: core/swipe.cpp tests/engine.cpp core/swipe.h $(HEADERS)
build/rerank_tests build/rerank_sanitize: core/rerank.cpp tests/rerank.cpp core/rerank.h $(HEADERS)

build/engine_tests build/rerank_tests: BUILD_FLAGS = -O2
build/engine_sanitize build/rerank_sanitize: BUILD_FLAGS = $(SANITIZE)
build/engine_tests build/rerank_tests build/engine_sanitize build/rerank_sanitize:
	mkdir -p build
	$(CXX) $(FLAGS) $(CXXFLAGS) $(BUILD_FLAGS) $(filter %.cpp,$^) -o $@

sanitize: check-inputs build/engine_sanitize build/rerank_sanitize
	./build/engine_sanitize
	./build/rerank_sanitize

# Generate twice in independent processes. Then change only candidate order,
# keeping candidate membership intact. A failure must identify the changed row.
check-reference: check-inputs build/engine_tests
	./build/engine_tests --reference $(REFERENCE)
	./build/engine_tests --write-reference build/replay-a.tsv
	./build/engine_tests --write-reference build/replay-b.tsv
	cmp build/replay-a.tsv build/replay-b.tsv
	sed '/^tie\/as-we/s/as,we/we,as/' build/replay-a.tsv > build/swapped.tsv
	@if ./build/engine_tests --reference build/swapped.tsv > build/swapped.log 2>&1; then \
		echo 'Swapped candidates were not detected'; exit 1; fi
	grep -F 'FAIL: reference mismatch' build/swapped.log
	grep -F 'we,as' build/swapped.log

# Only after reviewing an intentional change to the seed reference.
regenerate-reference: build/engine_tests
	./build/engine_tests --write-reference $(REFERENCE)

clean:
	rm -f build/engine_tests build/rerank_tests build/engine_sanitize build/rerank_sanitize \
		build/replay-a.tsv build/replay-b.tsv build/swapped.tsv build/swapped.log
