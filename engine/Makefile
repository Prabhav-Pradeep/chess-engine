# Build:   mingw32-make            (from the engine/ folder)
# Debug:   mingw32-make DEBUG=1    (adds sanitizer-friendly flags, no optimisation)
CXX      := g++
SRC      := $(wildcard src/*.cpp)
OUT      := chess.exe

ifeq ($(DEBUG),1)
  CXXFLAGS := -std=c++17 -Wall -Wextra -O0 -g
else
  CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -march=native -DNDEBUG
endif

$(OUT): $(SRC) $(wildcard src/*.h)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(OUT) -static -pthread

clean:
	-del /Q $(OUT) 2>NUL || rm -f $(OUT)

.PHONY: clean
