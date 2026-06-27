#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>
#include <map>

using namespace std;

// Проверка скобок (), [] в строке; ошибки пишет в errors[lineNum]
bool checkBrackets(const string& s, int lineNum, map<int, vector<string>>& errors);

// Проверка баланса {} по всему файлу; ошибки пишет в errors[номер строки]
bool checkBrackets(const vector<string>& lines, map<int, vector<string>>& errors);

// Проверка корректного использования case, break, do..while
bool checkCaseBreak(const vector<string>& lines, map<int, vector<string>>& errors);

// Проверка использования необъявленных переменных, массивов, указателей
bool checkUndeclared(const vector<string>& lines, map<int, vector<string>>& errors);

// Проверка числовых литералов на лишние точки (3.4.5 — ошибка)
bool checkLiterals(const vector<string>& lines, map<int, vector<string>>& errors);

// Проверяет, является ли строка арифметическим выражением
bool isArithmeticExpression(const string& s);

// Определяет метку (класс) токена
int getTokenLabel(const string& w, const map<int, vector<string>>& tokens_map);

#endif
