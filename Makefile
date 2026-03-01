CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2
TARGET   := traffic_light_sim

SRCS :=  main.cpp \
         hal/mcu.cpp \
         hal/timer.cpp \
         bsp/board.cpp \
         firmware/traffic_fsm.cpp \
         firmware/isr.cpp \
         sim/display.cpp

OBJS := $(SRCS:.cpp=.o)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: clean
