CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -shared -fPIC
PY       := .venv/bin/python
LIB      := tools/libdither.so

.PHONY: all test preview clean

all: $(LIB)

$(LIB): src/dither.cpp src/dither.h
	$(CXX) $(CXXFLAGS) -o $@ src/dither.cpp

test: $(LIB)
	$(PY) -m pytest tools -q

preview: $(LIB)
	$(PY) tools/preview.py

clean:
	rm -f $(LIB)
