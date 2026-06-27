#include "parser.h"
#include <cctype>
#include <algorithm>
#include <iostream>
#include <set>

// Проверка скобок (), [] в одной строке; ошибки пишет в errors[lineNum].
// Фигурные скобки {} проверяются только на уровне всего файла (перегрузка ниже),
// поскольку блоки в C открываются и закрываются на разных строках.
bool checkBrackets(const string& s, int lineNum, map<int, vector<string>>& errors) {
    int round = 0, square = 0;
    bool ok = true;
    for (char c : s) {
        if      (c == '(') round++;
        else if (c == ')') { round--;  if (round  < 0) { errors[lineNum].push_back("Error: unexpected ')'");  round = 0;  ok = false; } }
        else if (c == '[') square++;
        else if (c == ']') { square--; if (square < 0) { errors[lineNum].push_back("Error: unexpected ']'"); square = 0; ok = false; } }
    }
    if (round  != 0) { errors[lineNum].push_back("Error: unmatched '('");  ok = false; }
    if (square != 0) { errors[lineNum].push_back("Error: unmatched '['");  ok = false; }
    return ok;
}

// Проверка баланса {} по всему файлу (блоки многострочные).
// Использует стек с отступами: } с отступом d сначала «вытаскивает» все
// незакрытые { с отступом > d (они ошибочны), затем закрывает ближайшую
// { с отступом ≤ d. Это позволяет точно указать строку незакрытой скобки.
bool checkBrackets(const vector<string>& lines, map<int, vector<string>>& errors) {
    bool ok = true;
    // стек пар (номер строки, отступ строки)
    vector<pair<int,int>> openStack;

    auto lineIndent = [](const string& s) {
        int ind = 0;
        for (char c : s) { if (c == ' ') ind++; else if (c == '\t') ind += 4; else break; }
        return ind;
    };

    for (int ln = 0; ln < (int)lines.size(); ln++) {
        int indent = lineIndent(lines[ln]);
        for (char c : lines[ln]) {
            if (c == '{') {
                openStack.push_back({ln, indent});
            } else if (c == '}') {
                if (openStack.empty()) {
                    errors[ln].push_back("Error: unexpected '}' (no matching '{')");
                    ok = false;
                } else {
                    // все { с отступом глубже текущего } остались незакрытыми
                    while (!openStack.empty() && openStack.back().second > indent) {
                        errors[openStack.back().first].push_back("Error: unclosed '{'");
                        openStack.pop_back();
                        ok = false;
                    }
                    if (!openStack.empty()) {
                        openStack.pop_back(); // нормальное закрытие
                    } else {
                        errors[ln].push_back("Error: unexpected '}' (no matching '{')");
                        ok = false;
                    }
                }
            }
        }
    }
    for (auto& p : openStack) {
        errors[p.first].push_back("Error: unclosed '{'");
        ok = false;
    }
    return ok;
}

// Вспомогательная функция: разбивает строку на слова и односимвольные токены.
static vector<string> splitWords(const string& s) {
    vector<string> tokens;
    string word;
    for (char c : s) {
        if (isalnum((unsigned char)c) || c == '_') {
            word += c;
        } else {
            if (!word.empty()) { tokens.push_back(word); word.clear(); }
            if (!isspace((unsigned char)c)) tokens.push_back(string(1, c));
        }
    }
    if (!word.empty()) tokens.push_back(word);
    return tokens;
}

// Проверка корректного расположения case, break и конструкции do..while.
// Отслеживает контекст блоков: switch, loop или просто block.
bool checkCaseBreak(const vector<string>& lines, map<int, vector<string>>& errors) {
    bool ok = true;
    vector<string> context;   // стек контекстов блоков
    string pending = "block"; // контекст для ближайшего '{'
    bool awaitingWhile = false;
    int doLine = -1;

    for (int ln = 0; ln < (int)lines.size(); ln++) {
        vector<string> toks = splitWords(lines[ln]);
        for (const string& t : toks) {
            if      (t == "switch") { pending = "switch"; }
            else if (t == "for")   { pending = "loop"; }
            else if (t == "do")    { pending = "loop"; awaitingWhile = true; doLine = ln; }
            else if (t == "while") {
                if (awaitingWhile) awaitingWhile = false; // do..while: while закрывает do
                else               pending = "loop";
            }
            else if (t == "{") { context.push_back(pending); pending = "block"; }
            else if (t == "}") { if (!context.empty()) context.pop_back(); }
            else if (t == "case") {
                bool inSwitch = false;
                for (const auto& c : context) if (c == "switch") { inSwitch = true; break; }
                if (!inSwitch) {
                    errors[ln].push_back("Error: 'case' outside switch");
                    ok = false;
                }
            }
            else if (t == "break") {
                bool valid = false;
                for (const auto& c : context) if (c == "switch" || c == "loop") { valid = true; break; }
                if (!valid) {
                    errors[ln].push_back("Error: 'break' outside loop or switch");
                    ok = false;
                }
            }
        }
    }
    if (awaitingWhile) {
        errors[doLine >= 0 ? doLine : (int)lines.size() - 1].push_back("Error: 'do' without matching 'while'");
        ok = false;
    }
    return ok;
}

// Проверка использования необъявленных переменных, массивов и указателей.
// Первый проход: собирает объявленные имена (строки вида: [модификатор] тип [*] имя ...).
// Второй проход: для строк с присваиванием проверяет, что левая часть была объявлена.
bool checkUndeclared(const vector<string>& lines, map<int, vector<string>>& errors) {
    bool ok = true;
    set<string> declared;

    const set<string> typeKw  = { "int","float","double","char","long","short",
                                   "unsigned","signed","void","bool","auto","string" };
    const set<string> modKw   = { "const","static","extern","register","volatile" };
    const set<string> ctrlKw  = { "if","else","while","for","do","switch","case",
                                   "break","continue","return","default","goto",
                                   "printf","scanf" };

    for (int ln = 0; ln < (int)lines.size(); ln++) {
        vector<string> toks = splitWords(lines[ln]);
        if (toks.empty() || toks[0] == "#") continue;

        size_t i = 0;
        while (i < toks.size() && modKw.count(toks[i])) i++; // пропускаем модификаторы

        if (i < toks.size() && typeKw.count(toks[i])) {
            // Строка объявления — собираем имена идентификаторов
            i++; // пропускаем тип
            while (i < toks.size()) {
                while (i < toks.size() && toks[i] == "*") i++; // пропускаем указатель *
                if (i < toks.size() && (isalpha((unsigned char)toks[i][0]) || toks[i][0] == '_'))
                    declared.insert(toks[i]);
                i++;
                while (i < toks.size() && toks[i] != "," && toks[i] != ";") i++;
                if (i >= toks.size() || toks[i] == ";") break;
                i++; // пропускаем запятую (несколько объявлений через запятую)
            }
        } else {
            // Строка выражения — ищем простое присваивание
            bool foundAssign = false;
            for (size_t j = 0; j < toks.size(); j++) {
                if (toks[j] != "=") continue;
                // Пропускаем составные операторы ==, !=, <=, >=, +=, -=, *=, /=
                bool isCompound = (j > 0 && (toks[j-1] == "!" || toks[j-1] == "<" ||
                                              toks[j-1] == ">" || toks[j-1] == "=" ||
                                              toks[j-1] == "+" || toks[j-1] == "-" ||
                                              toks[j-1] == "*" || toks[j-1] == "/"))
                                || (j+1 < toks.size() && toks[j+1] == "=");
                if (isCompound) continue;

                foundAssign = true;
                // Определяем имя идентификатора слева от '='
                string name = (j > 0) ? toks[j-1] : "";
                if (name == "]") { // arr[i] = ...: ищем имя перед '['
                    for (int k = (int)j-1; k >= 0; k--) {
                        if (toks[k] == "[" && k > 0) { name = toks[k-1]; break; }
                    }
                }
                if ((isalpha((unsigned char)name[0]) || name[0] == '_') && !typeKw.count(name)) {
                    if (!declared.count(name)) {
                        errors[ln].push_back("Error: '" + name + "' undeclared");
                        ok = false;
                    }
                }
                break; // проверяем только первое присваивание в строке
            }

            // Использование идентификатора без присваивания: l1; b--; и т.п.
            if (!foundAssign && !toks.empty()) {
                const string& first = toks[0];
                bool isFuncCall = (toks.size() >= 2 && toks[1] == "(");
                if (!isFuncCall
                    && (isalpha((unsigned char)first[0]) || first[0] == '_')
                    && !typeKw.count(first) && !ctrlKw.count(first)
                    && !declared.count(first)) {
                    errors[ln].push_back("Error: '" + first + "' undeclared");
                    ok = false;
                }
            }
        }
    }
    return ok;
}

// Проверка числовых литералов: если в числе больше одной точки (3.4.5) — ошибка.
// Считаем точки только пока идём по цифрам; буква или пробел сбрасывают счётчик.
bool checkLiterals(const vector<string>& lines, map<int, vector<string>>& errors) {
    bool ok = true;
    for (int ln = 0; ln < (int)lines.size(); ln++) {
        const string& s = lines[ln];
        bool inNumber = false;
        int  dots     = 0;
        for (char c : s) {
            if (isdigit((unsigned char)c)) {
                if (!inNumber) { inNumber = true; dots = 0; }
            } else if (c == '.' && inNumber) {
                dots++;
                if (dots > 1) {
                    errors[ln].push_back("Error: invalid numeric literal (multiple dots)");
                    ok = false;
                    break;
                }
            } else {
                inNumber = false;
                dots     = 0;
            }
        }
    }
    return ok;
}

bool isArithmeticExpression(const string& s) { // ??????? ?????????, ???????? ?? ?????? ?????????? ???????? ??????????
    if (s.empty()) return false;

    // ???? ???? '=', ????????? ?? ????? ????? (??????????) ? ?????? (?????????)
    // ???? ????????? '=', ????????? '==', '>=', '<=', '!='
    size_t eqPos = string::npos;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '=' ) {
            bool prevSpecial = (i > 0 && (s[i-1] == '!' || s[i-1] == '<' || s[i-1] == '>' || s[i-1] == '='));
            bool nextEq      = (i + 1 < s.size() && s[i+1] == '=');
            if (!prevSpecial && !nextEq) {
                eqPos = i;
                break;
            }
        }
    }

    // ??????????, ????? ????? ????????? ? ???? ???? '=', ???? ?????? ?????
    string expr = (eqPos != string::npos) ? s.substr(eqPos + 1) : s;

    const string singleOps = "+-*/";
    const string twoCharOps[] = {"==", "!=", ">=", "<=", "&&", "||"};

    bool hasOperator = false; // ???? ??????? ?????????
    bool hasOperand  = false; // ???? ??????? ????????
    int  balance     = 0;     // ??????? ??????

    for (size_t i = 0; i < expr.size(); i++) {
        char c = expr[i];

        // 1. ??????? ??????????
        if (isspace(c)) continue;

        // 2. ??????
        if (c == '(') { balance++; continue; }
        if (c == ')') { balance--; continue; }

        // 3. ?????????????? ?????????
        if (i + 1 < expr.size()) {
            string two = string(1, c) + expr[i + 1];
            for (const string& op : twoCharOps) {
                if (two == op) {
                    hasOperator = true;
                    i++; // ?????????? ?????? ?????? ?????????
                    goto next_iter;
                }
            }
        }

        // 4. ?????????????? ?????????
        if (singleOps.find(c) != string::npos) {
            hasOperator = true;
            continue;
        }

        // 5. ???????? ???????
        if (isdigit(c) ||                                    // ?????????? ? ?????
            ((c == '+' || c == '-') &&                       // ??? ?????????? ?? ?????
             i + 1 < expr.size() && isdigit(expr[i + 1]))) { // ?? ??????? ??????????? ??? ?????

            hasOperand = true; // ????? ???????

            size_t j = i + 1; // ???????? ?????? ????? ????? ??????? ???????

            // ????? ?????
            while (j < expr.size() && isdigit(expr[j])) j++; // ?????? ?????

            // ??????? ?????
            if (j < expr.size() && expr[j] == '.' &&           // ???? ?????
                j + 1 < expr.size() && isdigit(expr[j + 1])) { // ? ?? ??? ?????
                j++;                                            // ?????????? ?????
                while (j < expr.size() && isdigit(expr[j])) j++; // ?????? ??????? ?????
            }

            // ??????? ?????
            if (j < expr.size() &&
                (expr[j] == 'f' || expr[j] == 'F' ||
                 expr[j] == 'l' || expr[j] == 'L')) {
                j++; // ?????????? ???????
            }
            i = j - 1;
            continue;
        }

        if (c == ';') continue;

        // 6. ????? ?????? ?????? ? ??????
        return false;

        next_iter:;
    }

    // 7. ????????? ????????
    if (balance != 0) return false;  // ?????? ?????? ???? ??????????????
    if (!hasOperator) return false;  // ?????? ???? ???? ?? ???? ????????
    if (!hasOperand) return false;   // ?????? ???? ???? ?? ???? ?????

    return true; // ?? ????????? ? ??? ???????? ?????????
}

// ??????????? ????? (?????????) ??????
int getTokenLabel(const string& w, const map<int, vector<string>>& tokens_map) {
    if (w.empty()) return 0;

    // ???????? ?? ?????????? ? ????????????? ????????? ???????? ????
    for (const auto& [code, words] : tokens_map)
        if (find(words.begin(), words.end(), w) != words.end())
            return code;

    // ???? ????? 0, ?????? ????? ?? ?? ????????????? ?????? ???????? ????
    if (isalpha(static_cast<unsigned char>(w[0])) || w[0] == '_') {
        return 2; // ????? ? ????? 2 (??????????)
    } else if (isdigit(static_cast<unsigned char>(w[0])) ||
               ((w[0] == '-' || w[0] == '+') && w.size() > 1 && isdigit(static_cast<unsigned char>(w[1])))) {
        return 3; // ????? ? ????? 3 (?????????)
    } else if (w[0] == '"' && w[w.length() - 1] == '"') {
        return 6; // ????????? ??????? ? ????? 6
    }

    return 7; // ?? ?????????? ? ????? 7
}
