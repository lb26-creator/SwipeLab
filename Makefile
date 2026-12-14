CXX ?= c++
FLAGS = -std=c++17 -Wall -Wextra -Werror -pedantic -Icore
CODE = core/swipe.cpp tests/engine.cpp
HEADERS = core/swipe.h core/seeds.h

.PHONY: test sanitize clean
test: build/engine_tests
	./build/engine_tests

build/engine_tests: $(CODE) $(HEADERS)
	mkdir -p build
	$(CXX) $(FLAGS) $(CXXFLAGS) -O2 $(CODE) -o $@

sanitize:
	mkdir -p build
	$(CXX) $(FLAGS) -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined $(CODE) -o build/sanitize
	./build/sanitize

clean:
	rm -f build/engine_tests build/sanitize
