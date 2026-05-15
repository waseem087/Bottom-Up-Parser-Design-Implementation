# Compiler Construction - Assignment 3
# Makefile for SLR(1) and LR(1) Parser

CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
SRCDIR = src
OBJDIR = obj
TARGET = parser

SOURCES = $(SRCDIR)/main.cpp \
          $(SRCDIR)/grammar.cpp \
          $(SRCDIR)/items.cpp \
          $(SRCDIR)/parsing_table.cpp \
          $(SRCDIR)/slr_parser.cpp \
          $(SRCDIR)/lr1_parser.cpp \
          $(SRCDIR)/stack.cpp \
          $(SRCDIR)/tree.cpp

OBJECTS = $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.o,$(SOURCES))

all: $(OBJDIR) $(TARGET)

$(OBJDIR):
	mkdir -p $(OBJDIR)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

clean:
	rm -rf $(OBJDIR) $(TARGET) output/*.txt

run: $(TARGET)
	./$(TARGET)

test: $(TARGET)
	./$(TARGET) input/grammar2.txt input/input_valid.txt

.PHONY: all clean run test
