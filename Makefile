CXX ?= g++
CXXFLAGS ?= -O3 -ffast-math -march=native
export OMP_NUM_THREADS ?= 48
export OMP_WAIT_POLICY = passive
HEADERS := $(wildcard src/*.hpp src/*.inc)
.PHONY: all terrain check stills film sample mux verify
all: build/land build/longshadow build/detail build/lens
build/%: src/%.cpp $(HEADERS)
	@mkdir -p build review
	$(CXX) -std=c++17 -fopenmp $(CXXFLAGS) $< -o $@
mare.raw:
	bash scripts/fetch-dem.sh
terrain: all mare.raw
	build/land
	build/longshadow
	build/detail >review/density.log
check: all
	TAIL=1 build/lens check >build/gate
	bash scripts/status.sh
stills: all
	bash scripts/still.sh
sample: all
	bash scripts/film.sh test
film: all
	bash scripts/film.sh all
mux:
	bash scripts/mux.sh "$(AUDIO)"
verify:
	python3 scripts/checkfilm.py
