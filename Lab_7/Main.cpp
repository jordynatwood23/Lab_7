/* 
Jordyn Atwood
C++ FA2025
Due: December 16th
Lab 7
Description: create a battleship game where the user plays against the computer on a 10x10 grid where
the player can place the ships and then tale turns firing at each other's ships until one side wins.
*/

#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
using namespace std;

static const int N = 10;

struct Ship {
    string name;
    int length;
};

struct Coord {
    int x; // 1-10
    int y; // 1-10
};

enum Direction { HORIZONTAL, VERTICAL };

struct GameState {
    // grids
    char userShipGrid[N][N];
    char userGuessGrid[N][N];
    char compShipGrid[N][N];
    char compGuessGrid[N][N];
    // Ships
    vector<Ship> ships;
    // stats
    int userHits = 0;
    int userTotalShipCells = 0;
    int compHits = 0;
    int compTotalShipCells = 0;
    // win/loss record
    int wins = 0;
    int losses = 0;
};

/* Pre: grid is a 10x10 character array
   Post: fills all cells with '~' */
void initGrid(char grid[N][N]) {
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            grid[r][c] = '~';
}

/* Pre: 
   Post: returns a vector of ships with correct sizes */
vector<Ship> defaultShips() {
    return {
        {"Carrier", 5},
        {"Battleship", 4},
        {"Cruiser", 3},
        {"Submarine", 3},
        {"Destroyer", 2}
    };
}

/* Pre: game ships set
   Post: returns total number of ship cells */
int totalShipCells(const vector<Ship>& ships) {
    int sum = 0;
    for (auto& s : ships) sum += s.length;
    return sum;
}

/* Pre: x,y are 1-10
   Post: returns true if ship fits on grid and does not overlap ships ('#') */
bool canPlaceShip(const char grid[N][N], int x, int y, Direction dir, int len) {
    int r = y - 1;
    int c = x - 1;
    if (dir == HORIZONTAL) {
        if (c + len > N) return false;
        for (int j = 0; j < len; ++j) {
            if (grid[r][c + j] == '#') return false;
        }
    }
    else {
        if (r + len > N) return false;
        for (int i = 0; i < len; ++i) {
            if (grid[r + i][c] == '#') return false;
        }
    }
    return true;
}

/* Pre: canPlaceShip(...) is true for given paramaters
   Post: writes '#' into grid for the ship cells */
void placeShip(char grid[N][N], int x, int y, Direction dir, int len) {
    int r = y - 1;
    int c = x - 1;
    if (dir == HORIZONTAL) {
        for (int j = 0; j < len; ++j) grid[r][c + j] = '#';
    }
    else {
        for (int i = 0; i < len; ++i) grid[r + i][c] = '#';
    }
}

/* Pre: grid allocated, ship list provided
   Post: randomly places all ships on grid without overlap or out-of-bounds */
void randomPlaceFleet(char grid[N][N], const vector<Ship>& ships) {
    for (auto& s : ships) {
        bool placed = false;
        int tries = 0;
        while (!placed) {
            ++tries;
            Direction dir = (rand() % 2 == 0) ? HORIZONTAL : VERTICAL;
            int x = 1 + rand() % N;
            int y = 1 + rand() % N;
            if (canPlaceShip(grid, x, y, dir, s.length)) {
                placeShip(grid, x, y, dir, s.length);
                placed = true;
            }
            
            if (tries > 5000 && !placed) {
                for (int yy = 1; yy <= N && !placed; ++yy) {
                    for (int xx = 1; xx <= N && !placed; ++xx) {
                        for (int d = 0; d < 2 && !placed; ++d) {
                            Direction dd = d == 0 ? HORIZONTAL : VERTICAL;
                            if (canPlaceShip(grid, xx, yy, dd, s.length)) {
                                placeShip(grid, xx, yy, dd, s.length);
                                placed = true;
                            }
                        }
                    }
                }
            }
        }
    }
}

/* Pre: grid is 10x10.
   Post: prints grid with x (columns) and y (rows) labels aligned. */
void printGridWithBorder(const char grid[N][N], const string& title) {
    cout << "\n" << title << "\n";

    // print column headers
    cout << "    ";
    for (int c = 1; c <= N; ++c) {
        cout << c << " ";
        if (c < 10) cout << " "; // add extra space for single-digit numbers
    }
    cout << "\n";

    // top border
    cout << "   +";
    for (int c = 0; c < N; ++c) cout << "-- ";
    cout << "+\n";

    // rows
    for (int r = 0; r < N; ++r) {
        if (r + 1 < 10) cout << " " << (r + 1) << " | ";
        else cout << (r + 1) << " | ";
        for (int c = 0; c < N; ++c) {
            cout << grid[r][c] << "  ";
        }
        cout << "|\n";
    }

    // bottom border
    cout << "   +";
    for (int c = 0; c < N; ++c) cout << "-- ";
    cout << "+\n";
}


/* Pre: user input coordinate 1-10,1-10.
   Post: returns whether the shot is valid on the guessGrid (not fired before) */
bool isValidShot(const char guessGrid[N][N], int x, int y) {
    int r = y - 1;
    int c = x - 1;
    if (x < 1 || x > N || y < 1 || y > N) return false;
    char cell = guessGrid[r][c];
    return cell != 'H' && cell != 'M';
}

/* Pre: targetGrid has ships '#', water '~'. guess grid tracks results
   Post: updates both grids with 'H' or 'M', returns true if hit */
bool applyShot(char targetGrid[N][N], char guessGrid[N][N], int x, int y) {
    int r = y - 1;
    int c = x - 1;
    if (targetGrid[r][c] == '#') {
        targetGrid[r][c] = 'H';
        guessGrid[r][c] = 'H';
        return true;
    }
    else if (targetGrid[r][c] == '~') {
        targetGrid[r][c] = 'M';
        guessGrid[r][c] = 'M';
        return false;
    }
    else {
        // if already H/M on target, still reflect on guess grid
        guessGrid[r][c] = targetGrid[r][c];
        return targetGrid[r][c] == 'H';
    }
}

/* Pre: target grid after placements and shots.
   Post: returns number of cells with '#' + 'H' originally representing ships
   Note: for total ship cells already known, we can count hits by scanning 'H' */
int countHitsOnGrid(const char targetGrid[N][N]) {
    int hits = 0;
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            if (targetGrid[r][c] == 'H') ++hits;
    return hits;
}

/* Pre: 
   Post: reads an integer from stdin in [minVal, maxVal], re-prompts on invalid */
int readIntInRange(const string& prompt, int minVal, int maxVal) {
    while (true) {
        cout << prompt;
        int v;
        if (!(cin >> v)) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Invalid input. Please enter a number.\n";
            continue;
        }
        if (v < minVal || v > maxVal) {
            cout << "Please enter a number from " << minVal << " to " << maxVal << ".\n";
            continue;
        }
        return v;
    }
}

/* Pre: 
   Post: returns Direction from user input ('H' or 'V') */
Direction readDirection(const string& prompt) {
    while (true) {
        cout << prompt;
        string s;
        cin >> s;
        if (s.size() == 0) continue;
        char ch = toupper(s[0]);
        if (ch == 'H') return HORIZONTAL;
        if (ch == 'V') return VERTICAL;
        cout << "Enter H for horizontal or V for vertical.\n";
    }
}

/* Pre: userShipGrid initialized to '~'; ships provided
   Post: places user ships by asking x,y,and direction, validates placement */
void userPlaceFleet(char userShipGrid[N][N], const vector<Ship>& ships) {
    printGridWithBorder(userShipGrid, "Your ship grid (place your fleet):");
    for (auto& s : ships) {
        cout << "\nPlacing " << s.name << " (length " << s.length << ")\n";
        while (true) {
            int x = readIntInRange("Enter starting x (1-10): ", 1, 10);
            int y = readIntInRange("Enter starting y (1-10): ", 1, 10);
            Direction dir = readDirection("Enter direction (H/V): ");
            if (canPlaceShip(userShipGrid, x, y, dir, s.length)) {
                placeShip(userShipGrid, x, y, dir, s.length);
                printGridWithBorder(userShipGrid, "Updated ship grid:");
                break;
            }
            else {
                cout << "Invalid placement: out of bounds or overlaps another ship. Try again.\n";
            }
        }
    }
}

/* Pre: compGuessGrid tracks previous shots
   Post: chooses a random valid unseen coordinate for computer to fire */
Coord computerChooseShot(const char compGuessGrid[N][N]) {
    // try random picks
    for (int tries = 0; tries < 1000; ++tries) {
        int x = 1 + rand() % N;
        int y = 1 + rand() % N;
        if (compGuessGrid[y - 1][x - 1] != 'H' && compGuessGrid[y - 1][x - 1] != 'M') {
            return { x, y };
        }
    }
    // fallback, first available
    for (int y = 1; y <= N; ++y) {
        for (int x = 1; x <= N; ++x) {
            if (compGuessGrid[y - 1][x - 1] != 'H' && compGuessGrid[y - 1][x - 1] != 'M') {
                return { x, y };
            }
        }
    }
    return { 1, 1 }; // should never happen if counts are consistent
}

/* Pre: userGuessGrid, compShipGrid available
   Post: performs a user shot after showing guess grid, updates hit/miss and prints result */
bool userFireTurn(GameState& g) {
    printGridWithBorder(g.userGuessGrid, "Your guess grid (computer's board hidden):");
    int x = readIntInRange("Enter fire x (1-10): ", 1, 10);
    int y = readIntInRange("Enter fire y (1-10): ", 1, 10);

    if (!isValidShot(g.userGuessGrid, x, y)) {
        cout << "You already fired at (" << x << ", " << y << "). Turn forfeited.\n";
        return false;
    }
    bool hit = applyShot(g.compShipGrid, g.userGuessGrid, x, y);
    if (hit) {
        cout << "HIT! at (" << x << ", " << y << ")\n";
    }
    else {
        cout << "MISS at (" << x << ", " << y << ")\n";
    }
    g.userHits = countHitsOnGrid(g.compShipGrid);
    printGridWithBorder(g.userGuessGrid, "Updated guess grid:");
    return hit;
}

/* Pre: compGuessGrid, userShipGrid available
   Post: computer fires a valid unseen shot, shows coordinates and prints updated user grid */
bool computerFireTurn(GameState& g) {
    Coord shot = computerChooseShot(g.compGuessGrid);
    bool hit = applyShot(g.userShipGrid, g.compGuessGrid, shot.x, shot.y);
    cout << "\nComputer fires at (" << shot.x << ", " << shot.y << "): ";
    if (hit) cout << "HIT!\n"; else cout << "MISS\n";
    g.compHits = countHitsOnGrid(g.userShipGrid);
    printGridWithBorder(g.userShipGrid, "Your ship grid (after computer's shot):");
    printGridWithBorder(g.compGuessGrid, "Computer's guess grid (tracking its shots):");
    return hit;
}

/* Pre: total ship cells known
   Post: returns true if all ship cells have been hit on target grid */
bool fleetDestroyed(int hits, int totalCells) {
    return hits >= totalCells;
}

/* Pre: GameState with grids and ships
   Post: runs a single game session, updates win/loss */
void runGame(GameState& g) {
    // initialize grids
    initGrid(g.userShipGrid);
    initGrid(g.userGuessGrid);
    initGrid(g.compShipGrid);
    initGrid(g.compGuessGrid);

    // place fleets
    g.ships = defaultShips();
    g.userTotalShipCells = totalShipCells(g.ships);
    g.compTotalShipCells = g.userTotalShipCells;

    userPlaceFleet(g.userShipGrid, g.ships);
    randomPlaceFleet(g.compShipGrid, g.ships);

    // reset hit counters
    g.userHits = 0;
    g.compHits = 0;

    cout << "\nGame start! Options each turn:\n";
    cout << "1) Fire\n2) View your ship grid\n3) Surrender\n";

    // main loop
    while (true) {
        int choice = readIntInRange("\nChoose action (1-3): ", 1, 3);
        if (choice == 2) {
            printGridWithBorder(g.userShipGrid, "Your ship grid:");
            continue;
        }
        if (choice == 3) {
            cout << "You surrendered. Computer wins.\n";
            g.losses++;
            break;
        }
        // user fires
        userFireTurn(g);
        if (fleetDestroyed(g.userHits, g.compTotalShipCells)) {
            cout << "\nYou destroyed the computer's fleet! You win!\n";
            g.wins++;
            break;
        }
        // computer fires
        computerFireTurn(g);
        if (fleetDestroyed(g.compHits, g.userTotalShipCells)) {
            cout << "\nYour fleet has been destroyed. You lose.\n";
            g.losses++;
            break;
        }
    }
}

/* Pre: 
   Post: starts program loop with replay option, shows running W/L record */
int main() {
    srand(static_cast<unsigned>(time(nullptr)));
    GameState g;
    g.ships = defaultShips();
    bool again = true;
    cout << "=== Battleship (10x10) ===\n";
    while (again) {
        runGame(g);
        cout << "\nRecord: Wins " << g.wins << " | Losses " << g.losses << "\n";
        cout << "Play again? (Y/N): ";
        string s;
        cin >> s;
        again = !s.empty() && (toupper(s[0]) == 'Y');
    }
    cout << "Thanks for playing!\n";
    return 0;
}
