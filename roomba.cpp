#include <iostream>
#include <fstream>
#include <vector>
#include <ctime>
#include <cstdlib>
#include <cmath>
#include <queue>
#include <windows.h>
#include <cstdlib>
#include <sstream> 

using namespace std;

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
    vector<cellStruct> cleanedCells;
    int foundCells = 1;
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

bool inBounds(const mapStruct &map, int x, int y)
{
    return x >= 0 && x < map.nCol && y >= 0 && y < map.nRow;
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
    string filePath = "dataset/" + fileName;
    ifstream readFile(filePath);
    if (!readFile.is_open())
    {
        cerr << "Error: could not open " << filePath << endl;
        return false;
    }

    string newLine = "";
    if(!getline(readFile, newLine)){
        cerr << "Error: " << filePath << " is empty\n";
        return false;
    }

    // Collect the row and column number
    istringstream header(newLine);
    string extra;
    if (!(header >> map.nRow >> map.nCol) || (header >> extra))
    {
        cerr << "Error: line 1 must be two numbers: <rows> <columns>\n";
        return false;
    }

    if(map.nRow > 25 || map.nCol > 25 || map.nCol < 5 || map.nRow < 5){
        cerr << "Error: invalid map size (" << map.nRow <<", " << map.nCol <<") , map must be between 5x5 and 25x25 size" << endl;
        return false;
    }

    // reserve the amount of memory needed for the full grid
    map.mapCells.reserve(map.nRow * map.nCol);

    bool foundStart = false;
    int row = 0;
    // Use a while loop together with the getline() function to read the file line by line
    while (getline(readFile, newLine))
    {
        if(newLine.length() != map.nCol){
            cerr << "Error: File says there are " << map.nCol << " columns, but " << newLine.length() <<" columns were read instead" << endl;
            return false;
        }

        for (int i = 0; i < newLine.length(); i++)
        {
            // Assign the cellStruct to its correct vector
            cellStruct newCell = {i, row, newLine[i], false};

            switch (newCell.type)
            {
            case 'S':
                robot.robotPos = newCell;
                foundStart = true;
                break;
            case '.':
                emptyC.push_back(newCell);
                break;
            case '#':
                blockedC.push_back(newCell);
                break;
            case 'D':
                dirtyC.push_back(newCell);
            default:
                cerr << "Error: invalid character '" << newCell.type << "'\n";
                return false;
            }

            map.mapCells.push_back(newCell);
        }
        row++;
    }

    if(row != map.nRow){
        cerr << "Error: File says there are " << map.nRow << " rows, but " << row <<" rows were read instead" << endl;
        return false;
    }

    if(!foundStart && emptyC.size() == 0){
        cerr << "Error: no starting point was specified for robot, but there are no valid cells to start" << endl;
        return false;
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
                mapString += "? ";
            }
            else
            {
                mapString += currentCell.type;
                mapString += " ";
            }
        }
        mapString += "\n";
    }
    mapString += "\n";

    return mapString;
}

void saveStepsToFile(string fileName, vector<mapStruct> stepList, string summary)
{
    string output;
    string finalFileName = "outputs/" + fileName + "_output.log";

    int row = stepList[0].nRow;
    int col = stepList[0].nCol;

    output += "FULL MAP:\n";
    output += "Map size: " + to_string(col) + " columns, " + to_string(row) + " rows.\n";
    output += "Total cells: " + to_string(row * col) + "\n";
    output += convertMapToString(stepList[0], row, col);

    output += "SIMULATION START\n";
    output += convertMapToString(stepList[1], row, col);

    for (int i = 2; i < stepList.size(); i++)
    {
        output += "STEP: " + to_string(i - 1);
        output += "\n";
        output += convertMapToString(stepList[i], row, col);
    }

    output += summary;

    ofstream outputFile;
    outputFile.open(finalFileName);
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
        if (map.mapCells[i].type != 'S')
        {
            map.mapCells[i].hidden = true;
        }

        if (map.mapCells[i].type == 'S')
        {
            map.mapCells[i].type = 'R';
        }
    }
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

            if (!inBounds(map, nx, ny))
                continue;

            if (map.mapCells[ny * columns + nx].hidden)
            {
                map.mapCells[ny * columns + nx].hidden = false;
                roomba.foundCells++;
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
        // Add to list of cleaned cells
        robot.cleanedCells.push_back(map.mapCells[robot.robotPos.y * map.nCol + robot.robotPos.x]);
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

            if (!inBounds(map, nx, ny))
                continue;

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

    int DX[4] = {-1, 1, 0, 0};
    int DY[4] = {0, 0, -1, 1};

    vector<cellStruct> validCells;

    for (int i = 0; i < 4; i++)
    {
        int nx = cellX + DX[i];
        int ny = cellY + DY[i];

        if (!inBounds(map, nx, ny))
            continue;

        if (map.mapCells[getIndex(nx, ny, map.nCol)].type != '#' && !map.mapCells[getIndex(nx, ny, map.nCol)].hidden)
        {
            validCells.push_back({nx, ny});
        }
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

string showFinalResult(robotStruct robot, int totalSteps, int originalDirtyTiles)
{
    string output;
    output += "Simulation finished.";
    output += "\n\n";
    output += "Total steps: " + to_string(totalSteps);
    output += "\n";
    output += "Dirty cells available: " + to_string(originalDirtyTiles);
    output += "\n";
    output += "Cells cleaned: " + to_string(robot.cleanedCells.size());
    output += "\n";
    output += "Cells discovered: " + to_string(robot.foundCells);

    return output;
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

int main(int argc, char *argv[])
{

    if(argc != 3){
        cerr << "Error: Invalid number of arguments given, expected 2, received " << argc - 1;
        return 1;
    }

    if(atoi(argv[1]) <= 0){
        cerr << "Error: Invalid value for steps given, must be greater than 0";
        return 1;
    }

    int maxSteps = 300;
    maxSteps = atoi(argv[1]);

    string fileName;
    fileName = argv[2];

    cout << "================= Roomba simulator =================" << endl;
    // Store rows, cols
    int currentSteps = 0;
    robotStruct robot;
    mapStruct map;
    vector<mapStruct> mapSteps;

    vector<cellStruct> emptyCells;
    vector<cellStruct> blockedCells;
    vector<cellStruct> dirtyCells;

    bool trackingOutput = true;

    if (!readMapFromFile(map, robot, emptyCells, blockedCells, dirtyCells, fileName))
    {
        cerr << "ERROR IN READING FILE" << endl;
        return 1;
    }

    if (robot.robotPos.x == -1)
    {
        cout << "NO STARTING POINT FOR ROBOT FOUND, ASSIGNING RANDOM LOCATION" << endl;
        assignRobotStart(map, emptyCells, robot.robotPos);
    }

    cout << "Loaded Map: " << endl;
    drawMap(map);
    cout << "Rows = " << map.nRow << ", Col = " << map.nCol << endl;

    cout << "robotStruct starting pos: (" << robot.robotPos.x + 1 << ", " << robot.robotPos.y + 1 << ")" << endl;

    string runSim;

    bool validInput = false;

    while (!validInput)
    {
        cout << "Run current simulation? (Y/N): ";
        cin >> runSim;

        if(runSim.size() > 1){
            cout << "ENTER A VALID INPUT\n";
        }

        runSim[0] = toupper(runSim[0]);

        if (runSim == "Y")
        {
            validInput = true;
        }
        else if(runSim == "N"){
            cout << "Simulation ended" << endl;
            return 1;
        }
        else{
            cout << "ENTER A VALID INPUT\n";
        }
    }

    updateCurrentSteps(map, mapSteps);
    startSim(map);

    for (int i = 0; i < maxSteps; i++)
    {
        currentSteps++;
        Sleep(50);
        system("cls");

        cout << "Step: " << currentSteps << "\n";
        cout << "Discovered map:\n";
        revealCells(map, robot);
        drawMap(map);
        updateCurrentSteps(map, mapSteps);
        cout << "Current position: (" << robot.robotPos.x + 1 << ", " << robot.robotPos.y + 1 << ")\n";
        if (!updateSim(robot, map))
        {
            cout << "NO POSSIBLE MOVES LEFT, SIM ENDING\n";
            cout << endl;
            break;
        }

        cout << endl;
    }

    if (currentSteps == maxSteps)
    {
        cout << "MAX STEPS REACHED, SIM ENDING EARLY\n";
        cout << endl;
    }

    string finalSummary = showFinalResult(robot, currentSteps, dirtyCells.size());
    cout << finalSummary;

    if (trackingOutput)
    {
        saveStepsToFile(fileName, mapSteps, finalSummary);
    }

    return 0;
}
