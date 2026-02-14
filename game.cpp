#include <conio.h>
#include <ctime>
#include <iostream>
#include <string>
#include <vector>
#include <windows.h>

using namespace std;

const int WIDTH = 60;
const int HEIGHT = 30;

// --- GLOBAL HANDLES FOR DOUBLE BUFFERING ---
HANDLE hConsole;
CHAR_INFO* consoleBuffer;
SMALL_RECT windowRect;
COORD bufferSize;
COORD characterPos;

// --- SPIRTES ---
const vector<string> PLAYER_SPRITE = {
    "  ^  ",
    " / \\ ",
    "/ | \\",
    "v   v"
};
const int PLAYER_W = 5;
const int PLAYER_H = 4;

const vector<string> ENEMY_SPRITE = {
    "|-|",
    "(o)",
    "|-|"
};
const int ENEMY_W = 3;
const int ENEMY_H = 3;

const vector<string> BOSS_SPRITE = {
    "    .--------.    ",
    "  .-'  .----.  '-.",
    ".'   .'      '.   '.",
    "/    /   ()     \\    \\",
    "|    |    /\\      |    |",
    "\\    \\   \\/     /    /",
    " '.   '._    _.'   .'",
    "   '-.   '--'   .-'",
    "      '-.____.-'    "
};
const int BOSS_W = 20;
const int BOSS_H = 9;

struct Obj {
  int x, y;
  int w, h;
  int hp; // Added HP property

  // Constructor for easier initialization
  Obj(int _x = 0, int _y = 0, int _w = 1, int _h = 1, int _hp = 1) 
      : x(_x), y(_y), w(_w), h(_h), hp(_hp) {}
};

bool running = true;
bool isPaused = false;

int playerX;
int score;
int level;
int lives;

vector<Obj> bullets;
vector<Obj> enemyBullets;
vector<Obj> enemies;

bool bossActive = false;
bool bossDefeated = false;
bool gameWon = false;
Obj boss;
int bossHP = 30;

void gotoxy(int x, int y) {
  COORD c;
  c.X = x;
  c.Y = y;
  SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), c);
}

void setColor(int color) {
  SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

int getConsoleWidth() {
  CONSOLE_SCREEN_BUFFER_INFO csbi;
  if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
    return csbi.srWindow.Right - csbi.srWindow.Left + 1;
  }
  return 80;
}

static vector<string> splitLines(const string &s) {
  vector<string> out;
  string cur;
  for (char c : s) {
    if (c == '\n') {
      out.push_back(cur);
      cur.clear();
    } else {
      cur.push_back(c);
    }
  }
  if (!cur.empty())
    out.push_back(cur);
  return out;
}

void printArtGradient(const string &rawArt, const vector<int> &colors) {
  vector<string> lines = splitLines(rawArt);
  int artH = (int)lines.size();
  int artW = 0;
  for (auto &l : lines)
    artW = max(artW, (int)l.size());

  int cw = getConsoleWidth();
  int startX = max(0, (cw - artW) / 2);
  int startY = 1;

  for (int i = 0; i < artH; ++i) {
    gotoxy(startX, startY + i);
    setColor(colors[i % colors.size()]);
    cout << lines[i];
  }
  setColor(7); 
}

void printArtCentered(const string &rawArt, int color = 14) {
  setColor(color);
  vector<string> lines = splitLines(rawArt);
  int artH = (int)lines.size();
  int artW = 0;
  for (auto &l : lines)
    artW = max(artW, (int)l.size());

  int cw = getConsoleWidth();
  int startX = max(0, (cw - artW) / 2);
  int startY = 1;

  for (int i = 0; i < artH; ++i) {
    gotoxy(startX, startY + i);
    cout << lines[i] << "\n";
  }
  setColor(7); 
}

void hideCursor() {
  HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
  CONSOLE_CURSOR_INFO cursorInfo;
  GetConsoleCursorInfo(out, &cursorInfo);
  cursorInfo.bVisible = FALSE;
  SetConsoleCursorInfo(out, &cursorInfo);
}

void printTitleArt() {
    string art = R"(
      ________       .__                           
     /  _____/_____  |  | _____  ___  ______.__.   
    /   \  ___\__  \ |  | \__  \ \  \/  <   |  |   
    \    \_\  \/ __ \|  |__/ __ \_>    < \___  |   
     \______  (____  /____(____  /__/\_ \/ ____|   
            \/     \/          \/      \/\/        
  _________.__                   __                
 /   _____/|  |__   ____   _____/  |_  ___________ 
 \_____  \ |  |  \ /  _ \ /  _ \   __\/ __ \_  __ \
 /        \|   Y  (  <_> |  <_> )  | \  ___/|  | \/
/_______  /|___|  /\____/ \____/|__|  \___  >__|   
        \/      \/                        \/       
)";
  // Cyber Palette: Light Blue (11), Cyan (3), Blue (1), Magenta (13)
  printArtGradient(art, {11, 3, 1, 13});
}

void printBoxedText(int x, int y, int width, const vector<string> &lines,
                    int borderColor = 9, int textColor = 15) {
  if (x < 0) {
    int consoleW = getConsoleWidth();
    x = max(0, (consoleW - width) / 2);
  }
  setColor(borderColor);
  gotoxy(x, y);
  cout << string(width, '=');

  for (size_t i = 0; i < lines.size(); ++i) {
    int innerWidth = width - 2;
    string line = lines[i];
    if ((int)line.size() > innerWidth)
      line = line.substr(0, innerWidth);
    int pad = innerWidth - (int)line.size();
    int padLeft = pad / 2;
    int padRight = pad - padLeft;
    gotoxy(x, y + 1 + (int)i);
    setColor(borderColor);
    cout << "|";
    setColor(textColor);
    cout << string(padLeft, ' ') << line << string(padRight, ' ');
    setColor(borderColor);
    cout << "|";
  }

  gotoxy(x, y + 1 + (int)lines.size());
  cout << string(width, '=');
  setColor(7);
}

void printInstructionsArt() {
  string art = R"(
.___ _______    ______________________________ ____ _______________________.___________    _______    _________
|   |\      \  /   _____/\__    ___/\______   \    |   \_   ___ \__    ___/|   \_____  \   \      \  /   _____/
|   |/   |   \ \_____  \   |    |    |       _/    |   /    \  \/ |    |   |   |/   |   \  /   |   \ \_____  \ 
|   /    |    \/        \  |    |    |    |   \    |  /\     \____|    |   |   /    |    \/    |    \/        \
|___\____|__  /_______  /  |____|    |____|_  /______/  \______  /|____|   |___\_______  /\____|__  /_______  /
            \/        \/                    \/                 \/                      \/         \/        \/ 
)";
   // Simple gradient for instructions: White (15), Gray (7), Dark Gray (8)
  printArtGradient(art, {15, 7, 8});
}

void printGameOverArt() {
  string art = R"(
  ________    _____      _____  ___________     
 /  _____/   /  _  \    /     \ \_   _____/     
/   \  ___  /  /_\  \  /  \ /  \ |    __)_      
\    \_\  \/    |    \/    Y    \|        \     
 \______  /\____|__  /\____|__  /_______  /     
  \/         \/         \/        \/      
____________   _________________________        
\_____  \   \ /   /\_   _____/\______   \       
 /   |   \   Y   /  |    __)_  |       _/       
/    |    \     /   |        \ |    |   \       
\_______  /\___/   /_______  / |____|_  /       
  \/                 \/         \/        
)";
  // Danger Palette: Red (12), Dark Red (4)
  printArtGradient(art, {12, 4});
}

void printVictoryArt() {
  string art = R"(
_____.___.               
\__  |   | ____  __ __   
 /   |   |/  _ \|  |  \  
 \____   (  <_> )  |  /  
 / ______|\____/|____/   
 \/                      
 __      __              
/  \    /  \____   ____  
\   \/\/   /  _ \ /    \ 
 \        (  <_> )   |  \
  \__/\  / \____/|___|  /
       \/             \/ 
)";
  // Victory Palette: Yellow (14), Green (10), Cyan (11)
  printArtGradient(art, {14, 10, 11});
}

int victoryMenu() {
  system("cls");
  printVictoryArt();

  vector<string> lines;
  lines.push_back("");
  lines.push_back(string("FINAL SCORE: ") + to_string(score));
  lines.push_back("");
  lines.push_back("1. Restart");
  lines.push_back("2. Quit");

  int boxX = -1;
  int boxY = 16;
  int boxW = 40;
  printBoxedText(boxX, boxY, boxW, lines);

  int consoleW = getConsoleWidth();
  int startX = max(0, (consoleW - boxW) / 2);
  string prompt = "Select: ";
  int promptX = startX + max(0, (boxW - (int)prompt.size()) / 2);
  gotoxy(promptX, boxY + 1 + (int)lines.size() + 2);
  cout << prompt;

  while (true) {
    char c = _getch();
    if (c == '1') return 1;
    if (c == '2') return 2;
  }
}

void resetGame() {
  playerX = (WIDTH - PLAYER_W) / 2;
  score = 0;
  level = 1;
  lives = 4;
  bullets.clear();
  enemyBullets.clear();
  enemies.clear();
  bossActive = false;
  bossDefeated = false;
  gameWon = false;
  bossHP = 30;
}

bool checkCollision(int x1, int y1, int w1, int h1, int x2, int y2, int w2, int h2) {
    return x1 < x2 + w2 &&
           x1 + w1 > x2 &&
           y1 < y2 + h2 &&
           y1 + h1 > y2;
}

void drawFrame() {
  // Clear buffer with spaces
  for (int i = 0; i < WIDTH * HEIGHT; ++i) {
      consoleBuffer[i].Char.AsciiChar = ' ';
      consoleBuffer[i].Attributes = 7;
  }

  // Calculate total perimeter for smooth gradient flow
  int totalPerimeter = (WIDTH * 2) + (HEIGHT * 2) - 4; // -4 to avoid counting corners twice
  
  // Rainbow colors for smooth transition around the border
  // Cyan -> Blue -> Magenta -> Red -> Yellow -> Green -> Cyan
  int rainbowColors[] = {11, 9, 1, 13, 5, 12, 4, 14, 6, 10, 2, 3};
  int numColors = 12;
  
  int position = 0;
  
  // Draw Top Border (left to right) - starts with Cyan/Blue
  for (int x = 0; x < WIDTH; ++x) {
      int colorIdx = (position * numColors) / totalPerimeter;
      int borderColor = rainbowColors[colorIdx % numColors];
      
      consoleBuffer[x].Char.AsciiChar = 196; // ─ (thin line for cleaner look)
      consoleBuffer[x].Attributes = borderColor;
      position++;
  }
  
  // Draw Right Border (top to bottom) - transitions through Magenta/Purple
  for (int y = 1; y < HEIGHT - 1; ++y) {
      int colorIdx = (position * numColors) / totalPerimeter;
      int borderColor = rainbowColors[colorIdx % numColors];
      
      consoleBuffer[y * WIDTH + (WIDTH - 1)].Char.AsciiChar = 179; // │ (thin vertical)
      consoleBuffer[y * WIDTH + (WIDTH - 1)].Attributes = borderColor;
      position++;
  }
  
  // Draw Bottom Border (right to left) - transitions through Yellow/Green
  for (int x = WIDTH - 1; x >= 0; --x) {
      int colorIdx = (position * numColors) / totalPerimeter;
      int borderColor = rainbowColors[colorIdx % numColors];
      
      consoleBuffer[(HEIGHT - 1) * WIDTH + x].Char.AsciiChar = 196; // ─
      consoleBuffer[(HEIGHT - 1) * WIDTH + x].Attributes = borderColor;
      position++;
  }
  
  // Draw Left Border (bottom to top) - transitions through Red/Orange back to Cyan
  for (int y = HEIGHT - 2; y >= 1; --y) {
      int colorIdx = (position * numColors) / totalPerimeter;
      int borderColor = rainbowColors[colorIdx % numColors];
      
      consoleBuffer[y * WIDTH + 0].Char.AsciiChar = 179; // │
      consoleBuffer[y * WIDTH + 0].Attributes = borderColor;
      position++;
  }
  
  // Corner markers - small squares matching the image
  consoleBuffer[0].Char.AsciiChar = 254; // ■ (small square - top-left)
  consoleBuffer[0].Attributes = 11; // Cyan
  
  consoleBuffer[WIDTH - 1].Char.AsciiChar = 254; // ■ (top-right)
  consoleBuffer[WIDTH - 1].Attributes = 13; // Magenta
  
  consoleBuffer[(HEIGHT - 1) * WIDTH].Char.AsciiChar = 254; // ■ (bottom-left)
  consoleBuffer[(HEIGHT - 1) * WIDTH].Attributes = 14; // Yellow
  
  consoleBuffer[(HEIGHT - 1) * WIDTH + (WIDTH - 1)].Char.AsciiChar = 254; // ■ (bottom-right)
  consoleBuffer[(HEIGHT - 1) * WIDTH + (WIDTH - 1)].Attributes = 10; // Green





  // Draw Player
  for(int r = 0; r < PLAYER_H; r++) {
      for(int c = 0; c < PLAYER_W; c++) {
          int py = HEIGHT - 2 - (PLAYER_H - 1) + r;
          int px = playerX + c;
          if(py >= 0 && py < HEIGHT && px >= 0 && px < WIDTH) {
              if (PLAYER_SPRITE[r][c] != ' ') {
                  consoleBuffer[py * WIDTH + px].Char.AsciiChar = PLAYER_SPRITE[r][c];
                  consoleBuffer[py * WIDTH + px].Attributes = 10; // Green
              }
          }
      }
  }

  // Draw Bullets
  for (auto &b : bullets) {
    if (b.y >= 0 && b.y < HEIGHT && b.x >= 0 && b.x < WIDTH) {
        consoleBuffer[b.y * WIDTH + b.x].Char.AsciiChar = '|';
        consoleBuffer[b.y * WIDTH + b.x].Attributes = 14; // Yellow
    }
  }

  // Draw Enemy Bullets
  for (auto &b : enemyBullets) {
    if (b.y >= 0 && b.y < HEIGHT && b.x >= 0 && b.x < WIDTH) {
        consoleBuffer[b.y * WIDTH + b.x].Char.AsciiChar = '!';
        consoleBuffer[b.y * WIDTH + b.x].Attributes = 12; // Red
    }
  }

  // Draw Enemies
  if (!bossActive) {
    for (auto &e : enemies) {
        for(int r = 0; r < ENEMY_H; r++) {
            for(int c = 0; c < ENEMY_W; c++) {
                int ey = e.y + r;
                int ex = e.x + c;
                if(ey >= 0 && ey < HEIGHT && ex >= 0 && ex < WIDTH) {
                    if (ENEMY_SPRITE[r][c] != ' ') {
                        consoleBuffer[ey * WIDTH + ex].Char.AsciiChar = ENEMY_SPRITE[r][c];
                        consoleBuffer[ey * WIDTH + ex].Attributes = 12; // Red
                    }
                }
            }
        }
    }
  }

  // Draw Boss
  if (bossActive) {
      for(int r = 0; r < BOSS_H; r++) {
          for(int c = 0; c < BOSS_W; c++) {
              int by = boss.y + r;
              int bx = boss.x + c;
               if(by >= 0 && by < HEIGHT && bx >= 0 && bx < WIDTH) {
                   if (BOSS_SPRITE[r][c] != ' ') {
                       consoleBuffer[by * WIDTH + bx].Char.AsciiChar = BOSS_SPRITE[r][c];
                       consoleBuffer[by * WIDTH + bx].Attributes = 13; // Magenta
                   }
               }
          }
      }
  }

  // Draw HUD inside the buffer (Top Row or Bottom Row)
  string hud = " Score: " + to_string(score) + "  Level: " + to_string(level) + "  Lives: ";
  for (int i = 0; i < hud.length(); ++i) {
      if (1 < WIDTH && i + 2 < WIDTH) {
        consoleBuffer[1 * WIDTH + i + 2].Char.AsciiChar = hud[i];
        consoleBuffer[1 * WIDTH + i + 2].Attributes = 11; // Cyan
      }
  }
  // Lives hearts
  int offset = (int)hud.length() + 2;
  for (int i = 0; i < lives; i++) {
        if (1 < WIDTH && offset + i*2 < WIDTH) {
            consoleBuffer[1 * WIDTH + offset + i*2].Char.AsciiChar = 3;
            consoleBuffer[1 * WIDTH + offset + i*2].Attributes = 12; // Red
        }
  }

  if (isPaused) {
    string pType = "PAUSED";
    int pX = (WIDTH - (int)pType.length()) / 2;
    int pY = HEIGHT / 2;
    for (int i = 0; i < pType.length(); ++i) {
        consoleBuffer[pY * WIDTH + pX + i].Char.AsciiChar = pType[i];
        consoleBuffer[pY * WIDTH + pX + i].Attributes = 15;
    }
  }

  WriteConsoleOutputA(hConsole, consoleBuffer, bufferSize, characterPos, &windowRect);
}

void spawnEnemy() {
  if (bossActive) return;
  
  int rate = 25; // Level 1: Slow spawn (Every ~25 frames)
  if (level >= 2) rate = 8; // Level 2: Fast spawn (Every ~8 frames)

  // HP Logic based on level
  int enemyHP = 1;
  if (level == 1) enemyHP = 3;      // Level 1: 3 Hits
  else if (level >= 2) enemyHP = 5; // Level 2+: 5 Hits

  if (rand() % rate == 0)
    enemies.push_back({rand() % (WIDTH - ENEMY_W - 2) + 1, 1, ENEMY_W, ENEMY_H, enemyHP});
}

void updateBullets() {
  for (int i = 0; i < bullets.size(); i++) {
    bullets[i].y--;
    bool hit = false;

    if (bossActive) {
      if (checkCollision(bullets[i].x, bullets[i].y, bullets[i].w, bullets[i].h, 
                         boss.x, boss.y, boss.w, boss.h)) {
        bossHP--;
        hit = true;
        if (bossHP <= 0) {
          bossActive = false;
          bossDefeated = true;
          gameWon = true;
          running = false;
          score += 50;
        }
      }
    } else {
        for (int j = 0; j < enemies.size(); j++) {
            if (checkCollision(bullets[i].x, bullets[i].y, bullets[i].w, bullets[i].h,
                               enemies[j].x, enemies[j].y, enemies[j].w, enemies[j].h)) {
                
                enemies[j].hp--; // Damage enemy
                hit = true;
                
                if (enemies[j].hp <= 0) {
                    score += 10;
                    enemies.erase(enemies.begin() + j);
                }
                break;
            }
        }
    }

    if (hit) {
        bullets.erase(bullets.begin() + i);
        i--;
        continue;
    }
    if (i >= 0 && i < bullets.size() && bullets[i].y < 0) {
      bullets.erase(bullets.begin() + i);
      i--;
    }
  }
}

void updateEnemies() {
  if (bossActive) return;

  for (int i = 0; i < enemies.size(); i++) {
    enemies[i].y++;
    // enemies despawn at bottom
    if (enemies[i].y >= HEIGHT - 1) {
      enemies.erase(enemies.begin() + i);
      i--;
      continue; 
    }
    
    int playerY = HEIGHT - 2 - (PLAYER_H - 1);
    
    int trackChance = 3;
    if (level >= 2) trackChance = 6;

    if (rand() % 10 < trackChance) {
        if (enemies[i].x + ENEMY_W/2 < playerX + PLAYER_W/2) {
             if (enemies[i].x < WIDTH - ENEMY_W - 1) enemies[i].x++;
        } else if (enemies[i].x + ENEMY_W/2 > playerX + PLAYER_W/2) {
             if (enemies[i].x > 1) enemies[i].x--;
        }
    }

    if (checkCollision(enemies[i].x, enemies[i].y, enemies[i].w, enemies[i].h,
                       playerX, playerY, PLAYER_W, PLAYER_H)) {
        lives--;
        enemies.erase(enemies.begin() + i);
        i--;
        if (lives <= 0) running = false;
        continue;
    }
  }
}

void updateEnemyBullets() {
    for(int i=0; i<enemyBullets.size(); i++) {
        enemyBullets[i].y++;
        if (enemyBullets[i].y >= HEIGHT - 1) {
            enemyBullets.erase(enemyBullets.begin() + i);
            i--;
            continue;
        }

        int playerY = HEIGHT - 2 - (PLAYER_H - 1);
        if (checkCollision(enemyBullets[i].x, enemyBullets[i].y, 1, 1,
                           playerX, playerY, PLAYER_W, PLAYER_H)) {
             lives--;
             enemyBullets.erase(enemyBullets.begin() + i);
             i--;
             if (lives <= 0) running = false;
             continue;
        }
    }
}

void updateBoss() {
  if (!bossActive) return;
  static int direction = 1;
  boss.x += direction;

  if (rand() % 10 < 3)
      enemyBullets.push_back({boss.x + BOSS_W/2, boss.y + BOSS_H, 1, 1});
  
  if (boss.x <= 1 || boss.x + boss.w >= WIDTH - 1) {
      direction *= -1;
      boss.x += direction; 
  }
  
  boss.y++;
  int playerY = HEIGHT - 2 - (PLAYER_H - 1);

  if (checkCollision(boss.x, boss.y, boss.w, boss.h, 
                     playerX, playerY, PLAYER_W, PLAYER_H)) {
    lives--;
    if (lives <= 0) running = false;
  }

  if (boss.y > HEIGHT - BOSS_H - 2) boss.y = 1; 
}

void checkPlayerCollision() {
   int playerY = HEIGHT - 2 - (PLAYER_H - 1);
   for (int i = 0; i < enemies.size(); i++) {
        if (checkCollision(enemies[i].x, enemies[i].y, enemies[i].w, enemies[i].h,
                           playerX, playerY, PLAYER_W, PLAYER_H)) {
            lives--;
            enemies.erase(enemies.begin() + i);
            if (lives <= 0) running = false;
            return; 
        }
   }
   if (bossActive) {
       if (checkCollision(boss.x, boss.y, boss.w, boss.h,
                          playerX, playerY, PLAYER_W, PLAYER_H)) {
           lives--;
           if (lives <= 0) running = false;
       }
   }
}

void input() {
  if (_kbhit()) {
    char ch = _getch();
    if (ch == 27) { 
      isPaused = !isPaused;
      return;
    }
    if (isPaused) return;

    if (ch == -32) {
      ch = _getch();
      if (ch == 75 && playerX > 1) playerX--;
      if (ch == 77 && playerX < WIDTH - PLAYER_W - 1) playerX++;
      checkPlayerCollision(); 
    } else if (ch == ' ')
      bullets.push_back({playerX + PLAYER_W / 2, HEIGHT - 2 - PLAYER_H, 1, 1});
  }
}

void levelLogic() {
  if (score >= 40) level = 3;
  else if (score >= 20) level = 2;
  else level = 1;

  if (level == 3 && !bossActive && !bossDefeated) {
    bossActive = true;
    boss = {(WIDTH - BOSS_W) / 2, 2, BOSS_W, BOSS_H};
    bossHP = 30;
    enemies.clear();
  }
}

void instructions() {
  system("cls");
  printInstructionsArt();
  vector<string> lines;
  lines.push_back("1. Use LEFT and RIGHT arrows to move.");
  lines.push_back("2. Press SPACE to shoot.");
  lines.push_back("3. Avoid enemies.");
  lines.push_back("4. Destroy the boss in Level 3.");

  int boxX = -1; int boxY = 14; int boxW = 60;
  printBoxedText(boxX, boxY, boxW, lines);

  int consoleW = getConsoleWidth();
  int startX = max(0, (consoleW - boxW) / 2);
  string prompt = "Press any key to go back...";
  int promptX = startX + max(0, (boxW - (int)prompt.size()) / 2);
  gotoxy(promptX, boxY + 1 + (int)lines.size() + 2);
  cout << prompt;
  _getch();
}

int startMenu() {
  while (true) {
    system("cls");
    printTitleArt();
    vector<string> lines;
    lines.push_back("1. Start Game");
    lines.push_back("2. Instructions");
    lines.push_back("3. Exit");

    int boxW = 40; int boxY = 15; int boxX = -1;
    printBoxedText(boxX, boxY, boxW, lines);

    int consoleW = getConsoleWidth();
    int startX = max(0, (consoleW - boxW) / 2);
    string prompt = "Select: ";
    int promptX = startX + max(0, (boxW - (int)prompt.size()) / 2);
    gotoxy(promptX, boxY + 1 + (int)lines.size() + 2);
    char c = 0;
    while (true) {
      c = _getch();
      if (c) break;
    }
    if (c == '1') return 1;
    if (c == '2') instructions();
    if (c == '3') return 2;
  }
}

int gameOverMenu() {
  system("cls");
  printGameOverArt();
  vector<string> lines;
  lines.push_back("");
  lines.push_back(string("FINAL SCORE: ") + to_string(score));
  lines.push_back("");
  lines.push_back("1. Restart");
  lines.push_back("2. Quit");
  int boxX = -1; int boxY = 16; int boxW = 40;
  printBoxedText(boxX, boxY, boxW, lines);

  int consoleW = getConsoleWidth();
  int startX = max(0, (consoleW - boxW) / 2);
  string prompt = "Select: ";
  int promptX = startX + max(0, (boxW - (int)prompt.size()) / 2);
  gotoxy(promptX, boxY + 1 + (int)lines.size() + 2);
  cout << prompt;
  while (true) {
    char c = _getch();
    if (c == '1') return 1;
    if (c == '2') return 2;
  }
}

int main() {
  SetConsoleTitleA("Space Shooter");
  srand(time(0));
  hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
  
  // Set console buffer size manually slightly larger or exactly match
  bufferSize = { (short)WIDTH, (short)HEIGHT };
  characterPos = { 0, 0 };
  windowRect = { 0, 0, (short)(WIDTH - 1), (short)(HEIGHT - 1) };
  
  consoleBuffer = new CHAR_INFO[WIDTH * HEIGHT];
  
  hideCursor();

  while (true) {
    // 1. Show Start Menu
    int menuChoice = startMenu();
    if (menuChoice == 2) break; // Exit

    // 2. Game Session Loop (Play -> Restart -> Play ...)
    bool stayInGame = true;
    while (stayInGame) {
        resetGame();
        running = true;
        system("cls");

        int enemyTimer = 0;
        int bossTimer = 0;

        // 3. Gameplay Loop
        while (running) {
            input();
            if (isPaused) {
                drawFrame();
                Sleep(50);
                continue;
            }
            spawnEnemy();
            updateBullets();
            updateEnemyBullets();

            // Enemy Speed Control
            int enemySpeedLimit = 10; // Level 1 (Super Slow)
            if (level >= 2) enemySpeedLimit = 6; // Level 2+ (Slow)

            enemyTimer++;
            if (enemyTimer >= enemySpeedLimit) { 
                updateEnemies();
                enemyTimer = 0;
            }

            bossTimer++;
            if (bossTimer >= 3) {
                updateBoss();
                bossTimer = 0;
            }

            levelLogic();
            drawFrame();
            Sleep(16); // 60 FPS for smooth gameplay 
        }

        // 4. Game Over / Victory Menu
        int postGameChoice = 0;
        if (gameWon) {
            postGameChoice = victoryMenu();
        } else {
            postGameChoice = gameOverMenu();
        }

        if (postGameChoice == 1) {
            // Restart: stayInGame remains true, loop back to resetGame()
            stayInGame = true; 
        } else {
            // Quit to Title: break inner loop, go back to startMenu()
            stayInGame = false;
        }
    }
  }

  delete[] consoleBuffer;
  return 0;
}
