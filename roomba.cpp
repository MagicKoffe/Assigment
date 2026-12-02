#include <iostream>
#include <fstream>
#include <vector>
#include <ctime>
#include <cstdlib>
#include <cmath>
#include <queue>
#include <windows.h>
#include <cstdlib>

using namespace std;

/*
//////////////////////////////////////////////
URGENT FIX SPAWN.

'S' IS WHERE robotStruct SPAWNS NOT WHERE R

PLACE R ON S RATHER THAN JUST WHERE R IS

//////////////////////////////////////////////
*/

// Structure for a cellStruct on the grid
struct cellStruct
{
    int x, y;
    char type;
    bool hidden;
};

struct robotStruct
{
    cellStruct robotPos = {-1, -1, 'R'};
    vector<cellStruct> discoveredDirtCells;
};

struct mapStruct
{
    int nRow, nCol;
    vector<cellStruct> mapCells;
};

// r * nCol + c
int getIndex(int x, int y, int nCol)
{
    return y * nCol + x;
}

// Method that draw the current map
void drawMap(mapStruct map)
{
    int row = map.nRow;
    int col = map.nCol;

    for (int r = 0; r < row; r++)
    {
        for (int c = 0; c < col; c++)
        {
            cellStruct currentCell = map.mapCells[r * col + c];
            if (currentCell.hidden == true)
            {
                cout << "? ";
            }
            else
            {
                cout << currentCell.type << " ";
            }
        }
        cout << "\n";
    }
    cout << endl;
}

// Access the map from the file, and read all the necessary values
bool readMapFromFile(mapStruct &map, robotStruct &robot, vector<cellStruct> &emptyC, vector<cellStruct> &blockedC, vector<cellStruct> &dirtyC, string fileName)
{
    // Read from the text file
    ifstream readFile(fileName);
    if (!readFile.is_open())
    {
        cerr << "FILE NOT OPENED" << endl;
        return false;
    }

    // Collect the row and column number
    readFile >> map.nRow >> map.nCol;

    // read past the first line, since that contains the row and column number
    readFile.ignore();

    string newLine = "";

    // reserve the amount of memory needed for the full grid
    map.mapCells.reserve(map.nRow * map.nCol);

    int currentCol = 0;
    // Use a while loop together with the getline() function to read the file line by line
    while (getline(readFile, newLine))
    {
        for (int i = 0; i < newLine.length(); i++)
        {
            // Assign the cellStruct to its correct vector
            cellStruct newCell = {i, currentCol, newLine[i], false};

            if (newCell.type == 'R')
            {
                robot.robotPos = newCell;
            }

            if (newCell.type == '.')
            {
                emptyC.push_back(newCell);
            }

            if (newCell.type == '#')
            {
                blockedC.push_back(newCell);
            }

            if (newCell.type == 'D')
            {
                dirtyC.push_back(newCell);
            }

            map.mapCells.push_back(newCell);
        }
        currentCol++;
    }

    // Close the file
    readFile.close();
    return true;
}

string convertMapToString(mapStruct step, int row, int col)
{
    string mapString;

    for (int r = 0; r < row; r++)
    {
        for (int c = 0; c < col; c++)
        {
            cellStruct currentCell = step.mapCells[r * col + c];
            if (currentCell.hidden == true)
            {
                mapString += "?";
            }
            else
            {
                mapString += currentCell.type;
            }
        }
        mapString += "\n";
    }
    mapString += "\n";

    return mapString;
}

void saveStepsToFile(vector<mapStruct> stepList)
{
    string output;

    int row = stepList[0].nRow;
    int col = stepList[0].nCol;

    output += "FULL MAP:\n" ;
    output += convertMapToString(stepList[0], row, col);

    output += "SIMULATION START\n";
    output += convertMapToString(stepList[1], row, col);

    for (int i = 2; i < stepList.size(); i++)
    {
        output += "STEP: " + to_string(i - 1);
        output += "\n";
        output += convertMapToString(stepList[i], row, col);
    }

    ofstream outputFile;
    outputFile.open("output.txt");
    outputFile << output;
    outputFile.close();
}

void updateCurrentSteps(mapStruct currentStep, vector<mapStruct> &stepList)
{
    stepList.push_back(currentStep);
}

// Called if there is no robotStruct in the loaded map
void assignRobotStart(mapStruct &map, vector<cellStruct> validCells, cellStruct &robotPos)
{
    // Get a different random number each time the program runs
    srand(time(0));

    // Generate a random cellStruct
    int randomCell = (rand() % validCells.size());
    cellStruct newStartCell = validCells[randomCell];
    robotPos = newStartCell;

    for (int i = 0; i < map.mapCells.size(); i++)
    {
        if (map.mapCells[i].x == newStartCell.x && map.mapCells[i].y == newStartCell.y)
        {
            map.mapCells[i].type = 'R';
            return;
        }
    }
}

// Hides all cells apart from the robotStruct starting cellStruct
void startSim(mapStruct &map)
{
    for (int i = 0; i < map.mapCells.size(); i++)
    {
        if (map.mapCells[i].type != 'R')
        {
            map.mapCells[i].hidden = true;
        }
    }
}

bool checkIfCellAlreadyAdded(vector<cellStruct> list, cellStruct check)
{
    for (int i = 0; i < list.size(); i++)
    {
        if (check.x == list[i].x && check.y == list[i].y)
        {
            return true;
        }
    }

    return false;
}

// Reveals the 8 surrounding cells around the robotStruct
void revealCells(mapStruct &map, robotStruct &roomba)
{
    int columns = map.nCol;

    for (int dy = -1; dy <= 1; dy++)
    {
        for (int dx = -1; dx <= 1; dx++)
        {
            int ny = roomba.robotPos.y + dy;
            int nx = roomba.robotPos.x + dx;

            map.mapCells[ny * columns + nx].hidden = false;

            if (map.mapCells[ny * columns + nx].type == 'D' && !checkIfCellAlreadyAdded(roomba.discoveredDirtCells, map.mapCells[ny * columns + nx]))
            {
                roomba.discoveredDirtCells.push_back(map.mapCells[ny * columns + nx]);
            }
        }
    }
}

// r * nCol + c
void robotMove(robotStruct &robot, mapStruct &map, int xMove, int yMove)
{
    map.mapCells[robot.robotPos.y * map.nCol + robot.robotPos.x].type = '.';

    robot.robotPos.x += xMove;
    robot.robotPos.y += yMove;

    if (map.mapCells[robot.robotPos.y * map.nCol + robot.robotPos.x].type == 'D')
    {
        int dirtX = robot.robotPos.x;
        int dirtY = robot.robotPos.y;

        int index = -1;

        // Remove dirt cell from found cell
        for (int i = 0; i < robot.discoveredDirtCells.size(); i++)
        {
            if (robot.discoveredDirtCells[i].x == dirtX && robot.discoveredDirtCells[i].y == dirtY)
            {
                index = i;
                break;
            }
        }

        robot.discoveredDirtCells.erase(robot.discoveredDirtCells.begin() + index);
    }

    map.mapCells[robot.robotPos.y * map.nCol + robot.robotPos.x].type = 'R';
}

bool isDirt(mapStruct map, int i)
{
    return (map.mapCells[i].type == 'D');
}

bool isFrontier(mapStruct map, int i)
{
    int x = map.mapCells[i].x;
    int y = map.mapCells[i].y;

    for (int dx = -1; dx <= 1; dx++)
    {
        for (int dy = -1; dy <= 1; dy++)
        {
            if (dx == 0 && dy == 0)
            {
                continue;
            }

            int nx = x + dx;
            int ny = y + dy;

            int index = getIndex(nx, ny, map.nCol);

            if (map.mapCells[index].hidden)
            {
                return true;
            }
        }
    }
    return false;
}

vector<cellStruct> getNeighbours(mapStruct map, cellStruct cell)
{
    int cellX = cell.x;
    int cellY = cell.y;

    vector<cellStruct> validCells;

    if (map.mapCells[getIndex(cellX - 1, cellY, map.nCol)].type != '#' && !map.mapCells[getIndex(cellX - 1, cellY, map.nCol)].hidden)
    {
        validCells.push_back({cellX - 1, cellY});
    }

    if (map.mapCells[getIndex(cellX + 1, cellY, map.nCol)].type != '#' && !map.mapCells[getIndex(cellX + 1, cellY, map.nCol)].hidden)
    {
        validCells.push_back({cellX + 1, cellY});
    }

    if (map.mapCells[getIndex(cellX, cellY - 1, map.nCol)].type != '#' && !map.mapCells[getIndex(cellX, cellY - 1, map.nCol)].hidden)
    {
        validCells.push_back({cellX, cellY - 1});
    }

    if (map.mapCells[getIndex(cellX, cellY + 1, map.nCol)].type != '#' && !map.mapCells[getIndex(cellX, cellY + 1, map.nCol)].hidden)
    {
        validCells.push_back({cellX, cellY + 1});
    }

    return validCells;
}

int BFS(mapStruct map, robotStruct robot, bool lookingForDirt)
{

    int start = getIndex(robot.robotPos.x, robot.robotPos.y, map.nCol);

    // unvisited cells
    vector<int> parent(map.nCol * map.nRow, -1);
    parent[start] = start;

    queue<int> q;
    q.push(start);

    while (q.size() > 0)
    {
        int cur = q.front();
        q.pop();

        bool found;
        if (lookingForDirt)
        {
            found = isDirt(map, cur);
        }
        else
        {
            found = isFrontier(map, cur);
        }

        if (cur != start && found)
        {
            while (parent[cur] != start)
            {
                cur = parent[cur];
            }
            return cur;
        }

        vector<cellStruct> neighbours = getNeighbours(map, map.mapCells[cur]);

        for (int i = 0; i < neighbours.size(); i++)
        {
            int neighbourIndex = getIndex(neighbours[i].x, neighbours[i].y, map.nCol);

            if (parent[neighbourIndex] == -1)
            {
                parent[neighbourIndex] = cur; // mark visited when pushed, and remember where we came from
                q.push(neighbourIndex);
            }
        }
    }

    return -1;
}

void showFinalResult()
{
    /*Simulation finished.
    Total steps: 42
    Dirty items available: 10
    Cells discovered: 30
    Dirty items cleaned: 5*/
}

bool updateSim(robotStruct &robot, mapStruct &map)
{
    int nextStep = BFS(map, robot, true);
    if (nextStep == -1)
    {
        nextStep = BFS(map, robot, false);
    }

    if (nextStep == -1)
    {
        return false; // NO MORE VALID MOVES
    }

    int xMove = map.mapCells[nextStep].x - robot.robotPos.x;
    int yMove = map.mapCells[nextStep].y - robot.robotPos.y;

    robotMove(robot, map, xMove, yMove);

    return true;
}

int main()
{
    cout << "================= Roomba simulator =================" << endl;
    // Store rows, cols
    int currentSteps = 0;
    int maxSteps = 1000;
    robotStruct robot;
    mapStruct map;
    vector<mapStruct> mapSteps;
    string fileName = "map3.txt";

    vector<cellStruct> emptyCells;
    vector<cellStruct> blockedCells;
    vector<cellStruct> dirtyCells;
    // vector<cellStruct> map;
    bool trackingOutput = true;

    if (!readMapFromFile(map, robot, emptyCells, blockedCells, dirtyCells, fileName))
    {
        cerr << "ERROR IN READING FILE" << endl;
        return 0;
    }

    if (robot.robotPos.x == -1)
    {
        cout << "NO STARTING POINT FOR robotStruct FOUND, ASSIGNING RANDOM LOCATION" << endl;
        assignRobotStart(map, emptyCells, robot.robotPos);
    }

    cout << "Loaded Map: " << endl;
    drawMap(map);
    cout << "Rows = " << map.nRow << ", Col = " << map.nCol << endl;

    cout << "robotStruct starting pos: " << robot.robotPos.x + 1 << ", " << robot.robotPos.y + 1 << endl;

    string runSim;
    int simSpeed;
    cout << "Run current simulation? (Y/N): ";
    cin >> runSim;

    if (runSim != "Y")
    {
        cout << "Simulation ended" << endl;
        return 0;
    }
    
    cout << "Enter sim speed: (1 = Slow, 2 = Fast, 3 = instant)";
    cin >> simSpeed;

    int sleepTime;

    if(simSpeed == 1){
        sleepTime = 100;
    }
    else if(simSpeed == 2){
        sleepTime = 50;
    }
    else{
        sleepTime = 10;
    }

    updateCurrentSteps(map, mapSteps);
    startSim(map);

    for (int i = 0; i < maxSteps; i++)
    {
        Sleep(sleepTime);
        system("cls");

        revealCells(map, robot);
        drawMap(map);
        updateCurrentSteps(map, mapSteps);
        if(!updateSim(robot, map))
        {
            cout << "NO POSSIBLE MOVES LEFT, SIM ENDING EARLY";
            break;
        }

        cout << endl;

    }

    if (trackingOutput)
    {
        saveStepsToFile(mapSteps);
    }

    return 0;
}
