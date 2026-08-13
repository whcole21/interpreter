#pragma once

#include "token.h"
#include "ast.h"
#include "lexer.h"

/**
 * @brief Recursive descent parser that builds an AST from a token stream.
 *
 * Each private parse method corresponds to a single grammar production.
 * The parser uses single-token lookahead via Lexer::peek() to decide
 * which production to apply.
 */
class Parser {
    public:

        explicit Parser(Lexer& l) : lexer(l) {}

        /** @brief Entry point. Parses the entire token stream into a Program AST. */
        Program parse();

    private:

        Lexer& lexer;

        /**
         * @brief Consumes the next token and verifies its type.
         * @throws std::runtime_error if the next token does not match the expected type.
         */
        Token expect(TokenType type);

        /** @brief program → var_section body input_list EOF */
        Program parseProgram();

        /** @brief var_section → { declaration } (zero or more VAR declarations) */
        std::vector<std::string> parseVarSection();

        /** @brief body → LBRACE { stmt } RBRACE */
        std::unique_ptr<Block> parseBody();

        /** @brief input_list → { NUM } (zero or more integer literals after the body) */
        std::vector<int> parseInputs();

        /** @brief declaration → VAR id_list SEMICOLON */
        void parseDeclaration(std::vector<std::string>& vars);

        /** @brief id_list → ID { COMMA ID } */
        void parseIdList(std::vector<std::string>& vars);

        /**
         * @brief Dispatches to the appropriate statement parser based on the
         *        next token type.
         * @throws std::runtime_error if the next token cannot begin a statement.
         */
        std::unique_ptr<Stmt> parseStmt();

        /** @brief assign_stmt → ID EQUAL expr SEMICOLON */
        std::unique_ptr<AssignStmt> parseAssignStmt();

        /** @brief while_stmt → WHILE condition body */
        std::unique_ptr<WhileStmt> parseWhileStmt();

        /** @brief if_stmt → IF condition body [ ELSE ( if_stmt | body ) ] */
        std::unique_ptr<IfStmt> parseIfStmt();

        /** @brief switch_stmt → SWITCH ID LBRACE case_list [ DEFAULT COLON body ] RBRACE */
        std::unique_ptr<SwitchStmt> parseSwitchStmt();

        /** @brief for_stmt → FOR LPAREN assign_stmt condition SEMICOLON assign_update RPAREN body */
        std::unique_ptr<ForStmt> parseForStmt();

        /** @brief output_stmt → OUTPUT expr SEMICOLON */
        std::unique_ptr<OutputStmt> parseOutputStmt();

        /** @brief input_stmt → INPUT ID SEMICOLON */
        std::unique_ptr<InputStmt> parseInputStmt();

        /** @brief var_stmt → declaration (inline variable declaration inside a block) */
        std::unique_ptr<VarStmt> parseVarStmt();

        /** @brief expr → term { ( PLUS | MINUS ) term } (left-associative) */
        std::unique_ptr<Expr> parseExpression();

        /** @brief term → factor { ( MULT | DIV ) factor } (left-associative) */
        std::unique_ptr<Expr> parseTerm();

        /** @brief factor → LPAREN expr RPAREN | primary */
        std::unique_ptr<Expr> parseFactor();

        /**
         * @brief primary → ID | NUM
         * @throws std::runtime_error if the next token is neither ID nor NUM,
         *         or if a NUM literal exceeds int range.
         */
        std::unique_ptr<Expr> parsePrimary();

        /** @brief condition → LPAREN expr relop expr RPAREN */
        std::unique_ptr<Condition> parseCondition();

        /** @brief case_list → case { case } (one or more cases) */
        std::vector<std::unique_ptr<Case>> parseCaseList();

        /** @brief case → CASE NUM COLON body */
        std::unique_ptr<Case> parseCase();
};
