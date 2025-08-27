CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -g

TARGET = gatorTicketMaster
SRCS = gatorTicketMaster.cpp
OBJS = $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
	rm -f *_output_file.txt

cleanall: clean
	rm -f *_output_file.txt