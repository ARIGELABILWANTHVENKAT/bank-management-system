CXX      = g++
CXXFLAGS = -std=c++14 -Wall -Wextra -O2
TARGET   = bms
SRC      = src/main.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe accounts.dat

.PHONY: all run clean
