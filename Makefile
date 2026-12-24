CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2
TARGET = step_counter
SRC = step_counter.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)

.PHONY: all clean
