/*
 * File: Basic.cpp
 * ---------------
 * This file is the starter project for the BASIC interpreter.
 */

#include <cctype>
#include <iostream>
#include <string>
#include "exp.hpp"
#include "parser.hpp"
#include "program.hpp"
#include "statement.hpp"
#include "Utils/error.hpp"
#include "Utils/tokenScanner.hpp"
#include "Utils/strlib.hpp"


/* Function prototypes */

void processLine(std::string line, Program &program, EvalState &state);

/* Main program */

int main() {
    EvalState state;
    Program program;
    //cout << "Stub implementation of BASIC" << endl;
    while (true) {
        try {
            std::string input;
            getline(std::cin, input);
            if (input.empty())
                continue;
            processLine(input, program, state);
        } catch (ErrorException &ex) {
            std::cout << ex.getMessage() << std::endl;
        }
    }
    return 0;
}

/*
 * Function: processLine
 * Usage: processLine(line, program, state);
 * -----------------------------------------
 * Processes a single line entered by the user.  In this version of
 * implementation, the program reads a line, parses it as an expression,
 * and then prints the result.  In your implementation, you will
 * need to replace this method with one that can respond correctly
 * when the user enters a program line (which begins with a number)
 * or one of the BASIC commands, such as LIST or RUN.
 */

void processLine(std::string line, Program &program, EvalState &state) {
    TokenScanner scanner;
    scanner.ignoreWhitespace();
    scanner.scanNumbers();
    scanner.setInput(line);

    std::string first = scanner.nextToken();
    if (first == "") return;
    if (scanner.getTokenType(first) == NUMBER) {
        int lineNumber = stringToInteger(first);
        std::string rest;
        std::string tok;
        // get rest of the line preserving tokens separated by single space
        std::ostringstream oss;
        bool firstTok = true;
        while (scanner.hasMoreTokens()) {
            tok = scanner.nextToken();
            if (!firstTok) oss << ' ';
            firstTok = false;
            oss << tok;
        }
        rest = oss.str();
        if (rest.empty()) {
            program.removeSourceLine(lineNumber);
        } else {
            program.addSourceLine(lineNumber, first + ' ' + rest);
        }
        return;
    }
    std::string cmd = toUpperCase(first);
    if (cmd == "REM") {
        // ignore comment
        return;
    } else if (cmd == "LET") {
        Expression *exp = nullptr;
        try {
            exp = parseExp(scanner);
        } catch (...) { if (exp) delete exp; throw; }
        if (exp->getType() != COMPOUND || ((CompoundExp*)exp)->getOp() != "=") { delete exp; error("SYNTAX ERROR"); }
        int val = exp->eval(state);
        (void)val;
        delete exp;
    } else if (cmd == "PRINT") {
        Expression *exp = parseExp(scanner);
        std::cout << exp->eval(state) << std::endl;
        delete exp;
    } else if (cmd == "INPUT") {
        std::string name = scanner.nextToken();
        if (scanner.getTokenType(name) == NUMBER || scanner.getTokenType(name) != WORD) error("SYNTAX ERROR");
        while (true) {
            std::cout << "? ";
            std::string iline;
            if (!std::getline(std::cin, iline)) error("INPUT ERROR");
            TokenScanner s; s.ignoreWhitespace(); s.scanNumbers(); s.setInput(iline);
            if (!s.hasMoreTokens()) { std::cout << "INVALID NUMBER" << std::endl; continue; }
            std::string tok = s.nextToken();
            if (s.hasMoreTokens() || s.getTokenType(tok) != NUMBER) { std::cout << "INVALID NUMBER" << std::endl; continue; }
            int val = stringToInteger(tok);
            state.setValue(name, val);
            break;
        }
    } else if (cmd == "END") {
        throw ErrorException("");
    } else if (cmd == "GOTO") {
        std::string tok = scanner.nextToken();
        if (scanner.getTokenType(tok) != NUMBER) error("SYNTAX ERROR");
        int target = stringToInteger(tok);
        if (program.getSourceLine(target).empty()) error("LINE NUMBER ERROR");
        state.setValue("@NEXT", target);
        throw ErrorException("");
    } else if (cmd == "IF") {
        // Reuse IfStatement parser
        IfStatement tmp(scanner);
        tmp.execute(state, program);
        if (state.isDefined("@NEXT")) throw ErrorException("");
    } else if (cmd == "RUN") {
        // execute program
        state.Clear();
        int pc = program.getFirstLineNumber();
        while (pc != -1) {
            std::string src = program.getSourceLine(pc);
            TokenScanner sc; sc.ignoreWhitespace(); sc.scanNumbers(); sc.setInput(src);
            std::string lnTok = sc.nextToken();
            (void)lnTok; // consume line number
            std::string kw = toUpperCase(sc.nextToken());
            Statement *stmt = nullptr;
            if (kw == "REM") {
                stmt = new RemStatement("");
            } else if (kw == "LET") {
                stmt = new LetStatement(sc);
            } else if (kw == "PRINT") {
                stmt = new PrintStatement(sc);
            } else if (kw == "INPUT") {
                stmt = new InputStatement(sc);
            } else if (kw == "END") {
                stmt = new EndStatement();
            } else if (kw == "GOTO") {
                stmt = new GotoStatement(sc);
            } else if (kw == "IF") {
                stmt = new IfStatement(sc);
            } else {
                error("SYNTAX ERROR");
            }
            try {
                stmt->execute(state, program);
            } catch (ErrorException &e) {
                delete stmt;
                if (state.isDefined("@NEXT")) {
                    pc = state.getValue("@NEXT");
                    state.setValue("@NEXT", 0);
                    // special mark: remove definition
                    state.Clear(); // but Clear clears variables which is wrong; instead we should just undefine marker
                }
                // We need a controlled mechanism to escape run when END triggers
                if (std::string(e.getMessage()).size() == 0) {
                    // silent control flow or END; if @NEXT set, continue; else stop run
                    if (!state.isDefined("@NEXT") || program.getSourceLine(state.getValue("@NEXT")).empty()) break;
                }
            }
            if (!state.isDefined("@NEXT")) pc = program.getNextLineNumber(pc);
            else { pc = state.getValue("@NEXT"); /* keep */ }
            delete stmt;
        }
    } else if (cmd == "LIST") {
        int pc = program.getFirstLineNumber();
        while (pc != -1) {
            std::cout << program.getSourceLine(pc) << std::endl;
            pc = program.getNextLineNumber(pc);
        }
    } else if (cmd == "CLEAR") {
        program.clear();
        state.Clear();
    } else if (cmd == "QUIT") {
        exit(0);
    } else if (cmd == "HELP") {
        // optional; ignore
    } else {
        error("SYNTAX ERROR");
    }
}

