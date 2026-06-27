#include "lexer.h"
#include <cctype>

// �������� ������ � �������� (����� - �������� ����� �� ���� �����)
const map<int, vector<string>> tokens_map = {
    {1, {
        "#include",
        "auto", "break", "case", "char", "const",
        "continue", "default", "do", "double", "else",
        "enum", "extern", "float", "for", "goto",
        "if", "inline", "int", "long", "register",
        "restrict", "return", "short", "signed", "sizeof",
        "static", "struct", "switch", "typedef", "union",
        "unsigned", "void", "volatile", "while",
        "_Alignas", "_Alignof", "_Atomic", "_Bool",
        "_Complex", "_Generic", "_Imaginary",
        "_Noreturn", "_Static_assert", "_Thread_local",
        "printf", "scanf"
    }},

    {4, { // ���������
        "+", "-", "*", "/", "=", // ��������������
        "==", "!=", ">", "<", ">=", "<=", // ���������
        "++", "--", //��������� � ���������
        "!", "&&", "||", "^", // ����������
        "+=", "-=", "*=", "/=", "%=", "->", "&", "." // ��������� ��������� ������������
    }},

    {5, { // �����������
        ";", ",", "(", ")", "{", "}", "[", "]",
    }}
};

const map<int, string> tokens_name = {
    {1, "function words"},
    {2, "variables"},
    {3, "constants"},
    {4, "operators"},
    {5, "delimiters"},
    {6, "text literals"},
    {7, "Unknown type"},
};

// ������� ��������� ������ �� ����� (�������) ��� �� ����������� ���������
vector<string> string_splitting(const string& line) {
    const string separators = ";,(){}[]+-*/=<>!.&";
    vector<string> tokens;
    string current_token;

    // Сбрасывает накопленный токен в список
    auto flush = [&]() {
        if (!current_token.empty()) {
            tokens.push_back(current_token);
            current_token.clear();
        }
    };

    for (size_t i = 0; i < line.size(); i++) {

        char c = line[i];

        if (isspace(c)) { flush(); continue; }

        // ��������� �� ������� �������������� ����������
        if (i + 1 < line.size()) {
            string two = string(1, c) + line[i + 1];

            if (two == "==" || two == "!=" || two == ">=" || two == "<=" ||
                two == "++" || two == "--" ||
                two == "+=" || two == "-=" || two == "*=" || two == "/=" || two == "%=" || two == "->") {

                flush();
                tokens.push_back(two);
                i++;
                continue;
            }
        }

        // ��������� �� ������� ���������� �������� ( ������ ���� "text" )
        if (c == '"') {
            current_token += c;
            for (int j = i + 1; j < (int)line.size(); j++) {
                i++;
                current_token += line[j];
                if (line[j] == '"') { flush(); break; }
            }
            continue;
        }

        if (isdigit(c) || ((c == '+' || c == '-') && i + 1 < line.size() && isdigit(line[i + 1]))) {

            string number;
            size_t j = i;

            if (c == '+' || c == '-') { number += c; j++; }

            while (j < line.size() && isdigit(line[j])) { number += line[j]; j++; }

            // ������� �����
            if (j < line.size() && line[j] == '.' && j + 1 < line.size() && isdigit(line[j + 1])) {
                number += '.'; j++;
                while (j < line.size() && isdigit(line[j])) { number += line[j]; j++; }
            }

            // ������� f/F/l/L
            if (j < line.size() && (line[j] == 'f' || line[j] == 'F' || line[j] == 'l' || line[j] == 'L'))
                number += line[j++];

            flush();
            tokens.push_back(number);
            i = j - 1;
            continue;
        }

        // ��������� �� ������� ���������� "�����������"
        if (separators.find(c) != string::npos) {
            flush();
            tokens.push_back(string(1, c));
            continue;
        }

        current_token += c;
    }

    flush();
    return tokens;
}
