/**
 * @file main.cc
 * @brief Command-ling entry point for the interpreter.
 * 
 * Reads a program from a file (or stdin when no file is given), then either
 * prints itstoken stream (--tokens) or parses it and reports a summary.
 * Execution is not implemented yet; see the roadmap in README.md.
 * 
 * Exit codes: 0 on success, 1 on a lex/parse error, 2 on a usage or I/O error.
 */

#include <fstream>
#include <iostream>
#include <string>

#include "lexer.h"
#include "parser.h"


int printTokens(std::istream& in)
{
    Lexer lexer(in);

    for (Token t = lexer.getToken(); t.type != TokenType::END_OF_FILE; t = lexer.getToken())
        std::cout << t << '\n';

    return 0;
}


int parseAndSummarize(std::istream& in)
{
    Lexer lexer(in);
    Parser parser(lexer);
    Program program = parser.parse();

    std::cout << "Parsed successfully: "
              << program.vars.size() << " variable(s), "
              << program.body->stmts.size() << " top-level statement(s), "
              << program.inputs.size() << " input value(s)\n";

    return 0;
}

int main(int argc, char* argv[])
{
    bool tokensOnly = false;
    std::string path;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--tokens")
            tokensOnly = true;
        else if (path.empty())
            path = arg;
        else {
            std::cerr << "usage: " << argv[0] << " [--tokens] [file]\n";
            return 2;
        }
    }

    std::ifstream file;
    if (!path.empty()) {
        file.open(path);
        if (!file) {
            std::cerr << "error: cannot open '" << path << "'\n";
            return 2;
        }
    }
    std::istream& in = path.empty() ? std::cin : file;

    try {
        return tokensOnly ? printTokens(in) : parseAndSummarize(in);
    }
    catch (const std::runtime_error& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
}
