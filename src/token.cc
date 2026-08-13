#include "token.h"


std::string to_string(TokenType type)
{
    switch (type) {
        case TokenType::NUM:          return "NUM";
        case TokenType::ID:           return "ID";
        case TokenType::IF:           return "if";
        case TokenType::WHILE:        return "while";
        case TokenType::SWITCH:       return "switch";
        case TokenType::CASE:         return "case";
        case TokenType::DEFAULT:      return "default";
        case TokenType::FOR:          return "for";
        case TokenType::VAR:          return "var";
        case TokenType::ELSE:         return "else";
        case TokenType::INPUT:        return "input";
        case TokenType::OUTPUT:       return "output";
        case TokenType::PLUS:         return "+";
        case TokenType::MINUS:        return "-";
        case TokenType::MULT:         return "*";
        case TokenType::DIV:          return "/";
        case TokenType::EQUAL:        return "=";
        case TokenType::GREATER:      return ">";
        case TokenType::LESS:         return "<";
        case TokenType::NOTEQUAL:     return "<>";
        case TokenType::GEQUAL:       return ">=";
        case TokenType::LEQUAL:       return "<=";
        case TokenType::ISEQUAL:      return "==";
        case TokenType::LBRACE:       return "{";
        case TokenType::RBRACE:       return "}";
        case TokenType::LPAREN:       return "(";
        case TokenType::RPAREN:       return ")";
        case TokenType::SEMICOLON:    return ";";
        case TokenType::COMMA:        return ",";
        case TokenType::COLON:        return ":";
        case TokenType::END_OF_FILE:  return "END_OF_FILE";
        default:                      return "UNKNOWN";
    }
}


std::ostream& operator<<(std::ostream& os, const Token& t)
{
    if (t.type == TokenType::NUM) {
        os << "NUM(\"" << t.lexeme << "\") at line " << t.line_no;
        return os;
    }

    if (t.type == TokenType::ID) {
        os << "ID(\"" << t.lexeme << "\") at line " << t.line_no;
        return os;
    }

    os << "'" << to_string(t.type) << "' at line " << t.line_no;
    return os;
}
