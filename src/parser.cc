#include "parser.h"


std::string unexpectedTokenMessage(Token t)
{
    return "Unexpected '" + to_string(t.type) + "' found at line " + std::to_string(t.line_no);
}


std::string numOutOfRangeMessage(Token t)
{
    return "Number '" + t.lexeme + "' out of range at line " + std::to_string(t.line_no);
}


Token Parser::expect(TokenType type)
{
    Token t = lexer.getToken();

    if (t.type != type) {
        throw std::runtime_error(
            "Expected '" + to_string(type) + "' at line " + std::to_string(t.line_no) +
            ", found '" + to_string(t.type) + "'"
        );
    }

    return t;
}


Program Parser::parse()
{
    return parseProgram();
}


Program Parser::parseProgram()
{
    Program p;
    p.vars = parseVarSection();
    p.body = parseBody();
    p.inputs = parseInputs();

    expect(TokenType::END_OF_FILE);

    return p;
}


std::vector<std::string> Parser::parseVarSection()
{
    std::vector<std::string> vars;

    while (lexer.peek().type == TokenType::VAR)
        parseDeclaration(vars);
    
    return vars;
}


void Parser::parseDeclaration(std::vector<std::string>& vars)
{
    expect(TokenType::VAR);
    parseIdList(vars);
    expect(TokenType::SEMICOLON);
}


void Parser::parseIdList(std::vector<std::string>& vars)
{
    vars.push_back(expect(TokenType::ID).lexeme);

    while (lexer.peek().type == TokenType::COMMA) {
        lexer.getToken(); // consume COMMA
        vars.push_back(expect(TokenType::ID).lexeme);
    }
}


std::unique_ptr<Block> Parser::parseBody()
{
    expect(TokenType::LBRACE);
    
    auto block = std::make_unique<Block>();
    while (lexer.peek().type != TokenType::RBRACE)
        block->stmts.push_back(parseStmt());

    expect(TokenType::RBRACE);

    return block;
}


std::unique_ptr<Stmt> Parser::parseStmt()
{
    switch (lexer.peek().type) {
        case TokenType::ID:      return parseAssignStmt();
        case TokenType::WHILE:   return parseWhileStmt();
        case TokenType::IF:      return parseIfStmt();
        case TokenType::SWITCH:  return parseSwitchStmt();
        case TokenType::FOR:     return parseForStmt();
        case TokenType::OUTPUT:  return parseOutputStmt();
        case TokenType::INPUT:   return parseInputStmt();
        case TokenType::VAR:     return parseVarStmt();
        default:
            throw std::runtime_error(unexpectedTokenMessage(lexer.peek()));
    }
}


std::unique_ptr<AssignStmt> Parser::parseAssignStmt()
{
    auto stmt = std::make_unique<AssignStmt>();

    stmt->target = expect(TokenType::ID).lexeme;
    expect(TokenType::EQUAL);
    stmt->expr = parseExpression();
    expect(TokenType::SEMICOLON);

    return stmt;
}


std::unique_ptr<WhileStmt> Parser::parseWhileStmt()
{
    expect(TokenType::WHILE);

    auto stmt = std::make_unique<WhileStmt>();
    stmt->condition = parseCondition();
    stmt->body = parseBody();

    return stmt;
}


std::unique_ptr<IfStmt> Parser::parseIfStmt()
{
    expect(TokenType::IF);

    auto stmt = std::make_unique<IfStmt>();
    stmt->condition = parseCondition();
    stmt->thenBody = parseBody();

    if (lexer.peek().type == TokenType::ELSE) {
        lexer.getToken(); // consume ELSE

        if (lexer.peek().type == TokenType::IF)
            stmt->elseBody = parseIfStmt();
        else
            stmt->elseBody = parseBody();
    }

    return stmt;
}


std::unique_ptr<SwitchStmt> Parser::parseSwitchStmt()
{
    auto stmt = std::make_unique<SwitchStmt>();

    expect(TokenType::SWITCH);
    stmt->target = expect(TokenType::ID).lexeme;
    expect(TokenType::LBRACE);
    stmt->cases = parseCaseList();

    if (lexer.peek().type == TokenType::DEFAULT) {
        lexer.getToken(); // consume DEFAULT
        expect(TokenType::COLON);
        stmt->defaultBody = parseBody();
    }

    expect(TokenType::RBRACE);

    return stmt;
}


std::unique_ptr<ForStmt> Parser::parseForStmt()
{
    auto stmt = std::make_unique<ForStmt>();

    expect(TokenType::FOR);
    expect(TokenType::LPAREN);
    stmt->init = parseAssignStmt();
    stmt->condition = parseCondition();
    expect(TokenType::SEMICOLON);

    // Parse AssignStmt with no trailing SEMICOLON
    stmt->update = std::make_unique<AssignStmt>();
    stmt->update->target = expect(TokenType::ID).lexeme;
    expect(TokenType::EQUAL);
    stmt->update->expr = parseExpression();

    expect(TokenType::RPAREN);
    stmt->body = parseBody();

    return stmt;
}


std::unique_ptr<OutputStmt> Parser::parseOutputStmt()
{
    auto stmt = std::make_unique<OutputStmt>();

    expect(TokenType::OUTPUT);
    stmt->expr = parseExpression();
    expect(TokenType::SEMICOLON);

    return stmt;
}


std::unique_ptr<InputStmt> Parser::parseInputStmt()
{
    auto stmt = std::make_unique<InputStmt>();

    expect(TokenType::INPUT);
    stmt->varName = expect(TokenType::ID).lexeme;
    expect(TokenType::SEMICOLON);

    return stmt;
}


std::unique_ptr<VarStmt> Parser::parseVarStmt()
{
    auto stmt = std::make_unique<VarStmt>();
    parseDeclaration(stmt->vars);

    return stmt;
}


std::unique_ptr<Expr> Parser::parseExpression()
{
    auto left = parseTerm();

    while (lexer.peek().type == TokenType::PLUS ||
           lexer.peek().type == TokenType::MINUS)
    {
        auto binExpr = std::make_unique<BinaryExpr>();
        binExpr->op = lexer.getToken().type;
        binExpr->left = std::move(left);
        binExpr->right = parseTerm();
        left = std::move(binExpr);
    }

    return left;
}


std::unique_ptr<Expr> Parser::parseTerm()
{
    auto left = parseFactor();

    while (lexer.peek().type == TokenType::MULT ||
           lexer.peek().type == TokenType::DIV)
    {
        auto binExpr = std::make_unique<BinaryExpr>();
        binExpr->op = lexer.getToken().type;
        binExpr->left = std::move(left);
        binExpr->right = parseFactor();
        left = std::move(binExpr);
    }

    return left;
}


std::unique_ptr<Expr> Parser::parseFactor()
{
    if (lexer.peek().type == TokenType::LPAREN) {
        expect(TokenType::LPAREN);
        auto factor = parseExpression();
        expect(TokenType::RPAREN);
        return factor;
    }

    return parsePrimary();
}


std::unique_ptr<Expr> Parser::parsePrimary()
{
    if (lexer.peek().type == TokenType::ID) {
        auto primary = std::make_unique<VarRef>();
        primary->varName = lexer.getToken().lexeme;
        return primary;
    }
    else if (lexer.peek().type == TokenType::NUM) {
        Token t = expect(TokenType::NUM);
        auto primary = std::make_unique<NumLiteral>();
        try {
            primary->value = stoi(t.lexeme);
        }
        catch (const std::out_of_range& e) {
            throw std::runtime_error(numOutOfRangeMessage(t));
        }
        return primary;
    }
    else
        throw std::runtime_error(unexpectedTokenMessage(lexer.peek()));
}


std::unique_ptr<Condition> Parser::parseCondition()
{
    expect(TokenType::LPAREN);

    auto cond = std::make_unique<Condition>();
    cond->left = parseExpression();

    Token relop = lexer.getToken();
    if (relop.type != TokenType::GREATER  &&
        relop.type != TokenType::LESS     &&
        relop.type != TokenType::NOTEQUAL &&
        relop.type != TokenType::GEQUAL   &&
        relop.type != TokenType::LEQUAL   &&
        relop.type != TokenType::ISEQUAL)
    {
        throw std::runtime_error(unexpectedTokenMessage(relop));
    }

    cond->relop = relop.type;
    cond->right = parseExpression();

    expect(TokenType::RPAREN);

    return cond;
}


std::vector<std::unique_ptr<Case>> Parser::parseCaseList()
{
    std::vector<std::unique_ptr<Case>> caseList;
    caseList.push_back(parseCase());

    while (lexer.peek().type == TokenType::CASE)
        caseList.push_back(parseCase());

    return caseList;
}

std::unique_ptr<Case> Parser::parseCase()
{
    auto c = std::make_unique<Case>();

    expect(TokenType::CASE);
    Token t = expect(TokenType::NUM);

    try {
        c->value = stoi(t.lexeme);
    }
    catch (const std::out_of_range& e) {
        throw std::runtime_error(numOutOfRangeMessage(t));
    }

    expect(TokenType::COLON);
    c->body = parseBody();

    return c;
}


std::vector<int> Parser::parseInputs()
{
    std::vector<int> inputs;

    while (lexer.peek().type == TokenType::NUM) {
        Token t = lexer.getToken();
        try {
            inputs.push_back(stoi(t.lexeme));
        }
        catch (const std::out_of_range& e) {
            throw std::runtime_error(numOutOfRangeMessage(t));
        }
    }

    return inputs;
}





