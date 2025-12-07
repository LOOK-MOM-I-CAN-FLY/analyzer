#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <cstdlib>
#include <stdexcept>
#include <fstream>


// ==========================================
// ЧАСТЬ 1: ОПРЕДЕЛЕНИЕ ТОКЕНОВ
// ==========================================

enum TokenType {
    TOKEN_EOF = 0,
    KW_IF,          // if
    KW_ELSE,        // else
    KW_PRINT,       // print
    LPAREN,         // (
    RPAREN,         // )
    SEMICOLON,      // ;
    OP_LESS,        // <
    OP_EQUAL,       // ==
    INT_LITERAL,    // Целое число I
    UNKNOWN
};

struct Token {
    TokenType type;
    std::string lexeme;
    int value; // Значение для INT_LITERAL

    Token(TokenType t, std::string l, int v = 0) : type(t), lexeme(l), value(v) {}
};

// Для вывода ошибок
std::string tokenTypeToString(TokenType type) {
    switch (type) {
        case KW_IF: return "if";
        case KW_ELSE: return "else";
        case KW_PRINT: return "print";
        case LPAREN: return "(";
        case RPAREN: return ")";
        case SEMICOLON: return ";";
        case OP_LESS: return "<";
        case OP_EQUAL: return "==";
        case INT_LITERAL: return "Integer";
        case TOKEN_EOF: return "EOF";
        default: return "Unknown";
    }
}

// ==========================================
// ЧАСТЬ 2: СКАНЕР (ЛЕКСИЧЕСКИЙ АНАЛИЗАТОР)
// ==========================================

class Lexer {
private:
    std::istream& input;
    char currentChar;

    void advance() {
        if (input.get(currentChar)) {
            // Успешно прочитали
        } else {
            currentChar = EOF;
        }
    }

public:
    Lexer(std::istream& in) : input(in) {
        advance(); // Читаем первый символ
    }

    Token getNextToken() {
        // 1. Пропуск пробелов
        while (currentChar != EOF && std::isspace(currentChar)) {
            advance();
        }

        // 2. Конец файла
        if (currentChar == EOF) {
            return Token(TOKEN_EOF, "");
        }

        // 3. Идентификаторы и Ключевые слова
        if (std::isalpha(currentChar)) {
            std::string text;
            while (std::isalnum(currentChar)) {
                text += currentChar;
                advance();
            }
            if (text == "if") return Token(KW_IF, text);
            if (text == "else") return Token(KW_ELSE, text);
            if (text == "print") return Token(KW_PRINT, text);
            
            // По грамматике переменные запрещены, только ключевые слова.
            // Но мы вернем UNKNOWN, чтобы парсер выдал ошибку.
            throw std::runtime_error("Лексическая ошибка: Неизвестный идентификатор '" + text + "'");
        }

        // 4. Числа (INT_LITERAL)
        if (std::isdigit(currentChar)) {
            std::string numStr;
            while (std::isdigit(currentChar)) {
                numStr += currentChar;
                advance();
            }
            return Token(INT_LITERAL, numStr, std::stoi(numStr));
        }

        // 5. Операторы и символы
        switch (currentChar) {
            case '(': advance(); return Token(LPAREN, "(");
            case ')': advance(); return Token(RPAREN, ")");
            case ';': advance(); return Token(SEMICOLON, ";");
            case '<': advance(); return Token(OP_LESS, "<");
            case '=': 
                advance();
                if (currentChar == '=') {
                    advance();
                    return Token(OP_EQUAL, "==");
                } else {
                    throw std::runtime_error("Лексическая ошибка: Ожидалось '==', найдено '='");
                }
            default:
                std::string err(1, currentChar);
                throw std::runtime_error("Лексическая ошибка: Недопустимый символ '" + err + "'");
        }
    }
};

// ==========================================
// ЧАСТЬ 3 и 4: ПАРСЕР И СЕМАНТИКА
// ==========================================

/*
 Грамматика:
 <программа> ::= <оператор>
 <оператор>  ::= if (<условие>) <operator> [else <operator>] | print (<выражение>) ;
 <условие>   ::= <выражение> < <выражение> | <выражение> == <выражение>
 <выражение> ::= I
*/

class Parser {
private:
    Lexer& lexer;
    Token currentToken;

    // Загрузка следующего токена
    void consume() {
        currentToken = lexer.getNextToken();
    }

    // Проверка типа токена и переход к следующему
    void match(TokenType expected) {
        if (currentToken.type == expected) {
            consume();
        } else {
            throw std::runtime_error("Синтаксическая ошибка: Ожидался " + tokenTypeToString(expected) + 
                                     ", но получен " + tokenTypeToString(currentToken.type) + 
                                     " ('" + currentToken.lexeme + "')");
        }
    }

    // <выражение> ::= I
    // Возвращает значение числа
    int parseExpression() {
        if (currentToken.type == INT_LITERAL) {
            int val = currentToken.value;
            match(INT_LITERAL);
            return val;
        } else {
            throw std::runtime_error("Ошибка в выражении: Ожидалось число");
        }
    }

    // <условие> ::= <выражение> < <выражение> | <выражение> == <выражение>
    // Возвращает true/false (результат сравнения)
    bool parseCondition() {
        int left = parseExpression(); // Получаем левое число

        if (currentToken.type == OP_LESS) {
            match(OP_LESS);
            int right = parseExpression();
            return left < right;
        } else if (currentToken.type == OP_EQUAL) {
            match(OP_EQUAL);
            int right = parseExpression();
            return left == right;
        } else {
            throw std::runtime_error("Ошибка в условии: Ожидался оператор '<' или '=='");
        }
    }

public:
    Parser(Lexer& lex) : lexer(lex), currentToken(TOKEN_EOF, "") {
        consume(); // Загружаем первый токен
    }

    // <программа> ::= <оператор>
    void parseProgram() {
        // Мы пытаемся разобрать столько операторов, сколько есть, пока не встретим EOF
        // Хотя по грамматике S = <оператор>, обычно разрешают последовательность.
        // Если строго следовать вашей грамматике "S = <оператор>", то цикл не нужен,
        // но тогда программа выполнит только одну команду. Я сделаю поддержку цепочки для удобства.
        
        while (currentToken.type != TOKEN_EOF) {
            parseOperator(true); // true означает "выполнять действия"
        }
    }

    /*
     <оператор> ::= if (<условие>) <оператор> [else <оператор>] 
                  | print (<выражение>) ;
     
     Аргумент 'execute' - это часть семантического анализатора.
     Если execute == true, мы реально выполняем print.
     Если execute == false (мы внутри ветки if, условие которого ложно), мы только парсим, но не печатаем.
    */
    void parseOperator(bool execute) {
        if (currentToken.type == KW_PRINT) {
            // --- Ветка PRINT ---
            match(KW_PRINT);
            match(LPAREN);
            int value = parseExpression();
            match(RPAREN);
            match(SEMICOLON);

            // Семантическое действие
            if (execute) {
                std::cout << "> " << value << std::endl;
            }

        } else if (currentToken.type == KW_IF) {
            // --- Ветка IF ---
            match(KW_IF);
            match(LPAREN);
            
            // Вычисляем условие, даже если execute=false (синтаксис надо проверить)
            bool conditionResult = parseCondition(); 
            match(RPAREN);

            // Определяем, нужно ли выполнять тело if
            // Тело выполняется, только если мы уже были в режиме выполнения (execute) 
            // И условие истинно.
            bool executeIfBody = execute && conditionResult;

            // Рекурсивный разбор вложенного оператора
            parseOperator(executeIfBody);

            // --- Обработка ELSE (Разрешение неоднозначности) ---
            // Если следующий токен ELSE, он относится к этому IF
            if (currentToken.type == KW_ELSE) {
                match(KW_ELSE);
                
                // Ветка else выполняется, если мы были в режиме выполнения, 
                // но условие if оказалось ложным.
                bool executeElseBody = execute && !conditionResult;
                
                parseOperator(executeElseBody);
            }

        } else {
            // Если попали сюда и это не конец файла, значит ошибка
             throw std::runtime_error("Неожиданный токен в начале оператора: " + currentToken.lexeme);
        }
    }
};

// ==========================================
// ЧАСТЬ 5: MAIN (ВХОДНАЯ ТОЧКА)
// ==========================================

int main() {

    std::cout << "=== Интерпретатор ===" << std::endl;
    std::cout << "Грамматика поддерживает:\n";
    std::cout << "  print(I);\n";
    std::cout << "  if (I < I) ... else ...\n";
    std::cout << "  if (I == I) ...\n";
    std::cout << "Введите код (Ctrl+D или Ctrl+Z для завершения):" << std::endl;

    // В данном случае читаем из std::cin (терминал), 
    // но Lexer принимает любой istream, так что можно передать файл.
    
    // Пример чтения из файла (раскомментируйте, если нужно):
    // std::ifstream file("input.txt");
    // if (!file.is_open()) { std::cerr << "Файл не найден\n"; return 1; }
    // Lexer lexer(file);

    Lexer lexer(std::cin);
    Parser parser(lexer);

    try {
        parser.parseProgram();
        std::cout << "\nПрограмма успешно выполнена." << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "\nОШИБКА: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
