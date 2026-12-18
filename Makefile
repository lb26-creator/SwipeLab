CXX ?= c++
FLAGS = -std=c++17 -Wall -Wextra -Werror -pedantic -Icore
SANITIZE = -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined
HEADERS = $(wildcard core/*.h) core/english.inc
REFERENCE = tests/fixtures/seed-v1.tsv

.PHONY: test sanitize clean check-inputs check-reference regenerate-reference
test: check-expanded check-lm check-inputs build/engine_tests build/rerank_tests experiments
	./build/engine_tests
	./build/rerank_tests

check-inputs:
	python3 tools/verify_inputs.py
	python3 tools/train_lm.py --check
	python3 -B -m unittest discover -s tests -p 'test_inputs.py'

build/engine_tests build/engine_sanitize: core/swipe.cpp tests/engine.cpp core/swipe.h $(HEADERS)
build/rerank_tests build/rerank_sanitize: core/rerank.cpp tests/rerank.cpp core/rerank.h $(HEADERS)

build/engine_tests build/rerank_tests: BUILD_FLAGS = -O2
build/engine_sanitize build/rerank_sanitize: BUILD_FLAGS = $(SANITIZE)
build/engine_tests build/rerank_tests build/engine_sanitize build/rerank_sanitize:
	mkdir -p build
	$(CXX) $(FLAGS) $(CXXFLAGS) -DSWIPELAB_SEED_ONLY $(BUILD_FLAGS) $(filter %.cpp,$^) -o $@

sanitize: check-expanded-safe check-lm-sanitize sanitize-experiments check-inputs build/engine_sanitize build/rerank_sanitize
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
	rm -rf build/clinc build/lm build/lm-safe build/model build/sanitized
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
	$(CXX) $(FLAGS) $(CXXFLAGS) $(MODE) -DSWIPELAB_SMALL tests/$(@F).cpp $(if $(filter-out geometry,$(@F)),$(filter core/%.cpp,$^)) -o $@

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

# Run both versions in the same process without sharing inline definitions.
LM_TESTS = lm_tables lm_window lm_safety lm_gestures lm_compare
LM_V2 = -DSWIPELAB_V2 -Dswipelab=swipelab_baseline -Dkb_rank=baseline_rank -Dkb_prepare=baseline_prepare \
        -Dkb_rank_filtered=baseline_filtered -Dkb_rerank=baseline_rerank
.PHONY: check-lm check-lm-sanitize
check-lm: $(addprefix build/lm/,$(LM_TESTS))
check-lm-sanitize: $(addprefix build/lm-safe/,$(LM_TESTS))
check-lm check-lm-sanitize:
	@set -e; for bin in $^; do ./$$bin; done

define lm_rules
build/$(1)/%.o: core/%.cpp $(HEADERS) Makefile
	mkdir -p $$(@D)
	$$(CXX) $$(FLAGS) $$(CXXFLAGS) $(2) -c $$< -o $$@
build/$(1)/v2_%.o: core/%.cpp $(HEADERS) Makefile
	mkdir -p $$(@D)
	$$(CXX) $$(FLAGS) $$(CXXFLAGS) $(2) $$(LM_V2) -c $$< -o $$@
build/$(1)/lm_safety: build/$(1)/swipe.o build/$(1)/rerank.o
build/$(1)/lm_compare: build/$(1)/rerank.o build/$(1)/v2_rerank.o
build/$(1)/lm_gestures: build/$(1)/swipe.o build/$(1)/small.o
build/$(1)/small.o: core/swipe.cpp $(HEADERS) Makefile
	mkdir -p $$(@D)
	$$(CXX) $$(FLAGS) $$(CXXFLAGS) $(2) -DSWIPELAB_SMALL -Dswipelab=swipelab_previous \
		-Dkb_prepare=original_prepare -Dkb_rank=original_rank -Dkb_rank_filtered=original_filtered -c $$< -o $$@
build/$(1)/lm_%: tests/lm_%.cpp tests/lm_overlap.h $(HEADERS) Makefile
	mkdir -p $$(@D)
	$$(CXX) $$(FLAGS) $$(CXXFLAGS) $(2) -pthread -Dbaseline_filtered=original_filtered $$(filter %.cpp %.o,$$^) -o $$@
endef
$(eval $(call lm_rules,lm,-O2))
$(eval $(call lm_rules,lm-safe,$(SANITIZE)))

.PHONY: check-expanded check-expanded-safe
check-expanded: build/lm/probes build/lm/index build/lm/personal_words build/lm/coverage build/lm/confidence
	./build/lm/probes
	./build/lm/index
	./build/lm/personal_words
	./build/lm/coverage
	./build/lm/coverage tests/coverage_fresh.txt
	./build/lm/confidence
check-expanded-safe: build/lm-safe/index build/lm-safe/personal_words
	./build/lm-safe/index
	./build/lm-safe/personal_words

build/lm/coverage: tests/coverage.cpp build/lm/swipe.o build/lm/small.o
	$(CXX) $(FLAGS) $(CXXFLAGS) -O2 $^ -o $@
build/lm/confidence: tests/confidence.cpp core/swipe.cpp build/lm/small.o
	$(CXX) $(FLAGS) $(CXXFLAGS) -O2 -DSWIPELAB_SMALL -DSWIPELAB_CONFIDENCE $^ -o $@
build/lm/index build/lm/personal_words: MODE = -O2
build/lm-safe/index build/lm-safe/personal_words: MODE = $(SANITIZE)
build/lm/index build/lm-safe/index: tests/index.cpp core/swipe.cpp $(HEADERS) Makefile
	mkdir -p $(@D)
	$(CXX) $(FLAGS) $(CXXFLAGS) $(MODE) $< -o $@
build/lm/personal_words: tests/personal_words.cpp build/lm/swipe.o
build/lm-safe/personal_words: tests/personal_words.cpp build/lm-safe/swipe.o
build/lm/personal_words build/lm-safe/personal_words:
	$(CXX) $(FLAGS) $(CXXFLAGS) $(MODE) $^ -o $@

# Keep the candidate model under build/. Never replace the keyboard weights.
.PHONY: compare-corpus
compare-corpus: check-inputs
	python3 tools/train_lm.py --clinc
	cp core/rerank.cpp core/rerank.h core/language_model.h core/lm_window.h core/grammar.h core/semantic.h core/scoring.h core/context.h core/seeds.h build/clinc/
	$(CXX) $(FLAGS) $(CXXFLAGS) -O2 -Dkb_rerank=baseline_rerank -Dswipelab=original_model -c core/rerank.cpp -o build/clinc/control.o
	$(CXX) -Ibuild/clinc $(FLAGS) $(CXXFLAGS) -O2 -DSWIPELAB_CLINC tests/lm_compare.cpp build/clinc/rerank.cpp build/clinc/control.o -o build/clinc/compare
	./build/clinc/compare

build/lm/probes: tests/engine.cpp build/lm/swipe.o
	$(CXX) $(FLAGS) $(CXXFLAGS) -O2 -DSWIPELAB_EXPANDED_PROBES $^ -o $@

.PHONY: sweep
sweep: check-inputs build/lm/all_words
	./build/lm/all_words
build/lm/all_words: tests/all_words.cpp build/lm/swipe.o
	$(CXX) $(FLAGS) $(CXXFLAGS) -O2 $^ -o $@

# The paired shortlist is available only to the practice app and native tests.
.PHONY: check-build3 check-build3-safe
test: check-build3
sanitize: check-build3-safe
check-build3: build/lm/diagnostic build/lm/mobile_personal
check-build3-safe: build/lm-safe/diagnostic build/lm-safe/mobile_personal
check-build3 check-build3-safe:
	@set -e; for bin in $^; do ./$$bin; done

build/lm/diagnostic build/lm/mobile_personal: MODE = -O2
build/lm-safe/diagnostic build/lm-safe/mobile_personal: MODE = $(SANITIZE)
build/lm/diagnostic build/lm-safe/diagnostic: tests/diagnostic.cpp core/swipe.cpp core/rerank.cpp $(HEADERS)
	mkdir -p $(@D)
	$(CXX) $(FLAGS) $(CXXFLAGS) $(MODE) -DSWIPELAB_DIAGNOSTICS $(filter %.cpp,$^) -o $@
build/lm/mobile_personal build/lm-safe/mobile_personal: tests/mobile_personal.cpp core/swipe.cpp core/mobile_personal.cpp $(HEADERS)
	mkdir -p $(@D)
	$(CXX) $(FLAGS) $(CXXFLAGS) $(MODE) $(filter %.cpp,$^) -o $@
