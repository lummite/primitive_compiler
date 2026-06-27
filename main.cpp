#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <iomanip>
#include <regex>

#include "lexer.h"
#include "parser.h"
#include "tree.h"
#include "editor.h"

using namespace std;

// ���������� ���� � �������� �����
const string FILE_PATH = "tu3/input.txt";

// ������ ���� ���������, ������� ������������ � ������������� �����������
void readFile(const string& filename, vector<string>& str_array_of_lines) {
    ifstream file(filename);
    string str;
    const regex single_line("//.*");
    const regex block_comment("/\\*[^*]*\\*+(?:[^/*][^*]*\\*+)*/");

    while (getline(file, str)) {
        str = regex_replace(str, single_line, "");
        str = regex_replace(str, block_comment, "");
        str_array_of_lines.push_back(str);
    }
}

// ������� ������ � ��������, ������������ ������, ������� �������������� ��������� � ������ �������
void processLines(const vector<string>& str_array_of_lines, vector<string>& words,
                  vector<pair<string, B_Tree_Node*>>& expr_trees,
                  map<int, vector<string>>& errors) {

    cout << endl << "Original code with line numbers:" << endl << endl;

    for (int i = 0; i < (int)str_array_of_lines.size(); i++) {
        const string& line = str_array_of_lines[i];
        cout << "\t" << i << " - " << line << endl;

        bool ok = checkBrackets(line, i, errors);

        for (const auto& msg : errors[i]) {
            cout << "\t   \033[1;31m>> " << msg << "\033[0m" << endl;
        }

        if (!ok) continue;

        if (isArithmeticExpression(line)) {
            string exprPart = line;
            for (size_t ei = 0; ei < line.size(); ei++) {
                if (line[ei] == '=') {
                    bool prevSpecial = (ei > 0 && (line[ei-1]=='!' || line[ei-1]=='<' || line[ei-1]=='>' || line[ei-1]=='='));
                    bool nextEq      = (ei + 1 < line.size() && line[ei+1] == '=');
                    if (!prevSpecial && !nextEq) {
                        exprPart = line.substr(ei + 1);
                        break;
                    }
                }
            }
            B_Tree_Node* root = buildExpTree(exprPart);
            expr_trees.push_back({line, root});
        }

        vector<string> line_tokens = string_splitting(line);
        words.insert(words.end(), line_tokens.begin(), line_tokens.end());
    }
}

// ������� ��� ������ �� ���� ����� �������
void printAllWords(const vector<string>& words) {
    cout << "\nThere are all elements from code:\n\n\t";
    for (int i = 0; i < (int)words.size(); i++)
        cout << "[" << words[i] << "]" << (i < (int)words.size() - 1 ? ", " : ".");
}

// ������� ��������� �������������� ��������� � �� �������� �������
void printExpressions(vector<pair<string, B_Tree_Node*>>& expr_trees) {
    for (size_t i = 0; i < expr_trees.size(); i++) {
        auto& p = expr_trees[i];
        cout << "\nExpression " << i + 1 << " found: " << p.first << endl;
        printTree(p.second);
    }
}

// ���������� ����� ������� ������ � ��������� �������
void analyzeTokens(const vector<string>& words, vector<pair<string, int>>& table) {
    for (const string& w : words)
        table.push_back({w, getTokenLabel(w, tokens_map)});
}

// ������� �������: ����� - �����
void printTable(const vector<pair<string, int>>& table) {
    cout << endl << "Table: word - label" << endl;

    cout << "\t-----------------------------------" << endl;

    for (auto& p : table) {
        cout << "\t| " << left << setw(16) << p.first << "| " << left << setw(5) << p.second << "|" << endl;
    }

    cout << "\t-----------------------------------" << endl;
}

// �������� �������, ���������, ������� ��������� � ������� ������ ��������
void printSymbolTree(vector<pair<string, int>> symbol_tree) {
    cout << "The symbol tree:" << endl;

    sort(symbol_tree.begin(), symbol_tree.end());
    symbol_tree.erase(unique(symbol_tree.begin(), symbol_tree.end()), symbol_tree.end());

    cout << "\t----------------------------------------------" << endl;

    for (auto& st : symbol_tree) {
        cout << "\t| " << left << setw(16) << st.first << "| " << left << setw(5) << st.second << "| " << left << setw(18) << tokens_name.at(st.second) << "|" << endl;
    }

    cout << "\t----------------------------------------------" << endl;
}

// -------------------------------------------------------

int main() {

    vector<string> str_array_of_lines;
    vector<string> words;
    vector<pair<string, int>> table;
    vector<pair<string, B_Tree_Node*>> expr_trees;

    map<int, vector<string>> errors;

    /* Чтение файла и файловые проверки */
    readFile(FILE_PATH, str_array_of_lines);
    checkBrackets(str_array_of_lines, errors);
    checkCaseBreak(str_array_of_lines, errors);
    checkUndeclared(str_array_of_lines, errors);
    checkLiterals(str_array_of_lines, errors);

    /* Построчный анализ и таблица токенов */
    processLines(str_array_of_lines, words, expr_trees, errors);
    analyzeTokens(words, table);

    const string SEP = "------------------------------------";

    cout << endl << SEP << endl;
    cout << "Choose an option:" << endl;
    cout << "  1 - Print all words and word-label table" << endl;
    cout << "  2 - Edit code" << endl;
    cout << "  3 - Print all expressions and build trees" << endl;
    cout << SEP << endl;
    cout << "Your choice: ";

    int choice;
    cin >> choice;

    cout << endl << SEP << endl;

    switch (choice) {

        case 1:
            printAllWords(words);
            cout << endl << endl << SEP << endl;
            printTable(table);
            cout << endl << SEP << endl << endl;
            printSymbolTree(table);
            break;

        case 2:
            editCode(str_array_of_lines);
            break;

        case 3:
            printExpressions(expr_trees);
            break;

        default:
            cout << "Unknown option." << endl;
            break;
    }

    cout << endl << SEP << endl;

    return 0;
}
