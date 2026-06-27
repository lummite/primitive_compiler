#ifndef EDITOR_H
#define EDITOR_H

#include <string>
#include <vector>
using namespace std;

// Узел символа: N — позиция (1-based), S — символ как строка
struct CharNode {
    unsigned  N;
    string    S;
    CharNode* next;
    CharNode(unsigned n, char c) : N(n), S(1, c), next(nullptr) {}
};

// Узел строки: N — номер строки, chars — связный список символов
struct LineNode {
    unsigned  N;
    CharNode* chars;
    LineNode* next;
    explicit LineNode(unsigned n) : N(n), chars(nullptr), next(nullptr) {}
};

void editCode(vector<string>& codeLines);

#endif
