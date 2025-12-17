#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define ROWS 6
#define COLS 7
#define CELL 100
#define WIDTH (COLS * CELL)
#define HEIGHT (ROWS * CELL)

/* Buttons */
#define BTN_W 90
#define BTN_H 35
#define BTN_X (WIDTH - BTN_W - 10)
#define BTN_Y 10

#define FS_SIZE 40
#define FS_X 10
#define FS_Y 10

#define MODE_BTN_W 200
#define MODE_BTN_H 60
#define MODE_BTN_X (WIDTH / 2 - MODE_BTN_W / 2)
#define MODE_BTN_Y_AI 200
#define MODE_BTN_Y_FRIEND 300

typedef enum { MODE_NONE, MODE_AI, MODE_FRIEND } GameMode;
GameMode mode = MODE_NONE;

int board[ROWS][COLS] = {0};
int currentPlayer = 1;
bool gameOver = false;
bool isFullscreen = false;

/* Animation state */
bool animating = false;
int animCol = -1;
int animRow = -1;
int animPlayer = 0;
float animY = 0;

/* -------- RESET GAME -------- */
void resetGame(void) {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            board[r][c] = 0;
    currentPlayer = 1;
    gameOver = false;
    animating = false;
}

/* -------- WIN CHECK -------- */
bool checkWin(int player) {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS - 3; c++)
            if (board[r][c] == player &&
                board[r][c+1] == player &&
                board[r][c+2] == player &&
                board[r][c+3] == player)
                return true;
    for (int c = 0; c < COLS; c++)
        for (int r = 0; r < ROWS - 3; r++)
            if (board[r][c] == player &&
                board[r+1][c] == player &&
                board[r+2][c] == player &&
                board[r+3][c] == player)
                return true;
    for (int r = 0; r < ROWS - 3; r++)
        for (int c = 0; c < COLS - 3; c++)
            if (board[r][c] == player &&
                board[r+1][c+1] == player &&
                board[r+2][c+2] == player &&
                board[r+3][c+3] == player)
                return true;
    for (int r = 3; r < ROWS; r++)
        for (int c = 0; c < COLS - 3; c++)
            if (board[r][c] == player &&
                board[r-1][c+1] == player &&
                board[r-2][c+2] == player &&
                board[r-3][c+3] == player)
                return true;
    return false;
}

/* -------- ANIMATION -------- */
void startDropAnimation(int col) {
    if (gameOver || animating || col < 0 || col >= COLS) return;
    for (int r = ROWS - 1; r >= 0; r--) {
        if (board[r][col] == 0) {
            animating = true;
            animCol = col;
            animRow = r;
            animPlayer = currentPlayer;
            animY = -CELL;
            return;
        }
    }
}

void updateAnimation(SDL_Window *window) {
    if (!animating) return;
    animY += 18;
    float targetY = animRow * CELL + CELL / 2;
    if (animY >= targetY) {
        animY = targetY;
        board[animRow][animCol] = animPlayer;
        animating = false;
        if (checkWin(animPlayer)) {
            gameOver = true;
            SDL_ShowSimpleMessageBox(
                SDL_MESSAGEBOX_INFORMATION,
                "Game Over",
                animPlayer == 1 ? "Player 1 Wins!" : "Player 2 Wins!",
                window
            );
        }
        currentPlayer = (currentPlayer == 1) ? 2 : 1;
    }
}

/* -------- DRAW CIRCLE -------- */
void drawFilledCircle(SDL_Renderer *renderer, int cx, int cy, int radius) {
    for (int y = -radius; y <= radius; y++)
        for (int x = -radius; x <= radius; x++)
            if (x*x + y*y <= radius*radius)
                SDL_RenderPoint(renderer, cx + x, cy + y);
}

/* -------- DRAW MODE SELECTION -------- */
void drawModeSelection(SDL_Renderer *renderer) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 50, 255);
    SDL_RenderClear(renderer);

    SDL_FRect aiBtn = {MODE_BTN_X, MODE_BTN_Y_AI, MODE_BTN_W, MODE_BTN_H};
    SDL_FRect friendBtn = {MODE_BTN_X, MODE_BTN_Y_FRIEND, MODE_BTN_W, MODE_BTN_H};

    // AI Button - green with single red circle
    SDL_SetRenderDrawColor(renderer, 50, 200, 50, 255);
    SDL_RenderFillRect(renderer, &aiBtn);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderRect(renderer, &aiBtn);
    drawFilledCircle(renderer, MODE_BTN_X + 50, MODE_BTN_Y_AI + MODE_BTN_H/2, 15);

    // Friend Button - blue with two small circles
    SDL_SetRenderDrawColor(renderer, 50, 50, 200, 255);
    SDL_RenderFillRect(renderer, &friendBtn);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderRect(renderer, &friendBtn);
    drawFilledCircle(renderer, MODE_BTN_X + 50, MODE_BTN_Y_FRIEND + MODE_BTN_H/2, 12);
    drawFilledCircle(renderer, MODE_BTN_X + 100, MODE_BTN_Y_FRIEND + MODE_BTN_H/2, 12);

    SDL_RenderPresent(renderer);
}

/* -------- DRAW BOARD -------- */
void drawBoard(SDL_Renderer *renderer) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 120, 255);
    SDL_RenderClear(renderer);

    int radius = CELL / 2 - 10;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            SDL_FRect cell = {c*CELL, r*CELL, CELL, CELL};
            SDL_SetRenderDrawColor(renderer, 255,255,255,255);
            SDL_RenderRect(renderer, &cell);
            int cx = c*CELL + CELL/2;
            int cy = r*CELL + CELL/2;
            if (board[r][c]==1) {
                SDL_SetRenderDrawColor(renderer,255,0,0,255);
                drawFilledCircle(renderer,cx,cy,radius);
            } else if (board[r][c]==2) {
                SDL_SetRenderDrawColor(renderer,255,255,0,255);
                drawFilledCircle(renderer,cx,cy,radius);
            }
        }

    if (animating) {
        int cx = animCol*CELL + CELL/2;
        SDL_SetRenderDrawColor(renderer, animPlayer==1?255:255, animPlayer==1?0:255,0,255);
        drawFilledCircle(renderer,cx,(int)animY,radius);
    }

    // Restart button
    SDL_FRect btn = {BTN_X, BTN_Y, BTN_W, BTN_H};
    SDL_SetRenderDrawColor(renderer, 180,0,0,255);
    SDL_RenderFillRect(renderer,&btn);
    SDL_SetRenderDrawColor(renderer,255,255,255,255);
    SDL_RenderRect(renderer,&btn);

    // Fullscreen button
    SDL_FRect fs = {FS_X, FS_Y, FS_SIZE, FS_SIZE};
    SDL_SetRenderDrawColor(renderer,50,150,255,255);
    SDL_RenderFillRect(renderer,&fs);
    SDL_SetRenderDrawColor(renderer,255,255,255,255);
    SDL_RenderRect(renderer,&fs);

    SDL_RenderPresent(renderer);
}

/* -------- AI MINIMAX -------- */
int isValidMove(int col) { return board[0][col]==0; }
int getNextRow(int col){for(int r=ROWS-1;r>=0;r--) if(board[r][col]==0) return r; return -1;}
void makeMove(int col,int player){int r=getNextRow(col); if(r!=-1) board[r][col]=player;}
void undoMove(int col){for(int r=0;r<ROWS;r++){if(board[r][col]!=0){board[r][col]=0; break;}}}
int evaluateWindow(int countPlayer,int countOpponent){
    if(countPlayer==4)return 100;
    else if(countPlayer==3&&countOpponent==0)return 5;
    else if(countPlayer==2&&countOpponent==0)return 2;
    else if(countOpponent==3&&countPlayer==0)return -4;
    return 0;
}
int scorePosition(int player){
    int score=0; int opp=(player==1?2:1);
    for(int r=0;r<ROWS;r++)for(int c=0;c<COLS-3;c++){int cp=0,co=0;for(int i=0;i<4;i++){if(board[r][c+i]==player)cp++; else if(board[r][c+i]==opp)co++; score+=evaluateWindow(cp,co);}}
    for(int c=0;c<COLS;c++)for(int r=0;r<ROWS-3;r++){int cp=0,co=0;for(int i=0;i<4;i++){if(board[r+i][c]==player)cp++; else if(board[r+i][c]==opp)co++; score+=evaluateWindow(cp,co);}}
    for(int r=0;r<ROWS-3;r++)for(int c=0;c<COLS-3;c++){int cp=0,co=0;for(int i=0;i<4;i++){if(board[r+i][c+i]==player)cp++; else if(board[r+i][c+i]==opp)co++; score+=evaluateWindow(cp,co);}}
    for(int r=3;r<ROWS;r++)for(int c=0;c<COLS-3;c++){int cp=0,co=0;for(int i=0;i<4;i++){if(board[r-i][c+i]==player)cp++; else if(board[r-i][c+i]==opp)co++; score+=evaluateWindow(cp,co);}}
    return score;
}
int minimax(int depth,bool maximizingPlayer){
    if(checkWin(1))return -1000;
    if(checkWin(2))return 1000;
    if(depth==0)return scorePosition(2);
    if(maximizingPlayer){
        int maxEval=-10000;
        for(int c=0;c<COLS;c++){if(isValidMove(c)){makeMove(c,2); int eval=minimax(depth-1,false); undoMove(c); if(eval>maxEval) maxEval=eval;}}
        return maxEval;
    }else{
        int minEval=10000;
        for(int c=0;c<COLS;c++){if(isValidMove(c)){makeMove(c,1); int eval=minimax(depth-1,true); undoMove(c); if(eval<minEval) minEval=eval;}}
        return minEval;
    }
}
void aiMove(){int bestScore=-10000; int bestCol=rand()%COLS; for(int c=0;c<COLS;c++){if(isValidMove(c)){makeMove(c,2); int score=minimax(4,false); undoMove(c); if(score>bestScore){bestScore=score; bestCol=c;}}} startDropAnimation(bestCol);}

/* -------- MAIN -------- */
int main(void){
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Event event;
    bool quit=false;
    float mx,my;

    SDL_Init(SDL_INIT_VIDEO);
    srand((unsigned int)time(NULL));

    window=SDL_CreateWindow("Connect 4 - SDL3",WIDTH,HEIGHT,0);
    renderer=SDL_CreateRenderer(window,NULL);

    /* MODE SELECTION */
    while(mode==MODE_NONE && !quit){
        while(SDL_PollEvent(&event)){
            if(event.type==SDL_EVENT_QUIT) quit=true;
            if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN){
                SDL_GetMouseState(&mx,&my);
                if(mx>=MODE_BTN_X && mx<=MODE_BTN_X+MODE_BTN_W){
                    if(my>=MODE_BTN_Y_AI && my<=MODE_BTN_Y_AI+MODE_BTN_H) mode=MODE_AI;
                    else if(my>=MODE_BTN_Y_FRIEND && my<=MODE_BTN_Y_FRIEND+MODE_BTN_H) mode=MODE_FRIEND;
                }
            }
        }
        drawModeSelection(renderer);
    }

    /* MAIN LOOP */
    while(!quit){
        while(SDL_PollEvent(&event)){
            if(event.type==SDL_EVENT_QUIT) quit=true;
            if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN){
                SDL_GetMouseState(&mx,&my);
                if(mx>=FS_X && mx<=FS_X+FS_SIZE && my>=FS_Y && my<=FS_Y+FS_SIZE){
                    isFullscreen=!isFullscreen;
                    SDL_SetWindowFullscreen(window,isFullscreen?SDL_WINDOW_FULLSCREEN:0);
                }else if(mx>=BTN_X && mx<=BTN_X+BTN_W && my>=BTN_Y && my<=BTN_Y+BTN_H){
                    resetGame();
                }else if (!gameOver && !animating) {
    if (mode == MODE_FRIEND) {
        // Both players can click
        startDropAnimation((int)(mx / CELL));
    } 
    else if (mode == MODE_AI && currentPlayer == 1) {
        // Only human clicks in AI mode
        startDropAnimation((int)(mx / CELL));
    }
}

            }
        }

        if(mode==MODE_AI && currentPlayer==2 && !animating && !gameOver){
            SDL_Delay(200);
            aiMove();
        }

        updateAnimation(window);
        drawBoard(renderer);
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}