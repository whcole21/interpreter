#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "token.h"
#include "lexer.h"
#include "parser.h"
#include "ast.h"
#include <sstream>


// Parsing pattern for each test:
//
//     std::istringstream input("{ x = 1; }");
//     Lexer lexer(input);
//     Parser parser(lexer);
//     Program p = parser.parse();
//
// istringstream and Lexer must be declared in the same scope as
// the parse() call — a helper function would leave Lexer with a
// dangling istream& reference.
//
// To verify AST node types, use dynamic_cast:
//
//     auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
//     REQUIRE(assign != nullptr);
//     REQUIRE(assign->target == "x");


// ============================================================
// Variable declarations
// ============================================================

TEST_CASE("parser handles empty var section", "[parser]")
{
    std::istringstream input(
        "{ }"
    );
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    REQUIRE(p.vars.empty());
    REQUIRE(p.body->stmts.empty());
    REQUIRE(p.inputs.empty());
}

TEST_CASE("parser handles single variable declaration", "[parser]")
{
    std::istringstream input(
        "var x;\n"
        "{ }"
    );
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    REQUIRE(p.vars.size() == 1);
    REQUIRE(p.vars[0] == "x");
    REQUIRE(p.body->stmts.empty());
    REQUIRE(p.inputs.empty());
}

TEST_CASE("parser handles multiple variable declarations", "[parser]")
{
    std::istringstream input(
        "var x;\n"
        "var y;\n"
        "{ }"
    );
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    REQUIRE(p.vars.size() == 2);
    REQUIRE(p.vars[0] == "x");
    REQUIRE(p.vars[1] == "y");
    REQUIRE(p.body->stmts.empty());
    REQUIRE(p.inputs.empty());
}

TEST_CASE("parser handles comma-separated id list", "[parser]")
{
    std::istringstream input(
        "var x, y, z;\n"
        "{ }"
    );
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    REQUIRE(p.vars.size() == 3);
    REQUIRE(p.vars[0] == "x");
    REQUIRE(p.vars[1] == "y");
    REQUIRE(p.vars[2] == "z");
    REQUIRE(p.body->stmts.empty());
    REQUIRE(p.inputs.empty());
}


// ============================================================
// Statements
// ============================================================

TEST_CASE("parser parses assignment statement", "[parser]")
{
    SECTION("right-hand side is num literal") {
        std::istringstream input(
            "var x;\n"
            "{ x = 10; }"
        );
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
        REQUIRE(assign != nullptr);
        REQUIRE(assign->target == "x");

        auto* rhs = dynamic_cast<NumLiteral*>(assign->expr.get());
        REQUIRE(rhs != nullptr);
        REQUIRE(rhs->value == 10);
    }

    SECTION("right-hand side is variable") {
        std::istringstream input(
            "var x, y;\n"
            "{ x = y; }"
        );
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
        REQUIRE(assign != nullptr);
        REQUIRE(assign->target == "x");

        auto* rhs = dynamic_cast<VarRef*>(assign->expr.get());
        REQUIRE(rhs != nullptr);
        REQUIRE(rhs->varName == "y");
    }

    SECTION("right-hand side is expression") {
        std::istringstream input(
            "var x;\n"
            "{ x = 1 + 2; }"
        );
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
        REQUIRE(assign != nullptr);
        REQUIRE(assign->target == "x");

        auto* rhs = dynamic_cast<BinaryExpr*>(assign->expr.get());
        REQUIRE(rhs != nullptr);

        auto* lNum = dynamic_cast<NumLiteral*>(rhs->left.get());
        auto* rNum = dynamic_cast<NumLiteral*>(rhs->right.get());
        REQUIRE(lNum != nullptr);
        REQUIRE(lNum->value == 1);
        REQUIRE(rhs->op == TokenType::PLUS);
        REQUIRE(rNum != nullptr);
        REQUIRE(rNum->value == 2);
    }
}

TEST_CASE("parser parses while statement", "[parser]")
{
    std::istringstream input(
        "{\n"
        "   while (x <> 10) {\n"
        "       x = x + 1;\n"
        "   }\n"
        "}"
    );
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    auto* _while = dynamic_cast<WhileStmt*>(p.body->stmts[0].get());
    REQUIRE(_while != nullptr);

    auto* lhs = dynamic_cast<VarRef*>(_while->condition->left.get());
    REQUIRE(lhs != nullptr);
    REQUIRE(lhs->varName == "x");
    REQUIRE(_while->condition->relop == TokenType::NOTEQUAL);
    auto* rhs = dynamic_cast<NumLiteral*>(_while->condition->right.get());
    REQUIRE(rhs != nullptr);
    REQUIRE(rhs->value == 10);

    REQUIRE(_while->body->stmts.size() == 1);
    auto* bodyStmt = dynamic_cast<AssignStmt*>(_while->body->stmts[0].get());
    REQUIRE(bodyStmt != nullptr);
    REQUIRE(bodyStmt->target == "x");
}

TEST_CASE("parser parses if statement", "[parser]")
{
    SECTION("if with no else") {
        std::istringstream input(
            "{ if (x > 0) { x = 1; } }"
        );
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* _if = dynamic_cast<IfStmt*>(p.body->stmts[0].get());
        REQUIRE(_if != nullptr);
        REQUIRE(_if->condition->relop == TokenType::GREATER);
        REQUIRE(_if->thenBody->stmts.size() == 1);
        REQUIRE(_if->elseBody == nullptr);
    }

    SECTION("if-else") {
        std::istringstream input(
            "{ if (x > 0) { x = 1; } else { x = 2; } }"
        );
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* _if = dynamic_cast<IfStmt*>(p.body->stmts[0].get());
        REQUIRE(_if != nullptr);
        REQUIRE(_if->thenBody->stmts.size() == 1);

        auto* elseBlock = dynamic_cast<Block*>(_if->elseBody.get());
        REQUIRE(elseBlock != nullptr);
        REQUIRE(elseBlock->stmts.size() == 1);

        auto* elseAssign = dynamic_cast<AssignStmt*>(elseBlock->stmts[0].get());
        REQUIRE(elseAssign != nullptr);
        REQUIRE(elseAssign->target == "x");
    }

    SECTION("if-else if-else chain") {
        std::istringstream input(
            "{\n"
            "   if (x > 0) { x = 1; }\n"
            "   else if (x < 0) { x = 2; }\n"
            "   else { x = 3; }\n"
            "}"
        );
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* _if = dynamic_cast<IfStmt*>(p.body->stmts[0].get());
        REQUIRE(_if != nullptr);
        REQUIRE(_if->condition->relop == TokenType::GREATER);
        REQUIRE(_if->thenBody->stmts.size() == 1);

        auto* elseIf = dynamic_cast<IfStmt*>(_if->elseBody.get());
        REQUIRE(elseIf != nullptr);
        REQUIRE(elseIf->condition->relop == TokenType::LESS);
        REQUIRE(elseIf->thenBody->stmts.size() == 1);

        auto* finalElse = dynamic_cast<Block*>(elseIf->elseBody.get());
        REQUIRE(finalElse != nullptr);
        REQUIRE(finalElse->stmts.size() == 1);
    }
}

TEST_CASE("parser parses switch statement", "[parser]")
{
    SECTION("single case, no default") {
        std::istringstream input(
            "{ switch x { case 1: { y = 10; } } }"
        );
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* sw = dynamic_cast<SwitchStmt*>(p.body->stmts[0].get());
        REQUIRE(sw != nullptr);
        REQUIRE(sw->target == "x");
        REQUIRE(sw->cases.size() == 1);
        REQUIRE(sw->cases[0]->value == 1);
        REQUIRE(sw->cases[0]->body->stmts.size() == 1);
        REQUIRE(sw->defaultBody == nullptr);
    }

    SECTION("multiple cases with default") {
        std::istringstream input(
            "{\n"
            "   switch x {\n"
            "       case 1: { y = 10; }\n"
            "       case 2: { y = 20; }\n"
            "       default: { y = 0; }\n"
            "   }\n"
            "}"
        );
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* sw = dynamic_cast<SwitchStmt*>(p.body->stmts[0].get());
        REQUIRE(sw != nullptr);
        REQUIRE(sw->target == "x");
        REQUIRE(sw->cases.size() == 2);
        REQUIRE(sw->cases[0]->value == 1);
        REQUIRE(sw->cases[1]->value == 2);
        REQUIRE(sw->defaultBody != nullptr);
        REQUIRE(sw->defaultBody->stmts.size() == 1);
    }
}

TEST_CASE("parser parses for statement", "[parser]")
{
    std::istringstream input(
        "{ for (i = 0; (i < 10); i = i + 1) { x = x + i; } }"
    );
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    auto* _for = dynamic_cast<ForStmt*>(p.body->stmts[0].get());
    REQUIRE(_for != nullptr);

    REQUIRE(_for->init->target == "i");
    auto* initVal = dynamic_cast<NumLiteral*>(_for->init->expr.get());
    REQUIRE(initVal != nullptr);
    REQUIRE(initVal->value == 0);

    REQUIRE(_for->condition->relop == TokenType::LESS);

    REQUIRE(_for->update->target == "i");
    auto* updateExpr = dynamic_cast<BinaryExpr*>(_for->update->expr.get());
    REQUIRE(updateExpr != nullptr);
    REQUIRE(updateExpr->op == TokenType::PLUS);

    REQUIRE(_for->body->stmts.size() == 1);
}

TEST_CASE("parser parses output statement", "[parser]")
{
    std::istringstream input(
        "{ output 42; }"
    );
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    auto* out = dynamic_cast<OutputStmt*>(p.body->stmts[0].get());
    REQUIRE(out != nullptr);

    auto* val = dynamic_cast<NumLiteral*>(out->expr.get());
    REQUIRE(val != nullptr);
    REQUIRE(val->value == 42);
}

TEST_CASE("parser parses input statement", "[parser]")
{
    std::istringstream input(
        "{ input x; }"
    );
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    auto* in = dynamic_cast<InputStmt*>(p.body->stmts[0].get());
    REQUIRE(in != nullptr);
    REQUIRE(in->varName == "x");
}

TEST_CASE("parser parses inline var declaration", "[parser]")
{
    std::istringstream input(
        "{ var a, b; a = 1; }"
    );
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    auto* varStmt = dynamic_cast<VarStmt*>(p.body->stmts[0].get());
    REQUIRE(varStmt != nullptr);
    REQUIRE(varStmt->vars.size() == 2);
    REQUIRE(varStmt->vars[0] == "a");
    REQUIRE(varStmt->vars[1] == "b");

    auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[1].get());
    REQUIRE(assign != nullptr);
    REQUIRE(assign->target == "a");
}


// ============================================================
// Expressions and precedence
// ============================================================

TEST_CASE("parser parses single primary expression", "[parser]")
{
    SECTION("number literal") {
        std::istringstream input("{ x = 42; }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
        auto* num = dynamic_cast<NumLiteral*>(assign->expr.get());
        REQUIRE(num != nullptr);
        REQUIRE(num->value == 42);
    }

    SECTION("variable reference") {
        std::istringstream input("{ x = y; }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
        auto* ref = dynamic_cast<VarRef*>(assign->expr.get());
        REQUIRE(ref != nullptr);
        REQUIRE(ref->varName == "y");
    }
}

TEST_CASE("parser parses addition and subtraction", "[parser]")
{
    SECTION("simple addition") {
        std::istringstream input("{ x = 1 + 2; }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
        auto* bin = dynamic_cast<BinaryExpr*>(assign->expr.get());
        REQUIRE(bin != nullptr);
        REQUIRE(bin->op == TokenType::PLUS);
        REQUIRE(dynamic_cast<NumLiteral*>(bin->left.get())->value == 1);
        REQUIRE(dynamic_cast<NumLiteral*>(bin->right.get())->value == 2);
    }

    SECTION("simple subtraction") {
        std::istringstream input("{ x = 5 - 3; }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
        auto* bin = dynamic_cast<BinaryExpr*>(assign->expr.get());
        REQUIRE(bin != nullptr);
        REQUIRE(bin->op == TokenType::MINUS);
        REQUIRE(dynamic_cast<NumLiteral*>(bin->left.get())->value == 5);
        REQUIRE(dynamic_cast<NumLiteral*>(bin->right.get())->value == 3);
    }

    SECTION("left-associative chaining") {
        // 1 + 2 + 3 → ((1 + 2) + 3)
        std::istringstream input("{ x = 1 + 2 + 3; }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
        auto* outer = dynamic_cast<BinaryExpr*>(assign->expr.get());
        REQUIRE(outer != nullptr);
        REQUIRE(outer->op == TokenType::PLUS);
        REQUIRE(dynamic_cast<NumLiteral*>(outer->right.get())->value == 3);

        auto* inner = dynamic_cast<BinaryExpr*>(outer->left.get());
        REQUIRE(inner != nullptr);
        REQUIRE(inner->op == TokenType::PLUS);
        REQUIRE(dynamic_cast<NumLiteral*>(inner->left.get())->value == 1);
        REQUIRE(dynamic_cast<NumLiteral*>(inner->right.get())->value == 2);
    }
}

TEST_CASE("parser parses multiplication and division", "[parser]")
{
    SECTION("simple multiplication") {
        std::istringstream input("{ x = 2 * 3; }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
        auto* bin = dynamic_cast<BinaryExpr*>(assign->expr.get());
        REQUIRE(bin != nullptr);
        REQUIRE(bin->op == TokenType::MULT);
        REQUIRE(dynamic_cast<NumLiteral*>(bin->left.get())->value == 2);
        REQUIRE(dynamic_cast<NumLiteral*>(bin->right.get())->value == 3);
    }

    SECTION("simple division") {
        std::istringstream input("{ x = 6 / 2; }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
        auto* bin = dynamic_cast<BinaryExpr*>(assign->expr.get());
        REQUIRE(bin != nullptr);
        REQUIRE(bin->op == TokenType::DIV);
        REQUIRE(dynamic_cast<NumLiteral*>(bin->left.get())->value == 6);
        REQUIRE(dynamic_cast<NumLiteral*>(bin->right.get())->value == 2);
    }
}

TEST_CASE("parser respects operator precedence", "[parser]")
{
    SECTION("multiplication binds tighter than addition") {
        // 1 + 2 * 3 → (1 + (2 * 3))
        std::istringstream input("{ x = 1 + 2 * 3; }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
        auto* add = dynamic_cast<BinaryExpr*>(assign->expr.get());
        REQUIRE(add != nullptr);
        REQUIRE(add->op == TokenType::PLUS);
        REQUIRE(dynamic_cast<NumLiteral*>(add->left.get())->value == 1);

        auto* mul = dynamic_cast<BinaryExpr*>(add->right.get());
        REQUIRE(mul != nullptr);
        REQUIRE(mul->op == TokenType::MULT);
        REQUIRE(dynamic_cast<NumLiteral*>(mul->left.get())->value == 2);
        REQUIRE(dynamic_cast<NumLiteral*>(mul->right.get())->value == 3);
    }

    SECTION("parentheses override precedence") {
        // (1 + 2) * 3 → ((1 + 2) * 3)
        std::istringstream input("{ x = (1 + 2) * 3; }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
        auto* mul = dynamic_cast<BinaryExpr*>(assign->expr.get());
        REQUIRE(mul != nullptr);
        REQUIRE(mul->op == TokenType::MULT);
        REQUIRE(dynamic_cast<NumLiteral*>(mul->right.get())->value == 3);

        auto* add = dynamic_cast<BinaryExpr*>(mul->left.get());
        REQUIRE(add != nullptr);
        REQUIRE(add->op == TokenType::PLUS);
        REQUIRE(dynamic_cast<NumLiteral*>(add->left.get())->value == 1);
        REQUIRE(dynamic_cast<NumLiteral*>(add->right.get())->value == 2);
    }
}

TEST_CASE("parser handles nested parentheses", "[parser]")
{
    // ((1 + 2)) should unwrap to the same tree as (1 + 2)
    std::istringstream input("{ x = ((1 + 2)); }");
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    auto* assign = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
    auto* bin = dynamic_cast<BinaryExpr*>(assign->expr.get());
    REQUIRE(bin != nullptr);
    REQUIRE(bin->op == TokenType::PLUS);
    REQUIRE(dynamic_cast<NumLiteral*>(bin->left.get())->value == 1);
    REQUIRE(dynamic_cast<NumLiteral*>(bin->right.get())->value == 2);
}


// ============================================================
// Conditions
// ============================================================

TEST_CASE("parser parses conditions with all relational operators", "[parser]")
{
    SECTION("greater than") {
        std::istringstream input("{ while (x > 0) { } }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* w = dynamic_cast<WhileStmt*>(p.body->stmts[0].get());
        REQUIRE(w->condition->relop == TokenType::GREATER);
    }

    SECTION("less than") {
        std::istringstream input("{ while (x < 0) { } }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* w = dynamic_cast<WhileStmt*>(p.body->stmts[0].get());
        REQUIRE(w->condition->relop == TokenType::LESS);
    }

    SECTION("not equal") {
        std::istringstream input("{ while (x <> 0) { } }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* w = dynamic_cast<WhileStmt*>(p.body->stmts[0].get());
        REQUIRE(w->condition->relop == TokenType::NOTEQUAL);
    }

    SECTION("greater or equal") {
        std::istringstream input("{ while (x >= 0) { } }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* w = dynamic_cast<WhileStmt*>(p.body->stmts[0].get());
        REQUIRE(w->condition->relop == TokenType::GEQUAL);
    }

    SECTION("less or equal") {
        std::istringstream input("{ while (x <= 0) { } }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* w = dynamic_cast<WhileStmt*>(p.body->stmts[0].get());
        REQUIRE(w->condition->relop == TokenType::LEQUAL);
    }

    SECTION("is equal") {
        std::istringstream input("{ while (x == 0) { } }");
        Lexer lexer(input);
        Parser parser(lexer);
        Program p = parser.parse();

        auto* w = dynamic_cast<WhileStmt*>(p.body->stmts[0].get());
        REQUIRE(w->condition->relop == TokenType::ISEQUAL);
    }
}

TEST_CASE("parser rejects invalid relational operator in condition", "[parser]")
{
    // EQUAL (=) is not a valid relational operator; only ==, <, >, <=, >=, <> are
    std::istringstream input("{ while (x = 0) { } }");
    Lexer lexer(input);
    Parser parser(lexer);

    REQUIRE_THROWS_AS(parser.parse(), std::runtime_error);
}


// ============================================================
// Input list
// ============================================================

TEST_CASE("parser handles empty input list", "[parser]")
{
    std::istringstream input("{ }");
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    REQUIRE(p.inputs.empty());
}

TEST_CASE("parser handles non-empty input list", "[parser]")
{
    std::istringstream input("{ } 1 2 3");
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    REQUIRE(p.inputs.size() == 3);
    REQUIRE(p.inputs[0] == 1);
    REQUIRE(p.inputs[1] == 2);
    REQUIRE(p.inputs[2] == 3);
}


// ============================================================
// Blocks
// ============================================================

TEST_CASE("parser handles empty block", "[parser]")
{
    std::istringstream input("{ while (x > 0) { } }");
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    auto* w = dynamic_cast<WhileStmt*>(p.body->stmts[0].get());
    REQUIRE(w != nullptr);
    REQUIRE(w->body->stmts.empty());
}

TEST_CASE("parser handles block with multiple statements", "[parser]")
{
    std::istringstream input(
        "{\n"
        "   x = 1;\n"
        "   y = 2;\n"
        "   z = 3;\n"
        "}"
    );
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    REQUIRE(p.body->stmts.size() == 3);

    auto* s0 = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
    auto* s1 = dynamic_cast<AssignStmt*>(p.body->stmts[1].get());
    auto* s2 = dynamic_cast<AssignStmt*>(p.body->stmts[2].get());
    REQUIRE(s0->target == "x");
    REQUIRE(s1->target == "y");
    REQUIRE(s2->target == "z");
}

TEST_CASE("parser handles nested blocks via control flow", "[parser]")
{
    std::istringstream input(
        "{\n"
        "   while (x > 0) {\n"
        "       if (y > 0) {\n"
        "           z = 1;\n"
        "       }\n"
        "   }\n"
        "}"
    );
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    REQUIRE(p.body->stmts.size() == 1);

    auto* w = dynamic_cast<WhileStmt*>(p.body->stmts[0].get());
    REQUIRE(w != nullptr);
    REQUIRE(w->body->stmts.size() == 1);

    auto* _if = dynamic_cast<IfStmt*>(w->body->stmts[0].get());
    REQUIRE(_if != nullptr);
    REQUIRE(_if->thenBody->stmts.size() == 1);

    auto* assign = dynamic_cast<AssignStmt*>(_if->thenBody->stmts[0].get());
    REQUIRE(assign != nullptr);
    REQUIRE(assign->target == "z");
}


// ============================================================
// Error handling
// ============================================================

TEST_CASE("parser throws on unexpected token in statement position", "[parser]")
{
    // NUM cannot begin a statement
    std::istringstream input("{ 42; }");
    Lexer lexer(input);
    Parser parser(lexer);

    REQUIRE_THROWS_AS(parser.parse(), std::runtime_error);
}

TEST_CASE("parser throws on unexpected token in primary position", "[parser]")
{
    // SEMICOLON cannot appear where a primary expression is expected
    std::istringstream input("{ x = ; }");
    Lexer lexer(input);
    Parser parser(lexer);

    REQUIRE_THROWS_AS(parser.parse(), std::runtime_error);
}

TEST_CASE("parser throws on missing semicolon", "[parser]")
{
    std::istringstream input("{ x = 1 }");
    Lexer lexer(input);
    Parser parser(lexer);

    REQUIRE_THROWS_AS(parser.parse(), std::runtime_error);
}

TEST_CASE("parser throws on missing closing brace", "[parser]")
{
    std::istringstream input("{ x = 1;");
    Lexer lexer(input);
    Parser parser(lexer);

    REQUIRE_THROWS_AS(parser.parse(), std::runtime_error);
}

TEST_CASE("parser throws on number exceeding int range", "[parser]")
{
    std::istringstream input("{ x = 99999999999; }");
    Lexer lexer(input);
    Parser parser(lexer);

    REQUIRE_THROWS_AS(parser.parse(), std::runtime_error);
}


// ============================================================
// Integration: full programs
// ============================================================

TEST_CASE("parser parses minimal valid program", "[parser]")
{
    std::istringstream input("{ }");
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    REQUIRE(p.vars.empty());
    REQUIRE(p.body != nullptr);
    REQUIRE(p.body->stmts.empty());
    REQUIRE(p.inputs.empty());
}

TEST_CASE("parser parses full program with vars, body, and inputs", "[parser]")
{
    std::istringstream input(
        "var x, y;\n"
        "{\n"
        "   x = 1;\n"
        "   y = x + 2;\n"
        "   output y;\n"
        "}\n"
        "10 20"
    );
    Lexer lexer(input);
    Parser parser(lexer);
    Program p = parser.parse();

    REQUIRE(p.vars.size() == 2);
    REQUIRE(p.vars[0] == "x");
    REQUIRE(p.vars[1] == "y");

    REQUIRE(p.body->stmts.size() == 3);

    auto* s0 = dynamic_cast<AssignStmt*>(p.body->stmts[0].get());
    REQUIRE(s0 != nullptr);
    REQUIRE(s0->target == "x");

    auto* s1 = dynamic_cast<AssignStmt*>(p.body->stmts[1].get());
    REQUIRE(s1 != nullptr);
    REQUIRE(s1->target == "y");
    auto* s1Expr = dynamic_cast<BinaryExpr*>(s1->expr.get());
    REQUIRE(s1Expr != nullptr);
    REQUIRE(s1Expr->op == TokenType::PLUS);

    auto* s2 = dynamic_cast<OutputStmt*>(p.body->stmts[2].get());
    REQUIRE(s2 != nullptr);

    REQUIRE(p.inputs.size() == 2);
    REQUIRE(p.inputs[0] == 10);
    REQUIRE(p.inputs[1] == 20);
}
