#ifndef UTILE
#define UTILE

#define TEXT_SIZE 255

typedef struct line {
    char data[TEXT_SIZE];
    int cursor;
} line;

typedef struct pos {
    int x;
    int y;
} pos;

#endif