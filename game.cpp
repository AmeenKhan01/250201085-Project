#include <iostream>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <limits>
using namespace std;

const int SIZE = 10;

int taxiRow = 1;
int taxiCol = 1;

int passengerRow;
int passengerCol;

int destinationRow;
int destinationCol;

int score = 0;
int fuel = 100;
int movesLeft = 120;
int level = 1;
int distanceTravelled = 0;

bool hasPassenger = false;
bool gameRunning = true;

char city[SIZE][SIZE] = {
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

void displayBoard()
{
    cout << "\n========== RUSH HOUR TAXI ==========\n\n";

    cout << "   ";

    for(int j = 0; j < SIZE; j++)
    {
        cout << j << " ";
    }

    cout << endl;

    for(int i = 0; i < SIZE; i++)
    {
        cout << i << "  ";

        for(int j = 0; j < SIZE; j++)
        {
            if(i == taxiRow && j == taxiCol)
            {
                cout << "T ";
            }
            else if(!hasPassenger &&
                    i == passengerRow &&
                    j == passengerCol)
            {
                cout << "P ";
            }
            else if(hasPassenger &&
                    i == destinationRow &&
                    j == destinationCol)
            {
                cout << "D ";
            }
            else if(traffic[i][j])
            {
                cout << "X ";
            }
            else
            {
                cout << city[i][j] << " ";
            }
        }

        cout << endl;
    }

    cout << "\n====================================\n";
}

void displayStatus()
{
    cout << "\nScore: " << score;
    cout << " | Fuel: " << fuel;
    cout << " | Moves Left: " << movesLeft;
    cout << " | Level: " << level << endl;

    if(hasPassenger)
    {
        cout << "Passenger: In Taxi";
        cout << " | Distance: " << distanceTravelled << endl;
    }
    else
    {
        cout << "Passenger: Waiting for Taxi\n";
    }
}
