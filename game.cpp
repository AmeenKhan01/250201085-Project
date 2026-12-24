/*
 * ============================================================
 *  Name:     Muhammad Ameen
 *  Roll No:  250201085
 *  Section:  CS07 B
 *  File:     250201085_project.cpp
 *  Project:  Rush Hour Taxi Game (OpenGL / GLUT + util.h)
 * ============================================================
 *
 *  HOW TO BUILD AND RUN (Starter-Code folder mein):
 *    1. Is file ko Starter-Code folder mein rakhein
 *    2. Makefile mein OBJS = util.o 250201085_project.o karein
 *       (ya is file ka code game.cpp mein paste kar dein)
 *    3. make
 *    4. ./game
 * ============================================================
 */

#include "util.h"
#include <iostream>
#include <fstream>
#include <string>
#include <cmath>
#include <cstdlib>

using namespace std;

// ============================================================
//  A. SCREEN AUR BOARD KI NAAP
// ============================================================
const int WIN_WIDTH      = 900;   // Left 600 board + Right 300 side panel
const int WIN_HEIGHT     = 700;
const int ROWS           = 20;
const int COLS           = 20;
const int CELL_SIZE      = 30;    // 20 * 30 = 600 px poora fit
const int BOARD_OFFSET_X = 0;
const int BOARD_OFFSET_Y = 50;    // Vertically center: (700 - 600) / 2 = 50

// ============================================================
//  B. DATA STRUCTURES
// ============================================================
enum TaxiColor {
    TAXI_YELLOW = 0,
    TAXI_RED    = 1
};

enum GameState {
    STATE_MENU        = 0,
    STATE_CHOOSE_TAXI = 1,
    STATE_ENTER_NAME  = 2,
    STATE_LEADERBOARD = 3,
    STATE_PLAYING     = 4,
    STATE_OVER        = 5
};

struct Taxi {
    int row;
    int col;
    TaxiColor color;
    int moveDelayMs;   // Peeli tez (kam waqfa), laal sust (zyada waqfa)
    int lastMoveMs;    // Timer check ke liye (sleep nahi)
    int safeUntilMs;   // Hit ke baad 1 second (1000 ms) hifazat
};

struct Passenger {
    int row;
    int col;
    int destRow;
    int destCol;
    bool pickedUp;     // true = taxi mein betha hai, false = road par khara hai
};

struct Car {
    int row;
    int col;
    int dir;           // 0 = upar, 1 = neeche, 2 = left, 3 = right
    int colorIndex;    // colors[] ka index (BLUE / GREEN / PURPLE / ORANGE)
    int speedDelayMs;  // Har move ka waqfa (300-500 ms, har 2 drops par kam hoga)
    int lastMoveMs;
    bool overtaken;    // Ek hi car par baar baar +1 rokne ke liye
};

struct Game {
    int score;
    int timeLeftSec;   // 180 second ulta ginna
    int drops;         // Kamyab drops ki ginti
    string playerName; // Space ke baghair naam
    GameState state;
    bool won;          // 100 points poore honay par true
    int lastSecondMs;  // 1-second countdown tracker
    string statusMsg;  // Side panel mein aakhri event dikhane ke liye
};

// ============================================================
//  C. BOARD DESIGN (20x20)
//  0 = Road, 1 = Building, 2 = Tree, 3 = Box
//  - Chaaron corners (0,0), (0,19), (19,0), (19,19) road hain
//  - Koi band gali (dead end) nahi: har road cell aapas mein jura hai
//  - 3 Trees (2) aur 3 Boxes (3) = 6 obstacles road par hain
// ============================================================
int board[ROWS][COLS] = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0},
    {0,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0},
    {0,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0},
    {0,0,0,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,3,0,0,0,0,0,0,0},
    {0,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0},
    {0,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0},
    {0,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0,0},
    {0,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0},
    {0,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0},
    {0,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0},
    {0,0,0,0,0,0,0,3,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0},
    {0,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0},
    {0,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0},
    {0,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

// ============================================================
//  GLOBAL VARIABLES + DYNAMIC ARRAYS
// ============================================================
Taxi taxi;
Game game;

// Dynamic arrays: new[] se banenge, game khatam par delete[]
Passenger* passengers = NULL;
int passengerCount = 0;

Car* cars = NULL;
int carCount = 0;
int baseCarDelayMs = 460;   // Shuruati car waqfa (300-500 ms ke darmiyan)

// Leaderboard arrays (size 5)
const string HIGHSCORE_FILE = "highscores.txt";
string lbNames[5];
int lbScores[5];
int lbCount = 0;

// Doosri cars ke rang: neela, hara, jamni, narangi (laal/peela kabhi nahi)
const int CAR_PALETTE[4] = { BLUE, FOREST_GREEN, PURPLE, ORANGE };

// Directions: 0=upar, 1=neeche, 2=left, 3=right
const int DROW[4] = { -1,  1,  0,  0 };
const int DCOL[4] = {  0,  0, -1,  1 };

// ============================================================
//  COORDINATE HELPER: cellToPixel
//  SetCanvasSize mein (0,0) bottom-left hai, is liye:
//    x = BOARD_OFFSET_X + col * 30
//    y = BOARD_OFFSET_Y + (ROWS - 1 - row) * 30
//  Is se row=0 upar aur row=19 neeche rehta hai.
// ============================================================
void cellToPixel(int row, int col, int &x, int &y) {
    x = BOARD_OFFSET_X + col * CELL_SIZE;
    y = BOARD_OFFSET_Y + (ROWS - 1 - row) * CELL_SIZE;
}

int manhattanDist(int r1, int c1, int r2, int c2) {
    return ABS(r1 - r2) + ABS(c1 - c2);
}

// ============================================================
//  MEMORY CLEANUP (delete[])
// ============================================================
void freeDynamicArrays() {
    if (passengers != NULL) {
        delete[] passengers;
        passengers = NULL;
    }
    passengerCount = 0;

    if (cars != NULL) {
        delete[] cars;
        cars = NULL;
    }
    carCount = 0;
}

// ============================================================
//  E. LEADERBOARD FILE (highscores.txt)
// ============================================================
void sortLeaderboard() {
    for (int i = 0; i < lbCount - 1; i++) {
        for (int j = i + 1; j < lbCount; j++) {
            if (lbScores[j] > lbScores[i]) {
                int tmpScore = lbScores[i];
                lbScores[i] = lbScores[j];
                lbScores[j] = tmpScore;

                string tmpName = lbNames[i];
                lbNames[i] = lbNames[j];
                lbNames[j] = tmpName;
            }
        }
    }
}

void loadLeaderboard() {
    lbCount = 0;
    ifstream fin(HIGHSCORE_FILE.c_str());
    if (!fin.is_open()) {
        // File na ho to leaderboard khaali, koi error nahi
        return;
    }
    string name;
    int sc;
    while (lbCount < 5 && (fin >> name >> sc)) {
        lbNames[lbCount] = name;
        lbScores[lbCount] = sc;
        lbCount++;
    }
    fin.close();
    sortLeaderboard();
}

void saveLeaderboard() {
    ofstream fout(HIGHSCORE_FILE.c_str());
    if (!fout.is_open()) return;
    for (int i = 0; i < lbCount; i++) {
        fout << lbNames[i] << " " << lbScores[i] << "\n";
    }
    fout.close();
}

void updateLeaderboard(const string &name, int newScore) {
    loadLeaderboard();
    string safeName = name.empty() ? "Player" : name;

    if (lbCount < 5) {
        lbNames[lbCount] = safeName;
        lbScores[lbCount] = newScore;
        lbCount++;
        sortLeaderboard();
        saveLeaderboard();
    } else if (newScore > lbScores[lbCount - 1]) {
        // Naya score sab se chhote se bara hai -> us ki jagah le
        lbNames[lbCount - 1] = safeName;
        lbScores[lbCount - 1] = newScore;
        sortLeaderboard();
        saveLeaderboard();
    }
}

// ============================================================
//  OCCUPANCY & RANDOM ROAD CELL HELPERS
// ============================================================
bool isOccupiedByPassenger(int r, int c, int ignoreIdx = -1) {
    for (int i = 0; i < passengerCount; i++) {
        if (i == ignoreIdx) continue;
        if (!passengers[i].pickedUp && passengers[i].row == r && passengers[i].col == c) {
            return true;
        }
    }
    return false;
}

bool isOccupiedByCar(int r, int c, int ignoreIdx = -1) {
    for (int i = 0; i < carCount; i++) {
        if (i == ignoreIdx) continue;
        if (cars[i].row == r && cars[i].col == c) {
            return true;
        }
    }
    return false;
}

// Aisi random road cell dhoondna jahan building/tree/box/taxi/car/passenger na ho
void findFreeRoadCell(int &outRow, int &outCol, bool avoidTaxi = true) {
    for (int tries = 0; tries < 500; tries++) {
        int r = rand() % ROWS;
        int c = rand() % COLS;
        if (board[r][c] != 0) continue;
        if (avoidTaxi && r == taxi.row && c == taxi.col) continue;
        if (isOccupiedByPassenger(r, c)) continue;
        if (isOccupiedByCar(r, c)) continue;
        outRow = r;
        outCol = c;
        return;
    }
    // Fallback agar bohat kam jagah bachi ho
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (board[r][c] == 0 && !(avoidTaxi && r == taxi.row && c == taxi.col) &&
                !isOccupiedByPassenger(r, c) && !isOccupiedByCar(r, c)) {
                outRow = r;
                outCol = c;
                return;
            }
        }
    }
    outRow = 0;
    outCol = 0;
}

// Destination ke liye koi bhi road cell jo taxi se kam az kam thori door ho
void findDestinationCell(int &outRow, int &outCol) {
    for (int tries = 0; tries < 500; tries++) {
        int r = rand() % ROWS;
        int c = rand() % COLS;
        if (board[r][c] != 0) continue;
        if (manhattanDist(r, c, taxi.row, taxi.col) < 5) continue;
        outRow = r;
        outCol = c;
        return;
    }
    findFreeRoadCell(outRow, outCol, true);
}

// ============================================================
//  GAME START & END
// ============================================================
void applyTaxiColor(TaxiColor c) {
    taxi.color = c;
    // Peeli tez (kam waqfa = 90 ms), laal sust (zyada waqfa = 175 ms)
    taxi.moveDelayMs = (c == TAXI_YELLOW) ? 90 : 175;
}

void spawnSinglePassenger(int idx) {
    int r, c;
    findFreeRoadCell(r, c, true);
    passengers[idx].row = r;
    passengers[idx].col = c;
    passengers[idx].destRow = -1;
    passengers[idx].destCol = -1;
    passengers[idx].pickedUp = false;
}

void initSingleCar(Car &car, int idx, int nowMs) {
    int r, c;
    findFreeRoadCell(r, c, true);
    car.row = r;
    car.col = c;
    car.dir = rand() % 4;
    car.colorIndex = CAR_PALETTE[idx % 4];
    car.speedDelayMs = baseCarDelayMs - (idx % 3) * 30;
    if (car.speedDelayMs < 180) car.speedDelayMs = 180;
    car.lastMoveMs = nowMs;
    car.overtaken = false;
}

void startNewGame() {
    freeDynamicArrays();

    int now = glutGet(GLUT_ELAPSED_TIME);

    // Taxi corner (0,0) se shuru
    taxi.row = 0;
    taxi.col = 0;
    taxi.lastMoveMs = now;
    taxi.safeUntilMs = now + 1000; // Shuru mein 1 sec safety

    game.score = 0;
    game.timeLeftSec = 180; // 3 minute
    game.drops = 0;
    game.won = false;
    game.lastSecondMs = now;
    game.statusMsg = "Game Started! Pick up a passenger.";
    game.state = STATE_PLAYING;

    baseCarDelayMs = 460;

    // Shuru mein 4 passengers dynamic array mein
    passengerCount = 4;
    passengers = new Passenger[passengerCount];
    for (int i = 0; i < passengerCount; i++) {
        passengers[i].row = -1;
        passengers[i].col = -1;
        passengers[i].pickedUp = false;
    }
    for (int i = 0; i < passengerCount; i++) {
        spawnSinglePassenger(i);
    }

    // Shuru mein 4 cars dynamic array mein
    carCount = 4;
    cars = new Car[carCount];
    for (int i = 0; i < carCount; i++) {
        cars[i].row = -1;
        cars[i].col = -1;
    }
    for (int i = 0; i < carCount; i++) {
        initSingleCar(cars[i], i, now);
    }
}

void endGame(bool playerWon) {
    game.won = playerWon;
    game.state = STATE_OVER;
    updateLeaderboard(game.playerName, game.score);
    // Game khatam par dynamic arrays delete[]
    freeDynamicArrays();
}

// ============================================================
//  HAR 2 DROPS PAR: EK CAR AUR + SAB KI SPEED BARHE
// ============================================================
void addCarAndSpeedUp() {
    int now = glutGet(GLUT_ELAPSED_TIME);

    // Dynamic array ko bara karna: new[] -> copy -> delete[]
    Car* newCars = new Car[carCount + 1];
    for (int i = 0; i < carCount; i++) {
        newCars[i] = cars[i];
    }
    delete[] cars;
    cars = newCars;

    // Sab cars ki speed thodi barh jaye (waqfa kam)
    baseCarDelayMs -= 40;
    if (baseCarDelayMs < 180) baseCarDelayMs = 180;

    for (int i = 0; i < carCount; i++) {
        cars[i].speedDelayMs -= 40;
        if (cars[i].speedDelayMs < 160) cars[i].speedDelayMs = 160;
    }

    // Nayi car aakhri index par
    cars[carCount].row = -1;
    cars[carCount].col = -1;
    initSingleCar(cars[carCount], carCount, now);
    carCount++;
}

// ============================================================
//  G. POINTS AUR COLLISION HELPERS
// ============================================================
void applyHitPenalty(int penalty, const string &msg) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    if (now < taxi.safeUntilMs) return; // 1 second hifazat active hai
    game.score -= penalty;
    taxi.safeUntilMs = now + 1000;
    game.statusMsg = msg;
}

int getSeatedPassengerIndex() {
    for (int i = 0; i < passengerCount; i++) {
        if (passengers[i].pickedUp) return i;
    }
    return -1;
}

// Overtake check: passenger betha ho aur taxi kisi car ke bilkul barabar wale
// khane se guzre -> +1. Ek hi car par dobara tab tak nahi jab tak door na ho.
void checkOvertake() {
    bool hasPassenger = (getSeatedPassengerIndex() != -1);

    for (int i = 0; i < carCount; i++) {
        int dist = manhattanDist(taxi.row, taxi.col, cars[i].row, cars[i].col);

        if (dist >= 3) {
            // Car door ho gayi -> ab dobara overtake count ho sakta hai
            cars[i].overtaken = false;
        } else if (hasPassenger && dist == 1 && !cars[i].overtaken) {
            game.score += 1;
            cars[i].overtaken = true;
            game.statusMsg = "Overtake! +1";

            if (game.score >= 100) {
                endGame(true);
                return;
            }
        }
    }
}

// ============================================================
//  F. TAXI MOVEMENT
// ============================================================
void moveTaxi(int dRow, int dCol) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    if (now - taxi.lastMoveMs < taxi.moveDelayMs) return;

    int newRow = taxi.row + dRow;
    int newCol = taxi.col + dCol;

    // Board se bahar ya building (1)? Move nahi
    if (newRow < 0 || newRow >= ROWS || newCol < 0 || newCol >= COLS) return;
    if (board[newRow][newCol] == 1) return;

    // Tree (2) ya Box (3)? Hit penalty + move rok dein
    if (board[newRow][newCol] == 2 || board[newRow][newCol] == 3) {
        int pen = (taxi.color == TAXI_YELLOW) ? 4 : 2;
        applyHitPenalty(pen, "Hit Obstacle! -" + Num2Str(pen));
        taxi.lastMoveMs = now;
        return;
    }

    // Doosri car se takkar? Hit penalty + move rok dein
    if (isOccupiedByCar(newRow, newCol)) {
        int pen = (taxi.color == TAXI_YELLOW) ? 2 : 3;
        applyHitPenalty(pen, "Hit Car! -" + Num2Str(pen));
        taxi.lastMoveMs = now;
        return;
    }

    // Khare passenger se takkar? -5, person wahi khara rahe, move rok dein
    if (isOccupiedByPassenger(newRow, newCol)) {
        applyHitPenalty(5, "Hit Person! -5");
        taxi.lastMoveMs = now;
        return;
    }

    // Road bilkul saaf hai -> taxi aage barhe
    taxi.row = newRow;
    taxi.col = newCol;
    taxi.lastMoveMs = now;

    checkOvertake();
}

// ============================================================
//  H. PASSENGER PICKUP & DROP (SPACEBAR)
// ============================================================
void handleSpacebar() {
    int seatedIdx = getSeatedPassengerIndex();

    if (seatedIdx == -1) {
        // Koi passenger betha nahi -> barabar wale khane mein passenger check karein
        for (int i = 0; i < passengerCount; i++) {
            if (!passengers[i].pickedUp &&
                manhattanDist(taxi.row, taxi.col, passengers[i].row, passengers[i].col) == 1) {
                passengers[i].pickedUp = true;
                findDestinationCell(passengers[i].destRow, passengers[i].destCol);
                game.statusMsg = "Passenger picked up! Go to GREEN.";
                return;
            }
        }
    } else {
        // Passenger betha hai -> sirf destination par pohanch kar utrega
        if (taxi.row == passengers[seatedIdx].destRow &&
            taxi.col == passengers[seatedIdx].destCol) {
            game.score += 10;
            game.drops += 1;
            game.statusMsg = "Drop Success! +10";

            // Drop ke baad naya passenger spawn (kul hamesha 4)
            spawnSinglePassenger(seatedIdx);

            // 100 points poore hon to foran jeet
            if (game.score >= 100) {
                endGame(true);
                return;
            }

            // Har 2 drops par ek car aur + sab ki speed barhe
            if (game.drops % 2 == 0) {
                addCarAndSpeedUp();
                game.statusMsg = "Drop +10! New car & faster traffic!";
            }
        }
    }
}

// ============================================================
//  I. DOOSRI CARS MOVEMENT (RUKTI NAHI)
// ============================================================
bool isCarCellOpen(int r, int c, int carIdx) {
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS) return false;
    if (board[r][c] != 0) return false; // Building/Tree/Box par nahi
    if (isOccupiedByCar(r, c, carIdx)) return false;
    if (isOccupiedByPassenger(r, c)) return false;
    return true;
}

void updateCars(int nowMs) {
    for (int i = 0; i < carCount; i++) {
        if (nowMs - cars[i].lastMoveMs < cars[i].speedDelayMs) continue;
        cars[i].lastMoveMs = nowMs;

        int nr = cars[i].row + DROW[cars[i].dir];
        int nc = cars[i].col + DCOL[cars[i].dir];

        // Agar car seedha taxi se takraye -> car hit penalty + naya rasta le
        if (nr == taxi.row && nc == taxi.col) {
            int pen = (taxi.color == TAXI_YELLOW) ? 2 : 3;
            applyHitPenalty(pen, "Car Hit You! -" + Num2Str(pen));
        } else if (isCarCellOpen(nr, nc, i)) {
            cars[i].row = nr;
            cars[i].col = nc;
            continue;
        }

        // Aage rasta band hai -> koi bhi khuli random direction chunein (rukti nahi)
        int validDirs[4];
        int validCount = 0;
        for (int d = 0; d < 4; d++) {
            int tr = cars[i].row + DROW[d];
            int tc = cars[i].col + DCOL[d];
            if (tr == taxi.row && tc == taxi.col) continue;
            if (isCarCellOpen(tr, tc, i)) {
                validDirs[validCount++] = d;
            }
        }
        if (validCount > 0) {
            int chosen = validDirs[rand() % validCount];
            cars[i].dir = chosen;
            cars[i].row += DROW[chosen];
            cars[i].col += DCOL[chosen];
        }
    }
    if (game.state == STATE_PLAYING) {
        checkOvertake();
    }
}

// ============================================================
//  K. DRAWING FUNCTIONS (util.h ke sath)
// ============================================================
void drawBoard() {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int x, y;
            cellToPixel(r, c, x, y);

            if (board[r][c] == 1) {
                // Building: kaala square
                DrawSquare(x, y, CELL_SIZE, colors[BLACK]);
            } else {
                // Road: safed square + halki grid line
                DrawSquare(x, y, CELL_SIZE, colors[WHITE]);
                DrawLine(x, y, x + CELL_SIZE, y, 1, colors[LIGHT_GRAY]);
                DrawLine(x, y, x, y + CELL_SIZE, 1, colors[LIGHT_GRAY]);
            }

            if (board[r][c] == 2) {
                // Tree: bhura tana + hara circle
                DrawRectangle(x + 12, y + 3, 6, 12, colors[SADDLE_BROWN]);
                DrawCircle(x + 15, y + 19, 9, colors[FOREST_GREEN]);
            } else if (board[r][c] == 3) {
                // Box: bhura square
                DrawSquare(x + 5, y + 5, CELL_SIZE - 10, colors[SIENNA]);
            }
        }
    }

    // Board border
    int bx = BOARD_OFFSET_X;
    int by = BOARD_OFFSET_Y;
    int bw = COLS * CELL_SIZE;
    int bh = ROWS * CELL_SIZE;
    DrawLine(bx, by, bx + bw, by, 2, colors[BLACK]);
    DrawLine(bx + bw, by, bx + bw, by + bh, 2, colors[BLACK]);
    DrawLine(bx + bw, by + bh, bx, by + bh, 2, colors[BLACK]);
    DrawLine(bx, by + bh, bx, by, 2, colors[BLACK]);
}

void drawDestination() {
    int seatedIdx = getSeatedPassengerIndex();
    if (seatedIdx == -1) return;

    int x, y;
    cellToPixel(passengers[seatedIdx].destRow, passengers[seatedIdx].destCol, x, y);

    // Green chamakta square (pulsing bright green / lime)
    int now = glutGet(GLUT_ELAPSED_TIME);
    bool bright = ((now / 250) % 2 == 0);
    DrawSquare(x + 2, y + 2, CELL_SIZE - 4, bright ? colors[LIME] : colors[GREEN]);
    DrawSquare(x + 8, y + 8, CELL_SIZE - 16, colors[PALE_GREEN]);
}

void drawVehicle(int row, int col, float* bodyColor) {
    int x, y;
    cellToPixel(row, col, x, y);

    // Body rectangle
    DrawRectangle(x + 3, y + 8, CELL_SIZE - 6, 14, bodyColor);
    // Chhoti window
    DrawRectangle(x + 8, y + 14, 14, 6, colors[LIGHT_SKY_BLUE]);
    // 2 kaale circle wheels
    DrawCircle(x + 8,  y + 7, 4, colors[BLACK]);
    DrawCircle(x + 22, y + 7, 4, colors[BLACK]);
}

void drawTaxi() {
    int now = glutGet(GLUT_ELAPSED_TIME);
    // Hit ke 1 second baad hifazat ke dauran halka blink
    if (now < taxi.safeUntilMs && ((now / 120) % 2 == 0)) {
        return;
    }
    float* col = (taxi.color == TAXI_YELLOW) ? colors[GOLD] : colors[RED];
    drawVehicle(taxi.row, taxi.col, col);
}

void drawCars() {
    for (int i = 0; i < carCount; i++) {
        drawVehicle(cars[i].row, cars[i].col, colors[cars[i].colorIndex]);
    }
}

void drawPassengers() {
    for (int i = 0; i < passengerCount; i++) {
        if (passengers[i].pickedUp) continue;

        int x, y;
        cellToPixel(passengers[i].row, passengers[i].col, x, y);

        // Stick figure: circle sar, line jism, bazu, do line tangen
        DrawCircle(x + 15, y + 23, 4, colors[BLACK]);            // Sar
        DrawLine(x + 15, y + 19, x + 15, y + 10, 2, colors[BLACK]); // Jism
        DrawLine(x + 9,  y + 16, x + 21, y + 16, 2, colors[BLACK]); // Bazu
        DrawLine(x + 15, y + 10, x + 10, y + 3,  2, colors[BLACK]); // Left tang
        DrawLine(x + 15, y + 10, x + 20, y + 3,  2, colors[BLACK]); // Right tang
    }
}

void drawSidePanel() {
    DrawRectangle(600, 0, 300, WIN_HEIGHT, colors[GHOST_WHITE]);
    DrawLine(600, 0, 600, WIN_HEIGHT, 2, colors[DARK_SLATE_GRAY]);

    DrawString(625, 650, "RUSH HOUR TAXI", colors[DARK_BLUE]);
    DrawLine(620, 635, 880, 635, 2, colors[LIGHT_GRAY]);

    DrawString(625, 590, "Player: " + game.playerName, colors[BLACK]);
    string taxiStr = (taxi.color == TAXI_YELLOW) ? "Yellow (Fast)" : "Red (Slow)";
    DrawString(625, 555, "Taxi:   " + taxiStr,
               (taxi.color == TAXI_YELLOW) ? colors[DARK_GOLDEN_ROD] : colors[RED]);

    DrawString(625, 500, "Score:  " + Num2Str(game.score) + " / 100", colors[DARK_GREEN]);

    // Time M:SS format (e.g. 2:45)
    int mins = game.timeLeftSec / 60;
    int secs = game.timeLeftSec % 60;
    string secStr = (secs < 10 ? "0" : "") + Num2Str(secs);
    DrawString(625, 465, "Time:   " + Num2Str(mins) + ":" + secStr, colors[CRIMSON]);

    DrawString(625, 430, "Drops:  " + Num2Str(game.drops), colors[BLACK]);
    DrawString(625, 395, "Cars:   " + Num2Str(carCount), colors[BLACK]);

    string passStr = (getSeatedPassengerIndex() != -1) ? "In Taxi (Drop at GREEN)" : "None (Find & Space)";
    DrawString(625, 345, "Passenger:", colors[DARK_SLATE_GRAY]);
    DrawString(625, 320, passStr, colors[BLUE]);

    DrawLine(620, 290, 880, 290, 1, colors[LIGHT_GRAY]);
    DrawString(625, 260, "Status:", colors[DARK_SLATE_GRAY]);
    DrawString(625, 232, game.statusMsg, colors[MAROON]);

    DrawLine(620, 195, 880, 195, 1, colors[LIGHT_GRAY]);
    DrawString(625, 165, "Controls:", colors[DARK_SLATE_GRAY]);
    DrawString(625, 138, "Arrows : Move Taxi", colors[BLACK]);
    DrawString(625, 113, "Space  : Pickup / Drop", colors[BLACK]);
    DrawString(625,  88, "ESC    : Back to Menu", colors[BLACK]);
}

// ============================================================
//  D. MENU, LEADERBOARD & GAME OVER SCREENS
// ============================================================
void drawMenuScreen() {
    DrawRectangle(0, 0, WIN_WIDTH, WIN_HEIGHT, colors[MIDNIGHT_BLUE]);
    DrawRoundRect(200, 140, 500, 440, colors[GHOST_WHITE], 20);

    DrawString(345, 510, "RUSH HOUR TAXI", colors[DARK_BLUE]);
    DrawString(330, 475, "Muhammad Hamza - 250201085", colors[DARK_SLATE_GRAY]);
    DrawLine(250, 455, 650, 455, 2, colors[LIGHT_GRAY]);

    DrawString(355, 385, "1. Start Game", colors[BLACK]);
    DrawString(355, 330, "2. Leaderboard", colors[BLACK]);
    DrawString(355, 275, "3. Exit", colors[CRIMSON]);

    DrawString(290, 190, "Press 1, 2, or 3 on keyboard", colors[GRAY]);
}

void drawChooseTaxiScreen() {
    DrawRectangle(0, 0, WIN_WIDTH, WIN_HEIGHT, colors[MIDNIGHT_BLUE]);
    DrawRoundRect(200, 160, 500, 400, colors[GHOST_WHITE], 20);

    DrawString(350, 495, "CHOOSE YOUR TAXI", colors[DARK_BLUE]);
    DrawLine(250, 470, 650, 470, 2, colors[LIGHT_GRAY]);

    DrawString(270, 405, "Y - Yellow Taxi (Fast, Higher Obstacle Penalty)", colors[DARK_GOLDEN_ROD]);
    DrawString(270, 350, "R - Red Taxi    (Slow, Higher Car Penalty)", colors[RED]);
    DrawString(270, 295, "X - Random Taxi", colors[PURPLE]);

    DrawString(340, 210, "Press ESC to go back", colors[GRAY]);
}

void drawEnterNameScreen() {
    DrawRectangle(0, 0, WIN_WIDTH, WIN_HEIGHT, colors[MIDNIGHT_BLUE]);
    DrawRoundRect(200, 180, 500, 360, colors[GHOST_WHITE], 20);

    DrawString(355, 475, "ENTER YOUR NAME", colors[DARK_BLUE]);
    DrawString(285, 435, "(No spaces allowed - press Enter to start)", colors[DARK_SLATE_GRAY]);

    DrawRectangle(270, 345, 360, 45, colors[WHITE]);
    DrawLine(270, 345, 630, 345, 2, colors[DARK_BLUE]);
    DrawLine(270, 390, 630, 390, 2, colors[DARK_BLUE]);
    DrawLine(270, 345, 270, 390, 2, colors[DARK_BLUE]);
    DrawLine(630, 345, 630, 390, 2, colors[DARK_BLUE]);

    DrawString(285, 360, game.playerName + "_", colors[BLACK]);

    string chosen = (taxi.color == TAXI_YELLOW) ? "Selected: Yellow Taxi" : "Selected: Red Taxi";
    DrawString(345, 285, chosen, (taxi.color == TAXI_YELLOW) ? colors[DARK_GOLDEN_ROD] : colors[RED]);
    DrawString(335, 225, "Press ESC to go back", colors[GRAY]);
}

void drawLeaderboardScreen() {
    DrawRectangle(0, 0, WIN_WIDTH, WIN_HEIGHT, colors[MIDNIGHT_BLUE]);
    DrawRoundRect(200, 140, 500, 440, colors[GHOST_WHITE], 20);

    DrawString(350, 515, "TOP 5 LEADERBOARD", colors[DARK_BLUE]);
    DrawLine(250, 490, 650, 490, 2, colors[LIGHT_GRAY]);

    if (lbCount == 0) {
        DrawString(345, 360, "No high scores yet!", colors[GRAY]);
    } else {
        for (int i = 0; i < lbCount; i++) {
            int yPos = 435 - i * 48;
            string line = Num2Str(i + 1) + ".  " + lbNames[i];
            DrawString(285, yPos, line, colors[BLACK]);
            DrawString(555, yPos, Num2Str(lbScores[i]), colors[DARK_GREEN]);
        }
    }

    DrawString(335, 175, "Press ESC to return to Menu", colors[GRAY]);
}

void drawGameOverScreen() {
    DrawRectangle(0, 0, WIN_WIDTH, WIN_HEIGHT, colors[MIDNIGHT_BLUE]);
    DrawRoundRect(200, 170, 500, 380, colors[GHOST_WHITE], 20);

    if (game.won) {
        DrawString(365, 480, "YOU WIN! (100+)", colors[FOREST_GREEN]);
    } else {
        DrawString(375, 480, "TIME'S UP!", colors[CRIMSON]);
    }

    DrawLine(250, 455, 650, 455, 2, colors[LIGHT_GRAY]);
    DrawString(330, 395, "Player:       " + game.playerName, colors[BLACK]);
    DrawString(330, 355, "Final Score:  " + Num2Str(game.score), colors[DARK_BLUE]);
    DrawString(330, 315, "Total Drops:  " + Num2Str(game.drops), colors[BLACK]);
    DrawString(295, 255, "Score checked against Leaderboard.", colors[DARK_SLATE_GRAY]);
    DrawString(290, 210, "Press ENTER or ESC for Main Menu", colors[GRAY]);
}

// ============================================================
//  GLUT CALLBACKS
// ============================================================
void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void GameDisplay() {
    glClearColor(0.18f, 0.18f, 0.20f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (game.state == STATE_MENU) {
        drawMenuScreen();
    } else if (game.state == STATE_CHOOSE_TAXI) {
        drawChooseTaxiScreen();
    } else if (game.state == STATE_ENTER_NAME) {
        drawEnterNameScreen();
    } else if (game.state == STATE_LEADERBOARD) {
        drawLeaderboardScreen();
    } else if (game.state == STATE_PLAYING) {
        drawBoard();
        drawDestination();
        drawPassengers();
        drawCars();
        drawTaxi();
        drawSidePanel();
    } else if (game.state == STATE_OVER) {
        drawGameOverScreen();
    }

    glutSwapBuffers();
}

void NonPrintableKeys(int key, int x, int y) {
    if (game.state != STATE_PLAYING) return;

    if (key == GLUT_KEY_UP) {
        moveTaxi(-1, 0);
    } else if (key == GLUT_KEY_DOWN) {
        moveTaxi(1, 0);
    } else if (key == GLUT_KEY_LEFT) {
        moveTaxi(0, -1);
    } else if (key == GLUT_KEY_RIGHT) {
        moveTaxi(0, 1);
    }
    glutPostRedisplay();
}

void PrintableKeys(unsigned char key, int x, int y) {
    if (game.state == STATE_MENU) {
        if (key == '1') {
            game.state = STATE_CHOOSE_TAXI;
        } else if (key == '2') {
            loadLeaderboard();
            game.state = STATE_LEADERBOARD;
        } else if (key == '3' || key == KEY_ESC) {
            freeDynamicArrays();
            exit(0);
        }
    }
    else if (game.state == STATE_CHOOSE_TAXI) {
        if (key == 'y' || key == 'Y') {
            applyTaxiColor(TAXI_YELLOW);
            game.playerName = "";
            game.state = STATE_ENTER_NAME;
        } else if (key == 'r' || key == 'R') {
            applyTaxiColor(TAXI_RED);
            game.playerName = "";
            game.state = STATE_ENTER_NAME;
        } else if (key == 'x' || key == 'X') {
            applyTaxiColor((rand() % 2 == 0) ? TAXI_YELLOW : TAXI_RED);
            game.playerName = "";
            game.state = STATE_ENTER_NAME;
        } else if (key == KEY_ESC) {
            game.state = STATE_MENU;
        }
    }
    else if (game.state == STATE_ENTER_NAME) {
        if (key == 13 || key == 10) { // Enter
            if (game.playerName.empty()) game.playerName = "Player";
            startNewGame();
        } else if (key == 8 || key == 127) { // Backspace
            if (!game.playerName.empty()) {
                game.playerName.erase(game.playerName.size() - 1);
            }
        } else if (key == KEY_ESC) {
            game.state = STATE_CHOOSE_TAXI;
        } else if (key > 32 && key < 127) {
            // Space (32) mana hai taake highscores.txt parhne mein masla na ho
            if (game.playerName.size() < 14) {
                game.playerName += (char)key;
            }
        }
    }
    else if (game.state == STATE_LEADERBOARD) {
        if (key == KEY_ESC) {
            game.state = STATE_MENU;
        }
    }
    else if (game.state == STATE_PLAYING) {
        if (key == ' ') {
            handleSpacebar();
        } else if (key == KEY_ESC) {
            freeDynamicArrays();
            game.state = STATE_MENU;
        }
    }
    else if (game.state == STATE_OVER) {
        if (key == 13 || key == 10 || key == KEY_ESC) {
            game.state = STATE_MENU;
        }
    }

    glutPostRedisplay();
}

void Timer(int unused) {
    if (game.state == STATE_PLAYING) {
        int now = glutGet(GLUT_ELAPSED_TIME);

        // 1-second ulta countdown (180 -> 0)
        if (now - game.lastSecondMs >= 1000) {
            game.timeLeftSec -= 1;
            game.lastSecondMs += 1000;
            if (game.timeLeftSec <= 0) {
                game.timeLeftSec = 0;
                endGame(game.score >= 100);
            }
        }

        // Doosri cars ki harkat
        if (game.state == STATE_PLAYING) {
            updateCars(now);
        }
    }

    glutPostRedisplay();
    glutTimerFunc(30, Timer, 0);
}

int main(int argc, char* argv[]) {
    InitRandomizer();
    atexit(freeDynamicArrays);

    game.state = STATE_MENU;
    game.playerName = "";
    loadLeaderboard();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(WIN_WIDTH, WIN_HEIGHT);
    glutCreateWindow("Rush Hour Taxi - 250201085");
    SetCanvasSize(WIN_WIDTH, WIN_HEIGHT);

    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutKeyboardFunc(PrintableKeys);
    glutTimerFunc(30, Timer, 0);

    glutMainLoop();
    return 0;
}
