// ============================================================================
//  VICE: PROJECT DOOM  -  PHASE 1 + PHASE 2
//  CS-1002 Programming Fundamentals - Fall 2026
//
//  The whole game is in this ONE file.  Read it section by section:
//     1  constants and level maps          7  weapons and bullets
//     2  global variables                  8  enemies, Level X spawner, boss
//     3  text and drawing helpers          9  pick-ups, tutorial, scoring
//     4  dynamic lists (new / delete)     10  rewind, save/load, leaderboard, cheats
//     5  levels and tiles                 11  drawing
//     6  the player (Quinn Hart)          12  main: menus and the game loop
//
//  Only first-semester C++ is used: variables, operators, if / else, loops,
//  arrays, pointers (new / delete) and functions.  No structs, classes,
//  strings or STL.  Save files are written with ofstream and read with ifstream.
//
//  HOW THE GAME STORES THINGS
//    * Quinn, grenades, pick-ups: ordinary arrays and variables.
//    * Enemies and every enemy attack (bullets, slime balls, orbs, rockets)
//      are made at run time with "new" and freed with "delete".  The list of
//      enemies is an array of pointers that is always EXACTLY as long as the
//      number of enemies (see section 4).
//
//  Compile (Ubuntu, SFML 2.6):
//      g++ -c vice_project_doom.cpp
//      g++ vice_project_doom.o -o vice-project-doom -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system
//  Run it from the folder that contains Data/ and Assets/ :   ./vice-project-doom
//
//  SFML functions that are NOT in "allowed SFML.pdf" but cannot be avoided
//  are marked with the words  NOT IN ALLOWED LIST :
//      window.pollEvent(), Time::asSeconds(), Music::openFromFile(),
//      Music::play(), Sound::play()
// ============================================================================

#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

// ============================================================================
//  SECTION 1: CONSTANTS
// ============================================================================

// ---------------------------------------------------------------- screen ----
const int CELL = 64;                       // one map cell is 64 x 64 pixels
const int ROWS = 14;                       // rows in every level (row 0 is the HUD)
const int SCREEN_COLS = 18;                // cells in one flip-screen
const int SCREEN_W = CELL * SCREEN_COLS;   // 1152 pixels
const int SCREEN_H = CELL * ROWS;          // 896 pixels
const int MAX_SCREENS = 6;
const int MAX_COLS = SCREEN_COLS * MAX_SCREENS;
const int PIXEL_SCALE = 3;                 // NES sprites are drawn 3 times bigger
const int TILE_SCALE = 4;                  // 16 x 16 tiles become 64 x 64 cells
const int TEXT_SIZE = 128;                 // size of every text buffer (char array)

// ---------------------------------------------------------------- player ----
const float GRAVITY = 0.8f;
const float TERMINAL_VELOCITY = 18.0f;
const float JUMP_SPEED = -17.0f;
const float DOUBLE_JUMP_SPEED = -15.0f;
const float WALK_SPEED = 4.5f;
const float RUN_SPEED = 7.0f;
const float CROUCH_SPEED = 2.5f;
const float CROUCH_RUN_SPEED = 4.5f;
const float CLIMB_SPEED = 3.5f;
const int PLAYER_W = 36;
const int PLAYER_H = 88;
const int PLAYER_CROUCH_H = 46;
const int MAX_HEALTH = 100;
const int START_LIVES = 5;
const float INVULNERABLE_TIME = 1.0f;

// ---------------------------------------------------------------- weapons ---
const int WEAPON_WHIP = 0;
const int WEAPON_MAGNUM = 1;
const int WEAPON_GRENADE = 2;
const int MAGNUM_START_AMMO = 10;          // 10 bullets per level
const int GRENADE_START_AMMO = 3;          // 3 grenades per level
const int MAGNUM_DAMAGE = 10;
const int GRENADE_DAMAGE = 40;
const int WHIP_DAMAGE = 20;
const float WHIP_RANGE = 150.0f;
const float WHIP_TIME = 0.25f;
const float WHIP_COOLDOWN = 0.40f;
const float MAGNUM_COOLDOWN = 0.30f;
const float GRENADE_COOLDOWN = 0.70f;
const float BULLET_SPEED = 14.0f;
const float EXPLOSION_RADIUS = 150.0f;
const float EXPLOSION_TIME = 0.5f;
const char* WEAPON_NAME[3] = { "LASER WHIP", ".44 MAGNUM", "GRENADES" };

// ---------------------------------------------------------------- enemies ---
// Phase 1 enemies
const int ENEMY_CRAWLER = 0, ENEMY_JUMPER = 1, ENEMY_INSECT = 2, ENEMY_LEOPARD = 3;
const int ENEMY_SHOOTER = 4, ENEMY_TRIBAL = 5, ENEMY_FISH = 6;
// Phase 2 enemies
const int ENEMY_BRUTE = 7, ENEMY_JACK = 8, ENEMY_RAT = 9, ENEMY_ORB = 10, ENEMY_LEAPER = 11;
// the three forms of the final boss and the skeleton's minions
const int ENEMY_TANK = 12, ENEMY_BOSS = 13, ENEMY_SKELETON = 14, ENEMY_MINION = 15;
const int ENEMY_TYPES = 16;

//                                       crawl jump insct leop shoot trib fish  brute jack rat  orb  leap  tank boss skel  mini
const int ENEMY_SCORE[ENEMY_TYPES]  =  { 50,   75,  75,   100, 100,  125, 100,  100,  125, 80,  175, 150,  0,   0,   0,    50 };
const int ENEMY_START_HP[ENEMY_TYPES] = { 20,  20,  10,   20,  20,   40,  20,   30,   30,  20,  60,  30,   200, 200, 300,  20 };
const int ENEMY_TOUCH_DAMAGE[ENEMY_TYPES] = { 10, 12, 10,  15,  10,   20,  15,   15,   15,  10,  20,  20,   25,  20,  30,   10 };
const int ENEMY_W[ENEMY_TYPES] =       { 60,   46,  60,   66,  40,   40,  60,   44,   44,  80,  56,  44,   260, 64,  110,  32 };
const int ENEMY_H[ENEMY_TYPES] =       { 50,   90,  50,   44,  90,   90,  56,   88,   88,  44,  110, 88,   150, 135, 230,  64 };

const int MAX_QUEUE = 64;                  // Phase 1 levels: enemies per level
const int MAX_ALIVE = 3;                   // Phase 1: at most 3 enemies at once
const float SPAWN_GAP = 2.5f;              // Phase 1: seconds between two enemies
const int MAX_GRENADES = 6;
const int MAX_EXPLOSIONS = 12;
const int MAX_PICKUPS = 20;
const int MAX_VINES = 12;
const int MAX_MARKERS = 120;

// Level X spawner ("Periodic Surge Scaling")
const float SURGE_GAP = 5.0f;              // a new spawn cycle every 5 seconds
const int SURGE_MAX_COUNT = 8;             // biggest group of one type
const int P2_MAX_ALIVE = 10;               // never more than 10 enemies at once
const int SURGE_TYPES[4] = { ENEMY_JACK, ENEMY_RAT, ENEMY_ORB, ENEMY_LEAPER };
// boss stage opens after these kills in the last 2 minutes
//                          brute jack rat orb leaper
const int QUOTA[5] =      { 2,    3,   3,  4,  2 };
const char* QUOTA_NAME[5] = { "BRUTE", "JACK", "RAT", "ORB", "LEAP" };
const float QUOTA_TIME = 120.0f;
const int KILL_LOG = 8;                    // we remember the last 8 kills of each type
const float TRAP_COOLDOWN = 6.0f;          // a booby trap can fire again after 6 s

// Level X machines
const float CURRENT_SPEED = 2.2f;          // water currents push Quinn
const float BELT_SPEED = 2.5f;             // conveyor belts move Quinn
const float ELECTRIC_CYCLE = 1.6f;         // electric bars: 1.6 s on, 1.6 s off
const int ELECTRIC_DAMAGE = 15;
const float WATERFALL_CROUCH_TIME = 2.0f;  // standing still in a waterfall forces a crouch

// ---------------------------------------------------------------- power-ups -
const int PICKUP_AMMO = 0, PICKUP_BOOST = 1, PICKUP_HEALTH = 2, PICKUP_TIME = 3;
const int PICKUP_DJUMP = 4, PICKUP_REWIND = 5;
const float HEALTH_SPAWN_INTERVAL = 25.0f;  // appears every 25 seconds
const float HEALTH_LIFETIME = 6.0f;         // and disappears after 6 seconds
const int HEALTH_RESTORE = 100;
const float SHIELD_TIME = 4.0f;
const float TIME_DILATION_TIME = 7.0f;
const float DOUBLE_JUMP_TIME = 15.0f;
const float BOOST_TIME = 10.0f;
const int AMMO_PICKUP_BULLETS = 5;
const int AMMO_PICKUP_GRENADES = 1;
const int REWIND_DROP_CHANCE = 10;          // 10 % of kills drop a rewind token

// ---------------------------------------------------------------- game states
const int STATE_MENU = 0, STATE_STORY = 1, STATE_CONTROLS = 2, STATE_PLAYING = 3;
const int STATE_PAUSED = 4, STATE_LEVEL_COMPLETE = 5, STATE_GAME_OVER = 6, STATE_VICTORY = 7;
const int STATE_LEVEL_SELECT = 8, STATE_LOAD = 9, STATE_LEADERBOARD = 10, STATE_NAME = 11;
const int STATE_CHEAT = 12, STATE_REWIND = 13;

// spawn marker kinds read from the level map
const int MARK_GROUND = 0;    // 'g'
const int MARK_AIR = 1;       // 'a'
const int MARK_WATER = 2;     // 'w'
const int MARK_SHOOTER = 3;   // 's'
const int MARK_RAT = 4;       // 'r'  dark corners for sewer rats
const int MARK_HIGH = 5;      // 'j'  upper platforms for Jacks

// ---------------------------------------------------------------- keys ------
const int KEY_LEFT = 0, KEY_RIGHT = 1, KEY_UP = 2, KEY_DOWN = 3, KEY_JUMP = 4, KEY_RUN = 5;
const int KEY_ATTACK = 6, KEY_WEAPON1 = 7, KEY_WEAPON2 = 8, KEY_WEAPON3 = 9, KEY_NEXT_WEAPON = 10;
const int KEY_PAUSE = 11, KEY_ENTER = 12, KEY_ESCAPE = 13, KEY_REWIND = 14, KEY_CHEAT = 15, KEY_BACK = 16;
const int KEY_COUNT = 17;
const int TYPE_KEYS = 36;                  // A..Z and 0..9 for typing names and cheats

// ---------------------------------------------------------------- sounds ----
const int SND_WHIP = 0, SND_SHOT = 1, SND_EXPLODE = 2, SND_HURT = 3, SND_PICKUP = 4, SND_JUMP = 5, SND_KILL = 6;
const int SOUND_COUNT = 7;
const char* SOUND_FILES[SOUND_COUNT] = { "Data/whip.wav", "Data/shot.wav", "Data/explode.wav", "Data/hurt.wav",
                                         "Data/pickup.wav", "Data/jump.wav", "Data/kill.wav" };

// ---------------------------------------------------------------- files -----
const char* SAVE_FILES[3] = { "save_slot1.txt", "save_slot2.txt", "save_slot3.txt" };
const char* AUTOSAVE_FILE = "save_autosave.txt";      // used by "CONTINUE LAST GAME"
const char* LEADERBOARD_FILE = "leaderboard.txt";
const int BOARD_SIZE = 7;                              // top 7 scores
const int NAME_SIZE = 12;

// ---------------------------------------------------------------- pictures --
// Assets/Sprites are NES pattern tables: "1_" = font and level tiles,
// "2_" and "3_" = characters.  The five colours are five palettes.
const int PAL_GREEN = 0, PAL_LIGHTBLUE = 1, PAL_ORANGE = 2, PAL_PURPLE = 3, PAL_RED = 4;
const char* SHEET1_FILES[5] = { "Assets/Sprites/1_green.png", "Assets/Sprites/1_lightblue.png", "Assets/Sprites/1_orange.png",
                                "Assets/Sprites/1_purple.png", "Assets/Sprites/1_red.png" };
const char* SHEET2_FILES[5] = { "Assets/Sprites/2_green.png", "Assets/Sprites/2_lightblue.png", "Assets/Sprites/2_orange.png",
                                "Assets/Sprites/2_purple.png", "Assets/Sprites/2_red.png" };
const char* SHEET3_FILES[5] = { "Assets/Sprites/3_Green.png", "Assets/Sprites/3_lightblue.png", "Assets/Sprites/3_orange.png",
                                "Assets/Sprites/3_purple.png", "Assets/Sprites/3_red.png" };
const char* BACKGROUND_FILES[3] = { "Data/bg.png", "Data/bg2.png", "Data/bg3.png" };

// Phase 2 sprite sheets (given with the Phase 2 PDF)
const int TX_BRUTE = 0, TX_JACK = 1, TX_LEAPER = 2, TX_MUTANT = 3, TX_ORB = 4, TX_SKELETON = 5;
const int TX_RAT = 6, TX_TANK = 7, TX_ITEMS = 8;
const int P2_SHEETS = 9;
const char* P2_FILES[P2_SHEETS] = { "Assets/Phase2/brute.png", "Assets/Phase2/jack.png", "Assets/Phase2/leaper.png",
                                    "Assets/Phase2/mutant.png", "Assets/Phase2/orbboss.png", "Assets/Phase2/skeleton.png",
                                    "Assets/Phase2/rat.png", "Assets/Phase2/tank.png", "Assets/Phase2/items.png" };
// The mutant sheets (brute, jack, leaper, mutant, orbboss, skeleton) all have
// 7 frames of 52 x 48 pixels side by side, looking to the RIGHT:
const int MF_STAND = 0, MF_WALK = 1, MF_CROUCH = 2, MF_LEAP = 3, MF_LOW = 4, MF_THROW = 5, MF_LUNGE = 6;
const IntRect RAT_FRAME(0, 0, 32, 17);         // looks to the right
const IntRect TANK_FRAME(0, 0, 96, 56);        // cannon on the left
const IntRect IT_BLUE_ORB(1, 2, 16, 16);       // items.png
const IntRect IT_GREEN_ORB(19, 2, 16, 16);
const IntRect IT_ORANGE_ORB(37, 2, 16, 16);
const IntRect IT_REWIND(55, 1, 16, 16);
const IntRect IT_ROCKET(72, 6, 17, 6);         // points to the right

// Quinn Hart frames (sheet 2, orange).  IntRect(x, y, width, height).
const IntRect Q_STAND(8, 64, 16, 32);
const IntRect Q_WALK[2] = { IntRect(8, 0, 16, 32), IntRect(24, 0, 16, 32) };
const IntRect Q_JUMP(40, 0, 24, 24);
const IntRect Q_CROUCH[2] = { IntRect(80, 64, 16, 16), IntRect(96, 64, 16, 16) };
const IntRect Q_ATTACK(40, 64, 16, 32);
const IntRect Q_SHOOT(24, 64, 16, 32);
const IntRect Q_THROW(112, 64, 16, 24);

// Phase 1 enemy frames (they look to the LEFT)
const IntRect E_CRAWLER[2] = { IntRect(0, 480, 24, 24), IntRect(24, 480, 24, 24) };                   // sheet 2 lightblue
const IntRect E_JUMPER[3] = { IntRect(0, 0, 24, 32), IntRect(24, 0, 16, 32), IntRect(40, 0, 16, 32) }; // sheet 3 purple
const IntRect E_INSECT[2] = { IntRect(80, 128, 24, 24), IntRect(104, 128, 24, 24) };                  // sheet 3 purple
const IntRect E_LEOPARD_RUN[2] = { IntRect(0, 464, 24, 16), IntRect(24, 464, 24, 16) };                // sheet 2 orange
const IntRect E_LEOPARD_LEAP(16, 448, 40, 14);
const IntRect E_TRIBAL[2] = { IntRect(96, 448, 16, 32), IntRect(112, 448, 16, 32) };                  // sheet 2 red
const IntRect E_SHOOTER(0, 416, 16, 32);                                                             // sheet 2 green
const IntRect E_FISH(104, 160, 24, 24);                                                              // sheet 3 lightblue

// weapons, effects and items (exactly the pictures of the original sheets)
const IntRect FX_FIREBALL(64, 0, 24, 8);       // sheet 3 red
const IntRect FX_BULLET(64, 56, 16, 8);        // sheet 2
const IntRect FX_GRENADE(0, 56, 8, 8);         // sheet 2 orange
const IntRect FX_EXPLOSION(112, 40, 16, 16);   // sheet 2 orange
const IntRect FX_PUFF[2] = { IntRect(40, 416, 16, 16), IntRect(40, 432, 16, 16) };
const IntRect FX_WHIP(72, 104, 16, 8);         // sheet 2 lightblue (laser whip piece)
const IntRect IT_AMMO(8, 36, 24, 20);          // sheet 2 green ("B G" ammo box)
const IntRect IT_HEALTH(112, 24, 16, 16);      // sheet 2 orange (meat)

// level tiles in sheet 1 (16 x 16)
const IntRect TL_GIRDER(64, 208, 16, 16);
const IntRect TL_THIN_GIRDER(64, 208, 16, 8);
const IntRect TL_CRUMBLE(0, 128, 16, 8);
const IntRect TL_COLUMN(112, 144, 16, 16);
const IntRect TL_BRACE_A(16, 160, 16, 16);
const IntRect TL_BRACE_B(32, 160, 16, 16);
const IntRect TL_HAZARD(80, 160, 16, 16);
const IntRect TL_MESH(16, 256, 16, 16);
const IntRect TL_ROCK(80, 384, 16, 16);
const IntRect TL_GOLD(64, 384, 16, 16);
const IntRect TL_GRASS(96, 384, 16, 16);

// tile numbers inside Data/extra.png (16 x 16 tiles, 8 per row)
const int X_LADDER = 0, X_WATER_A = 1, X_WATER_B = 2, X_WATER_DEEP = 3;
const int X_FALL_A = 4, X_FALL_B = 5, X_CONTAINER = 6, X_CONTAINER2 = 7;
const int X_CLOCK = 8, X_ARROW = 9, X_VINE = 10, X_LEAVES = 11, X_EXIT = 12;
const int X_RED = 13, X_GREEN = 14, X_GREY = 15, X_YELLOW = 16, X_BLACK = 17;
const int X_WHITE = 18, X_BLUE = 19, X_ORANGE = 20, X_BOOST = 21, X_DARKLEAVES = 22;

// ---------------------------------------------------------------- vines -----
const float VINE_LENGTH = 430.0f;
const float VINE_SWING = 0.6f;       // biggest swing angle (radians)
const float VINE_SPEED = 2.2f;       // swing speed (radians per second)
const float VINE_REGROW = 4.0f;      // seconds before a cut vine grows again

// ---------------------------------------------------------------- level maps
//  MAP LEGEND (one character = one 64 x 64 cell)
//    .  empty                     #  solid ground / girder
//    =  thin girder (one-way)     C  crumbling girder (one-way, falls down)
//    H  ladder                    Z  hazard-striped solid block
//    K  shipping container        R  solid rock
//    W  water (deadly)            F  waterfall (background)
//    |  vertical girder (bg)      /  \  girder braces (background)
//    X  mesh (background)         L  leaves (background)
//    G  grass (background)        E  level exit
//  PHASE 2 CELLS
//    1..6  training gates (open one by one in Level 0)
//    < >   water current pushing left / right     V  waterfall (forces a crouch)
//    { }   conveyor belt moving left / right       e  electric bar (on / off)
//    t     booby-trapped floor (calls a Brute)     D  dark area (background)
//  MARKERS (they become '.' or 'W' when the level is loaded)
//    P  player start              g  ground enemy spawn point
//    a  flying enemy spawn point  w  fish spawn point (in water)
//    s  green shooter spot        v  hanging vine anchor
//    r  sewer rat spawn point     j  Jack spawn point (upper platform)
//    T  time dilation pick-up     J  double jump pick-up     A  ammo pick-up

// LEVEL 0 - TRAINING GROUND (4 screens): every gate opens after one action
const char* L0_MAP[4][ROWS] = {
    {   "..................",
        "...............1..",
        "...............1..",
        "...............1..",
        "...............1..",
        "...............1..",
        "...............1..",
        "...............1..",
        "...............1..",
        "...............1..",
        "...............1..",
        "...............1..",
        ".P.............1..",
        "##################" },
    {   "..................",
        "..2..............3",
        "..2..............3",
        "..2..............3",
        "..2..............3",
        "..2..............3",
        "..2.........H====3",
        "..2.........H....3",
        "..2.######..H....3",
        "..2.######..H....3",
        "..2.######..H....3",
        "..2.######..H....3",
        "..2.........H....3",
        "##################" },
    {   "..................",
        "......4....5.....6",
        "......4....5.....6",
        "......4....5.....6",
        "......4....5.....6",
        "......4....5.....6",
        "......4....5.....6",
        "......4....5.....6",
        "......4....5.....6",
        "......4....5.....6",
        "......4....5.....6",
        "......4....5.....6",
        ".Z....4....5.....6",
        "##################" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "...............E..",
        "##################" }
};

// LEVEL 1 - THE CONSTRUCTION SITE (5 screens)
const char* L1_MAP[5][ROWS] = {
    {   "..................",
        "..................",
        "..................",
        "..................",
        "...........a......",
        "............g.....",
        ".........=====H===",
        "...|.....|....H..|",
        ".g............H...",
        "====H.........H...",
        "...|H....|....H..|",
        "../.H.\\.......H...",
        ".P..H....g....H.g.",
        "##################" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "......a...........",
        "...g..........g...",
        "=====.......======",
        "..|..........|....",
        "..|..........|....",
        "..|...CCCC...|....",
        "..|..........|....",
        "..|..........|....",
        ".g|.....J.....g...",
        "####...####...####" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        ".........a........",
        "......g.......g...",
        "....=======H======",
        "....|......H...|..",
        "...........H......",
        "...........H......",
        "...........H.ZZZZZ",
        "....|......H.ZZZZZ",
        "..g........H.ZZZZZ",
        "##################" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "..a..........a....",
        "...............g..",
        "======...CCC..====",
        "|.....|.......|...",
        ".......g..........",
        "......====........",
        "ZZZZZ.............",
        "ZZZZZ......../....",
        "ZZZZZ..g.......\\..",
        "ZZZZZ#######...###" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        ".....a............",
        "..................",
        "====..............",
        "|...........g...E.",
        "..........=====H==",
        "...............H..",
        "......|........H..",
        "......|........H..",
        ".g....|...g....H..",
        "#####...##########" }
};

// LEVEL 2 - THE RICARDO PORT (5 screens)
const char* L2_MAP[5][ROWS] = {
    {   "..................",
        "..................",
        "..................",
        "XXXXX.............",
        "X...X.............",
        "X...X.............",
        "XXXXX.............",
        "X...X.............",
        "X...X.......s.....",
        "XXXXX......KKKK...",
        ".......g...KKKK...",
        "......KKKK.KKKK...",
        ".P.g..KKKK.KKKK.g.",
        "##################" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "......s...........",
        ".....====H........",
        ".....X...H........",
        ".....X...H...g....",
        ".....X...H..======",
        ".....X...H..X....X",
        "..g..X...H..X..T.X",
        ".KKK.X...H..X....X",
        "#######...########" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "........s.........",
        ".......HKKK.......",
        ".......HKKK.......",
        ".......HKKK...g...",
        ".......HKKK..=====",
        "......HKKKKK......",
        "......HKKKKK......",
        "...J..HKKKKK......",
        "..g...HKKKKK....g.",
        "##################" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..........s.......",
        ".........KKKK.....",
        "====.....KKKK...g.",
        ".......KKKKKK..===",
        ".......KKKKKK.....",
        ".....KKKKKKKK.....",
        ".g...KKKKKKKK.Ag..",
        "##################" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "....s.............",
        "...====H..........",
        "...X...H..........",
        "...X...H...g......",
        "...X...H..=====...",
        "...X...H..........",
        ".g.X...H.......gE.",
        "######...#########" }
};

// LEVEL 3 - THE CLIFFS, WATERFALLS AND JUNGLE (6 screens)
const char* L3_MAP[6][ROWS] = {
    {   "..................",
        "LL.LLL..LLLL.LL.LL",
        ".L...L....L....L..",
        "..................",
        ".......a..........",
        "..................",
        "..........g.......",
        ".........####.....",
        "......g...........",
        "......###.........",
        ".P...g....J.....g.",
        "##################",
        "RRRRRRRRRRRRRRRRRR",
        "RRRRRRRRRRRRRRRRRR" },
    {   "..................",
        ".....FFFFFFFF.....",
        ".....FFFFFFFF.....",
        ".....FFFFFFFF.....",
        "..a..FFFFFFFF.....",
        ".....FFFFFFFF.....",
        ".....FFFFFFFF.....",
        ".....FFFFFFFF.....",
        ".....FFFFFFFF.....",
        ".....FFFF##FF.....",
        ".g...##FFFFFF##.g.",
        "###wWWWWwWWWwWWw##",
        "RRRWWWWWWWWWWWWWRR",
        "RRRWWWWWWWWWWWWWRR" },
    {   "..................",
        "LLLLLvLLLLLvLLLLLL",
        ".L.L....L......L..",
        "..............a...",
        "........a.........",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        ".gA.............g.",
        "###WWWwWWwWWwWW###",
        "RRRWWWWWWWWWWWWRRR",
        "RRRWWWWWWWWWWWWRRR" },
    {   "..................",
        "LL.LLL..LLLL.LL.LL",
        ".L...L....L....L..",
        "..................",
        "....a.............",
        "..................",
        "............g.....",
        "...........####...",
        ".........g........",
        "...g....####......",
        "..###.GG..T.GG..g.",
        "##################",
        "RRRRRRRRRRRRRRRRRR",
        "RRRRRRRRRRRRRRRRRR" },
    {   "..................",
        "LLLvLLLLLLLLvLLLLL",
        ".L....L....L....L.",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "........g.........",
        "g.......##......g.",
        "##WWWwWWWWwWWWwW##",
        "RRWWWWWWWWWWWWWWRR",
        "RRWWWWWWWWWWWWWWRR" },
    {   "..................",
        "LL.LLL..LLLL.LL.LL",
        ".L...L....L....L..",
        "..................",
        "......a.....a.....",
        "..................",
        "..................",
        "..................",
        ".....g.......g....",
        "...#####....###...",
        "..g...GG..g....E..",
        "##################",
        "RRRRRRRRRRRRRRRRRR",
        "RRRRRRRRRRRRRRRRRR" }
};

// LEVEL X - BIO-TECH LAB / WATERFALL FACILITY (5 screens)
const char* LX_MAP[5][ROWS] = {
    {   "..................",
        "..................",
        "..................",
        "..................",
        "...j........j.....",
        "..===H===..===H==.",
        ".....H..VV....H...",
        ".....H..VV....H...",
        ".....H..VV....H...",
        ".....H..VV....H...",
        ".....H..VV....H...",
        ".....H..VV....H...",
        ".Pg..H..VV....H.g.",
        "###}}}}####tt#{{##" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "................j.",
        ".........==H=tt===",
        "...........H......",
        "..j........H......",
        "=H====.....H......",
        ".H.........H......",
        ".H......e..H....e.",
        ".H.g....e..H.g..e.",
        ".H>>>>>.e<<H<<<<e.",
        "##################" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "...............g..",
        "............======",
        "DDDDDDDDDDDDDHDDDD",
        "DDDDDDDDDDDDDHDDDD",
        "DDDDDDDjDDDDDHDDDD",
        "DDDD========DHDDDD",
        "DDDDDDDDDDDDDHDDeD",
        "DDDDDgDDDDDDDHDDeD",
        "DDrDDDDDDrDDDHrDeD",
        "#####{{{{{{#######" },
    {   "..................",
        "..................",
        "..................",
        "................j.",
        ".............==H==",
        ".........e.....H..",
        "........je.....H..",
        ".......=====H..H..",
        "............H..H..",
        "............H..H..",
        "...j........H..H..",
        ".=====......H..H..",
        ".......g..g.H..H..",
        "#}}}}#tt##########" },
    {   "..................",
        "..................",
        "..................",
        "......VVVVV.......",
        "......VVVVV.......",
        "......VVVVV.......",
        "......VVVVV.......",
        ".j....VVVVV.....j.",
        "==H==.VVVVV..==H==",
        "..H...VVVVV....H..",
        "..H...VVVVV..e.H..",
        "..H.g.VVVVV.ge.H..",
        "..H...VVrVV>>e>H>.",
        "###tt#############" }
};

// FINAL BOSS ARENA (1 screen)
const char* LB_MAP[1][ROWS] = {
    {   "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..====......====..",
        "..................",
        "..................",
        "..................",
        "..P...............",
        "##################" }
};

// level 0 = training, 1..3 = Phase 1, 4 = Level X, 5 = final boss
const int LEVEL_COUNT = 6;
const int LEVEL_X = 4;
const int LEVEL_BOSS = 5;
const int LEVEL_SCREENS[LEVEL_COUNT] = { 4, 5, 5, 6, 5, 1 };
const int LEVEL_BACKGROUND[LEVEL_COUNT] = { 0, 0, 1, 2, 1, 2 };
const int LEVEL_PALETTE[LEVEL_COUNT] = { PAL_GREEN, PAL_RED, PAL_LIGHTBLUE, PAL_ORANGE, PAL_PURPLE, PAL_RED };
const char* LEVEL_NAME[LEVEL_COUNT] = { "TRAINING GROUND", "THE CONSTRUCTION SITE", "THE RICARDO PORT",
                                        "CLIFFS, WATERFALLS AND JUNGLE", "BIO-TECH LAB", "THE FINAL BOSS" };
const char* LEVEL_SHORT[LEVEL_COUNT] = { "0", "1", "2", "3", "X", "BOSS" };

// number of each Phase 1 enemy type in levels 1..3 (from the Phase 1 PDF)
//                                          crawler jumper insect leopard shooter tribal fish
const int LEVEL_ENEMIES[3][7] = { { 4,      5,     6,     0,      0,      0,     0 },
                                  { 0,      0,     0,     10,     4,      8,     0 },
                                  { 0,      5,     7,     10,     0,      8,     10 } };

// Level 0 training: the text written on the walls (world position + text)
const int TUTOR_LINES = 16;
const float TUTOR_X[TUTOR_LINES] = { 90, 90, 90, 600,   1380, 1380, 1840, 1840,   2350, 2350, 2350, 2770, 3090,   3530, 3530, 3530 };
const float TUTOR_Y[TUTOR_LINES] = { 170, 260, 300, 470,   230, 270, 230, 270,     170, 230, 270, 270, 270,     230, 290, 350 };
const char* TUTOR_TEXT[TUTOR_LINES] = {
    "VICE TRAINING - LEVEL 0", "A D OR ARROWS  WALK", "HOLD SHIFT  RUN", "SPACE  JUMP",
    "HOLD S  DUCK", "WALK WHILE DUCKING", "W  CLIMB THE LADDER", "TO OPEN THE GATE",
    "ONE KILL WITH EACH:", "1 LASER WHIP", "F  ATTACK", "2  MAGNUM", "3  GRENADE",
    "P PAUSE AND SAVE   R REWIND", "C TYPE A CHEAT CODE", "WALK INTO THE EXIT" };
const float TUTOR_SPAWN_X[3] = { 40 * CELL + 32, 45 * CELL + 32, 50 * CELL + 32 };   // one mutant per gate

// ============================================================================
//  SECTION 2: GLOBAL VARIABLES
// ============================================================================

// ---------------------------------------------------------------- pictures --
Texture sheet1Texture[5];          // font + level tiles (one per palette)
Texture sheet2Texture[5];          // Quinn, leopards, tribal warriors, crawlers ...
Texture sheet3Texture[5];          // blue jumpers, insects, fish, fireballs ...
Texture p2Texture[P2_SHEETS];      // Phase 2 enemies, boss and items
Texture extraTexture;              // Data/extra.png
Texture backgroundTexture[3];      // level backgrounds
Texture blockTexture;              // Data/block1.png from the starter (menu floor)
Sprite drawSprite;                 // one sprite re-used for every draw call
bool allTexturesLoaded = true;

// ---------------------------------------------------------------- input -----
bool keyDown[KEY_COUNT];           // is the key held down in this frame?
bool keyWasDown[KEY_COUNT];        // was it held down in the previous frame?
bool typeDown[TYPE_KEYS];          // letters A..Z and digits 0..9 (for typing)
bool typeWasDown[TYPE_KEYS];
char typed[TEXT_SIZE];             // what the player is typing (name or cheat)
int typedLength = 0;

// ---------------------------------------------------------------- sounds ----
SoundBuffer soundBuffers[SOUND_COUNT];
Sound sounds[SOUND_COUNT];
bool soundLoaded[SOUND_COUNT];

// ---------------------------------------------------------------- level -----
int currentLevel = 1;              // 0 .. 5
int screenCount = 5;               // number of flip-screens in this level
int levelCols = 90;                // total columns = screenCount * SCREEN_COLS
char levelMap[ROWS][MAX_COLS];     // the cells of the current level
float crumbleTouchTime[ROWS][MAX_COLS];   // when a crumbling girder was stepped on (-1 = never)
float crumbleFallTime[ROWS][MAX_COLS];    // when it fell (-1 = still there)
int currentScreen = 0;             // flip-screen that is shown
float exitX = 0, exitY = 0;        // position of the exit sign
float levelStartX = 0, levelStartY = 0;   // where Quinn starts this level

// spawn markers (parallel arrays: marker i = markerKind[i], markerX[i] ...)
int markerCount = 0;
int markerKind[MAX_MARKERS];
float markerX[MAX_MARKERS];        // bottom-centre of the marker cell
float markerY[MAX_MARKERS];
int markerScreen[MAX_MARKERS];

// hanging vines (parallel arrays)
int vineCount = 0;
float vineAnchorX[MAX_VINES];
float vineAnchorY[MAX_VINES];
float vinePhase[MAX_VINES];
bool vineDestroyed[MAX_VINES];
float vineDestroyedTime[MAX_VINES];

// ---------------------------------------------------------------- player ----
float playerX, playerY;            // top-left corner of Quinn's hit box (world pixels)
float playerVX, playerVY;          // speed in pixels per frame
int playerW = PLAYER_W;
int playerH = PLAYER_H;
bool playerOnGround = false;
bool playerCrouching = false;
bool playerClimbing = false;
bool playerFacingRight = true;
bool playerRunning = false;
int playerVine = -1;               // vine being held (-1 = none)
float playerVineDist = 0;          // how far down the vine Quinn holds it
float playerVineReleaseTime = -10;
bool playerUsedDoubleJump = false;
int playerHealth = MAX_HEALTH;
int playerCarryHP = 0;             // extra HP saved for the next life
int playerLives = START_LIVES;
int playerWeapon = WEAPON_WHIP;
int playerBullets = MAGNUM_START_AMMO;
int playerGrenades = GRENADE_START_AMMO;
float playerLastHitTime = -10;
float playerAttackStart = -10;
int playerAttackWeapon = WEAPON_WHIP;
int playerWhipSwing = 0;           // counts swings so each enemy is hit once per swing
float playerSafeX, playerSafeY;    // last safe standing place (respawn point)
float playerAnimTime = 0;
bool playerDiedInGame = false;     // Phase 1 bonus: levels 1-3 without dying
bool playerDiedP2 = false;         // Phase 2 bonus: Level X + boss without dying
bool playerHurtP2 = false;         // Phase 2 bonus: Level X + boss without damage
bool clearedLevelX = false;
int gameStartLevel = 0;            // the level where this game was started
float waterfallStillTime = 0;      // when Quinn stopped moving inside a waterfall
bool forcedCrouch = false;         // the waterfall pushed Quinn down
int rewindTokens = 0;

// cheat codes
bool cheatGod = false;             // GOD   - invincible
bool cheatAmmo = false;            // AMMO  - unlimited ammo
bool cheatFly = false;             // FLY   - no gravity

// ---------------------------------------------------------------- enemies ---
// DYNAMIC LIST (section 4).  enemy[i] points to E_FIELDS floats:
const int E_TYPE = 0, E_X = 1, E_Y = 2, E_W = 3, E_H = 4, E_VX = 5, E_VY = 6, E_HP = 7;
const int E_RIGHT = 8;        // 1 = looks right, 0 = looks left
const int E_GROUND = 9;       // 1 = standing on something
const int E_STATE = 10;       // what the enemy is doing (meaning depends on the type)
const int E_TIMER = 11, E_TIMER2 = 12;   // time stamps for the AI
const int E_BASEY = 13;       // insects: flight height, fish: water surface
const int E_PHASE = 14;       // random number so enemies do not move in step
const int E_SWING = 15;       // last whip swing that hit it
const int E_HITTIME = 16;     // last time it was hurt (blinks)
const int E_HOMEX = 17;       // where it appeared
const int E_FLAG = 18;        // a yes/no memory (fish already shot, brute already fired ...)
const int E_HELPER = 19;      // 1 = helper from the HELP cheat (fights for Quinn)
const int E_MAXHP = 20;
const int E_ATTACK = 21;      // last time a helper bit an enemy
const int E_DEAD = 22;        // 1 = will be deleted at the end of this frame
const int E_FIELDS = 23;
float** enemy = 0;            // array of pointers, exactly enemyCount long
int enemyCount = 0;

// DYNAMIC LIST of bullets and every other flying attack.  bullet[i] points to:
const int B_X = 0, B_Y = 1, B_VX = 2, B_VY = 3;
const int B_OWNER = 4;        // 0 = hurts enemies (Quinn), 1 = hurts Quinn (enemy)
const int B_DAMAGE = 5, B_KIND = 6;
const int B_BOUNCED = 7;      // 1 = already bounced off a screen wall
const int B_TIME = 8;         // when it was fired
const int B_W = 9, B_H = 10, B_DEAD = 11;
const int B_FIELDS = 12;
float** bullet = 0;
int bulletCount = 0;
// kinds of bullets (what they look like and how they move)
const int K_MAGNUM = 0, K_BOLT = 1, K_FIREBALL = 2, K_BRUTE = 3, K_SLIME = 4;
const int K_ORB = 5, K_ROCKET = 6, K_SHELL = 7, K_ENERGY = 8;
const int KIND_W[9] = { 48, 30, 48, 32, 30, 34, 40, 48, 40 };
const int KIND_H[9] = { 20, 20, 16, 16, 30, 34, 14, 24, 40 };

// Phase 1 spawn queue (levels 1-3 have a fixed number of each enemy)
int spawnQueue[MAX_QUEUE];
int spawnTotal = 0;                // enemies in this level
int spawnNext = 0;                 // next queue entry to appear
int enemiesRemoved = 0;            // killed or fallen
float lastSpawnTime = 0;
float exitWaitStart = 0;

// Level X spawner and the boss quota
float surgeNextTime = 0;           // time of the next spawn cycle
int surgeCycle = 0;                // how many cycles have happened
int surgeTurn = 0;                 // whose turn it is (index into SURGE_TYPES)
int surgeCount[4];                 // how many of each type the next cycle makes
float killLog[5][KILL_LOG];        // times of the last kills of each Phase 2 type
int killLogNext[5];
float lastTrapTime = -100;
bool bossDefeated = false;

// Level 0 training
int tutorialStep = 0;              // gates 1..6 open when tutorialStep reaches them

// ---------------------------------------------------------------- grenades --
bool grenadeActive[MAX_GRENADES];
float grenadeX[MAX_GRENADES], grenadeY[MAX_GRENADES];
float grenadeVX[MAX_GRENADES], grenadeVY[MAX_GRENADES];
float grenadeStartTime[MAX_GRENADES];

// ---------------------------------------------------------------- explosions
bool explosionActive[MAX_EXPLOSIONS];
float explosionX[MAX_EXPLOSIONS], explosionY[MAX_EXPLOSIONS];
float explosionStartTime[MAX_EXPLOSIONS];
bool explosionBig[MAX_EXPLOSIONS]; // true = grenade, false = small puff

// ---------------------------------------------------------------- pick-ups --
bool pickupActive[MAX_PICKUPS];
int pickupType[MAX_PICKUPS];
float pickupX[MAX_PICKUPS], pickupY[MAX_PICKUPS];
float pickupSpawnTime[MAX_PICKUPS];
float pickupLifeTime[MAX_PICKUPS]; // 0 = stays forever

// ---------------------------------------------------------------- rewind ----
// The last 10 seconds are kept as a STACK of snapshots (one per frame).
// Rewinding takes the newest snapshot first, then the one before it ...
const int REWIND_FRAMES = 600;             // 10 seconds at 60 frames per second
const int REWIND_SPEED = 2;                // snapshots taken back per drawn frame
const int SNAP_ENEMIES = 20, SNAP_BULLETS = 20;
const int SNAP_PLAYER = 18;                // player and game values + the two counts
const int SNAP_SIZE = SNAP_PLAYER + SNAP_ENEMIES * E_FIELDS + SNAP_BULLETS * B_FIELDS;
float snapshot[REWIND_FRAMES][SNAP_SIZE];
int snapTop = 0;                   // where the next snapshot goes (it wraps around)
int snapCount = 0;                 // how many snapshots are stored
int rewindLeft = 0;                // snapshots still to take back

// ---------------------------------------------------------------- leaderboard
char boardName[BOARD_SIZE][NAME_SIZE];
int boardScore[BOARD_SIZE];
int boardCount = 0;

// ---------------------------------------------------------------- timers ----
float levelTime = 0;               // seconds since the level started (stops during pause)
float lastHealthSpawn = 0;
float shieldUntil = -1;            // health regeneration: less damage until this time
float slowUntil = -1;              // time dilation until this time
float doubleJumpUntil = -1;
float boostUntil = -1;             // magnum damage boost until this time
float messageUntil = 0;
char messageText[TEXT_SIZE];
float lastKillTime = -10;          // for the multi-kill bonus
int killStreak = 0;

// ---------------------------------------------------------------- game flow -
int score = 0;
int gameState = STATE_MENU;
int menuChoice = 0;
int levelBonus = 0, speedBonus = 0, extraBonus = 0;
float levelFinishTime = 0;
float realTime = 0;                // seconds since the program started
float stateStartTime = 0;
bool gameWon = false;              // the last game ended with the boss dead
char menuMessage[TEXT_SIZE];       // a short note shown on the menu screens
float menuMessageUntil = 0;

// ============================================================================
//  FUNCTIONS THAT ARE USED BEFORE THEY ARE WRITTEN
//  (C++ must know a function before it is called; all others appear in order)
// ============================================================================
void removeDeadEnemies();
void spawnPickup(int type, float x, float y, float lifeTime);
float playerCentreX();
void showMessage(const char* text, float seconds);
bool isHostile(float* e);
float* createEnemy(int type, float x, float y);
bool spawnAtMarker(int type);
void killEnemy(float* e, bool giveScore, int weapon);
bool enemyVisible(float* e);
void damageEnemy(float* e, int damage, int weapon);
void tutorialKill(int weapon);
void pushSnapshot();
void deleteAutosave();
void drawBossBar(RenderWindow& window);

// ============================================================================
//  SECTION 3: TEXT AND DRAWING HELPERS
// ============================================================================

// counts the characters before the '\0' at the end of a text
int textLength(const char* text)
{
    int count = 0;
    while (text[count] != '\0')
        count++;
    return count;
}

// copies source into target (target has room for TEXT_SIZE characters)
void textCopy(char* target, const char* source)
{
    int i = 0;
    while (source[i] != '\0' && i < TEXT_SIZE - 1)
    {
        target[i] = source[i];
        i++;
    }
    target[i] = '\0';
}

// adds source to the end of target
void textAdd(char* target, const char* source)
{
    int start = textLength(target);
    int i = 0;
    while (source[i] != '\0' && start + i < TEXT_SIZE - 1)
    {
        target[start + i] = source[i];
        i++;
    }
    target[start + i] = '\0';
}

// adds a number to the end of target with leading zeros: (42, 5) -> "00042"
void textAddNumber(char* target, int value, int digits)
{
    if (value < 0) value = 0;
    int length = 1;                 // how many digits the number has
    int temp = value;
    while (temp >= 10)
    {
        temp = temp / 10;
        length++;
    }
    if (length < digits) length = digits;

    char number[16];
    number[length] = '\0';
    for (int i = length - 1; i >= 0; i--)    // fill the digits from right to left
    {
        number[i] = (char)('0' + value % 10);
        value = value / 10;
    }
    textAdd(target, number);
}

// true if both texts have exactly the same letters
bool textSame(const char* a, const char* b)
{
    int i = 0;
    while (a[i] != '\0' && a[i] == b[i])
        i++;
    return a[i] == b[i];
}

// Draws one frame of a picture.  x, y = top-left corner on the screen.
// A negative x-scale mirrors the picture, so we move it right by its width.
void drawFrame(RenderWindow& window, Texture& texture, IntRect rect, float x, float y, float scale, bool mirror)
{
    drawSprite.setTexture(texture);
    drawSprite.setTextureRect(rect);
    if (mirror)
    {
        drawSprite.setScale(-scale, scale);
        drawSprite.setPosition(x + rect.width * scale, y);
    }
    else
    {
        drawSprite.setScale(scale, scale);
        drawSprite.setPosition(x, y);
    }
    window.draw(drawSprite);
}

// draws a frame stretched to any width and height (bars, boxes, backgrounds)
void drawStretched(RenderWindow& window, Texture& texture, IntRect rect, float x, float y, float w, float h)
{
    drawSprite.setTexture(texture);
    drawSprite.setTextureRect(rect);
    drawSprite.setScale(w / rect.width, h / rect.height);
    drawSprite.setPosition(x, y);
    window.draw(drawSprite);
}

// tile number "index" inside Data/extra.png
IntRect extraRect(int index)
{
    return IntRect((index % 8) * 16, (index / 8) * 16, 16, 16);
}

// frame number "index" of a Phase 2 mutant sheet (7 frames of 52 x 48)
IntRect mutantFrame(int index)
{
    return IntRect(index * 52, 0, 52, 48);
}

// a filled box in one colour (made from a single-colour tile)
void drawBox(RenderWindow& window, int colourTile, float x, float y, float w, float h)
{
    drawStretched(window, extraTexture, extraRect(colourTile), x, y, w, h);
}

// position of a letter in the NES font inside sheet 1 (8 x 8 characters)
IntRect charRect(char c)
{
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    if (c >= '0' && c <= '9') return IntRect((c - '0') * 8, 24, 8, 8);
    if (c >= 'A' && c <= 'O') return IntRect(8 + (c - 'A') * 8, 32, 8, 8);
    if (c >= 'P' && c <= 'Z') return IntRect((c - 'P') * 8, 40, 8, 8);
    // the font has only these signs:  ! " & ' , - . /  (row 16)   : < = > ?  (row 24)
    if (c == '!' || c == '"' || c == '&' || c == '\'' || (c >= ',' && c <= '/'))
        return IntRect((c - ' ') * 8, 16, 8, 8);
    if (c == ':' || (c >= '<' && c <= '?'))
        return IntRect((c - '0') * 8, 24, 8, 8);
    return IntRect(0, 16, 8, 8);    // space or unknown character
}

// draws a text with the NES font, scale 2 = 16 pixel letters
void drawText(RenderWindow& window, const char* text, float x, float y, float scale)
{
    int length = textLength(text);
    for (int i = 0; i < length; i++)
        drawFrame(window, sheet1Texture[PAL_PURPLE], charRect(text[i]), x + i * 8 * scale, y, scale, false);
}

void drawTextCentered(RenderWindow& window, const char* text, float centreX, float y, float scale)
{
    float width = textLength(text) * 8 * scale;
    drawText(window, text, centreX - width / 2, y, scale);
}

// ------------------------------------------------------------ loading ------
void loadTexture(Texture& texture, const char* path)
{
    if (!texture.loadFromFile(path))
    {
        cout << "WARNING: could not load " << path << endl;
        allTexturesLoaded = false;
    }
}

void loadAllTextures()
{
    for (int i = 0; i < 5; i++)
    {
        loadTexture(sheet1Texture[i], SHEET1_FILES[i]);
        loadTexture(sheet2Texture[i], SHEET2_FILES[i]);
        loadTexture(sheet3Texture[i], SHEET3_FILES[i]);
    }
    for (int i = 0; i < P2_SHEETS; i++)
        loadTexture(p2Texture[i], P2_FILES[i]);
    loadTexture(backgroundTexture[0], BACKGROUND_FILES[0]);
    for (int i = 1; i < 3; i++)
        if (!backgroundTexture[i].loadFromFile(BACKGROUND_FILES[i]))
            backgroundTexture[i] = backgroundTexture[0];      // missing: use the first one
    loadTexture(extraTexture, "Data/extra.png");
    loadTexture(blockTexture, "Data/block1.png");
    if (!allTexturesLoaded)
        cout << "Some pictures are missing. Run the game from the folder that contains Data/ and Assets/." << endl;
}

void loadAllSounds()
{
    for (int i = 0; i < SOUND_COUNT; i++)
    {
        soundLoaded[i] = soundBuffers[i].loadFromFile(SOUND_FILES[i]);
        if (soundLoaded[i])
        {
            sounds[i].setBuffer(soundBuffers[i]);
            sounds[i].setVolume(40);
        }
        else
            cout << "WARNING: could not load " << SOUND_FILES[i] << endl;
    }
}

void playSound(int soundId)
{
    if (soundLoaded[soundId])
        sounds[soundId].play();          // NOT IN ALLOWED LIST: play
}

// ============================================================================
//  SECTION 4: DYNAMIC LISTS (new / delete)
//
//  "enemy" is an array of pointers.  enemy[i] points to an array of E_FIELDS
//  floats that describe enemy number i.  When an enemy is born we make a NEW
//  pointer array one bigger, copy the old pointers, and delete the old array.
//  When an enemy dies we do the opposite.  So the list is always exactly as
//  long as the number of living enemies - no extra memory and no list that
//  is filled before the level starts.  Bullets work the same way.
//
//  Enemies are never deleted in the middle of an update loop (that would
//  move the others).  killEnemy() only sets E_DEAD = 1, and
//  removeDeadEnemies() deletes them at the end of the frame.
// ============================================================================

// makes room for one more enemy and returns its data (all zeros)
float* newEnemy()
{
    float** bigger = new float*[enemyCount + 1];
    for (int i = 0; i < enemyCount; i++)
        bigger[i] = enemy[i];                       // keep the old enemies
    bigger[enemyCount] = new float[E_FIELDS];       // memory for the new one
    for (int f = 0; f < E_FIELDS; f++)
        bigger[enemyCount][f] = 0;
    delete[] enemy;                                 // the old pointer array is not needed
    enemy = bigger;
    enemyCount++;
    return enemy[enemyCount - 1];
}

// deletes enemy number "index" and shrinks the list by one
void deleteEnemy(int index)
{
    delete[] enemy[index];
    float** smaller = 0;
    if (enemyCount > 1)
        smaller = new float*[enemyCount - 1];
    int j = 0;
    for (int i = 0; i < enemyCount; i++)
    {
        if (i != index)
        {
            smaller[j] = enemy[i];
            j++;
        }
    }
    delete[] enemy;
    enemy = smaller;
    enemyCount--;
}

void removeDeadEnemies()
{
    for (int i = enemyCount - 1; i >= 0; i--)       // backwards, so deleting is safe
        if (enemy[i][E_DEAD] == 1)
            deleteEnemy(i);
}

void clearEnemies()
{
    while (enemyCount > 0)
        deleteEnemy(enemyCount - 1);
}

// the same four functions for bullets
float* newBullet()
{
    float** bigger = new float*[bulletCount + 1];
    for (int i = 0; i < bulletCount; i++)
        bigger[i] = bullet[i];
    bigger[bulletCount] = new float[B_FIELDS];
    for (int f = 0; f < B_FIELDS; f++)
        bigger[bulletCount][f] = 0;
    delete[] bullet;
    bullet = bigger;
    bulletCount++;
    return bullet[bulletCount - 1];
}

void deleteBullet(int index)
{
    delete[] bullet[index];
    float** smaller = 0;
    if (bulletCount > 1)
        smaller = new float*[bulletCount - 1];
    int j = 0;
    for (int i = 0; i < bulletCount; i++)
    {
        if (i != index)
        {
            smaller[j] = bullet[i];
            j++;
        }
    }
    delete[] bullet;
    bullet = smaller;
    bulletCount--;
}

void removeDeadBullets()
{
    for (int i = bulletCount - 1; i >= 0; i--)
        if (bullet[i][B_DEAD] == 1)
            deleteBullet(i);
}

void clearBullets()
{
    while (bulletCount > 0)
        deleteBullet(bulletCount - 1);
}

// ============================================================================
//  SECTION 5: INPUT, LEVELS AND TILES
// ============================================================================
void readKeys()
{
    keyDown[KEY_LEFT] = Keyboard::isKeyPressed(Keyboard::Left) || Keyboard::isKeyPressed(Keyboard::A);
    keyDown[KEY_RIGHT] = Keyboard::isKeyPressed(Keyboard::Right) || Keyboard::isKeyPressed(Keyboard::D);
    keyDown[KEY_UP] = Keyboard::isKeyPressed(Keyboard::Up) || Keyboard::isKeyPressed(Keyboard::W);
    keyDown[KEY_DOWN] = Keyboard::isKeyPressed(Keyboard::Down) || Keyboard::isKeyPressed(Keyboard::S);
    keyDown[KEY_JUMP] = Keyboard::isKeyPressed(Keyboard::Space);
    keyDown[KEY_RUN] = Keyboard::isKeyPressed(Keyboard::LShift) || Keyboard::isKeyPressed(Keyboard::RShift);
    keyDown[KEY_ATTACK] = Keyboard::isKeyPressed(Keyboard::F) || Keyboard::isKeyPressed(Keyboard::J) ||
                          Keyboard::isKeyPressed(Keyboard::LControl);
    keyDown[KEY_WEAPON1] = Keyboard::isKeyPressed(Keyboard::Num1);
    keyDown[KEY_WEAPON2] = Keyboard::isKeyPressed(Keyboard::Num2);
    keyDown[KEY_WEAPON3] = Keyboard::isKeyPressed(Keyboard::Num3);
    keyDown[KEY_NEXT_WEAPON] = Keyboard::isKeyPressed(Keyboard::Q) || Keyboard::isKeyPressed(Keyboard::Tab);
    keyDown[KEY_PAUSE] = Keyboard::isKeyPressed(Keyboard::P);
    keyDown[KEY_ENTER] = Keyboard::isKeyPressed(Keyboard::Enter);
    keyDown[KEY_ESCAPE] = Keyboard::isKeyPressed(Keyboard::Escape);
    keyDown[KEY_REWIND] = Keyboard::isKeyPressed(Keyboard::R);
    keyDown[KEY_CHEAT] = Keyboard::isKeyPressed(Keyboard::C);
    keyDown[KEY_BACK] = Keyboard::isKeyPressed(Keyboard::BackSpace);

    // letters A..Z are keys 0..25 in SFML, digits 0..9 are Num0..Num9
    for (int i = 0; i < 26; i++)
        typeDown[i] = Keyboard::isKeyPressed((Keyboard::Key)(Keyboard::A + i));
    for (int i = 0; i < 10; i++)
        typeDown[26 + i] = Keyboard::isKeyPressed((Keyboard::Key)(Keyboard::Num0 + i));
}

// true only in the first frame of a key press (so one press = one action)
bool keyPressedNow(int keyId)
{
    return keyDown[keyId] && !keyWasDown[keyId];
}

// the letter or digit that was pressed in this frame, or 0 if none
char typedKeyNow()
{
    for (int i = 0; i < TYPE_KEYS; i++)
    {
        if (typeDown[i] && !typeWasDown[i])
        {
            if (i < 26) return (char)('A' + i);
            return (char)('0' + i - 26);
        }
    }
    return 0;
}

// one row of text of a level map
const char* getMapRow(int level, int screen, int row)
{
    if (level == 0) return L0_MAP[screen][row];
    if (level == 1) return L1_MAP[screen][row];
    if (level == 2) return L2_MAP[screen][row];
    if (level == 3) return L3_MAP[screen][row];
    if (level == LEVEL_X) return LX_MAP[screen][row];
    return LB_MAP[screen][row];
}

char tileAt(int col, int row)
{
    if (col < 0 || col >= levelCols) return '#';    // the level edges act as walls
    if (row < 0 || row >= ROWS) return '.';
    return levelMap[row][col];
}

// electric bars switch on and off; each column starts a little later (a pattern)
bool electricOn(int col)
{
    int part = (int)((levelTime + col * 0.4f) / ELECTRIC_CYCLE);
    return part % 2 == 0;
}

bool isSolidCell(int col, int row)
{
    char c = tileAt(col, row);
    if (c == '#' || c == 'K' || c == 'R' || c == 'Z' || c == '{' || c == '}' || c == 't')
        return true;
    if (c >= '1' && c <= '6')                 // a training gate stays closed until its step
        return tutorialStep < c - '0';
    if (c == 'e')
        return electricOn(col);
    return false;
}

bool isLadderCell(int col, int row)
{
    return tileAt(col, row) == 'H';
}

bool isWaterCell(int col, int row)
{
    return tileAt(col, row) == 'W';
}

// one-way platforms: you can stand on them and jump through them from below
bool isPlatformCell(int col, int row)
{
    char c = tileAt(col, row);
    if (c == '=') return true;
    if (c == 'C') return crumbleFallTime[row][col] < 0;
    if (c == 'H') return tileAt(col, row - 1) != 'H';     // the top of a ladder
    return false;
}

bool isStandable(int col, int row)
{
    return isSolidCell(col, row) || isPlatformCell(col, row);
}

int toCol(float x)
{
    return (int)floor(x / CELL);
}

int toRow(float y)
{
    return (int)floor(y / CELL);
}

void addMarker(int kind, int col, int row)
{
    if (markerCount >= MAX_MARKERS) return;
    markerKind[markerCount] = kind;
    markerX[markerCount] = col * CELL + CELL / 2.0f;
    markerY[markerCount] = (row + 1) * CELL;
    markerScreen[markerCount] = col / SCREEN_COLS;
    markerCount++;
}

void addVine(int col, int row)
{
    if (vineCount >= MAX_VINES) return;
    vineAnchorX[vineCount] = col * CELL + CELL / 2.0f;
    vineAnchorY[vineCount] = row * CELL + 16;
    vinePhase[vineCount] = vineCount * 1.7f;
    vineDestroyed[vineCount] = false;
    vineDestroyedTime[vineCount] = -100;
    vineCount++;
}

// copies the screens of the level into levelMap and reads the markers
void loadLevelMap(int level)
{
    currentLevel = level;
    screenCount = LEVEL_SCREENS[level];
    levelCols = screenCount * SCREEN_COLS;
    markerCount = 0;
    vineCount = 0;
    levelStartX = 100;
    levelStartY = 600;
    exitX = 0;
    exitY = 0;
    for (int i = 0; i < MAX_PICKUPS; i++)
        pickupActive[i] = false;

    for (int screen = 0; screen < screenCount; screen++)
    {
        for (int row = 0; row < ROWS; row++)
        {
            const char* line = getMapRow(level, screen, row);
            for (int c = 0; c < SCREEN_COLS; c++)
            {
                char ch = line[c];
                int col = screen * SCREEN_COLS + c;
                crumbleTouchTime[row][col] = -1;
                crumbleFallTime[row][col] = -1;

                if (ch == 'P')
                {
                    levelStartX = col * CELL + 14;
                    levelStartY = (row + 1) * CELL - PLAYER_H;
                    ch = '.';
                }
                else if (ch == 'g') { addMarker(MARK_GROUND, col, row); ch = '.'; }
                else if (ch == 'a') { addMarker(MARK_AIR, col, row); ch = '.'; }
                else if (ch == 's') { addMarker(MARK_SHOOTER, col, row); ch = '.'; }
                else if (ch == 'r') { addMarker(MARK_RAT, col, row); ch = '.'; }
                else if (ch == 'j') { addMarker(MARK_HIGH, col, row); ch = '.'; }
                else if (ch == 'w') { addMarker(MARK_WATER, col, row); ch = 'W'; }
                else if (ch == 'v') { addVine(col, row); ch = 'L'; }
                else if (ch == 'T') { spawnPickup(PICKUP_TIME, col * CELL + 8, row * CELL + 16, 0); ch = '.'; }
                else if (ch == 'J') { spawnPickup(PICKUP_DJUMP, col * CELL + 8, row * CELL + 16, 0); ch = '.'; }
                else if (ch == 'A') { spawnPickup(PICKUP_AMMO, col * CELL + 8, row * CELL + 16, 0); ch = '.'; }
                else if (ch == 'E') { exitX = col * CELL; exitY = row * CELL; }
                if (ch == '.' && c > 0 && line[c - 1] == 'D') ch = 'D';   // a marker inside a dark area stays dark
                levelMap[row][col] = ch;
            }
        }
    }
}

// Phase 1: builds the enemy queue so the types take turns
// (crawler, jumper, insect, crawler, jumper, insect, ...)
void buildQueue(int level)
{
    int left[7];                            // how many of each type are still to add
    for (int type = 0; type < 7; type++)
        left[type] = LEVEL_ENEMIES[level - 1][type];
    spawnTotal = 0;
    bool added = true;
    while (added)                           // one round adds one enemy of every type
    {
        added = false;
        for (int type = 0; type < 7; type++)
        {
            if (left[type] > 0)
            {
                spawnQueue[spawnTotal] = type;
                spawnTotal++;
                left[type]--;
                added = true;
            }
        }
    }
}

void startLevel(int level)
{
    loadLevelMap(level);
    clearEnemies();                          // delete everything of the last level
    clearBullets();
    for (int i = 0; i < MAX_GRENADES; i++) grenadeActive[i] = false;
    for (int i = 0; i < MAX_EXPLOSIONS; i++) explosionActive[i] = false;

    spawnTotal = 0;
    if (level >= 1 && level <= 3) buildQueue(level);
    spawnNext = 0;
    enemiesRemoved = 0;
    lastSpawnTime = 0;
    exitWaitStart = 0;

    surgeNextTime = 3;                       // Level X: first cycle after 3 seconds
    surgeCycle = 0;
    surgeTurn = 0;
    for (int t = 0; t < 4; t++) surgeCount[t] = 1;
    for (int t = 0; t < 5; t++)
    {
        killLogNext[t] = 0;
        for (int i = 0; i < KILL_LOG; i++) killLog[t][i] = -1000;
    }
    lastTrapTime = -100;
    bossDefeated = false;
    tutorialStep = 0;

    levelTime = 0;
    lastHealthSpawn = 0;
    shieldUntil = -1;
    slowUntil = -1;
    doubleJumpUntil = -1;
    boostUntil = -1;
    currentScreen = 0;
    snapTop = 0;                             // nothing to rewind yet
    snapCount = 0;

    // Quinn starts every level with full health and fresh ammo
    playerX = levelStartX;
    playerY = levelStartY;
    playerVX = 0;
    playerVY = 0;
    playerW = PLAYER_W;
    playerH = PLAYER_H;
    playerOnGround = false;
    playerCrouching = false;
    playerClimbing = false;
    playerFacingRight = true;
    playerRunning = false;
    playerVine = -1;
    playerVineReleaseTime = -10;
    playerUsedDoubleJump = false;
    playerHealth = MAX_HEALTH;
    playerWeapon = WEAPON_WHIP;
    playerBullets = MAGNUM_START_AMMO;
    playerGrenades = GRENADE_START_AMMO;
    playerLastHitTime = -10;
    playerAttackStart = -10;
    playerAttackWeapon = WEAPON_WHIP;
    playerSafeX = levelStartX;
    playerSafeY = levelStartY;
    forcedCrouch = false;
    waterfallStillTime = 0;

    if (level == LEVEL_X)
    {
        playerDiedP2 = false;                // the Phase 2 bonuses start counting here
        playerHurtP2 = false;
        clearedLevelX = false;
    }
    if (level == LEVEL_BOSS)
        createEnemy(ENEMY_TANK, 14 * CELL, 13 * CELL);     // the boss arrives in a tank

    textCopy(messageText, "LEVEL ");
    textAdd(messageText, LEVEL_SHORT[level]);
    textAdd(messageText, " - ");
    textAdd(messageText, LEVEL_NAME[level]);
    messageUntil = 3;
    gameState = STATE_PLAYING;
}

void startNewGame(int level)
{
    score = 0;
    playerLives = START_LIVES;
    playerCarryHP = 0;
    playerDiedInGame = false;
    playerDiedP2 = false;
    playerHurtP2 = false;
    clearedLevelX = false;
    rewindTokens = 0;
    cheatGod = false;
    cheatAmmo = false;
    cheatFly = false;
    gameStartLevel = level;
    startLevel(level);
}

// Quinn stands on a floor cell: crumbling girders start to shake and
// booby-trapped floor calls a Brute
void touchFloor(int col, int row)
{
    char c = tileAt(col, row);
    if (c == 'C' && crumbleFallTime[row][col] < 0 && crumbleTouchTime[row][col] < 0)
        crumbleTouchTime[row][col] = levelTime;
    if (c == 't' && levelTime - lastTrapTime > TRAP_COOLDOWN)
    {
        lastTrapTime = levelTime;
        showMessage("BOOBY TRAP! A BRUTE IS COMING", 2);
        if (!spawnAtMarker(ENEMY_BRUTE))
        {
            float x = playerCentreX() + 320;                 // no marker: appear near Quinn
            if (x > (currentScreen + 1) * SCREEN_W - 60) x = playerCentreX() - 320;
            createEnemy(ENEMY_BRUTE, x, row * CELL);
        }
    }
}

// a crumbling girder falls 0.6 s after it was touched and grows back after 5 s
void updateCrumbles()
{
    for (int row = 0; row < ROWS; row++)
    {
        for (int col = 0; col < levelCols; col++)
        {
            if (levelMap[row][col] != 'C') continue;
            if (crumbleFallTime[row][col] < 0 && crumbleTouchTime[row][col] >= 0 && levelTime - crumbleTouchTime[row][col] > 0.6f)
                crumbleFallTime[row][col] = levelTime;
            if (crumbleFallTime[row][col] >= 0 && levelTime - crumbleFallTime[row][col] > 5.0f)
            {
                crumbleFallTime[row][col] = -1;
                crumbleTouchTime[row][col] = -1;
            }
        }
    }
}

// the vines swing like a pendulum: angle = maximum * sin(time)
float vineAngle(int vineId)
{
    return VINE_SWING * sin(levelTime * VINE_SPEED + vinePhase[vineId]);
}

// point on the vine "distance" pixels below the anchor (answer through pointers)
void vinePoint(int vineId, float distance, float* pointX, float* pointY)
{
    float angle = vineAngle(vineId);
    *pointX = vineAnchorX[vineId] + sin(angle) * distance;
    *pointY = vineAnchorY[vineId] + cos(angle) * distance;
}

void cutVine(int vineId)
{
    if (vineDestroyed[vineId]) return;
    vineDestroyed[vineId] = true;
    vineDestroyedTime[vineId] = levelTime;
}

void updateVines()
{
    for (int i = 0; i < vineCount; i++)
        if (vineDestroyed[i] && levelTime - vineDestroyedTime[i] > VINE_REGROW)
            vineDestroyed[i] = false;      // the vine grows back
}

// ============================================================================
//  SECTION 6: THE PLAYER - COLLISIONS, HEALTH AND MOVEMENT
// ============================================================================

// true if two rectangles (x, y, width, height) overlap
bool boxesOverlap(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2)
{
    return x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2;
}

float playerCentreX()
{
    return playerX + playerW / 2.0f;
}

float playerCentreY()
{
    return playerY + playerH / 2.0f;
}

void showMessage(const char* text, float seconds)
{
    textCopy(messageText, text);
    messageUntil = levelTime + seconds;
}

void loseLife()
{
    if (gameState != STATE_PLAYING) return;
    playerLives--;
    playerDiedInGame = true;
    if (currentLevel >= LEVEL_X) playerDiedP2 = true;
    score -= 200;                                  // Phase 2 penalty for a death
    if (score < 0) score = 0;
    playSound(SND_HURT);
    if (playerLives <= 0)
    {
        playerHealth = 0;
        gameState = STATE_GAME_OVER;
        gameWon = false;
        stateStartTime = realTime;
        deleteAutosave();                          // a lost game cannot be continued
        return;
    }
    // respawn at the last safe place; enemies and items keep their state
    playerHealth = MAX_HEALTH + playerCarryHP;
    playerCarryHP = 0;
    playerX = playerSafeX;
    playerY = playerSafeY;
    if (!isStandable(toCol(playerX + playerW / 2.0f), toRow(playerY + PLAYER_H + 1)))
    {
        playerX = levelStartX;                     // no ground there: use the level start
        playerY = levelStartY;
    }
    playerVX = 0;
    playerVY = 0;
    playerClimbing = false;
    playerCrouching = false;
    playerH = PLAYER_H;
    playerVine = -1;
    playerLastHitTime = levelTime;                // short invulnerability after respawning

    char text[TEXT_SIZE];
    textCopy(text, "OUCH! -200   LIVES LEFT ");
    textAddNumber(text, playerLives, 1);
    showMessage(text, 2);
}

void damagePlayer(int amount)
{
    if (gameState != STATE_PLAYING || cheatGod) return;
    if (levelTime - playerLastHitTime < INVULNERABLE_TIME) return;
    if (levelTime < shieldUntil)
        amount = (amount + 3) / 4;                 // health regeneration: 75% less damage
    playerHealth -= amount;
    playerLastHitTime = levelTime;
    if (currentLevel >= LEVEL_X) playerHurtP2 = true;
    playSound(SND_HURT);
    if (playerHealth <= 0)
        loseLife();
}

// Horizontal movement with three collision points on the side we move to
// (top, middle and bottom of the hit box).
void moveHorizontal(float dx)
{
    float newX = playerX + dx;
    float pointsY[3] = { playerY + 2, playerY + playerH / 2.0f, playerY + playerH - 2 };
    if (dx > 0)
    {
        int col = toCol(newX + playerW - 0.01f);
        for (int i = 0; i < 3; i++)
        {
            if (isSolidCell(col, toRow(pointsY[i])))
            {
                newX = col * CELL - playerW;     // stop just left of the wall
                break;
            }
        }
    }
    else if (dx < 0)
    {
        int col = toCol(newX);
        for (int i = 0; i < 3; i++)
        {
            if (isSolidCell(col, toRow(pointsY[i])))
            {
                newX = (col + 1) * CELL;         // stop just right of the wall
                break;
            }
        }
    }
    if (newX < 0) newX = 0;
    if (newX > levelCols * CELL - playerW) newX = levelCols * CELL - playerW;
    playerX = newX;
}

// Vertical movement and gravity (extended version of the starter's
// player_gravity).  Three collision points under the feet and over the head.
void player_gravity(float step)
{
    if (!cheatFly)                               // the FLY cheat switches gravity off
    {
        playerVY += GRAVITY * step;
        if (playerVY >= TERMINAL_VELOCITY) playerVY = TERMINAL_VELOCITY;
    }
    float oldBottom = playerY + playerH;
    float offset_y = playerY + playerVY * step;
    float pointsX[3] = { playerX + 2, playerX + playerW / 2.0f, playerX + playerW - 2 };
    playerOnGround = false;

    if (playerVY > 0)          // falling: check the three points under the feet
    {
        int row = toRow(offset_y + playerH);
        float rowTop = row * CELL;
        for (int i = 0; i < 3; i++)
        {
            int col = toCol(pointsX[i]);
            if (isSolidCell(col, row) || (isPlatformCell(col, row) && oldBottom <= rowTop + 0.5f))
            {
                offset_y = rowTop - playerH;
                playerVY = 0;
                playerOnGround = true;
                playerUsedDoubleJump = false;
                break;
            }
        }
        if (playerOnGround)
            for (int i = 0; i < 3; i++)
                touchFloor(toCol(pointsX[i]), row);
    }
    else if (playerVY < 0)     // rising: check the three points above the head
    {
        int row = toRow(offset_y);
        for (int i = 0; i < 3; i++)
        {
            if (isSolidCell(toCol(pointsX[i]), row))
            {
                offset_y = (row + 1) * CELL;
                playerVY = 0;
                break;
            }
        }
    }
    playerY = offset_y;
}

// is there room above Quinn to stand up after ducking?
bool canStandUp()
{
    float top = playerY + playerH - PLAYER_H;
    float pointsX[3] = { playerX + 2, playerX + playerW / 2.0f, playerX + playerW - 2 };
    for (int i = 0; i < 3; i++)
        if (isSolidCell(toCol(pointsX[i]), toRow(top)) || isSolidCell(toCol(pointsX[i]), toRow(top + CELL / 2)))
            return false;
    return true;
}

void setCrouch(bool wantCrouch)
{
    if (wantCrouch && !playerCrouching)
    {
        playerCrouching = true;
        playerY += PLAYER_H - PLAYER_CROUCH_H;    // keep the feet on the floor
        playerH = PLAYER_CROUCH_H;
    }
    else if (!wantCrouch && playerCrouching && canStandUp())
    {
        playerCrouching = false;
        playerY -= PLAYER_H - PLAYER_CROUCH_H;
        playerH = PLAYER_H;
    }
}

// column of a ladder Quinn can grab at height checkY, or -1
int ladderColumnNear(float checkY)
{
    int col = toCol(playerCentreX());
    if (!isLadderCell(col, toRow(checkY))) return -1;
    float ladderCentre = col * CELL + CELL / 2.0f;
    if (fabs(playerCentreX() - ladderCentre) > 26) return -1;
    return col;
}

void startClimbing(int col)
{
    playerClimbing = true;
    playerCrouching = false;
    playerH = PLAYER_H;
    playerVX = 0;
    playerVY = 0;
    playerX = col * CELL + CELL / 2.0f - playerW / 2.0f;   // snap to the ladder
}

void updateClimbing(float step)
{
    int col = toCol(playerCentreX());
    if (keyDown[KEY_UP]) playerY -= CLIMB_SPEED * step;
    if (keyDown[KEY_DOWN]) playerY += CLIMB_SPEED * step;
    if (keyDown[KEY_UP] || keyDown[KEY_DOWN])
        playerAnimTime += step / 60.0f;
    if (keyDown[KEY_LEFT]) playerFacingRight = false;   // turn to attack from the ladder
    if (keyDown[KEY_RIGHT]) playerFacingRight = true;

    float feet = playerY + playerH;
    if (keyDown[KEY_UP] && !isLadderCell(col, toRow(feet - 1)))       // reached the top
    {
        playerY = (toRow(feet - 1) + 1) * CELL - playerH;
        playerClimbing = false;
        playerOnGround = true;
        return;
    }
    if (keyDown[KEY_DOWN] && isSolidCell(col, toRow(feet)))           // reached the bottom
    {
        playerY = toRow(feet) * CELL - playerH;
        playerClimbing = false;
        playerOnGround = true;
        return;
    }
    if (!isLadderCell(col, toRow(feet - 1)) && !isLadderCell(col, toRow(playerY + 10)))
    {
        playerClimbing = false;                                       // climbed off the end
        return;
    }
    if (keyPressedNow(KEY_JUMP) && (keyDown[KEY_LEFT] || keyDown[KEY_RIGHT]))
    {
        playerClimbing = false;                                       // jump off sideways
        playerVY = JUMP_SPEED * 0.6f;
        playSound(SND_JUMP);
    }
}

// grab a vine when Quinn's hands come close to it in the air
void tryGrabVine()
{
    if (playerOnGround || playerClimbing || cheatFly) return;
    if (levelTime - playerVineReleaseTime < 0.4f) return;
    float handX = playerCentreX();
    float handYPos = playerY + 8;
    for (int i = 0; i < vineCount; i++)
    {
        if (vineDestroyed[i]) continue;
        for (float d = VINE_LENGTH * 0.25f; d <= VINE_LENGTH; d += 12)
        {
            float pointX, pointY;
            vinePoint(i, d, &pointX, &pointY);
            if (fabs(pointX - handX) < 44 && fabs(pointY - handYPos) < 56)
            {
                playerVine = i;
                playerVineDist = d;
                playerVX = 0;
                playerVY = 0;
                return;
            }
        }
    }
}

void updateOnVine(float step)
{
    if (vineDestroyed[playerVine])
    {
        playerVine = -1;                 // the vine was cut: fall down
        playerVineReleaseTime = levelTime;
        return;
    }
    if (keyDown[KEY_UP] && playerVineDist > VINE_LENGTH * 0.3f) playerVineDist -= 2 * step;
    if (keyDown[KEY_DOWN] && playerVineDist < VINE_LENGTH) playerVineDist += 2 * step;
    if (keyDown[KEY_LEFT]) playerFacingRight = false;
    if (keyDown[KEY_RIGHT]) playerFacingRight = true;

    float handX, handYPos;               // Quinn hangs from the vine with his hands
    vinePoint(playerVine, playerVineDist, &handX, &handYPos);
    playerX = handX - playerW / 2.0f;
    playerY = handYPos - 8;
    playerAnimTime += step / 60.0f;

    if (keyPressedNow(KEY_JUMP))         // let go: jump off in the direction Quinn faces
    {
        playerVY = JUMP_SPEED;
        playerVine = -1;
        playerVineReleaseTime = levelTime;
        playSound(SND_JUMP);
    }
}

// Level X machines: water currents, conveyor belts and waterfalls
void applyMachines(float step)
{
    int col = toCol(playerCentreX());
    char body = tileAt(col, toRow(playerY + playerH - 8));     // cell at Quinn's legs
    char feet = tileAt(col, toRow(playerY + playerH + 1));     // cell under Quinn's feet

    if (body == '>') moveHorizontal(CURRENT_SPEED * step);
    if (body == '<') moveHorizontal(-CURRENT_SPEED * step);
    if (playerOnGround && feet == '}') moveHorizontal(BELT_SPEED * step);
    if (playerOnGround && feet == '{') moveHorizontal(-BELT_SPEED * step);

    // standing still under a waterfall for 2 seconds pushes Quinn into a crouch
    if (body == 'V' && playerOnGround)
    {
        if (playerVX != 0 && !forcedCrouch)
            waterfallStillTime = levelTime;
        if (levelTime - waterfallStillTime > WATERFALL_CROUCH_TIME && !forcedCrouch)
        {
            forcedCrouch = true;
            showMessage("THE WATERFALL PUSHES YOU DOWN", 1.5f);
        }
    }
    else
    {
        waterfallStillTime = levelTime;
        forcedCrouch = false;
    }
}

// switched-on electric bars hurt Quinn when he touches them
void checkElectricBars()
{
    for (int col = toCol(playerX - 4); col <= toCol(playerX + playerW + 4); col++)
        for (int row = toRow(playerY); row <= toRow(playerY + playerH - 1); row++)
            if (tileAt(col, row) == 'e' && electricOn(col))
                damagePlayer(ELECTRIC_DAMAGE);
}

// all of Quinn's movement for one frame
void updatePlayer(float step)
{
    if (playerVine >= 0)
    {
        updateOnVine(step);
        return;
    }
    if (playerClimbing && !cheatFly)
    {
        updateClimbing(step);
        if (playerClimbing) return;
    }

    // --- start climbing a ladder ---------------------------------------
    if (!cheatFly && keyDown[KEY_UP] && !playerCrouching)
    {
        int col = ladderColumnNear(playerY + playerH - 4);
        if (col < 0) col = ladderColumnNear(playerY + playerH / 2.0f);
        if (col >= 0 && !(playerOnGround && !isLadderCell(col, toRow(playerY + playerH - 4))))
        {
            startClimbing(col);
            return;
        }
    }
    if (!cheatFly && keyDown[KEY_DOWN] && playerOnGround)
    {
        int col = ladderColumnNear(playerY + playerH + 4);     // ladder under the feet
        if (col >= 0)
        {
            startClimbing(col);
            playerY += 6;
            return;
        }
    }

    // --- duck (the waterfall can force it) -----------------------------
    if (cheatFly) setCrouch(false);
    else setCrouch((keyDown[KEY_DOWN] && playerOnGround) || forcedCrouch);

    // --- walk / run / crawl --------------------------------------------
    int dir = 0;
    if (keyDown[KEY_LEFT]) dir = -1;
    if (keyDown[KEY_RIGHT]) dir = 1;
    if (keyDown[KEY_LEFT] && keyDown[KEY_RIGHT]) dir = 0;
    playerRunning = keyDown[KEY_RUN];

    float speed = WALK_SPEED;
    if (playerCrouching)
    {
        speed = CROUCH_SPEED;
        if (keyDown[KEY_RUN]) speed = CROUCH_RUN_SPEED;
    }
    else if (keyDown[KEY_RUN])
        speed = RUN_SPEED;

    // after jumping off a vine Quinn flies forward until he lands
    bool vineLaunch = !playerOnGround && levelTime - playerVineReleaseTime < 0.8f;
    if (vineLaunch)
    {
        playerVX = RUN_SPEED;
        if (!playerFacingRight) playerVX = -RUN_SPEED;
    }
    else
    {
        playerVX = dir * speed;
        if (dir != 0) playerFacingRight = (dir > 0);
    }

    // --- jump, double jump, or fly -------------------------------------
    if (cheatFly)
    {
        playerVY = 0;                                 // no gravity: move freely
        if (keyDown[KEY_UP] || keyDown[KEY_JUMP]) playerVY = -RUN_SPEED;
        if (keyDown[KEY_DOWN]) playerVY = RUN_SPEED;
    }
    else if (keyPressedNow(KEY_JUMP))
    {
        if (playerOnGround && !forcedCrouch)
        {
            setCrouch(false);
            if (!playerCrouching)
            {
                playerVY = JUMP_SPEED;
                playerOnGround = false;
                playSound(SND_JUMP);
            }
        }
        else if (!playerOnGround && levelTime < doubleJumpUntil && !playerUsedDoubleJump)
        {
            playerVY = DOUBLE_JUMP_SPEED;             // second jump in the air
            playerUsedDoubleJump = true;
            playSound(SND_JUMP);
        }
    }
    moveHorizontal(playerVX * step);
    player_gravity(step);
    applyMachines(step);
    if (cheatFly)
    {
        if (playerY < CELL) playerY = CELL;           // stay below the HUD
        if (playerY > SCREEN_H - playerH) playerY = SCREEN_H - playerH;
    }

    if (playerVX != 0 && playerOnGround)
        playerAnimTime += step / 60.0f;
    tryGrabVine();

    // --- remember the last safe place to respawn ------------------------
    if (playerOnGround && !playerCrouching)
    {
        int row = toRow(playerY + playerH + 1);
        int colLeft = toCol(playerX + 2);
        int colRight = toCol(playerX + playerW - 2);
        bool leftFirm = isSolidCell(colLeft, row) || tileAt(colLeft, row) == '=' || tileAt(colLeft, row) == 'H';
        bool rightFirm = isSolidCell(colRight, row) || tileAt(colRight, row) == '=' || tileAt(colRight, row) == 'H';
        if (leftFirm && rightFirm)
        {
            playerSafeX = playerX;
            playerSafeY = playerY;
        }
    }

    // --- falling into a pit or into the water --------------------------
    if (playerY > SCREEN_H || isWaterCell(toCol(playerCentreX()), toRow(playerY + playerH - 20)))
    {
        if (cheatGod)
        {
            playerX = playerSafeX;                    // GOD cheat: just go back to safety
            playerY = playerSafeY;
            playerVY = 0;
        }
        else
            loseLife();
    }
}

// ============================================================================
//  SECTION 7: WEAPONS AND BULLETS
// ============================================================================

// time dilation: enemies, projectiles and bullets move at 50% speed
float slowFactor()
{
    if (levelTime < slowUntil) return 0.5f;
    return 1.0f;
}

// makes a new bullet with "new" and fills it in
float* spawnBullet(float x, float y, float vx, float vy, int owner, int damage, int kind)
{
    float* b = newBullet();
    b[B_X] = x;
    b[B_Y] = y;
    b[B_VX] = vx;
    b[B_VY] = vy;
    b[B_OWNER] = owner;
    b[B_DAMAGE] = damage;
    b[B_KIND] = kind;
    b[B_TIME] = levelTime;
    b[B_W] = KIND_W[kind];
    b[B_H] = KIND_H[kind];
    return b;
}

// an enemy throws something straight at Quinn
void aimBullet(float* e, float speed, int damage, int kind)
{
    float x = e[E_X] + e[E_W] / 2 - KIND_W[kind] / 2.0f;
    float y = e[E_Y] + e[E_H] / 3;
    float dx = playerCentreX() - (x + KIND_W[kind] / 2.0f);
    float dy = playerCentreY() - (y + KIND_H[kind] / 2.0f);
    float distance = sqrt(dx * dx + dy * dy);
    if (distance < 1) distance = 1;
    spawnBullet(x, y, dx / distance * speed, dy / distance * speed, 1, damage, kind);
}

void addExplosion(float x, float y, bool big)
{
    for (int i = 0; i < MAX_EXPLOSIONS; i++)
    {
        if (!explosionActive[i])
        {
            explosionActive[i] = true;
            explosionX[i] = x;
            explosionY[i] = y;
            explosionStartTime[i] = levelTime;
            explosionBig[i] = big;
            return;
        }
    }
}

void selectWeapons()
{
    if (keyDown[KEY_WEAPON1]) playerWeapon = WEAPON_WHIP;
    if (keyDown[KEY_WEAPON2]) playerWeapon = WEAPON_MAGNUM;
    if (keyDown[KEY_WEAPON3]) playerWeapon = WEAPON_GRENADE;
    if (keyPressedNow(KEY_NEXT_WEAPON)) playerWeapon = (playerWeapon + 1) % 3;
}

// height of Quinn's hand (lower while ducking)
float handY()
{
    if (playerCrouching) return playerY + 12;
    return playerY + 28;
}

// Quinn attacks with the selected weapon (also works on a ladder)
void useWeapon()
{
    if (!keyPressedNow(KEY_ATTACK)) return;    // one attack per key press
    float since = levelTime - playerAttackStart;

    if (playerWeapon == WEAPON_WHIP)
    {
        if (since < WHIP_COOLDOWN) return;
        playerAttackStart = levelTime;
        playerAttackWeapon = WEAPON_WHIP;
        playerWhipSwing++;
        playSound(SND_WHIP);
    }
    else if (playerWeapon == WEAPON_MAGNUM)
    {
        if (since < MAGNUM_COOLDOWN) return;
        if (playerBullets <= 0 && !cheatAmmo)
        {
            showMessage("NO MAGNUM AMMO", 1.5f);
            return;
        }
        if (!cheatAmmo) playerBullets--;
        playerAttackStart = levelTime;
        playerAttackWeapon = WEAPON_MAGNUM;
        int damage = MAGNUM_DAMAGE;
        if (levelTime < boostUntil) damage = MAGNUM_DAMAGE * 2;
        if (playerFacingRight)
            spawnBullet(playerX + playerW, handY(), BULLET_SPEED, 0, 0, damage, K_MAGNUM);
        else
            spawnBullet(playerX - 48, handY(), -BULLET_SPEED, 0, 0, damage, K_MAGNUM);
        playSound(SND_SHOT);
    }
    else
    {
        if (since < GRENADE_COOLDOWN) return;
        if (playerGrenades <= 0 && !cheatAmmo)
        {
            showMessage("NO GRENADES", 1.5f);
            return;
        }
        for (int i = 0; i < MAX_GRENADES; i++)
        {
            if (grenadeActive[i]) continue;
            grenadeActive[i] = true;
            grenadeX[i] = playerCentreX();
            grenadeY[i] = playerY + 10;
            grenadeVX[i] = -7.0f + playerVX * 0.3f;
            if (playerFacingRight) grenadeVX[i] = 7.0f + playerVX * 0.3f;
            grenadeVY[i] = -10;
            grenadeStartTime[i] = levelTime;
            if (!cheatAmmo) playerGrenades--;
            playerAttackStart = levelTime;
            playerAttackWeapon = WEAPON_GRENADE;
            playSound(SND_JUMP);
            break;
        }
    }
}

// the area the laser whip reaches (it stretches out over 0.25 seconds)
void whipBox(float* boxX, float* boxY, float* boxW, float* boxH)
{
    float t = (levelTime - playerAttackStart) / WHIP_TIME;
    if (t > 1) t = 1;
    *boxW = 40 + (WHIP_RANGE - 40) * t;
    *boxH = 34;
    *boxY = handY() - 8;
    if (playerFacingRight) *boxX = playerX + playerW;
    else *boxX = playerX - *boxW;
}

bool whipActive()
{
    return playerAttackWeapon == WEAPON_WHIP && levelTime - playerAttackStart < WHIP_TIME;
}

void updateWhip()
{
    if (!whipActive()) return;
    float x, y, w, h;
    whipBox(&x, &y, &w, &h);

    for (int i = 0; i < enemyCount; i++)
    {
        float* e = enemy[i];
        if (!isHostile(e) || e[E_SWING] == playerWhipSwing) continue;
        if (boxesOverlap(x, y, w, h, e[E_X], e[E_Y], e[E_W], e[E_H]))
        {
            e[E_SWING] = playerWhipSwing;            // each enemy only once per swing
            damageEnemy(e, WHIP_DAMAGE, WEAPON_WHIP);
        }
    }
    for (int i = 0; i < vineCount; i++)          // the whip cuts hanging vines
    {
        if (i == playerVine || vineDestroyed[i]) continue;
        for (float d = 0; d < VINE_LENGTH; d += 16)
        {
            float pointX, pointY;
            vinePoint(i, d, &pointX, &pointY);
            if (pointX > x && pointX < x + w && pointY > y && pointY < y + h)
            {
                cutVine(i);
                break;
            }
        }
    }
}

// moves one bullet; some kinds have their own way of moving
void moveBullet(float* b, float k)
{
    int kind = (int)b[B_KIND];
    if (kind == K_ROCKET)                        // homing rocket: turns towards Quinn
    {
        float dx = playerCentreX() - (b[B_X] + b[B_W] / 2);
        float dy = playerCentreY() - (b[B_Y] + b[B_H] / 2);
        float distance = sqrt(dx * dx + dy * dy);
        if (distance < 1) distance = 1;
        b[B_VX] += (dx / distance * 6.5f - b[B_VX]) * 0.04f * k;
        b[B_VY] += (dy / distance * 6.5f - b[B_VY]) * 0.04f * k;
    }
    if (kind == K_SLIME || kind == K_ENERGY)     // slime balls and energy orbs fall
        b[B_VY] += 0.5f * k;

    b[B_X] += b[B_VX] * k;
    b[B_Y] += b[B_VY] * k;

    int col = toCol(b[B_X] + b[B_W] / 2);
    int row = toRow(b[B_Y] + b[B_H]);
    if (kind == K_SLIME && b[B_VY] > 0 && isStandable(col, row))
    {
        b[B_Y] = row * CELL - b[B_H];            // slime rolls along the floor
        b[B_VY] = 0;
    }
    if (kind == K_ENERGY)
    {
        if (b[B_VY] > 0 && isStandable(col, row))
        {
            b[B_Y] = row * CELL - b[B_H];        // the energy orb jumps around
            b[B_VY] = -11;
        }
        float left = currentScreen * SCREEN_W;   // it also bounces off the screen sides
        if (b[B_X] < left)
        {
            b[B_X] = left;
            b[B_VX] = -b[B_VX];
        }
        if (b[B_X] + b[B_W] > left + SCREEN_W)
        {
            b[B_X] = left + SCREEN_W - b[B_W];
            b[B_VX] = -b[B_VX];
        }
        if (levelTime - b[B_TIME] > 3.0f)        // after 3 seconds it becomes a minion
        {
            b[B_DEAD] = 1;
            createEnemy(ENEMY_MINION, b[B_X] + b[B_W] / 2, b[B_Y] + b[B_H]);
        }
    }
}

void updateBullets(float step)
{
    float k = step * slowFactor();
    float left = currentScreen * SCREEN_W;
    float right = left + SCREEN_W;

    for (int i = 0; i < bulletCount; i++)
    {
        float* b = bullet[i];
        if (b[B_DEAD] == 1) continue;
        moveBullet(b, k);
        if (b[B_DEAD] == 1) continue;

        // DEFLECTING BULLETS: Quinn's bullets bounce back ONCE from the screen
        // walls.  After one bounce they simply fly out of the picture.
        if (b[B_OWNER] == 0 && b[B_BOUNCED] == 0)
        {
            if (b[B_VX] > 0 && b[B_X] + b[B_W] > right)
            {
                b[B_X] = right - b[B_W];
                b[B_VX] = -b[B_VX];
                b[B_BOUNCED] = 1;
            }
            else if (b[B_VX] < 0 && b[B_X] < left)
            {
                b[B_X] = left;
                b[B_VX] = -b[B_VX];
                b[B_BOUNCED] = 1;
            }
        }

        // gone: out of the picture, into a wall, or too old
        float centreX = b[B_X] + b[B_W] / 2;
        float centreY = b[B_Y] + b[B_H] / 2;
        bool gone = b[B_X] + b[B_W] < left || b[B_X] > right || b[B_Y] < 0 || b[B_Y] > SCREEN_H;
        if (b[B_KIND] != K_ENERGY && isSolidCell(toCol(centreX), toRow(centreY))) gone = true;
        if (levelTime - b[B_TIME] > 8.0f) gone = true;
        if (gone)
        {
            b[B_DEAD] = 1;
            continue;
        }

        if (b[B_OWNER] == 0)                    // Quinn's bullet: look for an enemy
        {
            for (int j = 0; j < enemyCount; j++)
            {
                float* e = enemy[j];
                if (!isHostile(e) || !enemyVisible(e)) continue;
                if (!boxesOverlap(b[B_X], b[B_Y], b[B_W], b[B_H], e[E_X], e[E_Y], e[E_W], e[E_H])) continue;
                b[B_DEAD] = 1;
                // the tribal warrior's shield blocks bullets from the front (unless he swings his bat)
                bool fromFront = (b[B_VX] > 0) != (e[E_RIGHT] == 1);
                if (e[E_TYPE] == ENEMY_TRIBAL && fromFront && e[E_STATE] == 0)
                    addExplosion(centreX, b[B_Y], false);
                else
                    damageEnemy(e, (int)b[B_DAMAGE], WEAPON_MAGNUM);
                break;
            }
        }
        else if (boxesOverlap(b[B_X], b[B_Y], b[B_W], b[B_H], playerX, playerY, playerW, playerH))
        {
            b[B_DEAD] = 1;                      // an enemy shot hits Quinn
            damagePlayer((int)b[B_DAMAGE]);
        }
    }
}

// grenade blast: hurts every enemy inside the radius and cuts vines
void explode(float x, float y)
{
    addExplosion(x, y, true);
    playSound(SND_EXPLODE);
    for (int i = 0; i < enemyCount; i++)
    {
        float* e = enemy[i];
        if (!isHostile(e)) continue;
        float dx = e[E_X] + e[E_W] / 2 - x;
        float dy = e[E_Y] + e[E_H] / 2 - y;
        if (dx * dx + dy * dy < EXPLOSION_RADIUS * EXPLOSION_RADIUS)
            damageEnemy(e, GRENADE_DAMAGE, WEAPON_GRENADE);
    }
    for (int i = 0; i < vineCount; i++)
    {
        float pointX, pointY;
        vinePoint(i, VINE_LENGTH, &pointX, &pointY);
        if (fabs(pointX - x) < EXPLOSION_RADIUS && fabs(pointY - y) < EXPLOSION_RADIUS && i != playerVine)
            cutVine(i);
    }
}

void updateGrenades(float step)
{
    float k = step * slowFactor();
    for (int i = 0; i < MAX_GRENADES; i++)
    {
        if (!grenadeActive[i]) continue;
        grenadeVY[i] += 0.45f * k;
        grenadeX[i] += grenadeVX[i] * k;
        grenadeY[i] += grenadeVY[i] * k;

        bool boom = levelTime - grenadeStartTime[i] > 2.0f || grenadeY[i] > SCREEN_H;
        int col = toCol(grenadeX[i]);
        int row = toRow(grenadeY[i] + 12);
        if (isSolidCell(col, row) || (grenadeVY[i] > 0 && isPlatformCell(col, row)) || isWaterCell(col, row))
            boom = true;
        for (int j = 0; j < enemyCount && !boom; j++)
        {
            float* e = enemy[j];
            if (isHostile(e) && enemyVisible(e) &&
                boxesOverlap(grenadeX[i] - 12, grenadeY[i] - 12, 24, 24, e[E_X], e[E_Y], e[E_W], e[E_H]))
                boom = true;
        }
        if (boom)
        {
            grenadeActive[i] = false;
            explode(grenadeX[i], grenadeY[i]);
        }
    }
}

void updateExplosions()
{
    for (int i = 0; i < MAX_EXPLOSIONS; i++)
        if (explosionActive[i] && levelTime - explosionStartTime[i] > EXPLOSION_TIME)
            explosionActive[i] = false;
}

// ============================================================================
//  SECTION 8: ENEMIES
//  Every enemy is "float* e" - a pointer to its E_FIELDS numbers, e.g.
//  e[E_X] is its x position and e[E_HP] its health.
// ============================================================================

// which flip-screen an x position belongs to
int screenOf(float x)
{
    int screen = (int)floor(x / SCREEN_W);
    if (screen < 0) screen = 0;
    return screen;
}

// a living enemy that fights Quinn (not a helper and not dying)
bool isHostile(float* e)
{
    return e[E_HELPER] == 0 && e[E_DEAD] == 0;
}

int aliveEnemies()
{
    int count = 0;
    for (int i = 0; i < enemyCount; i++)
        if (isHostile(enemy[i])) count++;
    return count;
}

bool typeAlive(int type)
{
    for (int i = 0; i < enemyCount; i++)
        if (isHostile(enemy[i]) && enemy[i][E_TYPE] == type) return true;
    return false;
}

// where each enemy type can appear
int markerKindFor(int type)
{
    if (type == ENEMY_INSECT) return MARK_AIR;
    if (type == ENEMY_FISH) return MARK_WATER;
    if (type == ENEMY_SHOOTER) return MARK_SHOOTER;
    if (type == ENEMY_RAT) return MARK_RAT;
    if (type == ENEMY_JACK) return MARK_HIGH;
    return MARK_GROUND;
}

// is a green shooter already standing on this spot?
bool shooterAlreadyAt(int markerId)
{
    for (int i = 0; i < enemyCount; i++)
    {
        float* e = enemy[i];
        if (isHostile(e) && e[E_TYPE] == ENEMY_SHOOTER && fabs(e[E_HOMEX] - markerX[markerId]) < 10 &&
            fabs(e[E_Y] + e[E_H] - markerY[markerId]) < 70)
            return true;
    }
    return false;
}

// picks a random suitable marker on one screen, -1 if there is none
int pickMarker(int kind, int screen)
{
    int list[MAX_MARKERS];
    int count = 0;
    for (int i = 0; i < markerCount; i++)
    {
        if (markerKind[i] != kind || markerScreen[i] != screen) continue;
        float dx = markerX[i] - playerCentreX();
        float dy = markerY[i] - (playerY + playerH);
        if (screen == currentScreen && dx * dx + dy * dy < 260 * 260) continue;   // not on top of Quinn
        if (kind == MARK_SHOOTER && shooterAlreadyAt(i)) continue;
        list[count] = i;
        count++;
    }
    if (count == 0) return -1;
    return list[rand() % count];
}

// makes a NEW enemy; x, y = the point under its feet (bottom-centre)
float* createEnemy(int type, float x, float y)
{
    float* e = newEnemy();
    e[E_TYPE] = type;
    e[E_W] = ENEMY_W[type];
    e[E_H] = ENEMY_H[type];
    e[E_X] = x - e[E_W] / 2;
    e[E_Y] = y - e[E_H];
    e[E_HP] = ENEMY_START_HP[type];
    e[E_MAXHP] = ENEMY_START_HP[type];
    if (playerCentreX() > x) e[E_RIGHT] = 1;
    e[E_TIMER] = levelTime + (rand() % 100) / 100.0f;
    e[E_TIMER2] = levelTime;
    e[E_BASEY] = e[E_Y];
    e[E_PHASE] = (rand() % 628) / 100.0f;
    e[E_SWING] = -1;
    e[E_HITTIME] = -10;
    e[E_HOMEX] = x;
    if (type == ENEMY_FISH)
    {
        e[E_BASEY] = y - CELL;          // top of the water surface
        e[E_Y] = e[E_BASEY] + 20;       // hidden under the water
    }
    addExplosion(x, y - e[E_H] / 2, false);   // a puff when it appears
    return e;
}

// an enemy appears at one of its spawn points on Quinn's screen
bool spawnAtMarker(int type)
{
    int m = pickMarker(markerKindFor(type), currentScreen);
    if (m < 0) m = pickMarker(MARK_GROUND, currentScreen);
    if (m < 0) return false;
    createEnemy(type, markerX[m], markerY[m]);
    return true;
}

// PHASE 1 levels: enemies come ONE AT A TIME (SPAWN_GAP seconds apart),
// at most MAX_ALIVE at once, never two of the same type together.
void updateSpawning()
{
    if (spawnNext >= spawnTotal) return;                 // every enemy has appeared
    if (aliveEnemies() >= MAX_ALIVE) return;
    if (levelTime - lastSpawnTime < SPAWN_GAP) return;

    for (int q = spawnNext; q < spawnTotal; q++)         // first enemy that can appear now
    {
        int type = spawnQueue[q];
        if (typeAlive(type)) continue;
        int m = pickMarker(markerKindFor(type), currentScreen);
        if (m < 0) continue;                             // no spawn point on this screen
        int temp = spawnQueue[spawnNext];                // keep the queue in order
        spawnQueue[spawnNext] = spawnQueue[q];
        spawnQueue[q] = temp;
        createEnemy(type, markerX[m], markerY[m]);
        spawnNext++;
        lastSpawnTime = levelTime;
        return;
    }
    if (aliveEnemies() == 0 && levelTime > messageUntil)
        showMessage("MORE ENEMIES ON OTHER SCREENS", 2);
}

// an enemy that wandered to another screen is brought back after 4 seconds
void callStragglers()
{
    for (int i = 0; i < enemyCount; i++)
    {
        float* e = enemy[i];
        if (isHostile(e) && screenOf(e[E_X] + e[E_W] / 2) == currentScreen)
        {
            exitWaitStart = levelTime;                   // someone is on this screen
            return;
        }
    }
    if (levelTime - exitWaitStart < 4.0f) return;
    for (int i = 0; i < enemyCount; i++)
    {
        float* e = enemy[i];
        if (!isHostile(e)) continue;
        int m = pickMarker(markerKindFor((int)e[E_TYPE]), currentScreen);
        if (m < 0) continue;
        e[E_DEAD] = 1;                                   // remove it here ...
        createEnemy((int)e[E_TYPE], markerX[m], markerY[m]);   // ... and make it again there
        exitWaitStart = levelTime;
        return;
    }
}

// ---------------------------------------------------------------- Level X ---
// remembers the time of a Phase 2 kill (a small circular list per type)
void logKill(int type)
{
    int t = type - ENEMY_BRUTE;
    killLog[t][killLogNext[t]] = levelTime;
    killLogNext[t] = (killLogNext[t] + 1) % KILL_LOG;
}

// how many enemies of Phase 2 type "index" were killed in the last 2 minutes
int recentKills(int index)
{
    int count = 0;
    for (int i = 0; i < KILL_LOG; i++)
        if (killLog[index][i] >= levelTime - QUOTA_TIME && killLog[index][i] <= levelTime) count++;
    return count;
}

// 2 Brutes, 3 Jacks, 3 Rats, 4 Orb Bosses and 2 Leapers in the last 2 minutes?
bool quotaReached()
{
    for (int t = 0; t < 5; t++)
        if (recentKills(t) < QUOTA[t]) return false;
    return true;
}

// PERIODIC SURGE SCALING: every SURGE_GAP seconds one enemy type (in turn)
// appears.  Every third cycle the group size of EVERY type doubles:
// 1, 1, 2, 2, 2, 4, 4, 4, 8 ...  Enemies keep coming forever.
void updateSurgeSpawner()
{
    if (levelTime < surgeNextTime) return;
    surgeNextTime = levelTime + SURGE_GAP;
    surgeCycle++;
    if (surgeCycle % 3 == 0)
    {
        for (int t = 0; t < 4; t++)
        {
            surgeCount[t] = surgeCount[t] * 2;
            if (surgeCount[t] > SURGE_MAX_COUNT) surgeCount[t] = SURGE_MAX_COUNT;
        }
    }
    int type = SURGE_TYPES[surgeTurn];
    int count = surgeCount[surgeTurn];
    surgeTurn = (surgeTurn + 1) % 4;
    int sameType = 0;                         // at most 4 of one type at the same time
    for (int i = 0; i < enemyCount; i++)
        if (isHostile(enemy[i]) && enemy[i][E_TYPE] == type) sameType++;
    for (int n = 0; n < count; n++)
    {
        if (aliveEnemies() < P2_MAX_ALIVE && sameType < 4)
            spawnAtMarker(type);
        sameType++;
    }
}

// ---------------------------------------------------------------- damage ----
// weapon = WEAPON_WHIP / WEAPON_MAGNUM / WEAPON_GRENADE, or -1 for anything else
void killEnemy(float* e, bool giveScore, int weapon)
{
    if (e[E_DEAD] == 1) return;
    e[E_DEAD] = 1;                       // deleted at the end of this frame
    int type = (int)e[E_TYPE];
    float centreX = e[E_X] + e[E_W] / 2;
    float bottom = e[E_Y] + e[E_H];
    addExplosion(centreX, bottom - e[E_H] / 2, type >= ENEMY_TANK && type <= ENEMY_SKELETON);
    if (e[E_HELPER] == 1) return;        // a helper just disappears
    enemiesRemoved++;

    // the final boss changes form: tank -> boss -> giant skeleton
    if (type == ENEMY_TANK)
    {
        createEnemy(ENEMY_BOSS, centreX, bottom);
        showMessage("THE BOSS CLIMBS OUT OF THE TANK!", 3);
    }
    if (type == ENEMY_BOSS)
    {
        createEnemy(ENEMY_SKELETON, centreX, bottom);
        showMessage("THE BOSS MUTATES INTO A GIANT SKELETON!", 3);
    }
    if (type == ENEMY_SKELETON)
    {
        bossDefeated = true;
        for (int i = 0; i < enemyCount; i++)        // the minions die with their master
            if (enemy[i][E_TYPE] == ENEMY_MINION) enemy[i][E_DEAD] = 1;
        for (int i = 0; i < bulletCount; i++)
            if (bullet[i][B_KIND] == K_ENERGY) bullet[i][B_DEAD] = 1;
    }
    if (!giveScore) return;

    score += ENEMY_SCORE[type];
    playSound(SND_KILL);
    if (type >= ENEMY_BRUTE && type <= ENEMY_LEAPER) logKill(type);
    if (currentLevel == 0) tutorialKill(weapon);

    if (weapon >= 0)                     // combat bonuses for Quinn's own kills
    {
        if (levelTime - lastKillTime < 0.5f) killStreak++;
        else killStreak = 1;
        lastKillTime = levelTime;
        if (killStreak == 2)
        {
            score += 200;
            showMessage("MULTI-KILL! 200 BONUS", 1.5f);
        }
        if (killStreak == 3)
        {
            score += 500;
            showMessage("MULTI-KILL! 500 BONUS", 1.5f);
        }
        if (!playerOnGround && !playerClimbing && playerVine < 0)
        {
            score += 350;
            showMessage("AERIAL DEFEAT! 350 BONUS", 1.5f);
        }
    }

    // drops: crawlers may leave ammo or a damage boost, any kill may leave a rewind token
    float dropX = centreX - 24;
    float dropY = bottom - 52;
    int chance = rand() % 100;
    if (type == ENEMY_CRAWLER && currentLevel != 0 && chance < 50) spawnPickup(PICKUP_AMMO, dropX, dropY, 10);
    else if (type == ENEMY_CRAWLER && currentLevel != 0 && chance < 75) spawnPickup(PICKUP_BOOST, dropX, dropY, 10);
    else if (rand() % 100 < REWIND_DROP_CHANCE) spawnPickup(PICKUP_REWIND, dropX, dropY, 10);
}

// a fish under the water cannot be seen or hit
bool enemyVisible(float* e)
{
    return !(e[E_TYPE] == ENEMY_FISH && e[E_STATE] == 0);
}

void damageEnemy(float* e, int damage, int weapon)
{
    if (e[E_DEAD] == 1 || !enemyVisible(e)) return;
    e[E_HP] -= damage;
    e[E_HITTIME] = levelTime;
    if (e[E_HP] <= 0)
        killEnemy(e, true, weapon);
}

// ---------------------------------------------------------------- moving ----
// moves an enemy sideways; returns true if it bumped into a wall
bool enemyMoveX(float* e, float dx)
{
    float newX = e[E_X] + dx;
    float pointsY[3] = { e[E_Y] + 2, e[E_Y] + e[E_H] / 2, e[E_Y] + e[E_H] - 2 };
    bool blocked = false;
    if (dx > 0)
    {
        int col = toCol(newX + e[E_W] - 0.01f);
        for (int i = 0; i < 3 && !blocked; i++)
        {
            if (isSolidCell(col, toRow(pointsY[i])))
            {
                newX = col * CELL - e[E_W];
                blocked = true;
            }
        }
    }
    else if (dx < 0)
    {
        int col = toCol(newX);
        for (int i = 0; i < 3 && !blocked; i++)
        {
            if (isSolidCell(col, toRow(pointsY[i])))
            {
                newX = (col + 1) * CELL;
                blocked = true;
            }
        }
    }
    e[E_X] = newX;
    return blocked;
}

// same gravity and landing rules as Quinn
void enemyGravity(float* e, float k)
{
    e[E_VY] += GRAVITY * k;
    if (e[E_VY] > TERMINAL_VELOCITY) e[E_VY] = TERMINAL_VELOCITY;
    float oldBottom = e[E_Y] + e[E_H];
    float newY = e[E_Y] + e[E_VY] * k;
    float pointsX[3] = { e[E_X] + 4, e[E_X] + e[E_W] / 2, e[E_X] + e[E_W] - 4 };
    e[E_GROUND] = 0;
    if (e[E_VY] > 0)
    {
        int row = toRow(newY + e[E_H]);
        for (int i = 0; i < 3; i++)
        {
            int col = toCol(pointsX[i]);
            if (isSolidCell(col, row) || (isPlatformCell(col, row) && oldBottom <= row * CELL + 0.5f))
            {
                newY = row * CELL - e[E_H];
                e[E_VY] = 0;
                e[E_GROUND] = 1;
                break;
            }
        }
    }
    else if (e[E_VY] < 0)
    {
        int row = toRow(newY);
        for (int i = 0; i < 3; i++)
        {
            if (isSolidCell(toCol(pointsX[i]), row))
            {
                newY = (row + 1) * CELL;
                e[E_VY] = 0;
                break;
            }
        }
    }
    e[E_Y] = newY;
}

// is there ground in front of the enemy's feet? (dir = 1 right, -1 left)
bool groundAhead(float* e, int dir)
{
    float frontX = e[E_X] - 4;
    if (dir > 0) frontX = e[E_X] + e[E_W] + 4;
    return isStandable(toCol(frontX), toRow(e[E_Y] + e[E_H] + 2));
}

// is there ground within 4 cells below a point? (checked before jumping)
bool landingExists(float x, float feetY)
{
    for (int r = 0; r < 4; r++)
        if (isStandable(toCol(x), toRow(feetY) + r)) return true;
    return false;
}

// 1 when the enemy looks right, -1 when it looks left
int facing(float* e)
{
    if (e[E_RIGHT] == 1) return 1;
    return -1;
}

// turn towards the target (dx = target x - enemy x)
void faceTarget(float* e, float dx)
{
    if (dx > 0) e[E_RIGHT] = 1;
    else e[E_RIGHT] = 0;
}

// walk forward, turn around at edges and walls
void enemyWalk(float* e, float speed, float k)
{
    if (e[E_GROUND] == 1 && !groundAhead(e, facing(e)))
    {
        e[E_RIGHT] = 1 - e[E_RIGHT];
        return;
    }
    if (enemyMoveX(e, facing(e) * speed * k))
        e[E_RIGHT] = 1 - e[E_RIGHT];
}

// the closest enemy that a helper should attack (0 = none)
float* nearestHostile(float* helper)
{
    float* best = 0;
    float bestDistance = 100000;
    for (int i = 0; i < enemyCount; i++)
    {
        float* e = enemy[i];
        if (!isHostile(e) || !enemyVisible(e)) continue;
        float distance = fabs(e[E_X] - helper[E_X]) + fabs(e[E_Y] - helper[E_Y]);
        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = e;
        }
    }
    return best;
}

// an enemy attack covers the box (x, y, w, h): a normal enemy hurts Quinn,
// a helper hurts the enemies inside the box (at most twice a second)
void enemyHitBox(float* e, float x, float y, float w, float h, int damage)
{
    if (e[E_HELPER] == 0)
    {
        if (boxesOverlap(x, y, w, h, playerX, playerY, playerW, playerH))
            damagePlayer(damage);
        return;
    }
    if (levelTime - e[E_ATTACK] < 0.5f) return;
    for (int i = 0; i < enemyCount; i++)
    {
        float* other = enemy[i];
        if (isHostile(other) && enemyVisible(other) && boxesOverlap(x, y, w, h, other[E_X], other[E_Y], other[E_W], other[E_H]))
        {
            damageEnemy(other, damage, -1);
            e[E_ATTACK] = levelTime;
        }
    }
}

// the three orange orbs that circle above an Orb Boss's head
void orbRingPoint(float* e, int i, float* x, float* y)
{
    float angle = levelTime * 3 + i * 2.094f;
    *x = e[E_X] + e[E_W] / 2 + cos(angle) * 52;
    *y = e[E_Y] + 4 + sin(angle) * 16;
}

// ------------------------------------------------------- Phase 1 enemies ---
void updatePhase1Enemy(float* e, float k, float dx, float dy, bool sameScreen)
{
    int type = (int)e[E_TYPE];
    float centreX = e[E_X] + e[E_W] / 2;
    float centreY = e[E_Y] + e[E_H] / 2;
    float now = levelTime;
    int owner = 1;                        // a helper's shots hurt enemies instead of Quinn
    if (e[E_HELPER] == 1) owner = 0;

    if (type == ENEMY_CRAWLER)            // crawls along platforms
    {
        enemyGravity(e, k);
        enemyWalk(e, 1.6f, k);
    }
    else if (type == ENEMY_JUMPER)        // keeps bouncing towards Quinn
    {
        if (e[E_GROUND] == 1)
        {
            e[E_VX] = 0;
            if (now - e[E_TIMER] > 0.9f)
            {
                if (sameScreen) faceTarget(e, dx);
                if (!landingExists(centreX + facing(e) * 120, e[E_Y] + e[E_H]))
                    e[E_RIGHT] = 1 - e[E_RIGHT];          // do not jump into a pit
                e[E_VX] = facing(e) * 3.5f;
                e[E_VY] = -13;
                e[E_GROUND] = 0;
                e[E_TIMER] = now;
            }
        }
        if (enemyMoveX(e, e[E_VX] * k)) e[E_VX] = 0;
        enemyGravity(e, k);
    }
    else if (type == ENEMY_INSECT)        // flies over gaps on a wavy path
    {
        if (sameScreen)
        {
            faceTarget(e, dx);
            float targetY = centreY + dy - 54;            // a little above its target
            if (e[E_BASEY] < targetY) e[E_BASEY] += 0.8f * k;
            else e[E_BASEY] -= 0.8f * k;
        }
        else
        {
            int homeScreen = screenOf(e[E_HOMEX]);
            if (centreX < homeScreen * SCREEN_W + 40) e[E_RIGHT] = 1;
            if (centreX > (homeScreen + 1) * SCREEN_W - 40) e[E_RIGHT] = 0;
        }
        e[E_X] += facing(e) * 2.3f * k;
        if (e[E_BASEY] < 80) e[E_BASEY] = 80;
        if (e[E_BASEY] > SCREEN_H - 200) e[E_BASEY] = SCREEN_H - 200;
        e[E_Y] = e[E_BASEY] + 30 * sin(now * 4 + e[E_PHASE]);
    }
    else if (type == ENEMY_LEOPARD)       // sprints at Quinn and leaps (state 1 = leaping)
    {
        enemyGravity(e, k);
        if (e[E_STATE] == 1)
        {
            enemyMoveX(e, e[E_VX] * k);
            if (e[E_GROUND] == 1) e[E_STATE] = 0;
        }
        else if (sameScreen && fabs(dy) < 120)
        {
            faceTarget(e, dx);
            if (fabs(dx) < 230 && e[E_GROUND] == 1 && now - e[E_TIMER] > 1.5f &&
                landingExists(centreX + facing(e) * 140, e[E_Y] + e[E_H]))
            {
                e[E_STATE] = 1;
                e[E_VY] = -9;
                e[E_VX] = facing(e) * 8;
                e[E_TIMER] = now;
            }
            else if (e[E_GROUND] == 1 && groundAhead(e, facing(e)))
                enemyMoveX(e, facing(e) * 5.5f * k);
        }
        else
            enemyWalk(e, 1.5f, k);
    }
    else if (type == ENEMY_SHOOTER)       // stands still and fires low bolts
    {
        enemyGravity(e, k);
        if (sameScreen)
        {
            faceTarget(e, dx);
            if (now - e[E_TIMER] > 2.2f)
            {
                if (e[E_RIGHT] == 1) spawnBullet(e[E_X] + e[E_W], e[E_Y] + e[E_H] - 34, 7, 0, owner, 10, K_BOLT);
                else spawnBullet(e[E_X] - 30, e[E_Y] + e[E_H] - 34, -7, 0, owner, 10, K_BOLT);
                e[E_TIMER] = now;
            }
        }
    }
    else if (type == ENEMY_TRIBAL)        // shield, and a bat swing when close (state 1)
    {
        enemyGravity(e, k);
        if (e[E_STATE] == 1)
        {
            if (e[E_FLAG] == 0 && now - e[E_TIMER2] > 0.3f)
            {
                e[E_FLAG] = 1;
                float hitX = e[E_X] - 60;
                if (e[E_RIGHT] == 1) hitX = e[E_X] + e[E_W];
                enemyHitBox(e, hitX, e[E_Y], 60, e[E_H], 20);
            }
            if (now - e[E_TIMER2] > 0.7f) e[E_STATE] = 0;
        }
        else if (sameScreen && fabs(dy) < 120)
        {
            faceTarget(e, dx);
            if (fabs(dx) < 80 && now - e[E_TIMER2] > 1.2f)
            {
                e[E_STATE] = 1;
                e[E_TIMER2] = now;
                e[E_FLAG] = 0;
            }
            else if (fabs(dx) > 40)
                enemyWalk(e, 2.2f, k);
        }
        else
            enemyWalk(e, 1.2f, k);
    }
    else if (type == ENEMY_FISH)          // jumps out of the water and spits a fireball
    {
        if (e[E_STATE] == 0)              // hiding under water
        {
            e[E_Y] = e[E_BASEY] + 20;
            if (now - e[E_TIMER] > 2.0f + e[E_PHASE] / 3.0f)
            {
                e[E_STATE] = 1;
                e[E_X] = e[E_HOMEX] - e[E_W] / 2;
                e[E_Y] = e[E_BASEY] - e[E_H] / 2;
                e[E_VY] = -15;
                e[E_FLAG] = 0;
                faceTarget(e, dx);
            }
        }
        else                              // in the air
        {
            e[E_VY] += 0.45f * k;
            e[E_Y] += e[E_VY] * k;
            if (e[E_VY] > 0 && e[E_FLAG] == 0)
            {
                e[E_FLAG] = 1;
                float distance = sqrt(dx * dx + dy * dy);
                if (distance < 1) distance = 1;
                if (sameScreen) spawnBullet(centreX, centreY, dx / distance * 6, dy / distance * 6, owner, 15, K_FIREBALL);
            }
            if (e[E_VY] > 0 && e[E_Y] > e[E_BASEY] + 10)
            {
                e[E_STATE] = 0;
                e[E_TIMER] = now;
            }
        }
    }
}

// ------------------------------------------------------- Phase 2 enemies ---
void updatePhase2Enemy(float* e, float k, float dx, float dy, bool sameScreen)
{
    int type = (int)e[E_TYPE];
    float now = levelTime;
    enemyGravity(e, k);

    if (type == ENEMY_BRUTE)
    {
        // leaps up onto roofs and ledges and fires at the top of every jump
        if (e[E_GROUND] == 1)
        {
            if (sameScreen) faceTarget(e, dx);
            if (fabs(dx) > 120) enemyWalk(e, 1.6f, k);
            if (now - e[E_TIMER] > 2.4f)
            {
                e[E_VY] = -19;                    // a huge jump (about 3.5 cells)
                e[E_VX] = facing(e) * 2.0f;
                e[E_FLAG] = 0;
                e[E_TIMER] = now;
            }
        }
        else
        {
            enemyMoveX(e, e[E_VX] * k);
            if (e[E_VY] >= 0 && e[E_FLAG] == 0)  // reached the top of the jump: fire!
            {
                e[E_FLAG] = 1;
                if (sameScreen) aimBullet(e, 8, 12, K_BRUTE);
            }
        }
    }
    else if (type == ENEMY_JACK)
    {
        // crawls and drifts along its platform; drops onto Quinn when he is right below
        if (e[E_STATE] == 0)
        {
            if (sameScreen && fabs(dx) > 30)
                faceTarget(e, dx);                       // drifts towards Quinn ...
            else if (now - e[E_TIMER2] > 3.0f + e[E_PHASE])
            {
                e[E_RIGHT] = 1 - e[E_RIGHT];             // ... or just wanders around
                e[E_TIMER2] = now;
            }
            enemyWalk(e, 1.4f, k);
            bool quinnBelow = dy > e[E_H] / 2 && fabs(dx) < 50;
            int col = toCol(e[E_X] + e[E_W] / 2);
            int row = toRow(e[E_Y] + e[E_H] + 1);
            if (sameScreen && quinnBelow && e[E_GROUND] == 1 && now - e[E_TIMER] > 1.5f && !isSolidCell(col, row))
            {
                e[E_STATE] = 1;                  // drop through the thin girder
                e[E_Y] += 6;
                e[E_TIMER] = now;
            }
        }
        else if (e[E_GROUND] == 1 && now - e[E_TIMER] > 0.3f)
        {
            e[E_STATE] = 0;                      // landed
            e[E_TIMER] = now;
        }
    }
    else if (type == ENEMY_RAT)
    {
        // darts around, hops, and rolls slime balls at Quinn every 3 seconds
        if (sameScreen && fabs(dx) > 60) faceTarget(e, dx);
        enemyWalk(e, 4.0f, k);
        if (e[E_GROUND] == 1 && now - e[E_TIMER] > 1.2f + e[E_PHASE] / 5)
        {
            e[E_VY] = -9;
            e[E_TIMER] = now;
        }
        if (sameScreen && now - e[E_TIMER2] > 3.0f)
        {
            e[E_TIMER2] = now;
            float ballX = e[E_X] - KIND_W[K_SLIME];
            if (e[E_RIGHT] == 1) ballX = e[E_X] + e[E_W];
            spawnBullet(ballX, e[E_Y] + e[E_H] - KIND_H[K_SLIME], facing(e) * 5.0f, 0, 1, 10, K_SLIME);
        }
    }
    else if (type == ENEMY_ORB)
    {
        // heavy and slow; its energy ring hurts, and it throws an orb every 7 seconds
        if (sameScreen)
        {
            faceTarget(e, dx);
            if (fabs(dx) > 90 && e[E_GROUND] == 1 && groundAhead(e, facing(e)))
                enemyMoveX(e, facing(e) * 1.1f * k);
            if (now - e[E_TIMER2] > 7.0f)
            {
                e[E_TIMER2] = now;
                aimBullet(e, 6, 15, K_ORB);
            }
        }
        else
            enemyWalk(e, 1.0f, k);
        for (int i = 0; i < 3; i++)
        {
            float ringX, ringY;
            orbRingPoint(e, i, &ringX, &ringY);
            enemyHitBox(e, ringX - 14, ringY - 14, 28, 28, 10);
        }
    }
    else if (type == ENEMY_LEAPER)
    {
        // crouches for a moment, then launches itself straight at Quinn
        if (e[E_STATE] == 0)
        {
            if (sameScreen) faceTarget(e, dx);
            if (sameScreen && e[E_GROUND] == 1 && now - e[E_TIMER] > 1.8f)
            {
                e[E_STATE] = 1;
                e[E_TIMER2] = now;
            }
            else if (!sameScreen)
                enemyWalk(e, 1.5f, k);
        }
        else if (e[E_STATE] == 1)
        {
            if (now - e[E_TIMER2] > 0.35f)
            {
                float t = 26;                   // frames to reach Quinn: very fast
                e[E_VX] = dx / t;
                e[E_VY] = (dy - 0.5f * GRAVITY * t * t) / t;
                if (e[E_VX] > 15) e[E_VX] = 15;
                if (e[E_VX] < -15) e[E_VX] = -15;
                if (e[E_VY] < -22) e[E_VY] = -22;
                if (e[E_VY] > -4) e[E_VY] = -4;
                e[E_STATE] = 2;
            }
        }
        else
        {
            enemyMoveX(e, e[E_VX] * k);
            if (e[E_GROUND] == 1)
            {
                e[E_STATE] = 0;
                e[E_VX] = 0;
                e[E_TIMER] = now;
            }
        }
    }
}

// --------------------------------------------------------- the final boss --
void updateBossEnemy(float* e, float k, float dx)
{
    int type = (int)e[E_TYPE];
    float now = levelTime;
    float centreX = e[E_X] + e[E_W] / 2;
    float arenaLeft = currentScreen * SCREEN_W + 20;
    float arenaRight = arenaLeft + SCREEN_W - 40;
    enemyGravity(e, k);

    if (type == ENEMY_TANK)
    {
        // drives left and right, stops, and fires three cannon shells
        faceTarget(e, dx);                       // the cannon points at Quinn
        if (e[E_STATE] == 0)
        {
            if (e[E_VX] == 0) e[E_VX] = -2;
            enemyMoveX(e, e[E_VX] * k);
            if (e[E_X] < arenaLeft) e[E_VX] = 2;
            if (e[E_X] + e[E_W] > arenaRight) e[E_VX] = -2;
            if (now - e[E_TIMER] > 2.5f)
            {
                e[E_STATE] = 1;
                e[E_FLAG] = 0;                   // shells fired so far
            }
        }
        else
        {
            if (now - e[E_TIMER2] > 0.45f && e[E_FLAG] < 3)
            {
                float cannonX = centreX - 130 - KIND_W[K_SHELL];
                if (e[E_RIGHT] == 1) cannonX = centreX + 130;
                float cannonY = e[E_Y] + 20;
                float aimX = playerCentreX() - cannonX;
                float aimY = playerCentreY() - cannonY;
                float distance = sqrt(aimX * aimX + aimY * aimY);
                if (distance < 1) distance = 1;
                spawnBullet(cannonX, cannonY, aimX / distance * 8, aimY / distance * 8, 1, 15, K_SHELL);
                playSound(SND_SHOT);
                e[E_FLAG] += 1;
                e[E_TIMER2] = now;
            }
            if (e[E_FLAG] >= 3 && now - e[E_TIMER2] > 0.6f)
            {
                e[E_STATE] = 0;
                e[E_TIMER] = now;
            }
        }
    }
    else if (type == ENEMY_BOSS)
    {
        // EXPONENTIAL dashes: the speed is multiplied by 1.07 every frame
        if (e[E_STATE] == 0)                     // short rest, looking at Quinn
        {
            faceTarget(e, dx);
            if (now - e[E_TIMER] > 1.0f)
            {
                e[E_STATE] = 1;
                e[E_VX] = facing(e) * 0.6f;
            }
        }
        else
        {
            e[E_VX] = e[E_VX] * (1.0f + 0.07f * k);
            if (e[E_VX] > 24) e[E_VX] = 24;
            if (e[E_VX] < -24) e[E_VX] = -24;
            bool wall = enemyMoveX(e, e[E_VX] * k);
            if (wall || e[E_X] < arenaLeft || e[E_X] + e[E_W] > arenaRight)
            {
                if (e[E_X] < arenaLeft) e[E_X] = arenaLeft;
                if (e[E_X] + e[E_W] > arenaRight) e[E_X] = arenaRight - e[E_W];
                e[E_STATE] = 0;
                e[E_VX] = 0;
                e[E_TIMER] = now;
            }
        }
        if (now - e[E_TIMER2] > 2.2f)            // a homing rocket that follows Quinn
        {
            e[E_TIMER2] = now;
            spawnBullet(centreX, e[E_Y] + 20, facing(e) * 4.0f, -3, 1, 15, K_ROCKET);
        }
    }
    else if (type == ENEMY_SKELETON)
    {
        // walks, then jumps and STOMPS where Quinn is standing
        if (e[E_STATE] == 0)
        {
            faceTarget(e, dx);
            if (fabs(dx) > 60) enemyMoveX(e, facing(e) * 1.3f * k);
            if (e[E_GROUND] == 1 && now - e[E_TIMER] > 2.6f)
            {
                e[E_VY] = -18;
                e[E_VX] = dx / 45;               // lands near Quinn after about 45 frames
                if (e[E_VX] > 12) e[E_VX] = 12;
                if (e[E_VX] < -12) e[E_VX] = -12;
                e[E_STATE] = 1;
            }
        }
        else
        {
            enemyMoveX(e, e[E_VX] * k);
            if (e[E_GROUND] == 1 && e[E_VY] == 0)
            {
                e[E_STATE] = 0;                  // STOMP: the floor shakes
                e[E_VX] = 0;
                e[E_TIMER] = now;
                addExplosion(e[E_X], e[E_Y] + e[E_H] - 20, false);
                addExplosion(e[E_X] + e[E_W], e[E_Y] + e[E_H] - 20, false);
                playSound(SND_EXPLODE);
                if (playerOnGround && fabs(dx) < 280) damagePlayer(25);
            }
        }
        // at 20% health it releases 4 orbs of energy (only once)
        if (e[E_HP] <= e[E_MAXHP] / 5 && e[E_FLAG] == 0)
        {
            e[E_FLAG] = 1;
            showMessage("THE SKELETON RELEASES ORBS OF ENERGY!", 2.5f);
            float speeds[4] = { -7, -3, 3, 7 };
            for (int i = 0; i < 4; i++)
                spawnBullet(centreX - 20, e[E_Y] + 40, speeds[i], -9 - i, 1, 10, K_ENERGY);
        }
    }
    else                                         // ENEMY_MINION: a mini skeleton
    {
        faceTarget(e, dx);
        if (fabs(dx) > 10) enemyMoveX(e, facing(e) * 2.4f * k);
        if (e[E_GROUND] == 1 && now - e[E_TIMER] > 1.4f)
        {
            e[E_VY] = -10;
            e[E_TIMER] = now;
        }
    }
}

// the behaviour of one enemy for one frame
void updateEnemy(float* e, float step)
{
    float k = step * slowFactor();
    int type = (int)e[E_TYPE];
    float centreX = e[E_X] + e[E_W] / 2;
    bool sameScreen = screenOf(centreX) == currentScreen;
    float targetX = playerCentreX();          // normal enemies hunt Quinn
    float targetY = playerCentreY();

    if (e[E_HELPER] == 1)                     // a helper hunts the nearest enemy
    {
        if (!sameScreen)                      // and always stays next to Quinn
        {
            e[E_X] = playerX - e[E_W] - 20;
            if (e[E_X] < currentScreen * SCREEN_W) e[E_X] = playerX + playerW + 20;
            e[E_Y] = playerY + playerH - e[E_H];
            e[E_BASEY] = e[E_Y];
            e[E_VX] = 0;
            e[E_VY] = 0;
            centreX = e[E_X] + e[E_W] / 2;
            sameScreen = true;
        }
        float* target = nearestHostile(e);
        if (target != 0)
        {
            targetX = target[E_X] + target[E_W] / 2;
            targetY = target[E_Y] + target[E_H] / 2;
        }
    }
    float dx = targetX - centreX;
    float dy = targetY - (e[E_Y] + e[E_H] / 2);

    if (type <= ENEMY_FISH) updatePhase1Enemy(e, k, dx, dy, sameScreen);
    else if (type <= ENEMY_LEAPER) updatePhase2Enemy(e, k, dx, dy, sameScreen);
    else updateBossEnemy(e, k, dx);
    if (e[E_DEAD] == 1) return;

    // keep inside the level
    if (e[E_X] < 0)
    {
        e[E_X] = 0;
        e[E_RIGHT] = 1;
    }
    if (e[E_X] > levelCols * CELL - e[E_W])
    {
        e[E_X] = levelCols * CELL - e[E_W];
        e[E_RIGHT] = 0;
    }
    // fell into a pit or into the water (no points)
    bool canSwimOrFly = type == ENEMY_FISH || type == ENEMY_INSECT;
    bool inWater = !canSwimOrFly && isWaterCell(toCol(e[E_X] + e[E_W] / 2), toRow(e[E_Y] + e[E_H] - 10));
    if (e[E_Y] > SCREEN_H || inWater)
    {
        killEnemy(e, false, -1);
        return;
    }
    // touching Quinn hurts him (a helper bites enemies instead)
    if (enemyVisible(e))
        enemyHitBox(e, e[E_X] + 6, e[E_Y] + 6, e[E_W] - 12, e[E_H] - 12, ENEMY_TOUCH_DAMAGE[type]);
}

void updateEnemies(float step)
{
    for (int i = 0; i < enemyCount; i++)
    {
        if (enemy[i][E_DEAD] == 0)
            updateEnemy(enemy[i], step);
        if (gameState != STATE_PLAYING) return;
    }
}

// ============================================================================
//  SECTION 9: PICK-UPS, TRAINING LEVEL, LEVEL END AND ONE GAME FRAME
// ============================================================================
void spawnPickup(int type, float x, float y, float lifeTime)
{
    for (int i = 0; i < MAX_PICKUPS; i++)
    {
        if (!pickupActive[i])
        {
            pickupActive[i] = true;
            pickupType[i] = type;
            pickupX[i] = x;
            pickupY[i] = y;
            pickupSpawnTime[i] = levelTime;
            pickupLifeTime[i] = lifeTime;
            return;
        }
    }
}

// health regeneration appears at a random free place on the current screen
void spawnHealthRegen()
{
    for (int tries = 0; tries < 60; tries++)
    {
        int col = currentScreen * SCREEN_COLS + 1 + rand() % (SCREEN_COLS - 2);
        int row = 2 + rand() % (ROWS - 3);
        if (tileAt(col, row) == '.' && tileAt(col, row - 1) == '.' && isStandable(col, row + 1))
        {
            spawnPickup(PICKUP_HEALTH, col * CELL + 8, row * CELL + 16, HEALTH_LIFETIME);
            return;
        }
    }
}

void collectPickup(int id)
{
    pickupActive[id] = false;
    playSound(SND_PICKUP);
    int type = pickupType[id];
    if (type == PICKUP_AMMO)
    {
        playerBullets += AMMO_PICKUP_BULLETS;
        playerGrenades += AMMO_PICKUP_GRENADES;
        if (playerBullets > 30) playerBullets = 30;
        if (playerGrenades > 9) playerGrenades = 9;
        showMessage("AMMO - 5 BULLETS AND 1 GRENADE", 2);
    }
    else if (type == PICKUP_BOOST)
    {
        boostUntil = levelTime + BOOST_TIME;
        showMessage("MAGNUM DAMAGE X2", 2);
    }
    else if (type == PICKUP_HEALTH)
    {
        playerHealth += HEALTH_RESTORE;
        if (playerHealth > MAX_HEALTH)
        {
            playerCarryHP += playerHealth - MAX_HEALTH;       // saved for the next life
            if (playerCarryHP > 200) playerCarryHP = 200;
            playerHealth = MAX_HEALTH;
        }
        shieldUntil = levelTime + SHIELD_TIME;
        showMessage("HEALTH 100 - DAMAGE 75 PERCENT LESS", 2);
    }
    else if (type == PICKUP_TIME)
    {
        slowUntil = levelTime + TIME_DILATION_TIME;
        showMessage("TIME DILATION!", 2);
    }
    else if (type == PICKUP_DJUMP)
    {
        doubleJumpUntil = levelTime + DOUBLE_JUMP_TIME;
        playerUsedDoubleJump = false;
        showMessage("DOUBLE JUMP!", 2);
    }
    else if (type == PICKUP_REWIND)
    {
        rewindTokens++;
        showMessage("REWIND TOKEN - PRESS R TO TURN BACK TIME", 2.5f);
    }
}

void updatePickups()
{
    if (levelTime - lastHealthSpawn >= HEALTH_SPAWN_INTERVAL)   // a new one every 25 s
    {
        lastHealthSpawn = levelTime;
        spawnHealthRegen();
    }
    for (int i = 0; i < MAX_PICKUPS; i++)
    {
        if (!pickupActive[i]) continue;
        if (pickupLifeTime[i] > 0 && levelTime - pickupSpawnTime[i] > pickupLifeTime[i])
        {
            pickupActive[i] = false;        // not collected in time
            continue;
        }
        if (boxesOverlap(playerX, playerY, playerW, playerH, pickupX[i], pickupY[i], 48, 48))
            collectPickup(i);
    }
}

// ------------------------------------------------------- Level 0 training --
// Gates 4, 5 and 6 open only after a kill with the right weapon
void tutorialKill(int weapon)
{
    if (tutorialStep < 3 || tutorialStep > 5) return;
    lastSpawnTime = levelTime;              // a short pause before the next mutant
    int needed = tutorialStep - 3;          // 0 = whip, 1 = magnum, 2 = grenade
    char text[TEXT_SIZE];
    if (weapon == needed)
    {
        tutorialStep++;
        showMessage("WELL DONE - THE GATE IS OPEN", 2);
        return;
    }
    textCopy(text, "TRY AGAIN WITH THE ");
    textAdd(text, WEAPON_NAME[needed]);
    showMessage(text, 2.5f);
}

// Gates 1, 2 and 3 open when Quinn jumps, crawls and climbs
void updateTutorial()
{
    if (tutorialStep == 0 && !playerOnGround && playerVY < 0 && !playerClimbing)
    {
        tutorialStep = 1;
        showMessage("GATE 1 OPEN - NICE JUMP!", 2);
    }
    if (tutorialStep == 1 && playerCrouching && playerVX != 0)
    {
        tutorialStep = 2;
        showMessage("GATE 2 OPEN - CRAWL THROUGH THE TUNNEL", 2);
    }
    if (tutorialStep == 2 && playerClimbing && playerY + playerH < 7 * CELL)
    {
        tutorialStep = 3;
        showMessage("GATE 3 OPEN - TIME TO FIGHT", 2);
    }
    // one training mutant at a time behind the weapon gates
    if (tutorialStep >= 3 && tutorialStep <= 5 && currentScreen == 2 && aliveEnemies() == 0 &&
        levelTime - lastSpawnTime > 1.5f)
    {
        createEnemy(ENEMY_CRAWLER, TUTOR_SPAWN_X[tutorialStep - 3], 13 * CELL);
        lastSpawnTime = levelTime;
    }
    if (playerBullets < 2) playerBullets = MAGNUM_START_AMMO;     // free ammo while training
    if (playerGrenades < 1) playerGrenades = GRENADE_START_AMMO;
}

// called when a level is won
void finishLevel()
{
    levelFinishTime = levelTime;
    const int CLEAR_BONUS[LEVEL_COUNT] = { 0, 1000, 1500, 2000, 2500, 5000 };
    levelBonus = CLEAR_BONUS[currentLevel];       // Level X 2500, killing the boss 5000
    speedBonus = 0;
    extraBonus = 0;
    float t = levelTime;
    if (currentLevel == 1)
    {
        if (t < 30) speedBonus = 1200;
        else if (t < 45) speedBonus = 1000;
        else if (t < 60) speedBonus = 500;
    }
    if (currentLevel == 3 && gameStartLevel <= 1 && !playerDiedInGame)
        extraBonus = 5000;                        // Phase 1: levels 1 to 3 without dying
    if (currentLevel == LEVEL_X)
    {
        if (t < 75) speedBonus = 2500;
        else if (t < 90) speedBonus = 2000;
        else if (t < 120) speedBonus = 1500;
        clearedLevelX = true;
    }
    if (currentLevel == LEVEL_BOSS)
    {
        if (t < 90) speedBonus = 3000;
        else if (t < 120) speedBonus = 2700;
        else if (t < 150) speedBonus = 2500;
        if (clearedLevelX && !playerDiedP2) extraBonus += 8000;    // both levels without dying
        if (clearedLevelX && !playerHurtP2) extraBonus += 10000;   // both levels without damage
    }
    score += levelBonus + speedBonus + extraBonus;

    playSound(SND_PICKUP);
    stateStartTime = realTime;
    clearEnemies();                               // free the memory of this level
    clearBullets();
    if (currentLevel == LEVEL_BOSS)
    {
        gameState = STATE_VICTORY;
        gameWon = true;
        deleteAutosave();
    }
    else
        gameState = STATE_LEVEL_COMPLETE;
}

// everything that happens in one frame of play (dt = seconds since last frame)
void updateGame(float dt)
{
    float step = dt * 60.0f;       // 1.0 when the game runs at 60 frames per second
    levelTime += dt;

    selectWeapons();
    updatePlayer(step);
    if (gameState != STATE_PLAYING) return;
    checkElectricBars();
    useWeapon();
    updateWhip();
    updateBullets(step);
    updateGrenades(step);
    updateExplosions();
    updateCrumbles();
    updateVines();

    // flip-screen camera: the screen changes when Quinn crosses its edge
    int screen = screenOf(playerCentreX());
    if (screen >= screenCount) screen = screenCount - 1;
    currentScreen = screen;

    if (currentLevel == 0) updateTutorial();
    else if (currentLevel <= 3)
    {
        updateSpawning();
        callStragglers();
    }
    else if (currentLevel == LEVEL_X) updateSurgeSpawner();
    updateEnemies(step);
    removeDeadEnemies();                       // delete the enemies that died this frame
    removeDeadBullets();
    if (gameState != STATE_PLAYING) return;
    updatePickups();

    // how each level is won
    bool atExit = exitX > 0 && boxesOverlap(playerX, playerY, playerW, playerH, exitX, exitY, CELL, CELL);
    if (currentLevel == 0 && atExit)
    {
        finishLevel();
        return;
    }
    if (currentLevel >= 1 && currentLevel <= 3 && atExit)
    {
        if (enemiesRemoved >= spawnTotal)
        {
            finishLevel();
            return;
        }
        if (levelTime > messageUntil)
        {
            char text[TEXT_SIZE];
            textCopy(text, "DEFEAT ALL ENEMIES - ");
            textAddNumber(text, spawnTotal - enemiesRemoved, 1);
            textAdd(text, " LEFT");
            showMessage(text, 1.5f);
        }
    }
    if ((currentLevel == LEVEL_X && quotaReached()) || (currentLevel == LEVEL_BOSS && bossDefeated))
    {
        finishLevel();
        return;
    }

    // REWIND: a token turns back the last 10 seconds
    if (keyPressedNow(KEY_REWIND))
    {
        if (rewindTokens <= 0) showMessage("NO REWIND TOKENS", 1.5f);
        else if (snapCount > 0)
        {
            rewindTokens--;
            rewindLeft = REWIND_FRAMES;
            gameState = STATE_REWIND;
            return;
        }
    }
    pushSnapshot();
}

// ============================================================================
//  SECTION 10: REWIND, SAVE / LOAD, LEADERBOARD AND CHEATS
// ============================================================================

// puts this frame on top of the rewind stack (when it is full, the oldest
// snapshot is overwritten because snapTop wraps around to 0)
void pushSnapshot()
{
    float* s = snapshot[snapTop];             // a pointer to one row of the 2D array
    s[0] = playerX;
    s[1] = playerY;
    s[2] = playerVX;
    s[3] = playerVY;
    s[4] = playerHealth;
    s[5] = playerFacingRight;
    s[6] = playerCrouching;
    s[7] = playerH;
    s[8] = playerOnGround;
    s[9] = playerClimbing;
    s[10] = playerVine;
    s[11] = levelTime;
    int enemies = enemyCount;
    if (enemies > SNAP_ENEMIES) enemies = SNAP_ENEMIES;
    int bullets = bulletCount;
    if (bullets > SNAP_BULLETS) bullets = SNAP_BULLETS;
    s[12] = enemies;
    s[13] = bullets;
    s[14] = score;                            // score, lives and the enemy counters go back too,
    s[15] = playerLives;                      // so a kill cannot be counted twice
    s[16] = spawnNext;
    s[17] = enemiesRemoved;
    for (int i = 0; i < enemies; i++)
        for (int f = 0; f < E_FIELDS; f++)
            s[SNAP_PLAYER + i * E_FIELDS + f] = enemy[i][f];
    for (int i = 0; i < bullets; i++)
        for (int f = 0; f < B_FIELDS; f++)
            s[SNAP_PLAYER + SNAP_ENEMIES * E_FIELDS + i * B_FIELDS + f] = bullet[i][f];

    snapTop = (snapTop + 1) % REWIND_FRAMES;
    if (snapCount < REWIND_FRAMES) snapCount++;
}

// takes the NEWEST snapshot off the stack and puts the game back to it
void popSnapshot()
{
    if (snapCount == 0) return;
    snapTop = (snapTop + REWIND_FRAMES - 1) % REWIND_FRAMES;
    snapCount--;
    float* s = snapshot[snapTop];
    playerX = s[0];
    playerY = s[1];
    playerVX = s[2];
    playerVY = s[3];
    playerHealth = (int)s[4];
    playerFacingRight = s[5] == 1;
    playerCrouching = s[6] == 1;
    playerH = (int)s[7];
    playerOnGround = s[8] == 1;
    playerClimbing = s[9] == 1;
    playerVine = (int)s[10];
    levelTime = s[11];
    score = (int)s[14];
    playerLives = (int)s[15];
    spawnNext = (int)s[16];
    enemiesRemoved = (int)s[17];

    clearEnemies();                           // rebuild the dynamic lists of that moment
    clearBullets();
    for (int i = 0; i < (int)s[12]; i++)
    {
        float* e = newEnemy();
        for (int f = 0; f < E_FIELDS; f++)
            e[f] = s[SNAP_PLAYER + i * E_FIELDS + f];
    }
    for (int i = 0; i < (int)s[13]; i++)
    {
        float* b = newBullet();
        for (int f = 0; f < B_FIELDS; f++)
            b[f] = s[SNAP_PLAYER + SNAP_ENEMIES * E_FIELDS + i * B_FIELDS + f];
    }
    currentScreen = screenOf(playerCentreX());
    if (currentScreen >= screenCount) currentScreen = screenCount - 1;
}

// writes everything needed to continue the game into a text file
void saveGame(const char* fileName)
{
    ofstream file(fileName);
    if (!file)
    {
        showMessage("COULD NOT SAVE THE GAME", 2);
        return;
    }
    file << currentLevel << " " << score << " " << playerLives << " " << playerHealth << " " << playerCarryHP << "\n";
    file << playerBullets << " " << playerGrenades << " " << playerWeapon << " " << playerX << " " << playerY << " "
         << playerFacingRight << "\n";
    file << levelTime << " " << playerDiedInGame << " " << playerDiedP2 << " " << playerHurtP2 << " " << clearedLevelX
         << " " << gameStartLevel << "\n";
    file << tutorialStep << " " << rewindTokens << " " << cheatGod << " " << cheatAmmo << " " << cheatFly << "\n";
    file << lastHealthSpawn << " " << shieldUntil << " " << slowUntil << " " << doubleJumpUntil << " " << boostUntil << "\n";
    file << spawnTotal << " " << spawnNext << " " << enemiesRemoved << "\n";
    for (int i = 0; i < spawnTotal; i++)
        file << spawnQueue[i] << " ";
    file << "\n" << surgeNextTime << " " << surgeCycle << " " << surgeTurn;
    for (int t = 0; t < 4; t++)
        file << " " << surgeCount[t];
    file << "\n";
    for (int t = 0; t < 5; t++)
    {
        for (int i = 0; i < KILL_LOG; i++)
            file << killLog[t][i] << " ";
        file << killLogNext[t] << "\n";
    }
    file << enemyCount << "\n";                 // the dynamic lists: count, then the numbers
    for (int i = 0; i < enemyCount; i++)
    {
        for (int f = 0; f < E_FIELDS; f++)
            file << enemy[i][f] << " ";
        file << "\n";
    }
    file << bulletCount << "\n";
    for (int i = 0; i < bulletCount; i++)
    {
        for (int f = 0; f < B_FIELDS; f++)
            file << bullet[i][f] << " ";
        file << "\n";
    }
    file.close();
}

// reads a file written by saveGame (in the same order); false if there is none
bool loadGame(const char* fileName)
{
    ifstream file(fileName);
    if (!file) return false;
    int level = -1;
    file >> level;
    if (level < 0 || level >= LEVEL_COUNT) return false;

    startLevel(level);                         // builds the map of that level
    file >> score >> playerLives >> playerHealth >> playerCarryHP;
    file >> playerBullets >> playerGrenades >> playerWeapon >> playerX >> playerY >> playerFacingRight;
    file >> levelTime >> playerDiedInGame >> playerDiedP2 >> playerHurtP2 >> clearedLevelX >> gameStartLevel;
    file >> tutorialStep >> rewindTokens >> cheatGod >> cheatAmmo >> cheatFly;
    file >> lastHealthSpawn >> shieldUntil >> slowUntil >> doubleJumpUntil >> boostUntil;
    file >> spawnTotal >> spawnNext >> enemiesRemoved;
    if (spawnTotal > MAX_QUEUE) spawnTotal = MAX_QUEUE;
    for (int i = 0; i < spawnTotal; i++)
        file >> spawnQueue[i];
    file >> surgeNextTime >> surgeCycle >> surgeTurn;
    for (int t = 0; t < 4; t++)
        file >> surgeCount[t];
    for (int t = 0; t < 5; t++)
    {
        for (int i = 0; i < KILL_LOG; i++)
            file >> killLog[t][i];
        file >> killLogNext[t];
    }
    clearEnemies();                            // e.g. the boss tank made by startLevel
    int count = 0;
    file >> count;
    for (int i = 0; i < count && !file.fail(); i++)
    {
        float* e = newEnemy();
        for (int f = 0; f < E_FIELDS; f++)
            file >> e[f];
    }
    count = 0;
    file >> count;
    for (int i = 0; i < count && !file.fail(); i++)
    {
        float* b = newBullet();
        for (int f = 0; f < B_FIELDS; f++)
            file >> b[f];
    }
    if (file.fail())                           // the file was damaged
    {
        clearEnemies();
        clearBullets();
        gameState = STATE_MENU;
        return false;
    }
    playerSafeX = playerX;
    playerSafeY = playerY;
    lastSpawnTime = levelTime;
    exitWaitStart = levelTime;
    playerLastHitTime = levelTime;             // a moment of safety after loading
    currentScreen = screenOf(playerCentreX());
    if (currentScreen >= screenCount) currentScreen = screenCount - 1;
    showMessage("GAME LOADED", 2);
    gameState = STATE_PLAYING;
    return true;
}

// level and score stored in a save file (for the load menu); -1 = empty
int savedLevel(const char* fileName, int* savedScore)
{
    *savedScore = 0;
    ifstream file(fileName);
    if (!file) return -1;
    int level = -1;
    file >> level >> *savedScore;
    if (file.fail() || level < 0 || level >= LEVEL_COUNT) return -1;
    return level;
}

// a finished game cannot be continued: mark the autosave as empty
void deleteAutosave()
{
    ofstream file(AUTOSAVE_FILE);
    file << -1 << "\n";
}

// reads the top 7 (name and score on every line, best first)
void loadLeaderboard()
{
    boardCount = 0;
    ifstream file(LEADERBOARD_FILE);
    if (!file) return;
    while (boardCount < BOARD_SIZE)
    {
        file.width(NAME_SIZE);                 // never read more letters than the array holds
        file >> boardName[boardCount] >> boardScore[boardCount];
        if (file.fail()) break;
        boardCount++;
    }
}

// puts a new score into the sorted top 7 and writes the file again
void addToLeaderboard(const char* name, int newScore)
{
    loadLeaderboard();
    int place = boardCount;                    // after the last one
    for (int i = boardCount - 1; i >= 0; i--)
        if (newScore > boardScore[i]) place = i;
    if (place >= BOARD_SIZE) return;           // not good enough for the top 7

    if (boardCount < BOARD_SIZE) boardCount++;
    for (int i = boardCount - 1; i > place; i--)   // move the lower scores one place down
    {
        for (int c = 0; c < NAME_SIZE; c++)
            boardName[i][c] = boardName[i - 1][c];
        boardScore[i] = boardScore[i - 1];
    }
    int c = 0;
    while (name[c] != '\0' && c < NAME_SIZE - 1)
    {
        boardName[place][c] = name[c];
        c++;
    }
    boardName[place][c] = '\0';
    boardScore[place] = newScore;

    ofstream file(LEADERBOARD_FILE);
    for (int i = 0; i < boardCount; i++)
        file << boardName[i] << " " << boardScore[i] << "\n";
}

// letters and digits typed by the player go into "typed"
void updateTyping(int maxLength)
{
    char c = typedKeyNow();
    if (c != 0 && typedLength < maxLength)
    {
        typed[typedLength] = c;
        typedLength++;
        typed[typedLength] = '\0';
    }
    if (keyPressedNow(KEY_BACK) && typedLength > 0)
    {
        typedLength--;
        typed[typedLength] = '\0';
    }
}

// the four cheat codes (typing one again switches it off)
void applyCheat()
{
    if (textSame(typed, "GOD"))
    {
        cheatGod = !cheatGod;
        if (cheatGod) showMessage("CHEAT: INVINCIBLE", 2);
        else showMessage("CHEAT OFF: NORMAL MODE", 2);
    }
    else if (textSame(typed, "AMMO"))
    {
        cheatAmmo = !cheatAmmo;
        if (cheatAmmo) showMessage("CHEAT: UNLIMITED AMMO", 2);
        else showMessage("CHEAT OFF: NORMAL AMMO", 2);
    }
    else if (textSame(typed, "FLY"))
    {
        cheatFly = !cheatFly;
        playerClimbing = false;
        if (cheatFly) showMessage("CHEAT: NO GRAVITY - W S TO FLY", 2);
        else showMessage("CHEAT OFF: GRAVITY IS BACK", 2);
    }
    else if (textSame(typed, "HELP"))
    {
        // one random Phase 1 enemy fights for Quinn (not the fish: it needs water)
        int type = rand() % 6;
        float* e = createEnemy(type, playerCentreX() - 70, playerY + playerH);
        e[E_HELPER] = 1;
        showMessage("A HELPER JOINS YOU!", 2);
    }
    else
        showMessage("UNKNOWN CHEAT CODE", 2);
}

// ============================================================================
//  SECTION 11: DRAWING
// ============================================================================

// draws one cell of the level at screen position (screenX, screenY)
void drawCell(RenderWindow& window, char c, int col, int row, float screenX, float screenY)
{
    int palette = LEVEL_PALETTE[currentLevel];
    bool animFrame = ((int)(levelTime * 4)) % 2 == 0;     // water and waterfall animation
    if (tileAt(col - 1, row) == 'D' || tileAt(col + 1, row) == 'D')
        drawBox(window, X_BLACK, screenX, screenY, CELL, CELL);   // ladders and bars inside a dark area

    if (c == '#')
    {
        if (currentLevel == 3) drawFrame(window, sheet1Texture[palette], TL_GOLD, screenX, screenY, TILE_SCALE, false);
        else drawFrame(window, sheet1Texture[palette], TL_GIRDER, screenX, screenY, TILE_SCALE, false);
    }
    else if (c == '=') drawFrame(window, sheet1Texture[palette], TL_THIN_GIRDER, screenX, screenY, TILE_SCALE, false);
    else if (c == 'C')
    {
        if (crumbleFallTime[row][col] < 0)                 // not fallen yet
        {
            float shake = 0;
            if (crumbleTouchTime[row][col] >= 0 && animFrame) shake = -3;
            if (crumbleTouchTime[row][col] >= 0 && !animFrame) shake = 3;
            drawFrame(window, sheet1Texture[PAL_RED], TL_CRUMBLE, screenX + shake, screenY, TILE_SCALE, false);
        }
    }
    else if (c == 'H') drawFrame(window, extraTexture, extraRect(X_LADDER), screenX, screenY, TILE_SCALE, false);
    else if (c == '|') drawFrame(window, sheet1Texture[palette], TL_COLUMN, screenX, screenY, TILE_SCALE, false);
    else if (c == '/') drawFrame(window, sheet1Texture[palette], TL_BRACE_A, screenX, screenY, TILE_SCALE, false);
    else if (c == '\\') drawFrame(window, sheet1Texture[palette], TL_BRACE_B, screenX, screenY, TILE_SCALE, false);
    else if (c == 'Z') drawFrame(window, sheet1Texture[PAL_RED], TL_HAZARD, screenX, screenY, TILE_SCALE, false);
    else if (c == 'K')
    {
        if (col % 2 == 1) drawFrame(window, extraTexture, extraRect(X_CONTAINER), screenX, screenY, TILE_SCALE, false);
        else drawFrame(window, extraTexture, extraRect(X_CONTAINER2), screenX, screenY, TILE_SCALE, false);
    }
    else if (c == 'X') drawFrame(window, sheet1Texture[PAL_LIGHTBLUE], TL_MESH, screenX, screenY, TILE_SCALE, false);
    else if (c == 'R') drawFrame(window, sheet1Texture[PAL_ORANGE], TL_ROCK, screenX, screenY, TILE_SCALE, false);
    else if (c == 'L') drawFrame(window, extraTexture, extraRect(X_LEAVES), screenX, screenY, TILE_SCALE, false);
    else if (c == 'G') drawFrame(window, sheet1Texture[PAL_GREEN], TL_GRASS, screenX, screenY, TILE_SCALE, false);
    else if (c == 'F' || c == 'V')                         // waterfall
    {
        if (animFrame) drawFrame(window, extraTexture, extraRect(X_FALL_A), screenX, screenY, TILE_SCALE, false);
        else drawFrame(window, extraTexture, extraRect(X_FALL_B), screenX, screenY, TILE_SCALE, false);
    }
    else if (c == 'W')
    {
        int tile = X_WATER_DEEP;
        if (tileAt(col, row - 1) != 'W')                   // top of the water: waves
        {
            tile = X_WATER_B;
            if (animFrame) tile = X_WATER_A;
        }
        drawFrame(window, extraTexture, extraRect(tile), screenX, screenY, TILE_SCALE, false);
    }
    else if (c == 'E') drawFrame(window, extraTexture, extraRect(X_EXIT), screenX, screenY, TILE_SCALE, false);
    else if (c >= '1' && c <= '6')                         // training gate (only while closed)
    {
        if (isSolidCell(col, row))
            drawFrame(window, sheet1Texture[PAL_RED], TL_HAZARD, screenX, screenY, TILE_SCALE, false);
    }
    else if (c == '<' || c == '>')                         // water current with moving arrows
    {
        int tile = X_WATER_B;
        if (animFrame) tile = X_WATER_A;
        drawFrame(window, extraTexture, extraRect(tile), screenX, screenY, TILE_SCALE, false);
        int shift = ((int)(levelTime * 30)) % 32;
        if (c == '<') shift = 31 - shift;
        char arrow[2] = { c, '\0' };
        drawText(window, arrow, screenX + shift, screenY + 28, 2);
    }
    else if (c == '{' || c == '}')                         // conveyor belt with moving stripes
    {
        drawFrame(window, sheet1Texture[palette], TL_GIRDER, screenX, screenY, TILE_SCALE, false);
        int shift = ((int)(levelTime * 40)) % 16;
        if (c == '{') shift = 15 - shift;
        for (int i = 0; i < 4; i++)
            drawBox(window, X_YELLOW, screenX + (i * 16 + shift) % 64, screenY + 4, 6, 6);
    }
    else if (c == 'e')                                     // electric bar
    {
        drawBox(window, X_GREY, screenX + 26, screenY, 12, CELL);
        if (electricOn(col))
        {
            drawBox(window, X_BLUE, screenX + 20, screenY, 24, CELL);
            if (animFrame) drawBox(window, X_WHITE, screenX + 28, screenY, 8, CELL);
            else drawBox(window, X_YELLOW, screenX + 28, screenY, 8, CELL);
        }
    }
    else if (c == 't')                                     // booby trap: girder in another colour
        drawFrame(window, sheet1Texture[PAL_ORANGE], TL_GIRDER, screenX, screenY, TILE_SCALE, false);
    else if (c == 'D')
        drawBox(window, X_BLACK, screenX, screenY, CELL, CELL);
}

// a vine is drawn as a chain of small pieces along its swinging line
void drawVines(RenderWindow& window)
{
    float screenLeft = currentScreen * SCREEN_W;
    for (int i = 0; i < vineCount; i++)
    {
        if (!vineDestroyed[i])
        {
            for (float d = 0; d < VINE_LENGTH; d += 20)
            {
                float pointX, pointY;
                vinePoint(i, d, &pointX, &pointY);
                drawFrame(window, extraTexture, extraRect(X_VINE), pointX - 16 - screenLeft, pointY - 16, 2, false);
            }
        }
        drawFrame(window, extraTexture, extraRect(X_DARKLEAVES), vineAnchorX[i] - 32 - screenLeft, vineAnchorY[i] - 40, 4, false);
    }
}

// background, wall texts of the training level, and every cell of the screen
// (extended version of display_level from the starter code)
void display_level(RenderWindow& window)
{
    drawStretched(window, backgroundTexture[LEVEL_BACKGROUND[currentLevel]], IntRect(0, 0, 1136, 896), 0, 0, SCREEN_W, SCREEN_H);
    float screenLeft = currentScreen * SCREEN_W;
    if (currentLevel == 0)
        for (int i = 0; i < TUTOR_LINES; i++)
            if (TUTOR_X[i] >= screenLeft - 300 && TUTOR_X[i] < screenLeft + SCREEN_W)
                drawText(window, TUTOR_TEXT[i], TUTOR_X[i] - screenLeft, TUTOR_Y[i], 2);

    int firstCol = currentScreen * SCREEN_COLS;
    for (int i = 0; i < ROWS; i++)
    {
        for (int j = 0; j < SCREEN_COLS; j++)
        {
            char c = levelMap[i][firstCol + j];
            if (c != '.')
                drawCell(window, c, firstCol + j, i, j * CELL, i * CELL);
        }
    }
    drawVines(window);
}

void drawPlayer(RenderWindow& window)
{
    // blink while invulnerable
    if (levelTime - playerLastHitTime < INVULNERABLE_TIME && ((int)(levelTime * 12)) % 2 == 0)
        return;

    IntRect frame = Q_STAND;
    bool mirror = !playerFacingRight;                       // the Quinn frames look right
    bool attacking = levelTime - playerAttackStart < 0.25f;
    int walkFrame = ((int)(playerAnimTime * 7)) % 2;
    if (playerRunning) walkFrame = ((int)(playerAnimTime * 10)) % 2;

    if (playerVine >= 0) frame = Q_ATTACK;                  // hanging with the arm up
    else if (attacking && playerAttackWeapon == WEAPON_MAGNUM && !playerCrouching) frame = Q_SHOOT;
    else if (attacking && playerAttackWeapon == WEAPON_GRENADE && !playerCrouching) frame = Q_THROW;
    else if (playerClimbing && !attacking)
    {
        frame = Q_ATTACK;
        mirror = ((int)(playerAnimTime * 6)) % 2 == 0;      // flip left/right while climbing
    }
    else if (attacking && playerCrouching) frame = Q_CROUCH[1];
    else if (attacking) frame = Q_ATTACK;
    else if (!playerOnGround && !cheatFly) frame = Q_JUMP;
    else if (playerCrouching)
    {
        frame = Q_CROUCH[0];
        if (playerVX != 0) frame = Q_CROUCH[walkFrame];
    }
    else if (playerVX != 0) frame = Q_WALK[walkFrame];

    // the picture's bottom-centre stands on the hit box's bottom-centre
    float screenLeft = currentScreen * SCREEN_W;
    float drawX = playerX + playerW / 2.0f - frame.width * PIXEL_SCALE / 2.0f - screenLeft;
    float drawY = playerY + playerH - frame.height * PIXEL_SCALE;
    if (playerVine >= 0) drawY = playerY - 4;               // hanging: hands at the top
    drawFrame(window, sheet2Texture[PAL_ORANGE], frame, drawX, drawY, PIXEL_SCALE, mirror);
}

void drawPhase1Enemy(RenderWindow& window, float* e, float screenLeft)
{
    int type = (int)e[E_TYPE];
    int anim = ((int)(levelTime * 6 + e[E_PHASE])) % 2;
    int sheet = 2;                       // which sheet: 2 or 3
    int palette = PAL_ORANGE;
    IntRect frame = E_CRAWLER[anim];

    if (type == ENEMY_CRAWLER) palette = PAL_LIGHTBLUE;
    else if (type == ENEMY_JUMPER)
    {
        sheet = 3;
        palette = PAL_PURPLE;
        frame = E_JUMPER[0];
        if (e[E_GROUND] == 1) frame = E_JUMPER[1 + anim];
    }
    else if (type == ENEMY_INSECT)
    {
        sheet = 3;
        palette = PAL_PURPLE;
        frame = E_INSECT[anim];
    }
    else if (type == ENEMY_LEOPARD)
    {
        frame = E_LEOPARD_RUN[anim];
        if (e[E_STATE] == 1 || e[E_GROUND] == 0) frame = E_LEOPARD_LEAP;
    }
    else if (type == ENEMY_SHOOTER)
    {
        palette = PAL_GREEN;
        frame = E_SHOOTER;
    }
    else if (type == ENEMY_TRIBAL)
    {
        palette = PAL_RED;
        frame = E_TRIBAL[anim];
        if (e[E_STATE] == 1) frame = E_TRIBAL[1];
    }
    else
    {
        sheet = 3;
        palette = PAL_LIGHTBLUE;
        frame = E_FISH;
    }
    if (e[E_HELPER] == 1) palette = PAL_GREEN;            // helpers are green

    float drawX = e[E_X] + e[E_W] / 2 - frame.width * PIXEL_SCALE / 2.0f - screenLeft;
    float drawY = e[E_Y] + e[E_H] - frame.height * PIXEL_SCALE;
    if (type == ENEMY_INSECT || type == ENEMY_FISH)
        drawY = e[E_Y] + e[E_H] / 2 - frame.height * PIXEL_SCALE / 2.0f;
    bool mirror = e[E_RIGHT] == 1;                         // these pictures look left
    if (sheet == 2) drawFrame(window, sheet2Texture[palette], frame, drawX, drawY, PIXEL_SCALE, mirror);
    else drawFrame(window, sheet3Texture[palette], frame, drawX, drawY, PIXEL_SCALE, mirror);

    if (type == ENEMY_TRIBAL && e[E_STATE] == 1)           // tribal warrior bat swing
    {
        float batX = e[E_X] - 48;
        if (e[E_RIGHT] == 1) batX = e[E_X] + e[E_W];
        drawFrame(window, sheet2Texture[PAL_RED], FX_WHIP, batX - screenLeft, e[E_Y] + 20, PIXEL_SCALE, !mirror);
    }
    if (e[E_HELPER] == 1)
        drawTextCentered(window, "HELPER", e[E_X] + e[E_W] / 2 - screenLeft, e[E_Y] - 20, 1.5f);
}

void drawPhase2Enemy(RenderWindow& window, float* e, float screenLeft)
{
    int type = (int)e[E_TYPE];
    int anim = ((int)(levelTime * 5 + e[E_PHASE])) % 2;    // 0 or 1: two walking frames
    int sheet = TX_BRUTE;
    float scale = 2;
    int f = anim;                                          // frame number in a mutant sheet
    bool inAir = e[E_GROUND] == 0;

    if (type == ENEMY_BRUTE)
    {
        if (inAir && e[E_FLAG] == 1) f = MF_THROW;         // firing at the top of the jump
        else if (inAir) f = MF_LUNGE;
    }
    else if (type == ENEMY_JACK)
    {
        sheet = TX_JACK;
        f = MF_LOW;
        if (anim == 1) f = MF_CROUCH;                      // crawling
        if (e[E_STATE] == 1) f = MF_LEAP;                  // dropping onto Quinn
    }
    else if (type == ENEMY_ORB)
    {
        sheet = TX_ORB;
        scale = 2.5f;
        if (levelTime - e[E_TIMER2] < 0.4f) f = MF_THROW;
    }
    else if (type == ENEMY_LEAPER)
    {
        sheet = TX_LEAPER;
        if (e[E_STATE] == 1) f = MF_CROUCH;
        if (e[E_STATE] == 2) f = MF_LEAP;
    }
    else if (type == ENEMY_BOSS)
    {
        sheet = TX_MUTANT;
        scale = 3;
        f = MF_STAND;
        if (e[E_STATE] == 1) f = MF_LUNGE;                 // dashing
    }
    else if (type == ENEMY_SKELETON)
    {
        sheet = TX_SKELETON;
        scale = 5;
        if (e[E_STATE] == 1 && e[E_VY] < 0) f = MF_CROUCH;
        else if (e[E_STATE] == 1) f = MF_LOW;              // coming down for the stomp
    }
    else if (type == ENEMY_MINION)
    {
        sheet = TX_SKELETON;
        scale = 1.4f;
        if (inAir) f = MF_LEAP;
    }

    IntRect frame = mutantFrame(f);
    bool mirror = e[E_RIGHT] == 0;                         // these pictures look right
    if (type == ENEMY_RAT)
    {
        sheet = TX_RAT;
        frame = RAT_FRAME;
        scale = 3;
    }
    if (type == ENEMY_TANK)
    {
        sheet = TX_TANK;
        frame = TANK_FRAME;
        scale = 3;
        mirror = e[E_RIGHT] == 1;                          // the tank's cannon is on the left
    }
    float bob = 0;
    if (type == ENEMY_RAT && anim == 1) bob = -3;          // the rat's body bobs as it runs
    float drawX = e[E_X] + e[E_W] / 2 - frame.width * scale / 2 - screenLeft;
    float drawY = e[E_Y] + e[E_H] - frame.height * scale + bob;
    drawFrame(window, p2Texture[sheet], frame, drawX, drawY, scale, mirror);

    if (type == ENEMY_ORB)                                 // the energy ring
    {
        for (int i = 0; i < 3; i++)
        {
            float ringX, ringY;
            orbRingPoint(e, i, &ringX, &ringY);
            drawFrame(window, p2Texture[TX_ITEMS], IT_ORANGE_ORB, ringX - 12 - screenLeft, ringY - 12, 1.5f, false);
        }
    }
}

void drawEnemies(RenderWindow& window)
{
    float screenLeft = currentScreen * SCREEN_W;
    for (int i = 0; i < enemyCount; i++)
    {
        float* e = enemy[i];
        if (e[E_DEAD] == 1 || !enemyVisible(e)) continue;
        if (e[E_X] + e[E_W] < screenLeft || e[E_X] > screenLeft + SCREEN_W) continue;   // other screen
        if (levelTime - e[E_HITTIME] < 0.2f && ((int)(levelTime * 20)) % 2 == 0) continue;   // hit flash
        if (e[E_TYPE] <= ENEMY_FISH) drawPhase1Enemy(window, e, screenLeft);
        else drawPhase2Enemy(window, e, screenLeft);
    }
}

// every kind of bullet uses a picture from the sprite sheets
void drawBullet(RenderWindow& window, float* b, float screenLeft)
{
    int kind = (int)b[B_KIND];
    float x = b[B_X] - screenLeft;
    float y = b[B_Y];
    bool left = b[B_VX] < 0;
    if (kind == K_MAGNUM) drawFrame(window, sheet2Texture[PAL_ORANGE], FX_BULLET, x, y, PIXEL_SCALE, left);
    else if (kind == K_BOLT) drawFrame(window, sheet2Texture[PAL_GREEN], FX_BULLET, x, y, 2, left);
    else if (kind == K_FIREBALL) drawFrame(window, sheet3Texture[PAL_RED], FX_FIREBALL, x, y, 2, !left);
    else if (kind == K_BRUTE) drawFrame(window, sheet2Texture[PAL_RED], FX_BULLET, x, y, 2, left);
    else if (kind == K_SLIME) drawFrame(window, p2Texture[TX_ITEMS], IT_GREEN_ORB, x - 1, y - 1, 2, false);
    else if (kind == K_ORB) drawFrame(window, p2Texture[TX_ITEMS], IT_ORANGE_ORB, x, y, 2.1f, false);
    else if (kind == K_ROCKET) drawFrame(window, p2Texture[TX_ITEMS], IT_ROCKET, x, y - 2, 2.4f, left);
    else if (kind == K_SHELL) drawFrame(window, sheet2Texture[PAL_LIGHTBLUE], FX_BULLET, x, y, 3, left);
    else drawFrame(window, p2Texture[TX_ITEMS], IT_BLUE_ORB, x, y, 2.5f, false);      // energy orb
}

void drawWeapons(RenderWindow& window)
{
    float screenLeft = currentScreen * SCREEN_W;

    if (whipActive())                     // laser whip: a chain of pieces from the hand
    {
        float x, y, w, h;
        whipBox(&x, &y, &w, &h);
        for (float d = 0; d < w; d += 40)
        {
            float pieceX = x + w - d - 48;
            if (playerFacingRight) pieceX = x + d;
            drawFrame(window, sheet2Texture[PAL_LIGHTBLUE], FX_WHIP, pieceX - screenLeft, y + 4 - (d / w) * 8, PIXEL_SCALE, !playerFacingRight);
        }
    }
    for (int i = 0; i < bulletCount; i++)
        if (bullet[i][B_DEAD] == 0)
            drawBullet(window, bullet[i], screenLeft);
    for (int i = 0; i < MAX_GRENADES; i++)
        if (grenadeActive[i])
            drawFrame(window, sheet2Texture[PAL_ORANGE], FX_GRENADE, grenadeX[i] - 12 - screenLeft, grenadeY[i] - 12, PIXEL_SCALE, false);

    for (int i = 0; i < MAX_EXPLOSIONS; i++)
    {
        if (!explosionActive[i]) continue;
        float t = (levelTime - explosionStartTime[i]) / EXPLOSION_TIME;
        if (explosionBig[i])              // grenade blast: five flames growing outwards
        {
            float size = 3 + 5 * t;
            float offsetX[5] = { 0, -60 * t, 60 * t, 0, 0 };
            float offsetY[5] = { 0, 0, 0, -60 * t, 40 * t };
            for (int j = 0; j < 5; j++)
                drawFrame(window, sheet2Texture[PAL_ORANGE], FX_EXPLOSION, explosionX[i] + offsetX[j] - 8 * size - screenLeft,
                          explosionY[i] + offsetY[j] - 8 * size, size, j % 2 == 1);
        }
        else
        {
            int f = 0;
            if (t >= 0.5f) f = 1;
            drawFrame(window, sheet2Texture[PAL_ORANGE], FX_PUFF[f], explosionX[i] - 24 - screenLeft, explosionY[i] - 24, PIXEL_SCALE, false);
        }
    }
}

void drawPickups(RenderWindow& window)
{
    float screenLeft = currentScreen * SCREEN_W;
    for (int i = 0; i < MAX_PICKUPS; i++)
    {
        if (!pickupActive[i]) continue;
        if (pickupX[i] < screenLeft - 64 || pickupX[i] > screenLeft + SCREEN_W) continue;
        // blink during the last 2 seconds
        if (pickupLifeTime[i] > 0 && pickupLifeTime[i] - (levelTime - pickupSpawnTime[i]) < 2 && ((int)(levelTime * 8)) % 2 == 0)
            continue;
        float x = pickupX[i] - screenLeft;
        float y = pickupY[i] + 4 * sin(levelTime * 4 + i);   // gentle up and down movement
        int type = pickupType[i];
        if (type == PICKUP_AMMO) drawFrame(window, sheet2Texture[PAL_GREEN], IT_AMMO, x - 8, y + 4, 2.5f, false);
        else if (type == PICKUP_HEALTH) drawFrame(window, sheet2Texture[PAL_ORANGE], IT_HEALTH, x, y, PIXEL_SCALE, false);
        else if (type == PICKUP_TIME) drawFrame(window, extraTexture, extraRect(X_CLOCK), x, y, PIXEL_SCALE, false);
        else if (type == PICKUP_DJUMP) drawFrame(window, extraTexture, extraRect(X_ARROW), x, y, PIXEL_SCALE, false);
        else if (type == PICKUP_BOOST) drawFrame(window, extraTexture, extraRect(X_BOOST), x, y, PIXEL_SCALE, false);
        else drawFrame(window, p2Texture[TX_ITEMS], IT_REWIND, x, y, PIXEL_SCALE, false);
    }
}

// one power-up on the third HUD line: icon, name and seconds left
void drawPowerUp(RenderWindow& window, float* x, float untilTime, Texture& texture, IntRect icon, const char* name)
{
    if (levelTime >= untilTime) return;
    char text[TEXT_SIZE];
    drawFrame(window, texture, icon, *x, 44, 16.0f / icon.width, false);
    textCopy(text, name);
    textAddNumber(text, (int)(untilTime - levelTime) + 1, 1);
    drawText(window, text, *x + 20, 46, 2);
    *x += 20 + textLength(text) * 16 + 20;
}

// heads-up display on the top row of the screen
void drawHUD(RenderWindow& window)
{
    char text[TEXT_SIZE];
    drawBox(window, X_BLACK, 0, 0, SCREEN_W, CELL);

    // line 1: score, level, lives, time and the goal of this level
    textCopy(text, "SCORE ");
    textAddNumber(text, score, 6);
    textAdd(text, "  LEVEL ");
    textAdd(text, LEVEL_SHORT[currentLevel]);
    textAdd(text, "  LIVES ");
    textAddNumber(text, playerLives, 1);
    textAdd(text, "  TIME ");
    textAddNumber(text, (int)levelTime, 3);
    if (currentLevel >= 1 && currentLevel <= 3)
    {
        textAdd(text, "  ENEMIES LEFT ");
        textAddNumber(text, spawnTotal - enemiesRemoved, 1);
    }
    if (currentLevel == 0)
    {
        textAdd(text, "  GATES OPEN ");
        textAddNumber(text, tutorialStep, 1);
        textAdd(text, "/6");
    }
    drawText(window, text, 8, 4, 2);

    // line 2: health bar, weapon and ammo
    drawText(window, "HP", 8, 24, 2);
    drawBox(window, X_GREY, 48, 24, 204, 16);
    int shownHealth = playerHealth;
    if (shownHealth > MAX_HEALTH) shownHealth = MAX_HEALTH;
    if (shownHealth < 0) shownHealth = 0;
    drawBox(window, X_RED, 50, 26, 200.0f * shownHealth / MAX_HEALTH, 12);
    textCopy(text, "");
    textAddNumber(text, playerHealth, 3);
    if (playerCarryHP > 0)
    {
        textAdd(text, " EXTRA ");
        textAddNumber(text, playerCarryHP, 1);
    }
    drawText(window, text, 262, 24, 2);
    textCopy(text, "WEAPON ");
    textAdd(text, WEAPON_NAME[playerWeapon]);
    drawText(window, text, 420, 24, 2);
    drawFrame(window, sheet2Texture[PAL_ORANGE], FX_BULLET, 760, 24, 2, false);
    drawFrame(window, sheet2Texture[PAL_ORANGE], FX_GRENADE, 860, 24, 2, false);
    if (cheatAmmo)
    {
        drawText(window, "99", 800, 24, 2);
        drawText(window, "99", 884, 24, 2);
    }
    else
    {
        textCopy(text, "");
        textAddNumber(text, playerBullets, 2);
        drawText(window, text, 800, 24, 2);
        textCopy(text, "");
        textAddNumber(text, playerGrenades, 2);
        drawText(window, text, 884, 24, 2);
    }
    if (playerWeapon == WEAPON_WHIP) drawBox(window, X_YELLOW, 532, 42, 160, 3);   // under the chosen weapon
    if (playerWeapon == WEAPON_MAGNUM) drawBox(window, X_YELLOW, 760, 42, 72, 3);
    if (playerWeapon == WEAPON_GRENADE) drawBox(window, X_YELLOW, 860, 42, 56, 3);
    drawFrame(window, p2Texture[TX_ITEMS], IT_REWIND, 944, 22, 1.2f, false);
    textCopy(text, "X");
    textAddNumber(text, rewindTokens, 1);
    drawText(window, text, 968, 24, 2);

    // line 3: active power-ups and cheats
    float x = 8;
    drawPowerUp(window, &x, shieldUntil, sheet2Texture[PAL_ORANGE], IT_HEALTH, "SHIELD ");
    drawPowerUp(window, &x, slowUntil, extraTexture, extraRect(X_CLOCK), "SLOW ");
    drawPowerUp(window, &x, doubleJumpUntil, extraTexture, extraRect(X_ARROW), "DOUBLE JUMP ");
    drawPowerUp(window, &x, boostUntil, extraTexture, extraRect(X_BOOST), "DAMAGE X2 ");
    textCopy(text, "");
    if (cheatGod) textAdd(text, "GOD ");
    if (cheatAmmo) textAdd(text, "AMMO ");
    if (cheatFly) textAdd(text, "FLY ");
    drawText(window, text, 760, 46, 2);
    textCopy(text, "SCREEN ");
    textAddNumber(text, currentScreen + 1, 1);
    textAdd(text, "/");
    textAddNumber(text, screenCount, 1);
    drawText(window, text, 984, 46, 2);

    // Level X: the kills still needed for the boss stage
    if (currentLevel == LEVEL_X)
    {
        textCopy(text, "BOSS QUOTA - LAST 2 MIN:");
        for (int t = 0; t < 5; t++)
        {
            textAdd(text, " ");
            textAdd(text, QUOTA_NAME[t]);
            textAdd(text, " ");
            textAddNumber(text, recentKills(t), 1);
            textAdd(text, "/");
            textAddNumber(text, QUOTA[t], 1);
        }
        drawBox(window, X_BLACK, 0, CELL, SCREEN_W, 22);
        drawTextCentered(window, text, SCREEN_W / 2.0f, CELL + 3, 2);
    }
    drawBossBar(window);

    if (levelTime < messageUntil)                 // message in the middle of the screen
        drawTextCentered(window, messageText, SCREEN_W / 2.0f, 110, 3);
}

// a big health bar for the current form of the final boss
void drawBossBar(RenderWindow& window)
{
    for (int i = 0; i < enemyCount; i++)
    {
        float* e = enemy[i];
        int type = (int)e[E_TYPE];
        if (e[E_DEAD] == 1 || type < ENEMY_TANK || type > ENEMY_SKELETON) continue;
        const char* NAMES[3] = { "METAL TANK", "THE BOSS", "GIANT SKELETON" };
        drawBox(window, X_BLACK, 226, CELL + 2, 700, 34);
        drawBox(window, X_GREY, 230, CELL + 20, 692, 12);
        float part = e[E_HP] / e[E_MAXHP];
        if (part < 0) part = 0;
        drawBox(window, X_ORANGE, 232, CELL + 22, 688 * part, 8);
        drawTextCentered(window, NAMES[type - ENEMY_TANK], SCREEN_W / 2.0f, CELL + 4, 2);
        return;
    }
}

void drawTitleBackground(RenderWindow& window)
{
    drawStretched(window, backgroundTexture[0], IntRect(0, 0, 1136, 896), 0, 0, SCREEN_W, SCREEN_H);
    for (int i = 0; i < SCREEN_COLS; i++)          // a row of starter blocks along the bottom
        drawFrame(window, blockTexture, IntRect(0, 0, 64, 64), i * CELL, SCREEN_H - CELL, 1, false);
}

// a list of menu options with > < around the chosen one
void drawMenuList(RenderWindow& window, const char** options, int count, float y, float gap)
{
    char text[TEXT_SIZE];
    for (int i = 0; i < count; i++)
    {
        textCopy(text, "  ");
        if (menuChoice == i) textCopy(text, "> ");
        textAdd(text, options[i]);
        if (menuChoice == i) textAdd(text, " <");
        else textAdd(text, "  ");
        drawTextCentered(window, text, SCREEN_W / 2.0f, y + i * gap, 3);
    }
    if (realTime < menuMessageUntil)
        drawTextCentered(window, menuMessage, SCREEN_W / 2.0f, y + count * gap + 10, 2);
}

void drawMenu(RenderWindow& window)
{
    drawTitleBackground(window);
    drawTextCentered(window, "VICE", SCREEN_W / 2.0f, 70, 14);
    drawTextCentered(window, " PROJECT DOOM ", SCREEN_W / 2.0f, 200, 5);
    drawTextCentered(window, " CS-1002 PROGRAMMING FUNDAMENTALS - PHASE 2 ", SCREEN_W / 2.0f, 255, 2);
    drawFrame(window, sheet2Texture[PAL_ORANGE], Q_STAND, 140, SCREEN_H - CELL - 32 * 6, 6, false);
    drawFrame(window, p2Texture[TX_BRUTE], mutantFrame(MF_STAND), 860, SCREEN_H - CELL - 48 * 4, 4, true);
    const char* options[7] = { "NEW GAME", "CONTINUE LAST GAME", "LOAD SAVED GAME", "SELECT LEVEL",
                               "CONTROLS", "LEADERBOARD", "EXIT" };
    drawMenuList(window, options, 7, 320, 52);
    drawTextCentered(window, " UP/DOWN TO CHOOSE - ENTER TO SELECT ", SCREEN_W / 2.0f, 760, 2);
}

void drawLevelSelect(RenderWindow& window)
{
    drawTitleBackground(window);
    drawTextCentered(window, "SELECT LEVEL", SCREEN_W / 2.0f, 120, 5);
    const char* options[LEVEL_COUNT] = { "LEVEL 0 - TRAINING GROUND", "LEVEL 1 - CONSTRUCTION SITE", "LEVEL 2 - RICARDO PORT",
                                         "LEVEL 3 - CLIFFS AND JUNGLE", "LEVEL X - BIO-TECH LAB", "FINAL BOSS" };
    drawMenuList(window, options, LEVEL_COUNT, 280, 60);
    drawTextCentered(window, " ENTER TO START - ESC TO GO BACK ", SCREEN_W / 2.0f, 760, 2);
}

void drawLoadMenu(RenderWindow& window)
{
    drawTitleBackground(window);
    drawTextCentered(window, "LOAD SAVED GAME", SCREEN_W / 2.0f, 120, 5);
    char lines[3][TEXT_SIZE];
    const char* options[3];
    for (int i = 0; i < 3; i++)
    {
        int savedScore = 0;
        int level = savedLevel(SAVE_FILES[i], &savedScore);
        textCopy(lines[i], "SLOT ");
        textAddNumber(lines[i], i + 1, 1);
        if (level < 0) textAdd(lines[i], " - EMPTY");
        else
        {
            textAdd(lines[i], " - LEVEL ");
            textAdd(lines[i], LEVEL_SHORT[level]);
            textAdd(lines[i], " - SCORE ");
            textAddNumber(lines[i], savedScore, 6);
        }
        options[i] = lines[i];
    }
    drawMenuList(window, options, 3, 320, 70);
    drawTextCentered(window, " SAVE DURING A GAME: P, THEN 1 2 OR 3 ", SCREEN_W / 2.0f, 700, 2);
    drawTextCentered(window, " ENTER TO LOAD - ESC TO GO BACK ", SCREEN_W / 2.0f, 760, 2);
}

void drawStory(RenderWindow& window)
{
    drawBox(window, X_BLACK, 0, 0, SCREEN_W, SCREEN_H);
    drawTextCentered(window, "THE YEAR IS 2139", SCREEN_W / 2.0f, 60, 4);
    const char* lines[11] = {
        "THE CITY HAS ITS DARK SIDE. INSANE CRIMINALS",
        "AND MUTANTS ARE EVERYWHERE, AND THE POLICE",
        "BELIEVE A NEW AND LETHAL SUBSTANCE IS TO BLAME -",
        "A DRUG CALLED GEL.",
        "",
        "DETECTIVE QUINN HART OF THE VICE SQUAD MUST",
        "TRAIN, CLEAR THE CITY, BREAK INTO THE BIO-TECH",
        "LAB AND STOP THE MONSTER WAITING INSIDE.",
        "",
        "FROM THE TOP OF THE COMPANY TOWER, THE BEDA",
        "PRESIDENT WATCHES THE STORM..." };
    for (int i = 0; i < 11; i++)
        drawText(window, lines[i], 40, 160 + i * 36, 2.5f);
    drawFrame(window, sheet2Texture[PAL_ORANGE], Q_SHOOT, 900, 580, 6, false);
    drawTextCentered(window, "PRESS ENTER TO BEGIN TRAINING", SCREEN_W / 2.0f, 800, 3);
}

void drawControls(RenderWindow& window)
{
    drawBox(window, X_BLACK, 0, 0, SCREEN_W, SCREEN_H);
    drawTextCentered(window, "CONTROLS", SCREEN_W / 2.0f, 24, 4);
    const char* lines[22] = {
        "A D / LEFT RIGHT   MOVE        SHIFT   RUN",
        "SPACE              JUMP - AGAIN IN AIR = DOUBLE JUMP",
        "S / DOWN           DUCK - MOVE WHILE DUCKING TO CRAWL",
        "W S / UP DOWN      CLIMB LADDERS AND VINES",
        "F / J / CTRL       ATTACK - ALSO WORKS ON A LADDER",
        "1 2 3 / Q / TAB    LASER WHIP - .44 MAGNUM - GRENADES",
        "R                  USE A REWIND TOKEN - BACK 10 SEC",
        "P                  PAUSE - THEN 1 2 3 SAVES THE GAME",
        "ESC                SAVE AND GO TO THE MENU",
        "C                  TYPE A CHEAT CODE, THEN ENTER",
        "",
        "CHEATS:  GOD  = INVINCIBLE       AMMO = UNLIMITED AMMO",
        "         FLY  = NO GRAVITY       HELP = A HELPER ENEMY",
        "         TYPE THE SAME CODE AGAIN TO SWITCH IT OFF",
        "",
        "YOUR BULLETS BOUNCE BACK ONCE FROM THE SCREEN WALLS.",
        "LEVEL X: KILL 2 BRUTES, 3 JACKS, 3 RATS, 4 ORB BOSSES",
        "AND 2 LEAPERS IN 2 MINUTES TO REACH THE BOSS.",
        "WATCH OUT FOR ELECTRIC BARS, CURRENTS, BELTS,",
        "WATERFALLS AND BOOBY-TRAPPED ORANGE FLOORS.",
        "",
        "" };
    for (int i = 0; i < 22; i++)
        drawText(window, lines[i], 40, 90 + i * 32, 2.5f);
    drawTextCentered(window, "PRESS ENTER TO RETURN", SCREEN_W / 2.0f, 830, 3);
}

// one "NAME  12345" line of a score screen
void drawScoreLine(RenderWindow& window, const char* name, int value, float y)
{
    char text[TEXT_SIZE];
    textCopy(text, name);
    textAddNumber(text, value, 5);
    drawTextCentered(window, text, SCREEN_W / 2.0f, y, 3);
}

void drawLevelComplete(RenderWindow& window)
{
    char text[TEXT_SIZE];
    drawBox(window, X_BLACK, 0, 0, SCREEN_W, SCREEN_H);
    textCopy(text, "LEVEL ");
    textAdd(text, LEVEL_SHORT[currentLevel]);
    textAdd(text, " COMPLETE");
    drawTextCentered(window, text, SCREEN_W / 2.0f, 140, 5);
    drawTextCentered(window, LEVEL_NAME[currentLevel], SCREEN_W / 2.0f, 230, 3);
    drawScoreLine(window, "TIME SECONDS ", (int)levelFinishTime, 330);
    drawScoreLine(window, "LEVEL BONUS  ", levelBonus, 390);
    drawScoreLine(window, "SPEED BONUS  ", speedBonus, 450);
    drawScoreLine(window, "NO DEATH     ", extraBonus, 510);
    textCopy(text, "SCORE ");
    textAddNumber(text, score, 6);
    drawTextCentered(window, text, SCREEN_W / 2.0f, 580, 3);
    textCopy(text, "NEXT: ");
    textAdd(text, LEVEL_NAME[currentLevel + 1]);
    drawTextCentered(window, text, SCREEN_W / 2.0f, 660, 2.5f);
    drawTextCentered(window, "PRESS ENTER TO CONTINUE", SCREEN_W / 2.0f, 800, 3);
}

// game over and victory screens
void drawGameOver(RenderWindow& window)
{
    char text[TEXT_SIZE];
    if (gameWon)
    {
        drawTitleBackground(window);
        drawTextCentered(window, "MISSION COMPLETE", SCREEN_W / 2.0f, 90, 6);
        drawTextCentered(window, " THE BOSS IS DEAD - THE CITY IS SAFE ", SCREEN_W / 2.0f, 190, 3);
        drawScoreLine(window, "BOSS KILLED   ", levelBonus, 270);
        drawScoreLine(window, "SPEED BONUS   ", speedBonus, 320);
        drawScoreLine(window, "PHASE 2 BONUS ", extraBonus, 370);
        drawFrame(window, p2Texture[TX_SKELETON], mutantFrame(MF_LOW), 460, 470, 4, false);
    }
    else
    {
        drawBox(window, X_BLACK, 0, 0, SCREEN_W, SCREEN_H);
        drawTextCentered(window, "GAME OVER", SCREEN_W / 2.0f, 260, 8);
    }
    textCopy(text, " FINAL SCORE ");
    textAddNumber(text, score, 6);
    textAdd(text, " ");
    drawTextCentered(window, text, SCREEN_W / 2.0f, 440, 4);
    drawTextCentered(window, " PRESS ENTER TO WRITE YOUR NAME ", SCREEN_W / 2.0f, 700, 3);
}

void drawLeaderboard(RenderWindow& window)
{
    char text[TEXT_SIZE];
    drawBox(window, X_BLACK, 0, 0, SCREEN_W, SCREEN_H);
    drawTextCentered(window, "LEADERBOARD", SCREEN_W / 2.0f, 100, 6);
    if (boardCount == 0)
        drawTextCentered(window, "NO SCORES YET", SCREEN_W / 2.0f, 360, 3);
    for (int i = 0; i < boardCount; i++)
    {
        textCopy(text, "");
        textAddNumber(text, i + 1, 1);
        textAdd(text, ".  ");
        textAdd(text, boardName[i]);
        while (textLength(text) < 18) textAdd(text, " ");     // line the scores up
        textAddNumber(text, boardScore[i], 6);
        drawText(window, text, 300, 240 + i * 60, 3);
    }
    drawTextCentered(window, "PRESS ENTER FOR THE MENU", SCREEN_W / 2.0f, 800, 3);
}

// name entry (after a game) and cheat entry (during a game) look the same
void drawNameEntry(RenderWindow& window)
{
    char text[TEXT_SIZE];
    drawBox(window, X_BLACK, 200, 300, SCREEN_W - 400, 240);
    if (gameState == STATE_NAME) drawTextCentered(window, "TYPE YOUR NAME", SCREEN_W / 2.0f, 330, 4);
    else drawTextCentered(window, "TYPE A CHEAT CODE", SCREEN_W / 2.0f, 330, 4);
    textCopy(text, typed);
    if (((int)(realTime * 3)) % 2 == 0) textAdd(text, "-");   // blinking cursor
    else textAdd(text, " ");
    drawTextCentered(window, text, SCREEN_W / 2.0f, 410, 4);
    drawTextCentered(window, "ENTER = OK      BACKSPACE = DELETE", SCREEN_W / 2.0f, 490, 2);
}

void drawPaused(RenderWindow& window)
{
    drawBox(window, X_BLACK, 250, 330, SCREEN_W - 500, 230);
    drawTextCentered(window, "PAUSED", SCREEN_W / 2.0f, 350, 5);
    drawTextCentered(window, "P  CONTINUE", SCREEN_W / 2.0f, 430, 2);
    drawTextCentered(window, "1 2 3  SAVE IN SLOT 1, 2 OR 3", SCREEN_W / 2.0f, 465, 2);
    drawTextCentered(window, "ESC  SAVE AND QUIT TO MENU", SCREEN_W / 2.0f, 500, 2);
}

// draws the level, the objects and the HUD (back to front)
void drawGame(RenderWindow& window)
{
    display_level(window);
    drawPickups(window);
    drawEnemies(window);
    drawPlayer(window);
    drawWeapons(window);
    drawHUD(window);
    if (gameState == STATE_REWIND && ((int)(realTime * 4)) % 2 == 0)
        drawTextCentered(window, "<< REWIND <<", SCREEN_W / 2.0f, 400, 5);
}

// ============================================================================
//  SECTION 12: MAIN - MENUS AND THE GAME LOOP
// ============================================================================

void setMenuMessage(const char* text)
{
    textCopy(menuMessage, text);
    menuMessageUntil = realTime + 2.5f;
}

// UP / DOWN moves the menu choice between 0 and count - 1
void moveMenuChoice(int count)
{
    if (keyPressedNow(KEY_UP)) menuChoice = (menuChoice + count - 1) % count;
    if (keyPressedNow(KEY_DOWN)) menuChoice = (menuChoice + 1) % count;
}

void startTyping()
{
    typed[0] = '\0';
    typedLength = 0;
}

int main()
{
    srand((unsigned)time(0));
    RenderWindow window(VideoMode(SCREEN_W, SCREEN_H), "VICE: Project Doom");
    loadAllTextures();
    loadAllSounds();

    Music lvlMusic;              // music as in the starter code
    // NOT IN ALLOWED LIST: openFromFile (SFML 2.6 has no Music::loadFromFile) and play
    if (lvlMusic.openFromFile("Data/mus.ogg"))
    {
        lvlMusic.setVolume(20);
        lvlMusic.setLoop(true);
        lvlMusic.play();
    }
    else
        cout << "WARNING: could not load Data/mus.ogg (the game continues without music)" << endl;

    textCopy(messageText, "");
    textCopy(menuMessage, "");
    startTyping();
    readKeys();
    for (int i = 0; i < KEY_COUNT; i++) keyWasDown[i] = keyDown[i];
    for (int i = 0; i < TYPE_KEYS; i++) typeWasDown[i] = typeDown[i];

    Clock frameClock;
    bool gameRunning = true;         // replaces window.isOpen()
    Event ev;

    while (gameRunning)
    {
        // NOT IN ALLOWED LIST: pollEvent (needed to read Event::type)
        while (window.pollEvent(ev))
            if (ev.type == Event::Closed)
                gameRunning = false;

        // wait until 1/60 of a second has passed (about 60 frames per second)
        // NOT IN ALLOWED LIST: asSeconds (the only way to read a Clock's time)
        while (frameClock.getElapsedTime().asSeconds() < 1.0f / 60.0f)
        {
        }
        float dt = frameClock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;          // avoid a big jump after a delay
        realTime += dt;
        readKeys();

        // ---------------- what each screen does with the keys ---------------
        if (gameState == STATE_MENU)
        {
            moveMenuChoice(7);
            if (keyPressedNow(KEY_ENTER))
            {
                if (menuChoice == 0) gameState = STATE_STORY;
                else if (menuChoice == 1)
                {
                    if (!loadGame(AUTOSAVE_FILE)) setMenuMessage("NO GAME TO CONTINUE");
                }
                else if (menuChoice == 2) gameState = STATE_LOAD;
                else if (menuChoice == 3) gameState = STATE_LEVEL_SELECT;
                else if (menuChoice == 4) gameState = STATE_CONTROLS;
                else if (menuChoice == 5)
                {
                    loadLeaderboard();
                    gameState = STATE_LEADERBOARD;
                }
                else gameRunning = false;
                if (gameState == STATE_LOAD || gameState == STATE_LEVEL_SELECT) menuChoice = 0;
            }
            if (keyPressedNow(KEY_ESCAPE)) gameRunning = false;
        }
        else if (gameState == STATE_STORY)
        {
            if (keyPressedNow(KEY_ENTER)) startNewGame(0);
            if (keyPressedNow(KEY_ESCAPE)) gameState = STATE_MENU;
        }
        else if (gameState == STATE_CONTROLS || gameState == STATE_LEADERBOARD)
        {
            if (keyPressedNow(KEY_ENTER) || keyPressedNow(KEY_ESCAPE))
            {
                gameState = STATE_MENU;
                menuChoice = 0;
            }
        }
        else if (gameState == STATE_LEVEL_SELECT)
        {
            moveMenuChoice(LEVEL_COUNT);
            if (keyPressedNow(KEY_ENTER)) startNewGame(menuChoice);
            if (keyPressedNow(KEY_ESCAPE)) gameState = STATE_MENU;
        }
        else if (gameState == STATE_LOAD)
        {
            moveMenuChoice(3);
            if (keyPressedNow(KEY_ENTER) && !loadGame(SAVE_FILES[menuChoice]))
                setMenuMessage("THIS SLOT IS EMPTY");
            if (keyPressedNow(KEY_ESCAPE))
            {
                gameState = STATE_MENU;
                menuChoice = 2;
            }
        }
        else if (gameState == STATE_PLAYING)
        {
            if (keyPressedNow(KEY_PAUSE)) gameState = STATE_PAUSED;
            else if (keyPressedNow(KEY_CHEAT))
            {
                startTyping();
                gameState = STATE_CHEAT;
            }
            else if (keyPressedNow(KEY_ESCAPE))
            {
                saveGame(AUTOSAVE_FILE);         // "CONTINUE LAST GAME" starts from here
                gameState = STATE_MENU;
                menuChoice = 1;
                setMenuMessage("GAME SAVED - CHOOSE CONTINUE TO GO ON");
            }
            else updateGame(dt);
        }
        else if (gameState == STATE_PAUSED)
        {
            if (keyPressedNow(KEY_PAUSE)) gameState = STATE_PLAYING;
            for (int slot = 0; slot < 3; slot++)
            {
                if (keyPressedNow(KEY_WEAPON1 + slot))
                {
                    saveGame(SAVE_FILES[slot]);
                    char text[TEXT_SIZE];
                    textCopy(text, "GAME SAVED IN SLOT ");
                    textAddNumber(text, slot + 1, 1);
                    showMessage(text, 2);
                }
            }
            if (keyPressedNow(KEY_ESCAPE))
            {
                saveGame(AUTOSAVE_FILE);
                gameState = STATE_MENU;
                menuChoice = 1;
                setMenuMessage("GAME SAVED - CHOOSE CONTINUE TO GO ON");
            }
        }
        else if (gameState == STATE_CHEAT)
        {
            updateTyping(10);
            if (keyPressedNow(KEY_ENTER))
            {
                applyCheat();
                gameState = STATE_PLAYING;
            }
            if (keyPressedNow(KEY_ESCAPE)) gameState = STATE_PLAYING;
        }
        else if (gameState == STATE_REWIND)
        {
            // take snapshots off the stack, newest first, and show each one
            for (int n = 0; n < REWIND_SPEED && rewindLeft > 0 && snapCount > 0; n++)
            {
                popSnapshot();
                rewindLeft--;
            }
            if (rewindLeft <= 0 || snapCount == 0)
            {
                gameState = STATE_PLAYING;
                playerLastHitTime = levelTime;    // a moment of safety
                playerAttackStart = levelTime - 10;
                lastSpawnTime = levelTime;
                showMessage("BACK 10 SECONDS!", 1.5f);
            }
        }
        else if (gameState == STATE_LEVEL_COMPLETE)
        {
            if (keyPressedNow(KEY_ENTER)) startLevel(currentLevel + 1);
        }
        else if (gameState == STATE_GAME_OVER || gameState == STATE_VICTORY)
        {
            if (keyPressedNow(KEY_ENTER) && realTime - stateStartTime > 1.0f)
            {
                startTyping();
                gameState = STATE_NAME;
            }
        }
        else if (gameState == STATE_NAME)
        {
            updateTyping(NAME_SIZE - 1);
            if (keyPressedNow(KEY_ENTER) || keyPressedNow(KEY_ESCAPE))
            {
                if (typedLength == 0) textCopy(typed, "PLAYER");
                addToLeaderboard(typed, score);
                loadLeaderboard();
                gameState = STATE_LEADERBOARD;
            }
        }

        // remember the keys for the next frame
        for (int i = 0; i < KEY_COUNT; i++) keyWasDown[i] = keyDown[i];
        for (int i = 0; i < TYPE_KEYS; i++) typeWasDown[i] = typeDown[i];

        // ---------------- drawing ---------------------------------------
        window.clear();
        if (gameState == STATE_MENU) drawMenu(window);
        else if (gameState == STATE_STORY) drawStory(window);
        else if (gameState == STATE_CONTROLS) drawControls(window);
        else if (gameState == STATE_LEVEL_SELECT) drawLevelSelect(window);
        else if (gameState == STATE_LOAD) drawLoadMenu(window);
        else if (gameState == STATE_LEADERBOARD) drawLeaderboard(window);
        else if (gameState == STATE_LEVEL_COMPLETE) drawLevelComplete(window);
        else if (gameState == STATE_GAME_OVER || gameState == STATE_VICTORY) drawGameOver(window);
        else if (gameState == STATE_NAME)
        {
            drawGameOver(window);
            drawNameEntry(window);
        }
        else
        {
            drawGame(window);                    // playing, paused, cheat entry or rewind
            if (gameState == STATE_PAUSED) drawPaused(window);
            if (gameState == STATE_CHEAT) drawNameEntry(window);
        }
        window.display();
    }

    // closing the window in the middle of a game keeps it for "CONTINUE LAST GAME"
    if (gameState == STATE_PLAYING || gameState == STATE_PAUSED || gameState == STATE_CHEAT || gameState == STATE_REWIND)
        saveGame(AUTOSAVE_FILE);
    clearEnemies();                              // give all the dynamic memory back
    clearBullets();
    window.close();
    return 0;
}
