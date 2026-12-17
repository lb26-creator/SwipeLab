CXX ?= c++
FLAGS = -std=c++17 -Wall -Wextra -Werror -pedantic -Icore
SANITIZE = -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined
HEADERS = $(wildcard core/*.h)
REFERENCE = tests/fixtures/seed-v1.tsv

.PHONY: test sanitize clean check-inputs check-reference regenerate-reference
test: check-inputs build/engine_tests build/rerank_tests experiments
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
	$(CXX) $(FLAGS) $(CXXFLAGS) -DSWIPELAB_SEED_ONLY $(BUILD_FLAGS) $(filter %.cpp,$^) -o $@

sanitize: sanitize-experiments check-inputs build/engine_sanitize build/rerank_sanitize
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
	rm -rf build/model build/sanitized
	rm -f build/engine_tests build/rerank_tests build/engine_sanitize build/rerank_sanitize \
		build/replay-a.tsv build/replay-b.tsv build/swapped.tsv build/swapped.log

# Keep the historical reference intact. The default mobile build uses the
# new scorer. Both modes run on the same inputs and C interfaces.
EXPERIMENTS = engine rerank semantic grammar geometry preferences lexicon contrast
BINS = $(addprefix build/model/,$(EXPERIMENTS))
SAFE = $(addprefix build/sanitized/,$(EXPERIMENTS))
$(BINS): MODE = -O2
$(SAFE): MODE = $(SANITIZE)
build/model/engine build/sanitized/engine: core/swipe.cpp
build/model/geometry build/sanitized/geometry: core/swipe.cpp
build/model/rerank build/model/preferences build/model/contrast \
build/sanitized/rerank build/sanitized/preferences build/sanitized/contrast: core/rerank.cpp
$(BINS): build/model/%: tests/%.cpp
$(SAFE): build/sanitized/%: tests/%.cpp
$(BINS) $(SAFE): $(HEADERS) Makefile
	mkdir -p $(@D)
	$(CXX) $(FLAGS) $(CXXFLAGS) $(MODE) tests/$(@F).cpp $(if $(filter-out geometry,$(@F)),$(filter core/%.cpp,$^)) -o $@

build/model/baseline: tests/contrast.cpp core/rerank.cpp $(HEADERS) Makefile
	mkdir -p $(@D)
	$(CXX) $(FLAGS) $(CXXFLAGS) -DSWIPELAB_SEED_ONLY -O2 $(filter %.cpp,$^) -o $@

.PHONY: experiments sanitize-experiments
experiments: $(BINS) build/model/baseline
sanitize-experiments: $(SAFE)
experiments sanitize-experiments:
	@set -e; for bin in $(filter-out %/lexicon %/contrast %/baseline,$^); do ./$$bin; done
	python3 -B tests/lexicon.py $(filter %/lexicon,$^)
	./$(filter %/contrast,$^) > $(dir $(firstword $^))contrast.txt
	@if test -n "$(filter %/baseline,$^)"; then ./build/model/baseline > build/model/baseline.txt && tail -1 build/model/baseline.txt; fi
	tail -1 $(dir $(firstword $^))contrast.txt
