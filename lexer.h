#ifndef LEXER_H
#define LEXER_H

#include <string>
#include <vector>
#include <map>

using namespace std;

// Таблица токенов: метка -> список ключевых слов
extern const map<int, vector<string>> tokens_map;

// Таблица названий меток
extern const map<int, string> tokens_name;

// Дробление строки на слова (токены)
vector<string> string_splitting(const string& line);

#endif
