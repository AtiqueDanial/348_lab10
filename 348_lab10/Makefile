CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

TARGET = lab10
SRC = src/main.cpp src/string_calc.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -Iinclude $(SRC) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
