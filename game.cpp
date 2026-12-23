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

void saveHighScore()
{
    int oldHighScore = 0;

    ifstream inputFile("highscore.txt");

    if(inputFile)
    {
        inputFile >> oldHighScore;
    }

    inputFile.close();

    if(score > oldHighScore)
    {
        ofstream outputFile("highscore.txt");

        outputFile << score;

        outputFile.close();

        cout << "\nCongratulations! New High Score!\n";
    }
}

void displayHighScore()
{
    int highScore = 0;

    ifstream inputFile("highscore.txt");

    if(inputFile)
    {
        inputFile >> highScore;
    }

    inputFile.close();

    cout << "\nHighest Score: " << highScore << endl;
}

void instructions()
{
    cout << "\n========== INSTRUCTIONS ==========\n";

    cout << "\nT = Taxi";
    cout << "\nP = Passenger";
    cout << "\nD = Destination";
    cout << "\n# = Building";
    cout << "\n. = Road";
    cout << "\nX = Traffic";

    cout << "\n\nControls:";
    cout << "\nW = Move Up";
    cout << "\nS = Move Down";
    cout << "\nA = Move Left";
    cout << "\nD = Move Right";
    cout << "\nQ = Quit Game";

    cout << "\n\nFirst pick up the passenger.";
    cout << "\nThen take the passenger to destination.";
    cout << "\nEarn points and save fuel.";

    cout << "\n==================================\n";
}

void gameOver()
{
    cout << "\n\n========== GAME OVER ==========\n";

    if(fuel <= 0)
    {
        cout << "Your taxi ran out of fuel!\n";
    }
    else if(movesLeft <= 0)
    {
        cout << "You ran out of moves!\n";
    }

    cout << "Final Score: " << score << endl;
    cout << "Level Reached: " << level << endl;

    saveHighScore();

    displayHighScore();

    cout << "================================\n";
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
    gameRunning = true;

    for(int i = 0; i < SIZE; i++)
    {
        for(int j = 0; j < SIZE; j++)
        {
            traffic[i][j] = false;
        }
    }

    createTraffic();
    generatePassenger();

    while(gameRunning && fuel > 0 && movesLeft > 0)
    {
        displayBoard();

        displayStatus();

        char move;

        cout << "\nEnter Movement (W/A/S/D) or Q to Quit: ";

        cin >> move;

        if(move == 'Q' || move == 'q')
        {
            gameRunning = false;
            break;
        }

        moveTaxi(move);
    }

    if(fuel <= 0 || movesLeft <= 0)
    {
        gameOver();
    }
}

int main()
{
    srand(time(0));

    int choice;

    do
    {
        cout << "\n\n";
        cout << "====================================\n";
        cout << "       RUSH HOUR TAXI GAME\n";
        cout << "====================================\n";

        cout << "\n1. Start Game";
        cout << "\n2. Instructions";
        cout << "\n3. High Score";
        cout << "\n4. Exit";

        cout << "\n\nEnter Your Choice: ";

        if(!(cin >> choice))
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            cout << "\nInvalid input!\n";
            continue;
        }

        switch(choice)
        {
            case 1:
                startGame();
                break;

            case 2:
                instructions();
                break;

            case 3:
                displayHighScore();
                break;

            case 4:
                cout << "\nThank you for playing!\n";
                break;

            default:
                cout << "\nInvalid choice! Try again.\n";
        }

    } while(choice != 4);

    return 0;
}
