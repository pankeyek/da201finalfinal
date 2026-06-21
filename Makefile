CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Iinclude
SRC      := src/main.cpp src/Graph.cpp src/Algorithms.cpp src/SvgWriter.cpp
TARGET   := flight_routing

$(TARGET): $(SRC) include/*.hpp
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

run: $(TARGET)
	./$(TARGET)

demo: $(TARGET)
	./$(TARGET) --interactive

clean:
	rm -f $(TARGET)

.PHONY: run demo clean
