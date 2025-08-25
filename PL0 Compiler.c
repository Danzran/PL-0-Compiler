#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 2 factors, first one has 2, nested one has 4
// STO L value is off? (perchance)
// LOD L Value as well !

#define IDENT_LENGTH 11
#define NUM_LENGTH 5
#define MAX_SYMBOL_TABLE_SIZE 500

typedef struct instruction {
  char opcode[20];
  char opL[20];
  int opM;
} instruction;

instruction code[999];

// global tracker variables
int curr = 0;
int cIndex = 0;
char currentIndex[5];
int L;
int jmpAddr;
int symIDx;
int space = 3;
int procx;

// List for keeping tokens
struct token *list;

void emit(int op, char *opcode, int opL, int opM) {
  sprintf(code[cIndex].opcode, "%d", op);
  sprintf(code[cIndex].opL, "%d", opL);
  code[cIndex].opM = opM;
  cIndex++;
}

typedef struct {
  int kind;      // const = 1, var = 2, proc = 3
  char name[10]; // name up to 11 chars
  int val;       // number (ASCII value)
  int level;     // L level
  int addr;      // M address
  int mark;      // to indicate unavailable or deleted
} symbol;

symbol table[MAX_SYMBOL_TABLE_SIZE];
int tableIndex;

int symbolTableCheck(char *name) {
  for (int i = 0; i <= tableIndex; i++) {
    if (strcmp(table[i].name, name) == 0) {
      return i;
    }
  }
  return -1;
}

int reverseSearch(char *name) {
  for (int i = tableIndex - 1; i >= 0; i--) {
    if (strcmp(table[i].name, name) == 0) {
      return i;
    }
  }
  return -1;
}

static int end_flag;

// The input file
static FILE *file_name = NULL;

// types of tokens
typedef enum {
  oddsym,
  identsym,
  numbersym,
  plusssym,
  minussym,
  multsym,
  slashsym,
  ifelsym,
  eqlsym,
  neqsym,
  lesssym,
  leqsym,
  gtrsym,
  geqsym,
  lparentsym,
  rparentsym,
  commasym,
  semicolonsym,
  periodsym,
  becomessym,
  beginsym,
  endsym,
  ifsym,
  thensym,
  whilesym,
  dosym,
  callsym,
  constsym,
  varsym,
  procsym,
  writesym,
  readsym,
  elsesym
} token_type;

typedef struct token {
  token_type typ;
  char *text; // text value
  int value;  // integer value if needed value
  int flag;
} token;

// function to create token
token analyze();

// Add entry to symbol table
void addTable(int kind, char *name, int val, int level, int addr) {

  table[tableIndex].kind = kind;
  strcpy(table[tableIndex].name, name);
  table[tableIndex].val = val;
  table[tableIndex].level = level;
  table[tableIndex].addr = addr;
  tableIndex++;
}

void printTable(symbol table[]) {
  printf("Kind | Name         | Value | Level | Address\n");
  printf("--------------------------------------------\n");
  for (int i = 0; i < tableIndex; i++) {
    printf("%-5d | %-5s | %-12d | %-5d | %-5d\n", table[i].kind, table[i].name,
           table[i].val, table[i].level, table[i].addr);
  }
}

// scanner functions
char getToken();
void ungetToken(char c);
void skip_comment();
token check_reserved(char c, token t);
token check_digit(char c, token t);
token check_colon(char c, token t);
token check_greater(char c, token t);
token check_less(char c, token t);
void skip_ignored();
token check_slash(char c, token t);
void Parse();

// Parser Functions
void ConstDeclaration();
void Program();
void Block();
int VarDeclaration();
void ProcDeclaration();

void Condition();
void Expression();
void Term();
void Factor();
void Statement();

int main(int argc, char **argv) {
  // Read in file and put it in an array
  FILE *fp;
  FILE *source;
  fp = fopen(argv[1], "r");
  char line[1000];

  // print input file
  printf("Source Program:\n");
  while (fgets(line, sizeof(line), fp)) {
    printf("%s", line);
  }
  printf("\n\n");

  // open file again for analyzing
  fclose(fp);
  file_name = fopen(argv[1], "r");
  list = malloc(sizeof(token) * 500);
  int currentTok = 0;
  int size = 0;

  // call scan functioon and scan into array of structs
  while (end_flag != 1) {
    token t = analyze();
    list[currentTok] = t;
    currentTok += 1;
    size++;
  }

  FILE *elf = fopen("elf.txt", "w");
  
  
  // Iterate over list and generate assembly code + symbol table
  Program(); // HERE
  // Print assembly code
  printf("\nGenerated Assembly Code:\n");
  printf("OP\tL\tM\n");
  for (int j = 0; j < cIndex; j++) {
    printf("%s\t%s\t%d\n", code[j].opcode, code[j].opL,
           code[j].opM);

    //print to elf.txt
    fprintf(elf, "%s\t%s\t%d\n", code[j].opcode, code[j].opL,
       code[j].opM);
    
    
  }
  printf("\nThis program is syntactically correct\n\n\n");
  // Cleanup: free dynamically allocated memory and close the input file
  //  for(int x = 0; x < cIndex; x++){
  //    printf("CODE " "%s" " %d\n", code[x].opcode, code[x].opM);
  //    printf("LIST " "%s" " %d\n", list[x].text, list[x].value);
  //  }
  free(list);
  fclose(file_name);

  return EXIT_SUCCESS;
}

void Program() {
  Block();
  if (list[curr].typ != periodsym) {
    // ERROR
    printf("\nError: Program must end with period");
    exit(1);
  }
  emit(9, "SYS", 0, 3);
}

void Block() {
  // L++;
  int cx0, tx0 = tableIndex;
  int prevsx = tableIndex;             // UNCOMMENT!!!!
  table[tableIndex].addr = cIndex * 3; // Where did this come from?
  jmpAddr = cIndex;
  emit(7, "JMP", 0, 0);
  ConstDeclaration();
  int numVars = VarDeclaration();
  space += numVars;

  ProcDeclaration();
  if (code[jmpAddr].opM != 0) {
    jmpAddr--;
  }
  code[jmpAddr].opM = cIndex * 3;

  procx = space;

  // table[jmpAddr + 1].addr = jmpAddr + space; //Unsure what this is even

  emit(6 ,"INC", 0, space); // space0 is 3, added numVars
  Statement();

  if (L > 0)
    emit(2, "OPR", 0, 0); // RTN
  tableIndex = prevsx; // UNCOMMENT!!!!!
                       // L--;
}

void ProcDeclaration() {
  int call = cIndex;
  while (list[curr].typ == procsym) {
    curr++;
    if (list[curr].typ != identsym) {
      // ERROR
      printf("\nError: Procedure must be followed by identifier");
      exit(1);
    }
    addTable(3, list[curr].text, list[curr].value, L, space);
    curr++;
    if (list[curr].typ != semicolonsym) {
      // ERROR
      printf("\n Errot: identifier must be followed by a semicolon");
    }
    curr++;
    L++;
    Block();
    L--;
    if (list[curr].typ != semicolonsym) {
      // ERROR
      printf("\nError identifier must be followed by a semicolon");
    }
    curr++;
  }
}

void ConstDeclaration() {
  char *identName;
  if (list[curr].typ == constsym) {
    do {
      curr++;
      if (list[curr].typ != identsym) {
        // ERROR
        printf("\nError: const declaration must be followed by identifier");
        exit(1);
      }
      if (reverseSearch(list[curr].text) != -1) {
        // ERROR
        printf("\nError: symbol name has already been declared");
        exit(1);
      }
      identName = list[curr].text;
      curr++;
      if (list[curr].typ != numbersym) {
        // ERROR
        printf("\nError: constants must be assigned an integer value");
        exit(1);
      }
      addTable(1, identName, list[curr].value, L, 0); // check after
      curr++;

    } while (list[curr].typ == commasym);

    if (list[curr].typ != semicolonsym) {
      // ERROR
      printf("\nError: constant declarations must be followed by semicolon");
      exit(1);
    }
    curr++;
  }
}

int VarDeclaration() {
  int numVars = 0;
  if (list[curr].typ == varsym) {
    do {
      numVars++;
      curr++; // Since tokens are in an array, using index increment instead
      if (list[curr].typ != identsym) {
        // ERROR
        printf("\nError: Var declaration must be followed by identifier");
        exit(1);
      }
      int x = reverseSearch(list[curr].text);
      if (reverseSearch(list[curr].text) != -1 && table[x].level == L) {
        // ERROR
        printf("\nError: symbol name has already been declared");
        exit(1);
      }
      addTable(2, list[curr].text, 0, L, numVars + 2);
      curr++;
    } while (list[curr].typ == commasym);

    if (list[curr].typ != semicolonsym) {
      // ERROR
      printf("\nError: Variable declaration must be followed by semicolon");
      exit(1);
    }
    curr++;
  }
  return numVars;
}

void Statement() {
  if (list[curr].typ == identsym) {
    symIDx = reverseSearch(list[curr].text);
    if (symIDx == -1) {
      // ERROR
      printf("\nError: Undeclared identifier %s", list[curr].text);
      exit(1);
    }
    if (table[symIDx].kind != 2) {
      // ERROR
      printf("\nError: Only variable values can be altered");
      exit(1);
    }
    curr++;
    if (list[curr].typ != becomessym) {
      // ERROR
      printf("\nError: Assignment statements use :=");
      exit(1);
    }
    curr++;
    // Call Expression Function
    Expression();
    emit(4, "STO", L - table[symIDx].level, table[symIDx].addr);
    return;
  }
  if (list[curr].typ == callsym) {
    curr++;
    int i;
    if (list[curr].typ != identsym) {
      // ERROR
      printf("\nError: Call must be followed by an identifier");
      exit(1);
    }
    i = reverseSearch(list[curr].text);
    if (i == 0) {
      // ERROR
      printf("\nError: Procedure being called does not exist");
      exit(1);
    }
    if (table[i].kind == 3) {
      emit(5, "CAL", L - table[i].level, table[i].addr);
    } else {
      // ERROR
      printf("Error: Call must be followed by a procedure identifier");
      exit(1);
    }
    curr++;
  }
  if (list[curr].typ == beginsym) {
    do {
      curr++;
      Statement();

    } while (list[curr].typ == semicolonsym);

    if (list[curr].typ != endsym) {
      // ERROR
      printf("\nError: Begin must be followed by end");
      exit(1);
    }
    curr++;
    return;
  }
  int jpcIdx;
  if (list[curr].typ == ifsym) {
    curr++;
    Condition();
    jpcIdx =
        cIndex; // cIndex = current code index (not sure what this means yet)
    emit(8, "JPC", table[symIDx].level,
         (cIndex * 3)); // 3rd parameter could be wrong!!!
    if (list[curr].typ != thensym) {
      // ERROR
      printf("\nError: expected then after condition");
      exit(1);
    }
    curr++;
    Statement();
    code[jpcIdx].opM = cIndex * 3;
    // code[jpcIdx].opM = cIndex; //HOW TO MAKE THIS WORK
    // strcpy(code[jpcIdx].opM, (char)cIndex, sizeof(code[jpcIdx].opM));
    return;
  }
  if (list[curr].typ == whilesym) {
    curr++;
    int loopIdx = cIndex;
    Condition();
    if (list[curr].typ != dosym) {
      // Error
      printf("\nError: while must be followed by do");
      exit(1);
    }
    curr++;
    jpcIdx = cIndex;
    emit(8, "JPC", 0, (cIndex * 3));
    Statement();
    emit(7, "JMP", 0, loopIdx);
    code[jpcIdx].opM = cIndex;
    return;
  }
  if (list[curr].typ == readsym) {
    curr++;
    if (list[curr].typ != identsym) {
      // ERROR
      printf("\nError: Expecteed identifier after do");
      exit(1);
    }
    int symIdx = reverseSearch(list[curr].text);
    if (symIdx == -1) {
      // ERROR
      printf("\nError: Undeclared identifer %s", list[curr].text);
      exit(1);
    }
    if (table[symIdx].kind != 2) {
      // ERROR
      printf("\nError: Expected variable");
      exit(1);
    }
    curr++;
    emit(9, "SYS", 0, 2);
    emit(4, "STO", L - table[symIdx].level, table[symIdx].addr);
    return;
  }
  if (list[curr].typ == writesym) {
    curr++;
    Expression();
    emit(9, "SYS", 0, 1);
    return;
  }
}

void Condition() {
  if (list[curr].typ == oddsym) {
    curr++;
    Expression();
    emit(2, "OPR", 0, 11);
  } else {
    Expression();
    if (list[curr].typ == eqlsym) {
      curr++;
      Expression();
      emit(2, "OPR", 0, 5);
    } else if (list[curr].typ == neqsym) {
      curr++;
      Expression();
      emit(2, "OPR", 0, 6);
    } else if (list[curr].typ == lesssym) {
      curr++;
      Expression();
      emit(2, "OPR", 0, 7);

    } else if (list[curr].typ == leqsym) {
      curr++;
      Expression();
      emit(2, "OPR", 0, 8);

    } else if (list[curr].typ == gtrsym) {
      curr++;
      Expression();
      emit(2, "OPR", 0, 9);
    } else if (list[curr].typ == geqsym) {
      curr++;
      Expression();
      emit(2, "OPR", 0, 10);
    } else {
      // ERROR
      printf("\nError Condition must contain comparison oporator");
      exit(1);
    }
  }
}

void Expression() {
  if (list[curr].typ == minussym) {
    curr++;
    Term();
    // emit NEG <--- Left out by design
    while (list[curr].typ == plusssym || list[curr].typ == minussym) {
      if (list[curr].typ == plusssym) {
        curr++;
        Term();
        emit(2, "OPR", 0, 1);
      } else {
        curr++;
        Term();
        emit(2, "OPR", 0, 2);
      }
    }
  } else {

    if (list[curr].typ == plusssym) {
      curr++;
    }
    Term();
    while (list[curr].typ == plusssym || list[curr].typ == minussym) {
      if (list[curr].typ == plusssym) {
        curr++;
        Term();
        emit(2, "OPR", 0, 1);
      } else {
        curr++;
        Term();
        emit(2, "OPR", 0, 2);
      }
    }
  }
}

void Term() {
  Factor();
  while (list[curr].typ == multsym || list[curr].typ == slashsym) {
    if (list[curr].typ == multsym) {
      curr++;
      Factor();
      emit(2, "OPR", 0, 3);
    } else {
      curr++;
      Factor();
      emit(2, "OPR", 0, 4);
    }
  }
}

void Factor() {
  if (list[curr].typ == identsym) {
    int symIdx = reverseSearch(list[curr].text);
    if (symIdx == -1) {
      // ERROR
      printf("\nError: Undeclared Identifier");
      exit(1);
    }
    if (table[symIdx].kind == 1) {
      emit(1, "LIT", 0, atoi(table[symIdx].name));
    } else {
      emit(3, "LOD", L - table[symIdx].level, table[symIdx].addr);
    }
    curr++;
  } else if (list[curr].typ == numbersym) {
    emit(1, "LIT", 0, atoi(list[curr].text));
    curr++;
  } else if (list[curr].typ == lparentsym) {
    curr++;
    Expression();
    if (list[curr].typ != rparentsym) {
      // ERROR
      printf("\nError: Right Parenthesis must follow left parenthesis");
      exit(1);
    }
    curr++;
  } else {
    // ERROR
    printf("\nError: arithmetic equations must contain operands, parentheses, "
           "numbers, or symbols");
    exit(1);
  }
}

// ANALYZER FUNCTIONS
token analyze() {
  token t;
  t.text = NULL;
  t.value = 0;
  t.flag = 0;

  skip_ignored();
  char c = getToken();

  // get rid of space
  assert(!isspace(c));

  if (c == EOF) {
    end_flag = 1;
    t.flag = end_flag;
    return t;
  }
  // check if letter or number
  if (isalpha(c)) {
    t = check_reserved(c, t);
  } else if (isdigit(c)) {
    t = check_digit(c, t);
  } else {
    t.text = malloc(3 * sizeof(char));
    t.text[0] = c;
    t.text[1] = '\0';

    // switch case for operator symbols
    // call other functions if :,<,> to scan next char
    switch (c) {
    case '+':
      t.typ = plusssym;
      break;
    case '-':
      t.typ = minussym;
      break;
    case '*':
      t.typ = multsym;
      break;
    case '/':
      t = check_slash(c, t);
      break;
    case '<':
      // function to see if less or equal
      t = check_less(c, t);
      break;
    case '>':
      // function to see if greater or equal
      t = check_greater(c, t);
      break;
    case '(':
      t.typ = lparentsym;
      break;
    case ')':
      t.typ = rparentsym;
      break;
    case ',':
      t.typ = commasym;
      break;
    case ':':
      // function for equal or begin
      t = check_colon(c, t);
      break;
    case '.':
      t.typ = periodsym;
      break;
    case ';':
      t.typ = semicolonsym;
      break;
    case '=':
      t.typ = eqlsym;
      break;
    default:
      t.typ = oddsym;
      t.flag = 1;
      return t;
    }
  }
  return t;
}

// scans next char from file and returns
char getToken() {
  char c = getc(file_name);
  return c;
}

void ungetToken(char c) {
  if (c == '\n') {
  }
  if (c != EOF) {
    ungetc(c, file_name);
  }
}

// skips comments spaces and new lines
void skip_ignored() {
  char c = getToken();
  while (isspace(c) || c == '/') {
    if (isspace(c)) {
      // ignore the whitespace char
      c = getToken();
    } else if (c == '/') {
      skip_comment();
      c = getToken();
    }
  }
  ungetToken(c);
}

// skips comments
void skip_comment() {
  char c = getToken();
  while (c != '\n' && c != EOF) {
    c = getToken();
  }
  ungetToken(c);
}

// function to scan in word and check against reserved words
// returns token to main loop
token check_reserved(char c, token t) {
  char *text = malloc((IDENT_LENGTH) * sizeof(char));
  text[0] = c;
  int n = 1;
  c = getToken();
  while (isalpha(c) || isdigit(c)) {

    // update text
    text[n] = c;
    n++;
    c = getToken();
  }
  if (n > IDENT_LENGTH) {
    printf("Error: Identifier too long\n");
    exit(1);
    t.text = "This word is too long";
    t.typ = 0;
    t.flag = 1;
    return t;
  }

  text[n + 1] = '\0';

  t.text = text;
  // Check for reserved words
  if (strcmp(t.text, "const") == 0) {
    t.typ = constsym;
  } else if (strcmp(t.text, "var") == 0) {
    t.typ = varsym;
  } else if (strcmp(t.text, "procedure") == 0) {
    t.typ = procsym;
  } else if (strcmp(t.text, "call") == 0) {
    t.typ = callsym;
  } else if (strcmp(t.text, "begin") == 0) {
    t.typ = beginsym;
  } else if (strcmp(t.text, "end") == 0) {
    t.typ = endsym;
  } else if (strcmp(t.text, "if") == 0) {
    t.typ = ifsym;
  } else if (strcmp(t.text, "then") == 0) {
    t.typ = thensym;
  } else if (strcmp(t.text, "ifel") == 0) {
    t.typ = identsym;
  } else if (strcmp(t.text, "else") == 0) {
    t.typ = elsesym;
  } else if (strcmp(t.text, "while") == 0) {
    t.typ = whilesym;
  } else if (strcmp(t.text, "do") == 0) {
    t.typ = dosym;
  } else if (strcmp(t.text, "read") == 0) {
    t.typ = readsym;
  } else if (strcmp(t.text, "write") == 0) {
    t.typ = writesym;
  } else {
    t.typ = identsym;
  }
  ungetToken(c);
  return t;
}

// check if int value returns token
token check_digit(char c, token t) {
  // scan for each number while it is less than the max length
  char *text = malloc((NUM_LENGTH + 1) * sizeof(char));
  text[0] = c;
  int n = 1;
  c = getToken();
  while (isdigit(c)) {
    if (n >= NUM_LENGTH) {
      // error message if number is too long

      text[n] = '\0';
      t.flag = 1;
    }
    text[n] = c;
    n++;
    c = getToken();
  }
  // unget last char and update value
  text[n + 1] = '\0';
  ungetToken(c);
  t.text = text;
  int val;

  // change values and return token to array
  t.value = val;
  t.typ = numbersym;
  return t;
}

// check colon symbol to see if = after
// returns token to analyze function
token check_colon(char c, token t) {
  assert(c == ':');
  c = getToken();

  if (c == '=') {
    t.text[1] = c;
    t.text[2] = '\0';
    t.typ = becomessym;
  } else
    ungetToken(c);
  return t;
}

// check greater symbol to see if = after
// returns token to analyze function
token check_greater(char c, token t) {
  assert(c == '>');
  c = getToken();
  t.text[1] = c;
  t.text[2] = '\0';

  switch (c) {
  case '=':
    t.typ = geqsym;
    break;
  default:
    t.text[1] = '\0';
    ungetToken(c);
    t.typ = gtrsym;
    break;
  }
  return t;
}

// check less symbol to see if = after
// returns token to analyze function
token check_less(char c, token t) {
  assert(c == '<');
  c = getToken();
  t.text[1] = c;
  t.text[2] = '\0';

  switch (c) {
  case '>':
    t.typ = neqsym;
    break;
  case '=':
    t.typ = leqsym;
    break;

  default:
    t.text[1] = '\0';
    ungetToken(c);
    t.typ = lesssym;
    break;
  }
  return t;
}

// check / to see if comment if comment skip
// returns token to analyze function
token check_slash(char c, token t) {
  assert(c == '/');
  c = getToken();
  if (c == '/') {
    skip_comment();
    t.flag = 1;
  } else {
    ungetToken(c);
    t.typ = slashsym;
    t.text[1] = '\0';
  }
  return t;
}