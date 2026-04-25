/*
 * File: statement.h
 * -----------------
 * This file defines the Statement abstract type.  In
 * the finished version, this file will also specify subclasses
 * for each of the statement types.  As you design your own
 * version of this class, you should pay careful attention to
 * the exp.h interface, which is an excellent model for
 * the Statement class hierarchy.
 */

#ifndef _statement_h
#define _statement_h

#include <string>
#include <sstream>
#include "evalstate.hpp"
#include "exp.hpp"
#include "Utils/tokenScanner.hpp"
#include "program.hpp"
#include "parser.hpp"
#include "Utils/error.hpp"
#include "Utils/strlib.hpp"

class Program;

/*
 * Class: Statement
 * ----------------
 * This class is used to represent a statement in a program.
 * The model for this class is Expression in the exp.h interface.
 * Like Expression, Statement is an abstract class with subclasses
 * for each of the statement and command types required for the
 * BASIC interpreter.
 */

class Statement {

public:

/*
 * Constructor: Statement
 * ----------------------
 * The base class constructor is empty.  Each subclass must provide
 * its own constructor.
 */

    Statement();

/*
 * Destructor: ~Statement
 * Usage: delete stmt;
 * -------------------
 * The destructor deallocates the storage for this expression.
 * It must be declared virtual to ensure that the correct subclass
 * destructor is called when deleting a statement.
 */

    virtual ~Statement();

/*
 * Method: execute
 * Usage: stmt->execute(state);
 * ----------------------------
 * This method executes a BASIC statement.  Each of the subclasses
 * defines its own execute method that implements the necessary
 * operations.  As was true for the expression evaluator, this
 * method takes an EvalState object for looking up variables or
 * controlling the operation of the interpreter.
 */

    virtual void execute(EvalState &state, Program &program) = 0;

};


/*
 * The remainder of this file must consists of subclass
 * definitions for the individual statement forms.  Each of
 * those subclasses must define a constructor that parses a
 * statement from a scanner and a method called execute,
 * which executes that statement.  If the private data for
 * a subclass includes data allocated on the heap (such as
 * an Expression object), the class implementation must also
 * specify its own destructor method to free that memory.
 */

class RemStatement : public Statement {
public:
    explicit RemStatement(const std::string &rest) : text(rest) {}
    void execute(EvalState &state, Program &program) override { (void)state; (void)program; }
private:
    std::string text;
};

class LetStatement : public Statement {
public:
    explicit LetStatement(TokenScanner &scanner) {
        Expression *exp = parseExp(scanner);
        if (exp->getType() != COMPOUND || ((CompoundExp*)exp)->getOp() != "=") {
            delete exp;
            error("SYNTAX ERROR");
        }
        assign = (CompoundExp*)exp;
    }
    ~LetStatement() override { delete assign; }
    void execute(EvalState &state, Program &program) override {
        (void)program;
        assign->eval(state);
    }
private:
    CompoundExp *assign{nullptr};
};

class PrintStatement : public Statement {
public:
    explicit PrintStatement(TokenScanner &scanner) { exp = parseExp(scanner); }
    ~PrintStatement() override { delete exp; }
    void execute(EvalState &state, Program &program) override {
        (void)program;
        std::cout << exp->eval(state) << std::endl;
    }
private:
    Expression *exp{nullptr};
};

class InputStatement : public Statement {
public:
    explicit InputStatement(TokenScanner &scanner) {
        std::string name = scanner.nextToken();
        if (scanner.getTokenType(name) == NUMBER) {
            // numeric names treated as numbers first => allowed only as identifier token
            // Here NUMBER means not identifier
            error("SYNTAX ERROR");
        }
        if (scanner.getTokenType(name) != WORD) error("SYNTAX ERROR");
        var = name;
    }
    void execute(EvalState &state, Program &program) override {
        (void)program;
        while (true) {
            std::cout << "? ";
            std::string line;
            if (!std::getline(std::cin, line)) { error("INPUT ERROR"); }
            TokenScanner s; s.ignoreWhitespace(); s.scanNumbers(); s.setInput(line);
            if (!s.hasMoreTokens()) { std::cout << "INVALID NUMBER" << std::endl; continue; }
            std::string tok = s.nextToken();
            if (s.hasMoreTokens() || s.getTokenType(tok) != NUMBER) {
                std::cout << "INVALID NUMBER" << std::endl; continue;
            }
            int val = stringToInteger(tok);
            state.setValue(var, val);
            break;
        }
    }
private:
    std::string var;
};

class EndStatement : public Statement {
public:
    void execute(EvalState &state, Program &program) override {
        (void)state; (void)program;
        throw ErrorException("");
    }
};

class GotoStatement : public Statement {
public:
    explicit GotoStatement(TokenScanner &scanner) {
        std::string tok = scanner.nextToken();
        if (scanner.getTokenType(tok) != NUMBER) error("SYNTAX ERROR");
        target = stringToInteger(tok);
    }
    void execute(EvalState &state, Program &program) override {
        (void)state;
        if (program.getSourceLine(target).empty()) error("LINE NUMBER ERROR");
        // hijack via EvalState: store next line number in a special variable
        state.setValue("@NEXT", target);
    }
private:
    int target{0};
};

class IfStatement : public Statement {
public:
    explicit IfStatement(TokenScanner &scanner) {
        // parse: <exp> <op> <exp> THEN <number>
        // Read left exp until operator
        // We'll get tokens and rebuild a scanner for each exp separated by op and THEN
        scanner.addOperator("<=");
        scanner.addOperator(">=");
        scanner.addOperator("<");
        scanner.addOperator(">");
        scanner.addOperator("=");
        // Read left expression tokens up to an operator token among {=,<,>}
        TokenScanner leftScan; leftScan.ignoreWhitespace(); leftScan.scanNumbers();
        std::ostringstream leftbuf;
        // We'll peek tokens from scanner
        std::string tok;
        // collect until operator
        while (true) {
            tok = scanner.nextToken();
            if (tok == "=" || tok == "<" || tok == ">") break;
            if (tok == "") error("SYNTAX ERROR");
            if (!leftbuf.str().empty()) leftbuf << ' ';
            leftbuf << tok;
        }
        op = tok;
        // read right expression until THEN
        std::ostringstream rightbuf;
        while (true) {
            tok = scanner.nextToken();
            if (equalsIgnoreCase(tok, "THEN")) break;
            if (tok == "") error("SYNTAX ERROR");
            if (!rightbuf.str().empty()) rightbuf << ' ';
            rightbuf << tok;
        }
        std::string lineTok = scanner.nextToken();
        if (scanner.getTokenType(lineTok) != NUMBER) error("SYNTAX ERROR");
        target = stringToInteger(lineTok);
        leftScan.setInput(leftbuf.str()); leftScan.ignoreWhitespace(); leftScan.scanNumbers();
        TokenScanner rightScan; rightScan.ignoreWhitespace(); rightScan.scanNumbers(); rightScan.setInput(rightbuf.str());
        left = parseExp(leftScan);
        right = parseExp(rightScan);
    }
    ~IfStatement() override { delete left; delete right; }
    void execute(EvalState &state, Program &program) override {
        (void)program;
        int lv = left->eval(state);
        int rv = right->eval(state);
        bool cond = false;
        if (op == "=") cond = (lv == rv);
        else if (op == "<") cond = (lv < rv);
        else if (op == ">") cond = (lv > rv);
        if (cond) state.setValue("@NEXT", target);
    }
private:
    std::string op; int target{0};
    Expression *left{nullptr};
    Expression *right{nullptr};
};

#endif
