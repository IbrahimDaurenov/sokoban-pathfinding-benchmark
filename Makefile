CXX = g++
CXXFLAGS = -std=c++17 -O3 -Wall -Wextra

sources = src/main.cpp src/map.cpp src/solver.cpp
headers = include/map.hpp include/solver.hpp

.PHONY: all clean
all: sokoban

sokoban: $(sources) $(headers)
	$(CXX) $(CPPFLAGS) -Iinclude $(CXXFLAGS) $(LDFLAGS) -o $@ $(sources) $(LDLIBS)

clean:
	$(RM) sokoban
