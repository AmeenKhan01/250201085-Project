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

bool isValidMove(int r, int c)
{
    if(r < 0 || r >= SIZE ||
       c < 0 || c >= SIZE)
    {
        cout << "\nYou cannot leave the city!\n";
        return false;
    }

    if(city[r][c] == '#')
    {
        cout << "\nRoad blocked by building!\n";
        return false;
    }

    if(traffic[r][c])
    {
        cout << "\nTraffic obstacle! Choose another road.\n";
        return false;
    }

    return true;
}

void pickupPassenger()
{
    if(!hasPassenger &&
       taxiRow == passengerRow &&
       taxiCol == passengerCol)
    {
        hasPassenger = true;
        distanceTravelled = 0;

        cout << "\nPassenger picked up successfully!\n";
        cout << "Now take the passenger to destination D.\n";
    }
}

void dropPassenger()
{
    if(hasPassenger &&
       taxiRow == destinationRow &&
       taxiCol == destinationCol)
    {
        int earnedPoints = 100 + (distanceTravelled * 10);

        score += earnedPoints;

        hasPassenger = false;

        cout << "\nPassenger dropped successfully!\n";
        cout << "Points Earned: " << earnedPoints << endl;

        if(score >= 700)
        {
            level = 3;
        }
        else if(score >= 300)
        {
            level = 2;
        }

        cout << "Current Level: " << level << endl;

        cout << "\nA new passenger is waiting!\n";

        generatePassenger();
    }
}

void moveTaxi(char direction)
{
    int newRow = taxiRow;
    int newCol = taxiCol;

    if(direction == 'W' || direction == 'w')
    {
        newRow--;
    }
    else if(direction == 'S' || direction == 's')
    {
        newRow++;
    }
    else if(direction == 'A' || direction == 'a')
    {
        newCol--;
    }
    else if(direction == 'D' || direction == 'd')
    {
        newCol++;
    }
    else
    {
        cout << "\nInvalid key! Use W, A, S, D.\n";
        return;
    }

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

        cout << "\nTaxi moved successfully!\n";

        pickupPassenger();
        dropPassenger();
    }
}
