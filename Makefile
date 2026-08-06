CXX= g++
CXXFLAGS= -Wall -Wextra -O2 -std=c++23
LDFLAGS= -I/usr/local/include -L/usr/local/lib -lraylib -lm -lGL -lpthread

.PHONY: clean

build/map.o: map/map.cpp
	$(CXX) $(CXXFLAGS) $^ -c -o $@
build/player.o: player/player.cpp
	$(CXX) $(CXXFLAGS) $^ -c -o $@
build/raycaster.o: renderer/raycaster.cpp
	$(CXX) $(CXXFLAGS) $^ -c -o $@
build/raylib_renderer.o: renderer/backend/raylib_renderer.cpp
	$(CXX) $(CXXFLAGS) $^ -c -o $@ $(LDFLAGS)

raycaster: build/map.o build/player.o build/raycaster.o build/raylib_renderer.o main.cpp 
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)
test: build/map.o build/player.o build/raycaster.o build/raylib_renderer.o test.cpp 
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -f raycaster
