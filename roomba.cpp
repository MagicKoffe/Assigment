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

// Structure for a cell on the grid
struct cellStruct
{
    int x, y;
    char type;
    bool hidden;
};

//Structure representing the robot  
struct robotStruct
{
    cellStruct robotPos = {-1, -1, 'R'};
    vector<cellStruct> cleanedCells;
    int foundCells = 1;
};

//struct representing the map 
struct mapStruct
{
    int nRow, nCol;
    vector<cellStruct> mapCells;
};

// r * nCol + c
//Used to calculate the index of a grid represented as a 1D vector
int getIndex(int x, int y, int nCol)
{
    return y * nCol + x;
}

//Validates if the new cell would be out of bounds of the grid
bool inBounds(const mapStruct &map, int x, int y)
{
    return x >= 0 && x < map.nCol && y >= 0 && y < map.nRow;
}

// Method that draw the current map
void drawMap(mapStruct map)
{
    int row = map.nRow;
    int col = map.nCol;

    //Loop through each column and row
    for (int r = 0; r < row; r++)
    {
        for (int c = 0; c < col; c++)
        {
            cellStruct currentCell = map.mapCells[r * col + c];
            //If the cell is hidden replace it with a ?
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
    int const maxSize = 25;
    int const minSize = 5;

    // Create a path and load the file from it
    string filePath = "dataset/" + fileName;
    ifstream readFile(filePath);
    //Check if file was opened
    if (!readFile.is_open())
    {
        cerr << "Error: could not open " << filePath << endl;
        return false;
    }

    //Check if file is empty
    string newLine = "";
    if(!getline(readFile, newLine)){
        cerr << "Error: " << filePath << " is empty\n";
        return false;
    }

    // Collect the row and column number
    istringstream header(newLine);
    string extra;
    //Check if line 1 correctly contains the row and columns
    if (!(header >> map.nRow >> map.nCol) || (header >> extra))
    {
        cerr << "Error: line 1 must be two numbers: <rows> <columns>\n";
        return false;
    }

    //check if map size is appropriate size
    if(map.nRow > maxSize || map.nCol > maxSize || map.nCol < minSize || map.nRow < minSize){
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
        //Check if the actual size of the columns matches what the program listed
        if(newLine.length() != map.nCol){
            cerr << "Error: File says there are " << map.nCol << " columns, but " << newLine.length() <<" columns were read instead" << endl;
            return false;
        }

        for (int i = 0; i < newLine.length(); i++)
        {
            // Assign the cellStruct to its correct vector
            cellStruct newCell = {i, row, newLine[i], false};

            //Assign the cell its types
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

    //Check if the actual size of the columns matches what the program listed
    if(row != map.nRow){
        cerr << "Error: File says there are " << map.nRow << " rows, but " << row <<" rows were read instead" << endl;
        return false;
    }

    //If no start location for robot found, then check if there are any valid cells for it to be spawned into
    if(!foundStart && emptyC.size() == 0){
        cerr << "Error: no starting point was specified for robot, but there are no valid cells to start" << endl;
        return false;
    }

    // Close the file
    readFile.close();
    return true;
}

//Converts a map into a string
string convertMapToString(mapStruct step, int row, int col)
{
    string mapString;

    for (int r = 0; r < row; r++)
    {
        for (int c = 0; c < col; c++)
        {
            cellStruct currentCell = step.mapCells[r * col + c];
            //Adds spacing between cells so it's more understandable in the log and terminal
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

//Save the list of logged maps to the log file along with the summary
void saveStepsToFile(string fileName, vector<mapStruct> stepList, string summary)
{
    //Assign it to the correct file
    string output;
    string finalFileName = "outputs/" + fileName + "_output.log";

    int row = stepList[0].nRow;
    int col = stepList[0].nCol;

    //First add the full map loaded in from the dataset along with all its information
    output += "FULL MAP:\n";
    output += "Map size: " + to_string(col) + " columns, " + to_string(row) + " rows.\n";
    output += "Total cells: " + to_string(row * col) + "\n";
    output += convertMapToString(stepList[0], row, col);

    output += "SIMULATION START\n";
    output += convertMapToString(stepList[1], row, col);

    //loops through the list of stored maps and creates a string of them which is added to the output
    for (int i = 2; i < stepList.size(); i++)
    {
        output += "STEP: " + to_string(i - 1);
        output += "\n";
        output += convertMapToString(stepList[i], row, col);
    }

    //Add summary at the end of log
    output += summary;

    ofstream outputFile;
    outputFile.open(finalFileName);
    outputFile << output;
    outputFile.close();
}

//Adds the current step to he list of maps, to be logged at the end of the sim
void updateCurrentSteps(mapStruct currentStep, vector<mapStruct> &stepList)
{
    stepList.push_back(currentStep);
}

// Called if there is no robotStruct in the loaded map
void assignRobotStart(mapStruct &map, vector<cellStruct> validCells, cellStruct &robotPos)
{
    // Select a random cellStruct
    int randomCell = (rand() % validCells.size());
    cellStruct newStartCell = validCells[randomCell];
    robotPos = newStartCell;

    //Assign that cell
    for (int i = 0; i < map.mapCells.size(); i++)
    {
        if (map.mapCells[i].x == newStartCell.x && map.mapCells[i].y == newStartCell.y)
        {
            map.mapCells[i].type = 'S';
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

        //Place the robot 'R' on the starting spot 'S'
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

    //Iterate in a circle around the robot
    for (int dy = -1; dy <= 1; dy++)
    {
        for (int dx = -1; dx <= 1; dx++)
        {
            int ny = roomba.robotPos.y + dy;
            int nx = roomba.robotPos.x + dx;

            //Need to validate if the cell is valid in case the robot is at eh edge of the map
            if (!inBounds(map, nx, ny))
                continue;

            if (map.mapCells[ny * columns + nx].hidden)
            {
                map.mapCells[ny * columns + nx].hidden = false;

                //Store found cells for the summary at the end of the sim
                roomba.foundCells++;
            }
        }
    }
}

//Moved the robot to its new cell
void robotMove(robotStruct &robot, mapStruct &map, int xMove, int yMove)
{
    map.mapCells[robot.robotPos.y * map.nCol + robot.robotPos.x].type = '.';

    robot.robotPos.x += xMove;
    robot.robotPos.y += yMove;

    //If the cell the robot is moving into is a dirty cell clean it
    if (map.mapCells[robot.robotPos.y * map.nCol + robot.robotPos.x].type == 'D')
    {
        // Add to list of cleaned cells
        robot.cleanedCells.push_back(map.mapCells[robot.robotPos.y * map.nCol + robot.robotPos.x]);
    }

    map.mapCells[robot.robotPos.y * map.nCol + robot.robotPos.x].type = 'R';
}

//Checks if cell is a dirt cell
bool isDirt(mapStruct map, int i)
{
    return (map.mapCells[i].type == 'D');
}

//A 'Frontier' cell is a cell that is adjacent to at least 1 undiscovered cell
//This is used for the BFS
bool isFrontier(mapStruct map, int i)
{
    int x = map.mapCells[i].x;
    int y = map.mapCells[i].y;

    //Check all cells surrounding and checks their hidden flag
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

//gets the neigbours of the cells
//only checks UP,DOWN,LEFT and right since that is the direction the robot can move
vector<cellStruct> getNeighbours(mapStruct map, cellStruct cell)
{
    int cellX = cell.x;
    int cellY = cell.y;

    //Difference in X and Y, allows us to iterate through these rather than duplicating code 
    int DX[4] = {-1, 1, 0, 0};
    int DY[4] = {0, 0, -1, 1};

    vector<cellStruct> validCells;

    for (int i = 0; i < 4; i++)
    {
        int nx = cellX + DX[i];
        int ny = cellY + DY[i];

        if (!inBounds(map, nx, ny))
            continue;

        //Invalid cells are obstacles since the robot cannot traverse them and hidden cells since the robot does not have access to them
        if (map.mapCells[getIndex(nx, ny, map.nCol)].type != '#' && !map.mapCells[getIndex(nx, ny, map.nCol)].hidden)
        {
            validCells.push_back({nx, ny});
        }
    }

    return validCells;
}

//The robot uses BFS to check its next valid cells
//It can either look for a dirt cell or a frontier cell
//If its target is not found it return -1
int BFS(mapStruct map, robotStruct robot, bool lookingForDirt)
{
    //get the current position
    int start = getIndex(robot.robotPos.x, robot.robotPos.y, map.nCol);

    // unvisited cells
    vector<int> parent(map.nCol * map.nRow, -1);
    parent[start] = start;

    queue<int> q;
    q.push(start);

    //While the queue isn't empty
    while (q.size() > 0)
    {
        int cur = q.front();
        q.pop();

        //If the target is found the BFS will terminate early
        bool found;
        if (lookingForDirt)
        {
            found = isDirt(map, cur);
        }
        else
        {
            found = isFrontier(map, cur);
        }

        //Return to the first entry of the array and return that index(cell) as the next step
        if (cur != start && found)
        {
            while (parent[cur] != start)
            {
                cur = parent[cur];
            }
            return cur;
        }

        //Check all cells around current cell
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


    //Target not found
    return -1;
}


//Summaries the simulation into a string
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

//Called every step
//Returns a boolean, true if a valid step was found, false if no more valid steps left
bool updateSim(robotStruct &robot, mapStruct &map)
{
    //First checks if there are any dirt cells near, they are the priority
    int nextStep = BFS(map, robot, true);
    if (nextStep == -1)
    {
        //Next look for frontier cell
        nextStep = BFS(map, robot, false);
    }

    //If both return -1, then no more dirt or frontier cells left, meaning the whole grid has been discovered
    if (nextStep == -1)
    {
        return false; // NO MORE VALID MOVES
    }

    //If a valid cell found, move robot in the correct direction
    int xMove = map.mapCells[nextStep].x - robot.robotPos.x;
    int yMove = map.mapCells[nextStep].y - robot.robotPos.y;

    robotMove(robot, map, xMove, yMove);

    return true;
}

int main(int argc, char *argv[])
{
    // Get a different random number each time the program runs
    srand(time(0));

    //Validates command line input
    //Is there a correct number of arguments
    if(argc != 3){
        cerr << "Error: Invalid number of arguments given, expected 2, received " << argc - 1;
        return 1;
    }

    //is the number of steps a valid integer
    if(atoi(argv[1]) <= 0){
        cerr << "Error: Invalid value for steps given, must be greater than 0";
        return 1;
    }

    int maxSteps = 300;
    maxSteps = atoi(argv[1]);

    string fileName;
    fileName = argv[2];

    cout << "================= Roomba simulator =================" << endl;
    //Initialise variables
    int currentSteps = 0;
    robotStruct robot;
    mapStruct map;

    //Vector store a history of map steps
    vector<mapStruct> mapSteps;

    //Store types of cells in loaded map
    vector<cellStruct> emptyCells;
    vector<cellStruct> blockedCells;
    vector<cellStruct> dirtyCells;

    //Try and read file from the command line argument
    if (!readMapFromFile(map, robot, emptyCells, blockedCells, dirtyCells, fileName))
    {
        cerr << "ERROR IN READING FILE" << endl;
        return 1;
    }

    //Checks if the robot has a spawn point, if no, assign it randomly
    if (robot.robotPos.x == -1)
    {
        cout << "NO STARTING POINT FOR ROBOT FOUND, ASSIGNING RANDOM LOCATION" << endl;
        assignRobotStart(map, emptyCells, robot.robotPos);
    }

    //Display the current map and its size
    cout << "Loaded Map: " << endl;
    drawMap(map);
    cout << "Rows = " << map.nRow << ", Col = " << map.nCol << endl;

    cout << "robotStruct starting pos: (" << robot.robotPos.x + 1 << ", " << robot.robotPos.y + 1 << ")" << endl;

    //Check if player wants to run the simulation
    string runSim;
    bool validInput = false;

    //Check for valid input
    while (!validInput)
    {
        cout << "Run current simulation? (Y/N): ";
        cin >> runSim;

        //Is a single character?
        if(runSim.size() > 1){
            cout << "ENTER A VALID INPUT\n";
        }

        //Accept lowercase values as well
        runSim[0] = toupper(runSim[0]);

        //Check if input is one of 2 valid inputs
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

    //Begin the simulation
    updateCurrentSteps(map, mapSteps);
    startSim(map);

    //Loop through sim until max step reaches or no more valid steps left for the robot
    for (int i = 0; i < maxSteps; i++)
    {
        currentSteps++;
        //Sleep and system cls allows for simualation to appear in motion
        Sleep(50);
        system("cls");

        cout << "Step: " << currentSteps << "\n";
        cout << "Discovered map:\n";
        revealCells(map, robot);
        drawMap(map);
        updateCurrentSteps(map, mapSteps);
        cout << "Current position: (" << robot.robotPos.x + 1 << ", " << robot.robotPos.y + 1 << ")\n";
        //If no valid step for robot left, terminate program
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

    //Output summary of simulation
    string finalSummary = showFinalResult(robot, currentSteps, dirtyCells.size());
    cout << finalSummary;

    //Save output to .log file
    saveStepsToFile(fileName, mapSteps, finalSummary);

    return 0;
}
