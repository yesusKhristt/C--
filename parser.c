#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#define LEN 50

typedef enum
{
    INT,
    PRINT,
    VARIABLE,
    NUMBER,
    ADD,
    SUB,
    MUL,
    DIV,
    ASSIGN,
    LEFTP,
    RIGHTP,
    END,
    OTHER
} tokenType;

typedef struct
{
    tokenType type;
    int value;
    char name[LEN];
} token;

typedef struct
{
    token tokens[LEN];
    int tokenCount;
} line;

typedef struct
{
    line lines[LEN];
    int lineCount;
} code;

line var;

int getVarIndex(token t)
{
    for (int i = 0; i < var.tokenCount; i++)
    {
        // printf("  Test currName: %-10s tName: %-10s\n", var.tokens[i].name, t.name);
        if (strcmp(t.name, var.tokens[i].name) == 0)
        {
            return i;
        }
    }
    var.tokens[var.tokenCount] = t;
    return var.tokenCount++;
}

int getVarIndexNull(token t)
{
    for (int i = 0; i < var.tokenCount; i++)
    {
        // printf("KITE TEST  Test currName: %-10s tName: %-10s\n", var.tokens[i].name, t.name);
        if (strcmp(t.name, var.tokens[i].name) == 0)
        {
            return i;
        }
    }
    return -999;
}

int number(line *l, int i, int line);
int variable(line *l, int i, int line);
int assign(line *l, int i, int line);
int leftP(line *l, int i, int line);
int rightP(line *l, int i, int line);
void end(line *l, int i, int line);
void error(int i, int val);

char *getNextToken(char *line, int *pos)
{
    static char token[LEN];
    int i = 0;

    while (line[*pos] == ' ' || line[*pos] == '\t')
        (*pos)++;

    if (line[*pos] == '\0' || line[*pos] == '\n')
        return NULL;

    char c = line[*pos];

    if (c == ';' || c == '(' || c == ')' ||
        c == '+' || c == '-' || c == '*' ||
        c == '/' || c == '=')
    {
        token[0] = c;
        token[1] = '\0';
        (*pos)++;
        return token;
    }

    if (isdigit(c))
    {
        while (isdigit(line[*pos]))
            token[i++] = line[(*pos)++];

        token[i] = '\0';
        return token;
    }

    if (isalpha(c))
    {
        while (isalnum(line[*pos]))
            token[i++] = line[(*pos)++];

        token[i] = '\0';
        return token;
    }

    token[0] = c;
    token[1] = '\0';
    (*pos)++;
    return token;
}

void tokenize(FILE *fp, code *c)
{
    char buffer[LEN];
    int lineCount = 0;

    while (fgets(buffer, LEN, fp))
    {
        line l;
        int tokenCount = 0;
        int pos = 0;
        char *term;
        int paranthesis = 0;

        while ((term = getNextToken(buffer, &pos)) != NULL)
        {
            token t;
            strcpy(t.name, term);
            t.value = -9999;

            if (strcmp(term, "int") == 0)
                t.type = INT;

            else if (strcmp(term, "print") == 0)
                t.type = PRINT;

            else if (isdigit(term[0]))
            {
                t.type = NUMBER;
                t.value = atoi(term);
            }

            else if (l.tokens[tokenCount - 1].type == INT && isalpha(term[0]))
            {
                int ifVar = getVarIndexNull(t);
                if (ifVar != -999) // defined
                {
                    error(5, lineCount + 1);
                }

                t.type = VARIABLE;
                t.value = -999;
                int index = getVarIndex(t);
                //printf("Init Name: %-10s  Index: %d\n", t.name, index);
            }
            else if (isalpha(term[0]))
            {
                //printf("Ref Name: %-10s\n", t.name);
                t.type = VARIABLE;
                t.value = -999;
                int ifVar = getVarIndexNull(t);
                if (ifVar == -999) // not defined
                {
                    t.type = OTHER;
                    error(2, lineCount + 1);
                }
            }

            else if (strcmp(term, "+") == 0)
                t.type = ADD;
            else if (strcmp(term, "-") == 0)
                t.type = SUB;
            else if (strcmp(term, "*") == 0)
                t.type = MUL;
            else if (strcmp(term, "/") == 0)
                t.type = DIV;

            else if (strcmp(term, "=") == 0)
                t.type = ASSIGN;

            else if (strcmp(term, "(") == 0)
            {
                t.type = LEFTP;
                paranthesis++;
            }

            else if (strcmp(term, ")") == 0)
            {
                t.type = RIGHTP;
                paranthesis--;
            }

            else if (strcmp(term, ";") == 0)
                t.type = END;

            else
            {
                t.type = OTHER;
                error(3, lineCount + 1);
            }

            l.tokens[tokenCount++] = t;
        }
        if (paranthesis != 0)
        {
            error(4, lineCount + 1);
        }
        l.tokenCount = tokenCount;
        c->lines[lineCount++] = l;
    }

    c->lineCount = lineCount;
}

void end(line *l, int i, int line)
{ // i = 3
    if (l->tokens[i + 1].type != END)
    {
        //printf("GO FLY A TREE");
        error(1, line);
    }
}

int assign(line *l, int i, int line)
{ // i = 1
    if (l->tokens[i + 1].type == ASSIGN)
    {
        if (l->tokens[i + 2].type == NUMBER)
        {
            return number(l, i + 1, line);
        }
        else if (l->tokens[i + 2].type == VARIABLE)
        {
            return variable(l, i + 1, line);
        }
        else if (l->tokens[i + 2].type == LEFTP)
        {
            return leftP(l, 0, line);
        }
        else
        {
            error(1, line);
        }
    }
}

int rightP(line *l, int i, int line)
{ // i = 0
    if (l->tokens[i + 1].type == RIGHTP)
    {
        if (l->tokens[i + 2].type == END)
        {
            end(l, i + 1, line);
            return 1;
        }
        else
        {
            error(1, line);
        }
    }
}

int add(line *l, int i, int prevVal, int line)
{
    if (l->tokens[i + 1].type == ADD)
    {
        if (l->tokens[i + 2].type == VARIABLE)
        {
            return prevVal + variable(l, i + 1, line);
        }
        else if (l->tokens[i + 2].type == NUMBER)
        {
            return prevVal + number(l, i + 1, line);
        }
        else
        {
            error(1, line);
        }
    }
    return 0;
}

int sub(line *l, int i, int prevVal, int line)
{
    if (l->tokens[i + 1].type == SUB)
    {
        if (l->tokens[i + 2].type == VARIABLE)
        {
            return prevVal - variable(l, i + 1, line);
        }
        else if (l->tokens[i + 2].type == NUMBER)
        {
            return prevVal - number(l, i + 1, line);
        }
        else
        {
            error(1, line);
        }
    }
    return 0;
}

int mul(line *l, int i, int prevVal, int line)
{
    if (l->tokens[i + 1].type == MUL)
    {
        if (l->tokens[i + 2].type == VARIABLE)
        {
            return prevVal * variable(l, i + 1, line);
        }
        else if (l->tokens[i + 2].type == NUMBER)
        {
            return prevVal * number(l, i + 1, line);
        }
        else
        {
            error(1, line);
        }
    }
    return 0;
}

int divv(line *l, int i, int prevVal, int line)
{
    if (l->tokens[i + 1].type == DIV)
    {
        if (l->tokens[i + 2].type == VARIABLE)
        {
            return prevVal / variable(l, i + 1, line);
        }
        else if (l->tokens[i + 2].type == NUMBER)
        {
            return prevVal / number(l, i + 1, line);
        }
        else
        {
            error(1, line);
        }
    }
    return 0;
}

int variable(line *l, int i, int line)
{ // i = 0 / = 1
    if (l->tokens[i + 1].type == VARIABLE)
    {
        int index = getVarIndex(l->tokens[i + 1]);
        if (l->tokens[i + 2].type == ASSIGN)
        {
            var.tokens[index].value = assign(l, i + 1, line);
            return var.tokens[index].value;
        }

        else if (l->tokens[i + 2].type == ADD)
        {
            return add(l, i + 1, var.tokens[index].value, line);
        }
        else if (l->tokens[i + 2].type == SUB)
        {
            return sub(l, i + 1, var.tokens[index].value, line);
        }
        else if (l->tokens[i + 2].type == MUL)
        {
            return mul(l, i + 1, var.tokens[index].value, line);
        }
        else if (l->tokens[i + 2].type == DIV)
        {
            return divv(l, i + 1, var.tokens[index].value, line);
        }

        else if (l->tokens[i + 2].type == END)
        {
            return var.tokens[index].value;
        }

        else if (rightP(l, i + 1, line))
        {
            return var.tokens[index].value;
        }
        else
        {
            error(1, line);
        }
    }
    return 0;
}

int number(line *l, int i, int line)
{ // i = 2
    if (l->tokens[i + 1].type == NUMBER)
    {
        if (l->tokens[i + 2].type == END)
        {
            return l->tokens[i + 1].value;
        }
        else if (l->tokens[i + 2].type == ADD)
        {
            return add(l, i + 1, l->tokens[i + 1].value, line);
        }
        else if (l->tokens[i + 2].type == SUB)
        {
            return sub(l, i + 1, l->tokens[i + 1].value, line);
        }
        else if (l->tokens[i + 2].type == MUL)
        {
            return mul(l, i + 1, l->tokens[i + 1].value, line);
        }
        else if (l->tokens[i + 2].type == DIV)
        {
            return divv(l, i + 1, l->tokens[i + 1].value, line);
        }
        else if (rightP(l, i + 1, line))
        {
            return l->tokens[i+1].value;
        }
        else
        {
            error(1, line);
        }
    }
    return 0;
}

int leftP(line *l, int i, int line)
{ // i = 0
    if (l->tokens[i + 1].type == LEFTP)
    {
        if (l->tokens[i + 2].type == VARIABLE)
        {
            return variable(l, i + 1, line);
        }
        else if (l->tokens[i + 2].type == NUMBER)
        {
            return number(l, i + 1, line);
        }
        else
        {
            error(1, line);
        }
    }
}

void error(int i, int val)
{
    printf("Error: ");
    switch (i)
    {
    case 0:
        printf("Missing semicolon in line %d", val);
        break;
    case 1:
        printf("Invalid Syntax in line %d", val);
        break;
    case 2:
        printf("Undefined Variable in line %d", val);
        break;
    case 3:
        printf("Semantics Error in line %d", val);
        break;
    case 4:
        printf("Paranthesis Imbalance in line %d", val);
        break;
    case 5:
        printf("Redecleration of variable in line %d", val);
        break;
    }
    exit(1);
}

void processor(code *c)
{
    for (int i = 0; i < c->lineCount; i++)
    {
        if (c->lines[i].tokens[c->lines[i].tokenCount - 1].type != END)
        {
            error(0, i + 1);
        }
        else if (c->lines[i].tokens[0].type == INT)
        {
            variable(&c->lines[i], 0, i + 1);
        }
        else if (c->lines[i].tokens[0].type == PRINT)
        {
            printf("%d", leftP(&c->lines[i], 0, i + 1));
        }
        else if (c->lines[i].tokens[0].type == VARIABLE)
        {
            variable(&c->lines[i], -1, i + 1);
            //printf("cumston\n");
        }
        else
            error(1, i + 1);
    }
}

void printCode(const code *c)
{
    printf("---- TOKENIZED CODE ----\n");

    for (int i = 0; i < c->lineCount; i++)
    {
        printf("Line %d:\n", i + 1);

        for (int j = 0; j < c->lines[i].tokenCount; j++)
        {
            token t = c->lines[i].tokens[j];

            printf("  Token %-10d  Name: %-10s", t.type, t.name);

            if (t.type == VARIABLE || t.type == NUMBER)
                printf("  Value: %d", t.value);

            printf("\n");
        }
    }

    printf("------------------------\n");
}

void printVar(const line *var)
{
    printf("---- VARIABLES ----\n");

    for (int j = 0; j < var->tokenCount; j++)
    {
        token t = var->tokens[j];

        printf("  Variable %-10s  Value: %-10d", t.name, t.value);

        printf("\n");
    }
    printf("------------------------\n");
}

int main(int argc, char *argv[])
{
    var.tokenCount = 0;
    FILE *fp = fopen(argv[1], "r");
    code c;

    tokenize(fp, &c);

    // for (int l = 0; l < c.lineCount; l++)
    // {
    //     line ln = c.lines[l];
    //     for (int t = 0; t < ln.tokenCount; t++)
    //     {
    //         printf("%p [%d], ", &ln.tokens[t], ln.tokens[t].type);
    //     }
    //     printf("\n\n");
    // }

    processor(&c);
    //printCode(&c);
    // printVar(&var);
    return 0;
}