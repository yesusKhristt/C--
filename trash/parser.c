#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_VARS 50
#define MAX_TOKENS 100
#define MAX_LEN 50

/* ---------- Symbol Table ---------- */
typedef struct {
    char name[MAX_LEN];
    int value;
    int initialized;
} Variable;

Variable symbols[MAX_VARS];
int symbolCount = 0;

typedef enum {
    KEYWORD, IDENTIFIER, NUMBER, OPERATOR, SYMBOL
} TokenType;

typedef struct {
    TokenType type;
    char value[MAX_LEN];
} Token;

Token tokens[MAX_TOKENS];
int tokenCount = 0;
int currentToken = 0;

/* ---------- Utility ---------- */
void error(const char *msg) {
    printf("Error: %s\n", msg);
    exit(1);
}

/* ---------- Symbol Table Functions ---------- */
int findVariable(const char *name) {
    for (int i = 0; i < symbolCount; i++) {
        if (strcmp(symbols[i].name, name) == 0)
            return i;
    }
    return -1;
}

void addVariable(const char *name, int value) {
    if (findVariable(name) != -1)
        error("Variable redeclared");

    strcpy(symbols[symbolCount].name, name);
    symbols[symbolCount].value = value;
    symbols[symbolCount].initialized = 1;
    symbolCount++;
}

/* ---------- Tokenizer ---------- */
void tokenize(FILE *fp) {
    char word[MAX_LEN];

    while (fscanf(fp, "%s", word) != EOF) {
        Token t;

        if (strcmp(word, "int") == 0 || strcmp(word, "print") == 0) {
            t.type = KEYWORD;
        } else if (isdigit(word[0])) {
            t.type = NUMBER;
        } else if (isalpha(word[0])) {
            t.type = IDENTIFIER;
        } else if (strcmp(word, "+") == 0 || strcmp(word, "=") == 0) {
            t.type = OPERATOR;
        } else {
            t.type = SYMBOL;
        }

        strcpy(t.value, word);
        tokens[tokenCount++] = t;
    }
}

/* ---------- Parser Helpers ---------- */
Token* peek() {
    return &tokens[currentToken];
}

Token* consume() {
    return &tokens[currentToken++];
}

void expect(const char *val) {
    if (strcmp(peek()->value, val) != 0)
        error("Unexpected token");
    consume();
}

/* ---------- Expression Parser ---------- */
int parseExpression() {
    Token *t = consume();
    int left;

    if (t->type == NUMBER) {
        left = atoi(t->value);
    } else if (t->type == IDENTIFIER) {
        int idx = findVariable(t->value);
        if (idx == -1)
            error("Undeclared variable");
        left = symbols[idx].value;
    } else {
        error("Invalid expression");
    }

    if (strcmp(peek()->value, "+") == 0) {
        consume(); // '+'
        int right = parseExpression();
        return left + right;
    }

    return left;
}

/* ---------- Statement Parsers ---------- */
void parseDeclaration() {
    expect("int");

    Token *id = consume();
    if (id->type != IDENTIFIER)
        error("Expected identifier");

    expect("=");

    int value = parseExpression();

    expect(";");

    addVariable(id->value, value);
}

void parsePrint() {
    expect("print");
    expect("(");

    Token *id = consume();
    if (id->type != IDENTIFIER)
        error("Expected identifier");

    int idx = findVariable(id->value);
    if (idx == -1)
        error("Undeclared variable");

    expect(")");
    expect(";");

    printf("%d\n", symbols[idx].value);
}

/* ---------- Program Parser ---------- */
void parseProgram() {
    while (currentToken < tokenCount) {
        if (strcmp(peek()->value, "int") == 0)
            parseDeclaration();
        else if (strcmp(peek()->value, "print") == 0)
            parsePrint();
        else
            error("Invalid statement");
    }
}

/* ---------- Main ---------- */
int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <inputfile>\n", argv[0]);
        return 1;
    }

    FILE *fp = fopen(argv[1], "r");
    if (!fp)
        error("Cannot open input file");

    tokenize(fp);
    fclose(fp);

    parseProgram();
    return 0;
}
