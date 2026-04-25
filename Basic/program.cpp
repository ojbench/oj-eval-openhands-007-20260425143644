/*
 * File: program.cpp
 * -----------------
 * This file is a stub implementation of the program.h interface
 * in which none of the methods do anything beyond returning a
 * value of the correct type.  Your job is to fill in the bodies
 * of each of these methods with an implementation that satisfies
 * the performance guarantees specified in the assignment.
 */

#include "program.hpp"
#include "statement.hpp"
#include "Utils/error.hpp"


Program::Program() = default;

Program::~Program() {
    for (auto &p : stmts) delete p.second;
}

void Program::clear() {
    for (auto &p : stmts) delete p.second;
    stmts.clear();
    src.clear();
}

void Program::addSourceLine(int lineNumber, const std::string &line) {
    // replace or insert source line
    auto it = src.find(lineNumber);
    if (it != src.end()) {
        it->second = line;
        // replacing invalidates any parsed statement
        auto sit = stmts.find(lineNumber);
        if (sit != stmts.end()) {
            delete sit->second;
            stmts.erase(sit);
        }
    } else {
        src.emplace(lineNumber, line);
    }
}

void Program::removeSourceLine(int lineNumber) {
    auto it = src.find(lineNumber);
    if (it != src.end()) src.erase(it);
    auto sit = stmts.find(lineNumber);
    if (sit != stmts.end()) {
        delete sit->second;
        stmts.erase(sit);
    }
}

std::string Program::getSourceLine(int lineNumber) {
    auto it = src.find(lineNumber);
    if (it == src.end()) return "";
    return it->second;
}

void Program::setParsedStatement(int lineNumber, Statement *stmt) {
    auto it = src.find(lineNumber);
    if (it == src.end()) error("LINE NUMBER ERROR");
    auto sit = stmts.find(lineNumber);
    if (sit != stmts.end()) {
        delete sit->second;
        sit->second = stmt;
    } else {
        stmts.emplace(lineNumber, stmt);
    }
}

Statement *Program::getParsedStatement(int lineNumber) {
    auto it = stmts.find(lineNumber);
    if (it == stmts.end()) return nullptr;
    return it->second;
}

int Program::getFirstLineNumber() {
    if (src.empty()) return -1;
    return src.begin()->first;
}

int Program::getNextLineNumber(int lineNumber) {
    auto it = src.upper_bound(lineNumber);
    if (it == src.end()) return -1;
    return it->first;
}

//more func to add
//todo


