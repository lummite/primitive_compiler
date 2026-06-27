#include "editor.h"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <vector>

// ─────────────────────────────────────────────
//  Вспомогательные операции над списком символов
// ─────────────────────────────────────────────

static CharNode* buildCharList(const string& s) {
    CharNode* head = nullptr;
    CharNode* tail = nullptr;
    for (unsigned i = 0; i < (unsigned)s.size(); i++) {
        CharNode* node = new CharNode(i + 1, s[i]);
        if (!tail) head = tail = node;
        else { tail->next = node; tail = node; }
    }
    return head;
}

static string charListToString(CharNode* head) {
    string result;
    for (CharNode* p = head; p; p = p->next) result += p->S;
    return result;
}

static void freeCharList(CharNode* head) {
    while (head) { CharNode* t = head->next; delete head; head = t; }
}

static void renumberChars(CharNode* head) {
    unsigned i = 1;
    for (CharNode* p = head; p; p = p->next) p->N = i++;
}

static unsigned charListLen(CharNode* head) {
    unsigned n = 0;
    for (CharNode* p = head; p; p = p->next) n++;
    return n;
}

static void printCharList(CharNode* head) {
    for (CharNode* p = head; p; p = p->next)
        cout << "[" << p->N << ":" << p->S << "]";
    cout << "\n";
}

// Вставка строки str начиная с позиции pos — каждый символ становится отдельным узлом
static bool insertString(CharNode*& head, unsigned pos, const string& str) {
    if (str.empty()) return true;
    unsigned len = charListLen(head);
    if (pos == 0 || pos > len + 1) return false;

    CharNode* strHead = buildCharList(str);
    CharNode* strTail = strHead;
    while (strTail->next) strTail = strTail->next;

    if (pos == 1) { strTail->next = head; head = strHead; }
    else {
        CharNode* p = head;
        for (unsigned i = 1; i < pos - 1; i++) p = p->next;
        strTail->next = p->next;
        p->next = strHead;
    }
    renumberChars(head);
    return true;
}

// Удаление символа на позиции pos (1-based)
static bool deleteChar(CharNode*& head, unsigned pos) {
    unsigned len = charListLen(head);
    if (!head || pos == 0 || pos > len) return false;
    if (pos == 1) { CharNode* t = head; head = head->next; delete t; }
    else {
        CharNode* p = head;
        for (unsigned i = 1; i < pos - 1; i++) p = p->next;
        CharNode* t = p->next;
        p->next = t->next;
        delete t;
    }
    renumberChars(head);
    return true;
}

// Замена символа на позиции pos
static bool changeChar(CharNode* head, unsigned pos, char ch) {
    for (CharNode* p = head; p; p = p->next)
        if (p->N == pos) { p->S = string(1, ch); return true; }
    return false;
}

// ─────────────────────────────────────────────
//  Поиск символа в строке
// ─────────────────────────────────────────────

// Прямой (линейный) поиск — возвращает позицию (1-based) или 0
static unsigned linearSearchChar(CharNode* head, char ch) {
    for (CharNode* p = head; p; p = p->next)
        if (p->S[0] == ch) return p->N;
    return 0;
}

/*
// Дихотомический поиск — строит отсортированную копию и делает бинарный поиск.
// Возвращает позицию в ОТСОРТИРОВАННОМ ряду (1-based) или 0.
// Применим только к данным, допускающим сортировку; показывает шаги поиска.
static unsigned binarySearchChar(CharNode* head, char ch) {
    vector<char> sorted;
    for (CharNode* p = head; p; p = p->next) sorted.push_back(p->S[0]);
    sort(sorted.begin(), sorted.end());

    cout << "  Sorted chars: ";
    for (char c : sorted) cout << c;
    cout << "\n";

    int lo = 0, hi = (int)sorted.size() - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        cout << "  Check pos=" << mid + 1 << " [" << sorted[mid] << "]";
        if (sorted[mid] == ch) { cout << " — match\n"; return (unsigned)mid + 1; }
        else if (sorted[mid] < ch) { cout << " — go right\n"; lo = mid + 1; }
        else                       { cout << " — go left\n";  hi = mid - 1; }
    }
    return 0;
} */

// ─────────────────────────────────────────────
//  Поиск подстроки в строке (только линейный)
// ─────────────────────────────────────────────

// Возвращает позицию начала (1-based) или 0
static unsigned linearSearchSubstr(CharNode* head, const string& sub) {
    if (sub.empty()) return 1;
    string line = charListToString(head);
    size_t pos = line.find(sub);
    return (pos != string::npos) ? (unsigned)pos + 1 : 0;
}

// ─────────────────────────────────────────────
//  Управление списком строк
// ─────────────────────────────────────────────

static LineNode* buildLineList(const vector<string>& lines) {
    LineNode* head = nullptr;
    LineNode* tail = nullptr;
    for (unsigned i = 0; i < (unsigned)lines.size(); i++) {
        LineNode* node = new LineNode(i + 1);
        node->chars = buildCharList(lines[i]);
        if (!tail) head = tail = node;
        else { tail->next = node; tail = node; }
    }
    return head;
}

static void freeLineList(LineNode* head) {
    while (head) {
        freeCharList(head->chars);
        LineNode* t = head->next;
        delete head;
        head = t;
    }
}

static vector<string> lineListToVector(LineNode* head) {
    vector<string> result;
    for (LineNode* p = head; p; p = p->next)
        result.push_back(charListToString(p->chars));
    return result;
}

static void printAllLines(LineNode* head) {
    for (LineNode* p = head; p; p = p->next)
        cout << "  " << p->N << ": " << charListToString(p->chars) << "\n";
}

// ─────────────────────────────────────────────
//  Поиск строки по номеру
// ─────────────────────────────────────────────

// Прямой поиск строки по номеру
static LineNode* linearSearchLine(LineNode* head, unsigned n) {
    for (LineNode* p = head; p; p = p->next)
        if (p->N == n) return p;
    return nullptr;
}

// Дихотомический поиск строки по номеру.
// Строки всегда упорядочены по N, поэтому бинарный поиск применим напрямую.
static LineNode* binarySearchLine(LineNode* head, unsigned n) {
    vector<LineNode*> arr;
    for (LineNode* p = head; p; p = p->next) arr.push_back(p);

    int lo = 0, hi = (int)arr.size() - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        cout << "  Check line N=" << arr[mid]->N << "\n";
        if      (arr[mid]->N == n) return arr[mid];
        else if (arr[mid]->N <  n) lo = mid + 1;
        else                       hi = mid - 1;
    }
    return nullptr;
}

// ─────────────────────────────────────────────
//  Главная функция редактора
// ─────────────────────────────────────────────

void editCode(vector<string>& codeLines) {
    LineNode* lineList = buildLineList(codeLines);

    while (true) {
        cout << "\nCurrent code:\n";
        printAllLines(lineList);

        cout << "\nDo you want to edit? 1-Yes, 2-No: ";
        int choice; cin >> choice; cin.ignore();
        if (choice != 1) break;

        // Выбор метода поиска строки
        cout << "Line search method: 1-Linear  2-Dichotomic: ";
        int method; cin >> method; cin.ignore();

        cout << "Enter line number: ";
        unsigned lineNum; cin >> lineNum; cin.ignore();

        LineNode* target = nullptr;
        if (method == 2) {
            cout << "Dichotomic search steps:\n";
            target = binarySearchLine(lineList, lineNum);
        } else {
            target = linearSearchLine(lineList, lineNum);
        }

        if (!target) { cout << "Line not found.\n"; continue; }

        cout << "Line " << target->N << ": " << charListToString(target->chars) << "\n";
        cout << "Chars: "; printCharList(target->chars);

        cout << "Choose operation:\n"
             << "  1 - Delete character\n"
             << "  2 - Insert character\n"
             << "  3 - Change character\n"
             << "  4 - Search character\n"
             << "  5 - Search substring\n"
             << "Your choice: ";
        int op; cin >> op; cin.ignore();

        if (op == 1) {
            cout << "Position to delete (1-based): ";
            unsigned pos; cin >> pos; cin.ignore();
            if (deleteChar(target->chars, pos))
                cout << "Result: " << charListToString(target->chars) << "\n";
            else
                cout << "Invalid position.\n";

        } else if (op == 2) {
            cout << "Insert before position (1-based, or " << charListLen(target->chars) + 1 << " to append): ";
            unsigned pos; cin >> pos; cin.ignore();
            cout << "String to insert: ";
            string str; getline(cin, str);
            if (insertString(target->chars, pos, str))
                cout << "Result: " << charListToString(target->chars) << "\n";
            else
                cout << "Invalid position.\n";

        } else if (op == 3) {
            cout << "Position to change (1-based): ";
            unsigned pos; cin >> pos; cin.ignore();
            cout << "New character: ";
            char ch; cin >> ch; cin.ignore();
            if (changeChar(target->chars, pos, ch))
                cout << "Result: " << charListToString(target->chars) << "\n";
            else
                cout << "Position not found.\n";

        } else if (op == 4) {
            cout << "Character to search: ";
            char ch; cin >> ch; cin.ignore();

            unsigned linPos = linearSearchChar(target->chars, ch);
            cout << "Linear search:      ";
            if (linPos) cout << "found at position " << linPos << "\n";
            else        cout << "not found\n";

            /*
            cout << "Dichotomic search:\n";
            unsigned binPos = binarySearchChar(target->chars, ch);
            cout << "  Result: ";
            if (binPos) cout << "found (sorted position " << binPos << ")\n";
            else        cout << "not found\n";
                */

        } else if (op == 5) {
            cout << "Substring to search: ";
            string sub; getline(cin, sub);

            unsigned pos = linearSearchSubstr(target->chars, sub);
            cout << "Linear search: ";
            if (pos) cout << "found at position " << pos << "\n";
            else     cout << "not found\n";

        } else {
            cout << "Invalid operation.\n";
        }
    }

    codeLines = lineListToVector(lineList);
    freeLineList(lineList);

    ofstream outFile("output.txt");
    if (!outFile) { cerr << "Error opening output file.\n"; return; }
    for (const auto& line : codeLines) outFile << line << '\n';
    outFile.close();
    cout << "Saved to output.txt\n";
}
