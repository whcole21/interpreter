CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
TARGET   = interpreter
SRC      = src/token.cc \
           src/lexer.cc \
           src/parser.cc
OBJ      = $(SRC:src/%.cc=build/%.o)

TEST_LEXER_SRC  = tests/test_lexer.cc
TEST_PARSER_SRC = tests/test_parser.cc
TEST_LEXER_BIN  = build/test_lexer
TEST_PARSER_BIN = build/test_parser

all: $(TARGET)

$(TARGET): $(OBJ) build/main.o
	$(CXX) $(CXXFLAGS) $(OBJ) build/main.o -o $(TARGET)

build/main.o: src/main.cc | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/%.o: src/%.cc | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build:
	mkdir -p build

test: test-lexer test-parser

test-lexer: $(TEST_LEXER_BIN)
	./$(TEST_LEXER_BIN)

test-parser: $(TEST_PARSER_BIN)
	./$(TEST_PARSER_BIN)

$(TEST_LEXER_BIN): $(TEST_LEXER_SRC) $(SRC) | build
	$(CXX) $(CXXFLAGS) -I src/ -I external/ $(TEST_LEXER_SRC) $(SRC) -o $(TEST_LEXER_BIN)

$(TEST_PARSER_BIN): $(TEST_PARSER_SRC) $(SRC) | build
	$(CXX) $(CXXFLAGS) -I src/ -I external/ $(TEST_PARSER_SRC) $(SRC) -o $(TEST_PARSER_BIN)

.PHONY: clean test test-lexer test-parser
clean:
	rm -rf build $(TARGET) $(TEST_LEXER_BIN) $(TEST_PARSER_BIN)
