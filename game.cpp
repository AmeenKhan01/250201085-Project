#include "util.h"
#include <iostream>
#include <fstream>
#include <string>
#include <cmath>
#include <cstdlib>

using namespace std;

const int winwidth = 900;
const int winheight = 700;
const int rows = 20;
const int cols = 20;
const int cellsize = 30;
const int boardoffsetx = 0;
const int boardoffsety = 50;

enum taxicolor
{
    taxiyellow = 0,
    taxired = 1
};

enum gamestate
{
    statemenu = 0,
    statechoosetaxi = 1,
    stateentername = 2,
    stateleaderboard = 3,
    stateplaying = 4,
    stateover = 5
};

struct taxiinfo
{
    int row;
    int col;
    taxicolor color;
    int movedelay;
    int lastmove;
    int safeuntil;
};

struct passenger
{
    int row;
    int col;
    int destrow;
    int destcol;
    bool pickedup;
};

struct car
{
    int row;
    int col;
    int dir;
    int coloridx;
    int speeddelay;
    int lastmove;
    bool overtaken;
};

struct gameinfo
{
    int score;
    int timeleft;
    int drops;
    string playername;
    gamestate state;
    bool won;
    int lastsec;
    string statusmsg;
};

int board[rows][cols] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0},
    {0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0},
    {0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0},
    {0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0},
    {0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};

taxiinfo taxi;
gameinfo game;

passenger *passengers = NULL;
int passcount = 0;

car *cars = NULL;
int carcount = 0;
int basecardelay = 460;

const string highscorefile = "highscores.txt";
string lbnames[5];
int lbscores[5];
int lbcount = 0;

const int carpalette[4] = {BLUE, FOREST_GREEN, PURPLE, ORANGE};
const int drow[4] = {-1, 1, 0, 0};
const int dcol[4] = {0, 0, -1, 1};

void celltopixel(int row, int col, int &x, int &y)
{
    x = boardoffsetx + col * cellsize;
    y = boardoffsety + (rows - 1 - row) * cellsize;
}

int manhattandist(int r1, int c1, int r2, int c2)
{
    return ABS(r1 - r2) + ABS(c1 - c2);
}

void freedynamicarrays()
{
    if (passengers != NULL)
    {
        delete[] passengers;
        passengers = NULL;
    }
    passcount = 0;

    if (cars != NULL)
    {
        delete[] cars;
        cars = NULL;
    }
    carcount = 0;
}

void sortleaderboard()
{
    for (int i = 0; i < lbcount - 1; i++)
    {
        for (int j = i + 1; j < lbcount; j++)
        {
            if (lbscores[j] > lbscores[i])
            {
                int tmpscore = lbscores[i];
                lbscores[i] = lbscores[j];
                lbscores[j] = tmpscore;

                string tmpname = lbnames[i];
                lbnames[i] = lbnames[j];
                lbnames[j] = tmpname;
            }
        }
    }
}

void loadleaderboard()
{
    lbcount = 0;
    ifstream fin(highscorefile.c_str());
    if (!fin.is_open())
    {
        return;
    }
    string name;
    int sc;
    while (lbcount < 5 && (fin >> name >> sc))
    {
        lbnames[lbcount] = name;
        lbscores[lbcount] = sc;
        lbcount++;
    }
    fin.close();
    sortleaderboard();
}

void saveleaderboard()
{
    ofstream fout(highscorefile.c_str());
    if (!fout.is_open())
        return;
    for (int i = 0; i < lbcount; i++)
    {
        fout << lbnames[i] << " " << lbscores[i] << "\n";
    }
    fout.close();
}

void updateleaderboard(const string &name, int newscore)
{
    loadleaderboard();
    string safename = name.empty() ? "Player" : name;

    if (lbcount < 5)
    {
        lbnames[lbcount] = safename;
        lbscores[lbcount] = newscore;
        lbcount++;
        sortleaderboard();
        saveleaderboard();
    }
    else if (newscore > lbscores[lbcount - 1])
    {
        lbnames[lbcount - 1] = safename;
        lbscores[lbcount - 1] = newscore;
        sortleaderboard();
        saveleaderboard();
    }
}

bool isoccupiedbypassenger(int r, int c, int ignoreidx = -1)
{
    for (int i = 0; i < passcount; i++)
    {
        if (i == ignoreidx)
            continue;
        if (!passengers[i].pickedup && passengers[i].row == r && passengers[i].col == c)
        {
            return true;
        }
    }
    return false;
}

bool isoccupiedbycar(int r, int c, int ignoreidx = -1)
{
    for (int i = 0; i < carcount; i++)
    {
        if (i == ignoreidx)
            continue;
        if (cars[i].row == r && cars[i].col == c)
        {
            return true;
        }
    }
    return false;
}

void findfreeroadcell(int &outrow, int &outcol, bool avoidtaxi = true)
{
    for (int tries = 0; tries < 500; tries++)
    {
        int r = rand() % rows;
        int c = rand() % cols;
        if (board[r][c] != 0)
            continue;
        if (avoidtaxi && r == taxi.row && c == taxi.col)
            continue;
        if (isoccupiedbypassenger(r, c))
            continue;
        if (isoccupiedbycar(r, c))
            continue;
        outrow = r;
        outcol = c;
        return;
    }

    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            if (board[r][c] == 0 && !(avoidtaxi && r == taxi.row && c == taxi.col) &&
                !isoccupiedbypassenger(r, c) && !isoccupiedbycar(r, c))
            {
                outrow = r;
                outcol = c;
                return;
            }
        }
    }
    outrow = 0;
    outcol = 0;
}

void finddestinationcell(int &outrow, int &outcol)
{
    for (int tries = 0; tries < 500; tries++)
    {
        int r = rand() % rows;
        int c = rand() % cols;
        if (board[r][c] != 0)
            continue;
        if (manhattandist(r, c, taxi.row, taxi.col) < 5)
            continue;
        outrow = r;
        outcol = c;
        return;
    }
    findfreeroadcell(outrow, outcol, true);
}

void applytaxicolor(taxicolor c)
{
    taxi.color = c;
    taxi.movedelay = (c == taxiyellow) ? 90 : 175;
}

void spawnsinglepassenger(int idx)
{
    int r, c;
    findfreeroadcell(r, c, true);
    passengers[idx].row = r;
    passengers[idx].col = c;
    passengers[idx].destrow = -1;
    passengers[idx].destcol = -1;
    passengers[idx].pickedup = false;
}

void initsinglecar(car &cobj, int idx, int nowms)
{
    int r, c;
    findfreeroadcell(r, c, true);
    cobj.row = r;
    cobj.col = c;
    cobj.dir = rand() % 4;
    cobj.coloridx = carpalette[idx % 4];
    cobj.speeddelay = basecardelay - (idx % 3) * 30;
    if (cobj.speeddelay < 180)
        cobj.speeddelay = 180;
    cobj.lastmove = nowms;
    cobj.overtaken = false;
}

void startnewgame()
{
    freedynamicarrays();

    int now = glutGet(GLUT_ELAPSED_TIME);

    taxi.row = 0;
    taxi.col = 0;
    taxi.lastmove = now;
    taxi.safeuntil = now + 1000;

    game.score = 0;
    game.timeleft = 180;
    game.drops = 0;
    game.won = false;
    game.lastsec = now;
    game.statusmsg = "Game Started! Pick up a passenger.";
    game.state = stateplaying;

    basecardelay = 460;

    passcount = 4;
    passengers = new passenger[passcount];
    for (int i = 0; i < passcount; i++)
    {
        passengers[i].row = -1;
        passengers[i].col = -1;
        passengers[i].pickedup = false;
    }
    for (int i = 0; i < passcount; i++)
    {
        spawnsinglepassenger(i);
    }

    carcount = 4;
    cars = new car[carcount];
    for (int i = 0; i < carcount; i++)
    {
        cars[i].row = -1;
        cars[i].col = -1;
    }
    for (int i = 0; i < carcount; i++)
    {
        initsinglecar(cars[i], i, now);
    }
}

void endgame(bool playerwon)
{
    game.won = playerwon;
    game.state = stateover;
    updateleaderboard(game.playername, game.score);
    freedynamicarrays();
}

void addcarandspeedup()
{
    int now = glutGet(GLUT_ELAPSED_TIME);

    car *newcars = new car[carcount + 1];
    for (int i = 0; i < carcount; i++)
    {
        newcars[i] = cars[i];
    }
    delete[] cars;
    cars = newcars;

    basecardelay -= 40;
    if (basecardelay < 180)
        basecardelay = 180;

    for (int i = 0; i < carcount; i++)
    {
        cars[i].speeddelay -= 40;
        if (cars[i].speeddelay < 160)
            cars[i].speeddelay = 160;
    }

    cars[carcount].row = -1;
    cars[carcount].col = -1;
    initsinglecar(cars[carcount], carcount, now);
    carcount++;
}

void applyhitpenalty(int penalty, const string &msg)
{
    int now = glutGet(GLUT_ELAPSED_TIME);
    if (now < taxi.safeuntil)
        return;
    game.score -= penalty;
    taxi.safeuntil = now + 1000;
    game.statusmsg = msg;
}

int getseatedpassengerindex()
{
    for (int i = 0; i < passcount; i++)
    {
        if (passengers[i].pickedup)
            return i;
    }
    return -1;
}

void checkovertake()
{
    bool haspassenger = (getseatedpassengerindex() != -1);

    for (int i = 0; i < carcount; i++)
    {
        int dist = manhattandist(taxi.row, taxi.col, cars[i].row, cars[i].col);

        if (dist >= 3)
        {
            cars[i].overtaken = false;
        }
        else if (haspassenger && dist == 1 && !cars[i].overtaken)
        {
            game.score += 1;
            cars[i].overtaken = true;
            game.statusmsg = "Overtake! +1";

            if (game.score >= 100)
            {
                endgame(true);
                return;
            }
        }
    }
}

void movetaxi(int dr, int dc)
{
    int now = glutGet(GLUT_ELAPSED_TIME);
    if (now - taxi.lastmove < taxi.movedelay)
        return;

    int newrow = taxi.row + dr;
    int newcol = taxi.col + dc;

    if (newrow < 0 || newrow >= rows || newcol < 0 || newcol >= cols)
        return;
    if (board[newrow][newcol] == 1)
        return;

    if (board[newrow][newcol] == 2 || board[newrow][newcol] == 3)
    {
        int pen = (taxi.color == taxiyellow) ? 4 : 2;
        applyhitpenalty(pen, "Hit Obstacle! -" + Num2Str(pen));
        taxi.lastmove = now;
        return;
    }

    if (isoccupiedbycar(newrow, newcol))
    {
        int pen = (taxi.color == taxiyellow) ? 2 : 3;
        applyhitpenalty(pen, "Hit Car! -" + Num2Str(pen));
        taxi.lastmove = now;
        return;
    }

    if (isoccupiedbypassenger(newrow, newcol))
    {
        applyhitpenalty(5, "Hit Person! -5");
        taxi.lastmove = now;
        return;
    }

    taxi.row = newrow;
    taxi.col = newcol;
    taxi.lastmove = now;

    checkovertake();
}

void handlespacebar()
{
    int seatedidx = getseatedpassengerindex();

    if (seatedidx == -1)
    {
        for (int i = 0; i < passcount; i++)
        {
            if (!passengers[i].pickedup &&
                manhattandist(taxi.row, taxi.col, passengers[i].row, passengers[i].col) == 1)
            {
                passengers[i].pickedup = true;
                finddestinationcell(passengers[i].destrow, passengers[i].destcol);
                game.statusmsg = "Passenger picked up! Go to GREEN.";
                return;
            }
        }
    }
    else
    {
        if (taxi.row == passengers[seatedidx].destrow &&
            taxi.col == passengers[seatedidx].destcol)
        {
            game.score += 10;
            game.drops += 1;
            game.statusmsg = "Drop Success! +10";

            spawnsinglepassenger(seatedidx);

            if (game.score >= 100)
            {
                endgame(true);
                return;
            }

            if (game.drops % 2 == 0)
            {
                addcarandspeedup();
                game.statusmsg = "Drop +10! New car & faster traffic!";
            }
        }
    }
}

bool iscarcellopen(int r, int c, int caridx)
{
    if (r < 0 || r >= rows || c < 0 || c >= cols)
        return false;
    if (board[r][c] != 0)
        return false;
    if (isoccupiedbycar(r, c, caridx))
        return false;
    if (isoccupiedbypassenger(r, c))
        return false;
    return true;
}

void updatecars(int nowms)
{
    for (int i = 0; i < carcount; i++)
    {
        if (nowms - cars[i].lastmove < cars[i].speeddelay)
            continue;
        cars[i].lastmove = nowms;

        int nr = cars[i].row + drow[cars[i].dir];
        int nc = cars[i].col + dcol[cars[i].dir];

        if (nr == taxi.row && nc == taxi.col)
        {
            int pen = (taxi.color == taxiyellow) ? 2 : 3;
            applyhitpenalty(pen, "Car Hit You! -" + Num2Str(pen));
        }
        else if (iscarcellopen(nr, nc, i))
        {
            cars[i].row = nr;
            cars[i].col = nc;
            continue;
        }

        int validdirs[4];
        int validcount = 0;
        for (int d = 0; d < 4; d++)
        {
            int tr = cars[i].row + drow[d];
            int tc = cars[i].col + dcol[d];
            if (tr == taxi.row && tc == taxi.col)
                continue;
            if (iscarcellopen(tr, tc, i))
            {
                validdirs[validcount++] = d;
            }
        }
        if (validcount > 0)
        {
            int chosen = validdirs[rand() % validcount];
            cars[i].dir = chosen;
            cars[i].row += drow[chosen];
            cars[i].col += dcol[chosen];
        }
    }
    if (game.state == stateplaying)
    {
        checkovertake();
    }
}

void drawboard()
{
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            int x, y;
            celltopixel(r, c, x, y);

            if (board[r][c] == 1)
            {
                DrawSquare(x, y, cellsize, colors[BLACK]);
            }
            else
            {
                DrawSquare(x, y, cellsize, colors[WHITE]);
                DrawLine(x, y, x + cellsize, y, 1, colors[LIGHT_GRAY]);
                DrawLine(x, y, x, y + cellsize, 1, colors[LIGHT_GRAY]);
            }

            if (board[r][c] == 2)
            {
                DrawRectangle(x + 12, y + 3, 6, 12, colors[SADDLE_BROWN]);
                DrawCircle(x + 15, y + 19, 9, colors[FOREST_GREEN]);
            }
            else if (board[r][c] == 3)
            {
                DrawSquare(x + 5, y + 5, cellsize - 10, colors[SIENNA]);
            }
        }
    }

    int bx = boardoffsetx;
    int by = boardoffsety;
    int bw = cols * cellsize;
    int bh = rows * cellsize;
    DrawLine(bx, by, bx + bw, by, 2, colors[BLACK]);
    DrawLine(bx + bw, by, bx + bw, by + bh, 2, colors[BLACK]);
    DrawLine(bx + bw, by + bh, bx, by + bh, 2, colors[BLACK]);
    DrawLine(bx, by + bh, bx, by, 2, colors[BLACK]);
}

void drawdestination()
{
    int seatedidx = getseatedpassengerindex();
    if (seatedidx == -1)
        return;

    int x, y;
    celltopixel(passengers[seatedidx].destrow, passengers[seatedidx].destcol, x, y);

    int now = glutGet(GLUT_ELAPSED_TIME);
    bool bright = ((now / 250) % 2 == 0);
    DrawSquare(x + 2, y + 2, cellsize - 4, bright ? colors[LIME] : colors[GREEN]);
    DrawSquare(x + 8, y + 8, cellsize - 16, colors[PALE_GREEN]);
}

void drawvehicle(int row, int col, float *bodycolor)
{
    int x, y;
    celltopixel(row, col, x, y);

    DrawRectangle(x + 3, y + 8, cellsize - 6, 14, bodycolor);
    DrawRectangle(x + 8, y + 14, 14, 6, colors[LIGHT_SKY_BLUE]);
    DrawCircle(x + 8, y + 7, 4, colors[BLACK]);
    DrawCircle(x + 22, y + 7, 4, colors[BLACK]);
}

void drawtaxi()
{
    int now = glutGet(GLUT_ELAPSED_TIME);
    if (now < taxi.safeuntil && ((now / 120) % 2 == 0))
    {
        return;
    }
    float *col = (taxi.color == taxiyellow) ? colors[GOLD] : colors[RED];
    drawvehicle(taxi.row, taxi.col, col);
}

void drawcars()
{
    for (int i = 0; i < carcount; i++)
    {
        drawvehicle(cars[i].row, cars[i].col, colors[cars[i].coloridx]);
    }
}

void drawpassengers()
{
    for (int i = 0; i < passcount; i++)
    {
        if (passengers[i].pickedup)
            continue;

        int x, y;
        celltopixel(passengers[i].row, passengers[i].col, x, y);

        DrawCircle(x + 15, y + 23, 4, colors[BLACK]);
        DrawLine(x + 15, y + 19, x + 15, y + 10, 2, colors[BLACK]);
        DrawLine(x + 9, y + 16, x + 21, y + 16, 2, colors[BLACK]);
        DrawLine(x + 15, y + 10, x + 10, y + 3, 2, colors[BLACK]);
        DrawLine(x + 15, y + 10, x + 20, y + 3, 2, colors[BLACK]);
    }
}

void drawsidepanel()
{
    DrawRectangle(600, 0, 300, winheight, colors[GHOST_WHITE]);
    DrawLine(600, 0, 600, winheight, 2, colors[DARK_SLATE_GRAY]);

    DrawString(625, 650, "RUSH HOUR TAXI", colors[DARK_BLUE]);
    DrawLine(620, 635, 880, 635, 2, colors[LIGHT_GRAY]);

    DrawString(625, 590, "Player: " + game.playername, colors[BLACK]);
    string taxistr = (taxi.color == taxiyellow) ? "Yellow (Fast)" : "Red (Slow)";
    DrawString(625, 555, "Taxi:   " + taxistr,
               (taxi.color == taxiyellow) ? colors[DARK_GOLDEN_ROD] : colors[RED]);

    DrawString(625, 500, "Score:  " + Num2Str(game.score) + " / 100", colors[DARK_GREEN]);

    int mins = game.timeleft / 60;
    int secs = game.timeleft % 60;
    string secstr = (secs < 10 ? "0" : "") + Num2Str(secs);
    DrawString(625, 465, "Time:   " + Num2Str(mins) + ":" + secstr, colors[CRIMSON]);

    DrawString(625, 430, "Drops:  " + Num2Str(game.drops), colors[BLACK]);
    DrawString(625, 395, "Cars:   " + Num2Str(carcount), colors[BLACK]);

    string passstr = (getseatedpassengerindex() != -1) ? "In Taxi (Drop at GREEN)" : "None (Find & Space)";
    DrawString(625, 345, "Passenger:", colors[DARK_SLATE_GRAY]);
    DrawString(625, 320, passstr, colors[BLUE]);

    DrawLine(620, 290, 880, 290, 1, colors[LIGHT_GRAY]);
    DrawString(625, 260, "Status:", colors[DARK_SLATE_GRAY]);
    DrawString(625, 232, game.statusmsg, colors[MAROON]);

    DrawLine(620, 195, 880, 195, 1, colors[LIGHT_GRAY]);
    DrawString(625, 165, "Controls:", colors[DARK_SLATE_GRAY]);
    DrawString(625, 138, "Arrows : Move Taxi", colors[BLACK]);
    DrawString(625, 113, "Space  : Pickup / Drop", colors[BLACK]);
    DrawString(625, 88, "ESC    : Back to Menu", colors[BLACK]);
}

void drawmenuscreen()
{
    DrawRectangle(0, 0, winwidth, winheight, colors[MIDNIGHT_BLUE]);
    DrawRoundRect(200, 140, 500, 440, colors[GHOST_WHITE], 20);

    DrawString(345, 510, "RUSH HOUR TAXI", colors[DARK_BLUE]);
    DrawString(330, 475, "Muhammad Hamza - 250201085", colors[DARK_SLATE_GRAY]);
    DrawLine(250, 455, 650, 455, 2, colors[LIGHT_GRAY]);

    DrawString(355, 385, "1. Start Game", colors[BLACK]);
    DrawString(355, 330, "2. Leaderboard", colors[BLACK]);
    DrawString(355, 275, "3. Exit", colors[CRIMSON]);

    DrawString(290, 190, "Press 1, 2, or 3 on keyboard", colors[GRAY]);
}

void drawchoosetaxiscreen()
{
    DrawRectangle(0, 0, winwidth, winheight, colors[MIDNIGHT_BLUE]);
    DrawRoundRect(200, 160, 500, 400, colors[GHOST_WHITE], 20);

    DrawString(350, 495, "CHOOSE YOUR TAXI", colors[DARK_BLUE]);
    DrawLine(250, 470, 650, 470, 2, colors[LIGHT_GRAY]);

    DrawString(270, 405, "Y - Yellow Taxi (Fast, Higher Obstacle Penalty)", colors[DARK_GOLDEN_ROD]);
    DrawString(270, 350, "R - Red Taxi    (Slow, Higher Car Penalty)", colors[RED]);
    DrawString(270, 295, "X - Random Taxi", colors[PURPLE]);

    DrawString(340, 210, "Press ESC to go back", colors[GRAY]);
}

void drawenternamescreen()
{
    DrawRectangle(0, 0, winwidth, winheight, colors[MIDNIGHT_BLUE]);
    DrawRoundRect(200, 180, 500, 360, colors[GHOST_WHITE], 20);

    DrawString(355, 475, "ENTER YOUR NAME", colors[DARK_BLUE]);
    DrawString(285, 435, "(No spaces allowed - press Enter to start)", colors[DARK_SLATE_GRAY]);

    DrawRectangle(270, 345, 360, 45, colors[WHITE]);
    DrawLine(270, 345, 630, 345, 2, colors[DARK_BLUE]);
    DrawLine(270, 390, 630, 390, 2, colors[DARK_BLUE]);
    DrawLine(270, 345, 270, 390, 2, colors[DARK_BLUE]);
    DrawLine(630, 345, 630, 390, 2, colors[DARK_BLUE]);

    DrawString(285, 360, game.playername + "_", colors[BLACK]);

    string chosen = (taxi.color == taxiyellow) ? "Selected: Yellow Taxi" : "Selected: Red Taxi";
    DrawString(345, 285, chosen, (taxi.color == taxiyellow) ? colors[DARK_GOLDEN_ROD] : colors[RED]);
    DrawString(335, 225, "Press ESC to go back", colors[GRAY]);
}

void drawleaderboardscreen()
{
    DrawRectangle(0, 0, winwidth, winheight, colors[MIDNIGHT_BLUE]);
    DrawRoundRect(200, 140, 500, 440, colors[GHOST_WHITE], 20);

    DrawString(350, 515, "TOP 5 LEADERBOARD", colors[DARK_BLUE]);
    DrawLine(250, 490, 650, 490, 2, colors[LIGHT_GRAY]);

    if (lbcount == 0)
    {
        DrawString(345, 360, "No high scores yet!", colors[GRAY]);
    }
    else
    {
        for (int i = 0; i < lbcount; i++)
        {
            int ypos = 435 - i * 48;
            string line = Num2Str(i + 1) + ".  " + lbnames[i];
            DrawString(285, ypos, line, colors[BLACK]);
            DrawString(555, ypos, Num2Str(lbscores[i]), colors[DARK_GREEN]);
        }
    }

    DrawString(335, 175, "Press ESC to return to Menu", colors[GRAY]);
}

void drawgameoverscreen()
{
    DrawRectangle(0, 0, winwidth, winheight, colors[MIDNIGHT_BLUE]);
    DrawRoundRect(200, 170, 500, 380, colors[GHOST_WHITE], 20);

    if (game.won)
    {
        DrawString(365, 480, "YOU WIN! (100+)", colors[FOREST_GREEN]);
    }
    else
    {
        DrawString(375, 480, "TIME'S UP!", colors[CRIMSON]);
    }

    DrawLine(250, 455, 650, 455, 2, colors[LIGHT_GRAY]);
    DrawString(330, 395, "Player:       " + game.playername, colors[BLACK]);
    DrawString(330, 355, "Final Score:  " + Num2Str(game.score), colors[DARK_BLUE]);
    DrawString(330, 315, "Total Drops:  " + Num2Str(game.drops), colors[BLACK]);
    DrawString(295, 255, "Score checked against Leaderboard.", colors[DARK_SLATE_GRAY]);
    DrawString(290, 210, "Press ENTER or ESC for Main Menu", colors[GRAY]);
}

void setcanvassize(int width, int height)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void gamedisplay()
{
    glClearColor(0.18f, 0.18f, 0.20f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (game.state == statemenu)
    {
        drawmenuscreen();
    }
    else if (game.state == statechoosetaxi)
    {
        drawchoosetaxiscreen();
    }
    else if (game.state == stateentername)
    {
        drawenternamescreen();
    }
    else if (game.state == stateleaderboard)
    {
        drawleaderboardscreen();
    }
    else if (game.state == stateplaying)
    {
        drawboard();
        drawdestination();
        drawpassengers();
        drawcars();
        drawtaxi();
        drawsidepanel();
    }
    else if (game.state == stateover)
    {
        drawgameoverscreen();
    }

    glutSwapBuffers();
}

void nonprintablekeys(int key, int x, int y)
{
    if (game.state != stateplaying)
        return;

    if (key == GLUT_KEY_UP)
    {
        movetaxi(-1, 0);
    }
    else if (key == GLUT_KEY_DOWN)
    {
        movetaxi(1, 0);
    }
    else if (key == GLUT_KEY_LEFT)
    {
        movetaxi(0, -1);
    }
    else if (key == GLUT_KEY_RIGHT)
    {
        movetaxi(0, 1);
    }
    glutPostRedisplay();
}

void printablekeys(unsigned char key, int x, int y)
{
    if (game.state == statemenu)
    {
        if (key == '1')
        {
            game.state = statechoosetaxi;
        }
        else if (key == '2')
        {
            loadleaderboard();
            game.state = stateleaderboard;
        }
        else if (key == '3' || key == KEY_ESC)
        {
            freedynamicarrays();
            exit(0);
        }
    }
    else if (game.state == statechoosetaxi)
    {
        if (key == 'y' || key == 'Y')
        {
            applytaxicolor(taxiyellow);
            game.playername = "";
            game.state = stateentername;
        }
        else if (key == 'r' || key == 'R')
        {
            applytaxicolor(taxired);
            game.playername = "";
            game.state = stateentername;
        }
        else if (key == 'x' || key == 'X')
        {
            applytaxicolor((rand() % 2 == 0) ? taxiyellow : taxired);
            game.playername = "";
            game.state = stateentername;
        }
        else if (key == KEY_ESC)
        {
            game.state = statemenu;
        }
    }
    else if (game.state == stateentername)
    {
        if (key == 13 || key == 10)
        {
            if (game.playername.empty())
                game.playername = "Player";
            startnewgame();
        }
        else if (key == 8 || key == 127)
        {
            if (!game.playername.empty())
            {
                game.playername.erase(game.playername.size() - 1);
            }
        }
        else if (key == KEY_ESC)
        {
            game.state = statechoosetaxi;
        }
        else if (key > 32 && key < 127)
        {
            if (game.playername.size() < 14)
            {
                game.playername += (char)key;
            }
        }
    }
    else if (game.state == stateleaderboard)
    {
        if (key == KEY_ESC)
        {
            game.state = statemenu;
        }
    }
    else if (game.state == stateplaying)
    {
        if (key == ' ')
        {
            handlespacebar();
        }
        else if (key == KEY_ESC)
        {
            freedynamicarrays();
            game.state = statemenu;
        }
    }
    else if (game.state == stateover)
    {
        if (key == 13 || key == 10 || key == KEY_ESC)
        {
            game.state = statemenu;
        }
    }

    glutPostRedisplay();
}

void timer(int unused)
{
    if (game.state == stateplaying)
    {
        int now = glutGet(GLUT_ELAPSED_TIME);

        if (now - game.lastsec >= 1000)
        {
            game.timeleft -= 1;
            game.lastsec += 1000;
            if (game.timeleft <= 0)
            {
                game.timeleft = 0;
                endgame(game.score >= 100);
            }
        }

        if (game.state == stateplaying)
        {
            updatecars(now);
        }
    }

    glutPostRedisplay();
    glutTimerFunc(30, timer, 0);
}

int main(int argc, char *argv[])
{
    InitRandomizer();
    atexit(freedynamicarrays);

    game.state = statemenu;
    game.playername = "";
    loadleaderboard();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(winwidth, winheight);
    glutCreateWindow("Rush Hour Taxi - 250201085");
    setcanvassize(winwidth, winheight);

    glutDisplayFunc(gamedisplay);
    glutSpecialFunc(nonprintablekeys);
    glutKeyboardFunc(printablekeys);
    glutTimerFunc(30, timer, 0);

    glutMainLoop();
    return 0;
}
