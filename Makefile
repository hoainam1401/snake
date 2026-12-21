CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
LDLIBS ?= -lncurses

TARGET := snake
OBJS := main.o game.o ui.o

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS) $(LDLIBS)

main.o: main.cpp game.hpp ui.hpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

game.o: game.cpp game.hpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

ui.o: ui.cpp ui.hpp game.hpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)
