#include "time.h"
#include "board.h"

void free_board(board* board) {
    free(board->grid);
}

void clear_board(board* b){
    int x, y;
    for(y = 0; y<b->h; y++){
        for(x = 0; x < b->w; x++){
            set_grid(b, x, y, 0);
        }
    }
}

