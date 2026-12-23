#include "util.h"
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
using namespace std;

const int SIZE = 10;
const int CELL_SIZE = 60;
const int BOARD_OFFSET_X = 100;
const int BOARD_OFFSET_Y = 50;
const int WIN_WIDTH = 800;
const int WIN_HEIGHT = 760;

const int STATE_MENU = 0;
const int STATE_PLAYING = 1;
const int STATE_INSTRUCTIONS = 2;
const int STATE_HIGHSCORE = 3;
const int STATE_GAMEOVER = 4;

int gameState = STATE_MENU;

int taxiRow = 1;
int taxiCol = 1;

int passengerRow = 1;
int passengerCol = 2;

int destinationRow = 8;
int destinationCol = 8;

int score = 0;
int fuel = 100;
int movesLeft = 120;
int level = 1;
int distanceTravelled = 0;
int highScore = 0;
bool newHighScore = false;

bool hasPassenger = false;
string statusMessage = "Pick up the passenger (P)!";

char city[SIZE][SIZE+1] = {
    "##########",
    "#........#",
    "#..##....#",
    "#........#",
    "#....#...#",
    "#........#",
    "#..#.....#",
    "#........#",
    "#........#",
    "##########"
};

bool traffic[SIZE][SIZE] = {false};

void SetCanvasSize(int width, int height)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void loadHighScore()
{
    highScore = 0;
    ifstream inputFile("highscore.txt");
    if(inputFile)
    {
        inputFile >> highScore;
    }
    inputFile.close();
}

void saveHighScore()
{
    loadHighScore();
    newHighScore = false;
    if(score > highScore)
    {
        highScore = score;
        ofstream outputFile("highscore.txt");
        outputFile << score;
        outputFile.close();
        newHighScore = true;
    }
}

void createTraffic()
{
    int count = 0;
    while(count < 8)
    {
        int r = rand() % SIZE;
        int c = rand() % SIZE;

        if(city[r][c] == '.' &&
           !(r == taxiRow && c == taxiCol) &&
           !traffic[r][c])
        {
            traffic[r][c] = true;
            count++;
        }
    }
}

void randomRoadPosition(int &r, int &c)
{
    do
    {
        r = rand() % SIZE;
        c = rand() % SIZE;
    } while(city[r][c] != '.' ||
            traffic[r][c] ||
            (r == taxiRow && c == taxiCol));
}

void generatePassenger()
{
    randomRoadPosition(passengerRow, passengerCol);
    do
    {
        randomRoadPosition(destinationRow, destinationCol);
    } while(destinationRow == passengerRow &&
            destinationCol == passengerCol);
}

void startGame()
{
    taxiRow = 1;
    taxiCol = 1;

    score = 0;
    fuel = 100;
    movesLeft = 120;
    level = 1;
    distanceTravelled = 0;
    hasPassenger = false;
    newHighScore = false;
    statusMessage = "Pick up the passenger (P)!";

    for(int i = 0; i < SIZE; i++)
    {
        for(int j = 0; j < SIZE; j++)
        {
            traffic[i][j] = false;
        }
    }

    createTraffic();
    generatePassenger();
    gameState = STATE_PLAYING;
}

bool isValidMove(int r, int c)
{
    if(r < 0 || r >= SIZE || c < 0 || c >= SIZE)
    {
        statusMessage = "You cannot leave the city!";
        return false;
    }

    if(city[r][c] == '#')
    {
        statusMessage = "Road blocked by building!";
        return false;
    }

    if(traffic[r][c])
    {
        statusMessage = "Traffic obstacle! Choose another road.";
        return false;
    }

    return true;
}

void pickupPassenger()
{
    if(!hasPassenger && taxiRow == passengerRow && taxiCol == passengerCol)
    {
        hasPassenger = true;
        distanceTravelled = 0;
        statusMessage = "Picked up! Drive to destination (D).";
    }
}

void dropPassenger()
{
    if(hasPassenger && taxiRow == destinationRow && taxiCol == destinationCol)
    {
        int earnedPoints = 100 + (distanceTravelled * 10);
        score += earnedPoints;
        hasPassenger = false;

        if(score >= 700)
        {
            level = 3;
        }
        else if(score >= 300)
        {
            level = 2;
        }

        statusMessage = "Dropped off! +" + Num2Str(earnedPoints) + " pts. New passenger!";
        generatePassenger();
    }
}

void moveTaxi(int dRow, int dCol)
{
    if(gameState != STATE_PLAYING)
    {
        return;
    }

    int newRow = taxiRow + dRow;
    int newCol = taxiCol + dCol;

    if(isValidMove(newRow, newCol))
    {
        taxiRow = newRow;
        taxiCol = newCol;

        fuel--;
        movesLeft--;

        if(hasPassenger)
        {
            distanceTravelled++;
        }

        statusMessage = hasPassenger ? "Take passenger to destination (D)." : "Pick up the passenger (P)!";

        pickupPassenger();
        dropPassenger();

        if(fuel <= 0 || movesLeft <= 0)
        {
            saveHighScore();
            gameState = STATE_GAMEOVER;
        }
    }

    glutPostRedisplay();
}

void drawCell(int row, int col, float* color)
{
    int x = BOARD_OFFSET_X + col * CELL_SIZE;
    int y = BOARD_OFFSET_Y + (SIZE - 1 - row) * CELL_SIZE;
    DrawSquare(x, y, CELL_SIZE, color);
}

void GameDisplay()
{
    glClearColor(0.12f, 0.14f, 0.18f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if(gameState == STATE_MENU)
    {
        DrawString(250, 560, "RUSH HOUR TAXI GAME", colors[YELLOW]);
        DrawRoundRect(230, 400, 340, 50, colors[DARK_SLATE_GRAY], 10);
        DrawString(285, 417, "1. Start Game", colors[WHITE]);

        DrawRoundRect(230, 330, 340, 50, colors[DARK_SLATE_GRAY], 10);
        DrawString(285, 347, "2. Instructions", colors[WHITE]);

        DrawRoundRect(230, 260, 340, 50, colors[DARK_SLATE_GRAY], 10);
        DrawString(285, 277, "3. High Score", colors[WHITE]);

        DrawRoundRect(230, 190, 340, 50, colors[DARK_SLATE_GRAY], 10);
        DrawString(285, 207, "4. Exit", colors[WHITE]);

        DrawString(245, 110, "Press 1, 2, 3, or 4 on keyboard", colors[LIGHT_GRAY]);
    }
    else if(gameState == STATE_INSTRUCTIONS)
    {
        DrawString(280, 620, "INSTRUCTIONS", colors[YELLOW]);
        DrawString(160, 540, "Controls: W/A/S/D or Arrow Keys to move", colors[WHITE]);
        DrawString(160, 490, "Q = Quit to Menu   |   ESC = Exit", colors[WHITE]);

        DrawSquare(160, 400, 30, colors[YELLOW]);
        DrawString(210, 407, "Taxi (You)", colors[WHITE]);

        DrawCircle(175, 355, 15, colors[CYAN]);
        DrawString(210, 347, "Passenger (Pick up)", colors[WHITE]);

        DrawSquare(160, 290, 30, colors[LIME_GREEN]);
        DrawString(210, 297, "Destination (Drop off)", colors[WHITE]);

        DrawSquare(160, 230, 30, colors[RED]);
        DrawString(210, 237, "Traffic Obstacle (Blocked)", colors[WHITE]);

        DrawSquare(160, 170, 30, colors[SLATE_GRAY]);
        DrawString(210, 177, "Building (Wall)", colors[WHITE]);

        DrawString(240, 90, "Press M or B to return to Menu", colors[GOLD]);
    }
    else if(gameState == STATE_HIGHSCORE)
    {
        DrawString(290, 480, "HIGH SCORE", colors[YELLOW]);
        DrawString(260, 390, "Highest Score: " + Num2Str(highScore), colors[LIME_GREEN]);
        DrawString(240, 250, "Press M or B to return to Menu", colors[GOLD]);
    }
    else if(gameState == STATE_PLAYING)
    {
        DrawString(100, 710, "Score: " + Num2Str(score), colors[WHITE]);
        DrawString(260, 710, "Fuel: " + Num2Str(fuel), colors[GOLD]);
        DrawString(410, 710, "Moves: " + Num2Str(movesLeft), colors[CYAN]);
        DrawString(580, 710, "Level: " + Num2Str(level), colors[LIME_GREEN]);

        for(int i = 0; i < SIZE; i++)
        {
            for(int j = 0; j < SIZE; j++)
            {
                int x = BOARD_OFFSET_X + j * CELL_SIZE;
                int y = BOARD_OFFSET_Y + (SIZE - 1 - i) * CELL_SIZE;

                if(city[i][j] == '#')
                {
                    DrawSquare(x, y, CELL_SIZE, colors[DARK_SLATE_GRAY]);
                    DrawRectangle(x + 4, y + 4, CELL_SIZE - 8, CELL_SIZE - 8, colors[SLATE_GRAY]);
                }
                else
                {
                    DrawSquare(x, y, CELL_SIZE, colors[DIM_GRAY]);
                    DrawLine(x, y, x + CELL_SIZE, y, 1, colors[GRAY]);
                    DrawLine(x, y, x, y + CELL_SIZE, 1, colors[GRAY]);
                }

                if(traffic[i][j])
                {
                    DrawRoundRect(x + 8, y + 12, CELL_SIZE - 16, CELL_SIZE - 24, colors[RED], 6);
                    DrawString(x + 22, y + 22, "X", colors[WHITE]);
                }
            }
        }

        if(!hasPassenger)
        {
            int px = BOARD_OFFSET_X + passengerCol * CELL_SIZE + CELL_SIZE / 2;
            int py = BOARD_OFFSET_Y + (SIZE - 1 - passengerRow) * CELL_SIZE + CELL_SIZE / 2;
            DrawCircle(px, py, 18, colors[CYAN]);
            DrawString(px - 8, py - 8, "P", colors[BLACK]);
        }
        else
        {
            int dx = BOARD_OFFSET_X + destinationCol * CELL_SIZE;
            int dy = BOARD_OFFSET_Y + (SIZE - 1 - destinationRow) * CELL_SIZE;
            DrawRoundRect(dx + 8, dy + 8, CELL_SIZE - 16, CELL_SIZE - 16, colors[LIME_GREEN], 8);
            DrawString(dx + 22, dy + 22, "D", colors[BLACK]);
        }

        int tx = BOARD_OFFSET_X + taxiCol * CELL_SIZE;
        int ty = BOARD_OFFSET_Y + (SIZE - 1 - taxiRow) * CELL_SIZE;
        DrawRoundRect(tx + 6, ty + 10, CELL_SIZE - 12, CELL_SIZE - 20, colors[YELLOW], 8);
        DrawRectangle(tx + 14, ty + 18, CELL_SIZE - 28, CELL_SIZE - 36, colors[ORANGE]);
        DrawString(tx + 22, ty + 22, "T", colors[BLACK]);

        DrawString(100, 668, statusMessage, colors[WHITE]);
        DrawString(100, 18, "W/A/S/D or Arrows: Move   |   Q: Menu", colors[LIGHT_GRAY]);
    }
    else if(gameState == STATE_GAMEOVER)
    {
        DrawString(300, 520, "GAME OVER", colors[RED]);

        if(fuel <= 0)
        {
            DrawString(240, 450, "Your taxi ran out of fuel!", colors[WHITE]);
        }
        else
        {
            DrawString(250, 450, "You ran out of moves!", colors[WHITE]);
        }

        DrawString(270, 390, "Final Score: " + Num2Str(score), colors[YELLOW]);
        DrawString(270, 340, "Level Reached: " + Num2Str(level), colors[LIME_GREEN]);
        DrawString(270, 290, "Highest Score: " + Num2Str(highScore), colors[CYAN]);

        if(newHighScore)
        {
            DrawString(230, 230, "Congratulations! New High Score!", colors[GOLD]);
        }

        DrawString(210, 150, "Press 1 to Play Again  |  M for Menu", colors[LIGHT_GRAY]);
    }

    glutSwapBuffers();
}

void NonPrintableKeys(int key, int x, int y)
{
    if(gameState == STATE_PLAYING)
    {
        if(key == GLUT_KEY_LEFT)
        {
            moveTaxi(0, -1);
        }
        else if(key == GLUT_KEY_RIGHT)
        {
            moveTaxi(0, 1);
        }
        else if(key == GLUT_KEY_UP)
        {
            moveTaxi(-1, 0);
        }
        else if(key == GLUT_KEY_DOWN)
        {
            moveTaxi(1, 0);
        }
    }
}

void PrintableKeys(unsigned char key, int x, int y)
{
    if(key == KEY_ESC)
    {
        exit(0);
    }

    if(gameState == STATE_MENU)
    {
        if(key == '1')
        {
            startGame();
        }
        else if(key == '2')
        {
            gameState = STATE_INSTRUCTIONS;
        }
        else if(key == '3')
        {
            loadHighScore();
            gameState = STATE_HIGHSCORE;
        }
        else if(key == '4')
        {
            exit(0);
        }
    }
    else if(gameState == STATE_INSTRUCTIONS || gameState == STATE_HIGHSCORE)
    {
        if(key == 'm' || key == 'M' || key == 'b' || key == 'B')
        {
            gameState = STATE_MENU;
        }
    }
    else if(gameState == STATE_GAMEOVER)
    {
        if(key == '1')
        {
            startGame();
        }
        else if(key == 'm' || key == 'M')
        {
            gameState = STATE_MENU;
        }
    }
    else if(gameState == STATE_PLAYING)
    {
        if(key == 'w' || key == 'W')
        {
            moveTaxi(-1, 0);
        }
        else if(key == 's' || key == 'S')
        {
            moveTaxi(1, 0);
        }
        else if(key == 'a' || key == 'A')
        {
            moveTaxi(0, -1);
        }
        else if(key == 'd' || key == 'D')
        {
            moveTaxi(0, 1);
        }
        else if(key == 'q' || key == 'Q')
        {
            gameState = STATE_MENU;
        }
    }

    glutPostRedisplay();
}

void Timer(int m)
{
    glutPostRedisplay();
    glutTimerFunc(1000.0 / FPS, Timer, 0);
}

int main(int argc, char* argv[])
{
    InitRandomizer();
    loadHighScore();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(WIN_WIDTH, WIN_HEIGHT);
    glutCreateWindow("Rush Hour Taxi");

    SetCanvasSize(WIN_WIDTH, WIN_HEIGHT);

    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutKeyboardFunc(PrintableKeys);
    glutTimerFunc(1000.0 / FPS, Timer, 0);

    glutMainLoop();
    return 0;
}
