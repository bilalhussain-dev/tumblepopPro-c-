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

// ============================================
// GLOBAL CONSTANTS
// ============================================
const int SCREEN_X = 1136;
const int SCREEN_Y = 896;
const int CELL_SIZE = 64;
const int HEIGHT = 14;
const int WIDTH = 18;

// ============================================
// FUNCTION 1: Display Level
// Concepts: Loops, Arrays with Pointers, Selections
// ============================================
void display_level(RenderWindow& window, char** lvl, Sprite& bgSprite, 
                   Sprite& blockSprite, const int height, const int width, 
                   const int cell_size)
{
    window.draw(bgSprite);

    // Loop through 2D array
    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            // Selection: check if block exists
            if (lvl[i][j] == '#')
            {
                blockSprite.setPosition(j * cell_size, i * cell_size);
                window.draw(blockSprite);
            }
        }
    }
}

// ============================================
// FUNCTION 2: Player Gravity
// Concepts: Pointers, Selections, Arrays
// ============================================
void player_gravity(char** lvl, float& offset_y, float& velocityY, 
                    bool& onGround, const float gravity, 
                    const float terminal_Velocity, const float player_x, 
                    float& player_y, const int cell_size, 
                    const int Pheight, const int Pwidth)
{
    offset_y = player_y;
    offset_y += velocityY;

    // Calculate collision points
    int bottom_y = ((int)(offset_y + Pheight)) / cell_size;
    int left_x = ((int)player_x) / cell_size;
    int right_x = ((int)(player_x + Pwidth)) / cell_size;
    int mid_x = ((int)(player_x + Pwidth / 2)) / cell_size;

    // Boundary checks (selections)
    if (bottom_y >= HEIGHT) bottom_y = HEIGHT - 1;
    if (left_x >= WIDTH) left_x = WIDTH - 1;
    if (right_x >= WIDTH) right_x = WIDTH - 1;
    if (mid_x >= WIDTH) mid_x = WIDTH - 1;
    if (bottom_y < 0) bottom_y = 0;
    if (left_x < 0) left_x = 0;

    // Check collision using pointer access
    char bottom_left_down = *(*(lvl + bottom_y) + left_x);
    char bottom_right_down = *(*(lvl + bottom_y) + right_x);
    char bottom_mid_down = *(*(lvl + bottom_y) + mid_x);

    // Selection: determine if on ground
    if (bottom_left_down == '#' || bottom_mid_down == '#' || bottom_right_down == '#')
    {
        onGround = true;
    }
    else
    {
        player_y = offset_y;
        onGround = false;
    }

    // Selection: apply gravity
    if (!onGround)
    {
        velocityY += gravity;
        if (velocityY >= terminal_Velocity)
        {
            velocityY = terminal_Velocity;
        }
    }
    else
    {
        velocityY = 0;
    }
}

// ============================================
// FUNCTION 3: Handle Horizontal Movement
// Concepts: Selections, Pointers, Bitwise
// ============================================
void handle_movement(char** lvl, float& player_x, float& player_y, 
                     const float speed, const int cell_size, 
                     const int Pheight, const int Pwidth)
{
    float offset_x = player_x;

    // Bitwise flags for movement direction
    int move_direction = 0;  // 0=none, bit0=right, bit1=left
    
    if (Keyboard::isKeyPressed(Keyboard::Right))
    {
        move_direction |= 1;  // Set bit 0
    }
    if (Keyboard::isKeyPressed(Keyboard::Left))
    {
        move_direction |= 2;  // Set bit 1
    }

    // Selection: move based on direction
    if (move_direction & 1)  // Check bit 0
    {
        offset_x += speed;
    }
    else if (move_direction & 2)  // Check bit 1
    {
        offset_x -= speed;
    }

    // Collision detection
    int mid_y = ((int)(player_y + Pheight / 2)) / cell_size;
    int new_left_x = ((int)offset_x) / cell_size;
    int new_right_x = ((int)(offset_x + Pwidth)) / cell_size;

    // Boundary checks
    if (mid_y < 0) mid_y = 0;
    if (mid_y >= HEIGHT) mid_y = HEIGHT - 1;
    if (new_left_x < 0) new_left_x = 0;
    if (new_right_x >= WIDTH) new_right_x = WIDTH - 1;

    // Check collision
    char left_check = *(*(lvl + mid_y) + new_left_x);
    char right_check = *(*(lvl + mid_y) + new_right_x);

    // Selection: only move if clear
    if (left_check != '#' && right_check != '#')
    {
        player_x = offset_x;
    }

    // Keep in bounds
    if (player_x < 0) player_x = 0;
    if (player_x > SCREEN_X - Pwidth) player_x = SCREEN_X - Pwidth;
}

// ============================================
// FUNCTION 4: Handle Jumping
// Concepts: Selections
// ============================================
void handle_jump(float& velocityY, bool onGround, const float jumpStrength)
{
    // Selection: can only jump if on ground
    if (Keyboard::isKeyPressed(Keyboard::Space) && onGround)
    {
        velocityY = jumpStrength;
    }
}

// ============================================
// FUNCTION 5: Initialize Level with Pointers
// Concepts: Pointers, Dynamic Memory, Loops
// ============================================
char** initialize_level(const int height, const int width)
{
    // Allocate pointer array
    char** lvl = new char*[height];
    
    // Loop to allocate each row
    for (int i = 0; i < height; i++)
    {
        lvl[i] = new char[width];
        
        // Initialize with empty spaces using pointers
        for (int j = 0; j < width; j++)
        {
            *(*(lvl + i) + j) = '.';
        }
    }
    
    return lvl;
}

// ============================================
// FUNCTION 6: Create Platform Pattern
// Concepts: Loops, Selections, Arrays, Pointers
// ============================================
void create_level_platforms(char** lvl, const int height, const int width)
{
    // Create bottom floor using loop and pointers
    for (int j = 0; j < width; j++)
    {
        *(*(lvl + (height - 1)) + j) = '#';
    }

    // Create platforms at specific locations using selections
    // Platform 1 (left side)
    for (int j = 2; j < 6; j++)
    {
        *(*(lvl + 10) + j) = '#';
    }

    // Platform 2 (center-left)
    for (int j = 7; j < 10; j++)
    {
        *(*(lvl + 7) + j) = '#';
    }

    // Platform 3 (center-right) 
    for (int j = 10; j < 14; j++)
    {
        *(*(lvl + 9) + j) = '#';
    }

    // Platform 4 (right side)
    for (int j = 14; j < 17; j++)
    {
        *(*(lvl + 6) + j) = '#';
    }

    // Upper platforms
    for (int j = 4; j < 8; j++)
    {
        *(*(lvl + 4) + j) = '#';
    }

    for (int j = 11; j < 15; j++)
    {
        *(*(lvl + 3) + j) = '#';
    }
}

// ============================================
// FUNCTION 7: Count Blocks (Statistics)
// Concepts: Loops, Selections, Pointers, Arrays
// ============================================
int count_blocks(char** lvl, const int height, const int width)
{
    int count = 0;
    
    // Loop through entire level
    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            // Selection: count blocks
            if (*(*(lvl + i) + j) == '#')
            {
                count++;
            }
        }
    }
    
    return count;
}

// ============================================
// FUNCTION 8: Save Level to File
// Concepts: File Handling, Loops, Pointers
// ============================================
void save_level(const char* filename, char** lvl, const int height, const int width)
{
    ofstream file(filename);
    
    // Selection: check if file opened
    if (!file.is_open())
    {
        cout << "Could not save level" << endl;
        return;
    }

    // Loop to write data
    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            file << *(*(lvl + i) + j) << " ";
        }
        file << "\n";
    }

    file.close();
    cout << "Level saved!" << endl;
}

// ============================================
// FUNCTION 9: Load Level from File
// Concepts: File Handling, Loops, Selections
// ============================================
bool load_level(const char* filename, char** lvl, const int height, const int width)
{
    ifstream file(filename);
    
    // Selection: check file
    if (!file.is_open())
    {
        return false;
    }

    // Loop to read data
    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            char ch;
            file >> ch;
            *(*(lvl + i) + j) = ch;
        }
    }

    file.close();
    return true;
}

// ============================================
// FUNCTION 10: Generate Random Platform
// Concepts: rand(), Loops, Selections, Pointers
// ============================================
void add_random_platform(char** lvl, const int height, const int width)
{
    // Use rand() to generate random position
    int plat_width = 3 + rand() % 4;  // 3 to 6 blocks
    int plat_y = 3 + rand() % (height - 5);
    int plat_x = 1 + rand() % (width - plat_width - 1);

    // Loop to create platform
    for (int j = plat_x; j < plat_x + plat_width; j++)
    {
        // Selection: boundary check
        if (j >= 0 && j < width && plat_y >= 0 && plat_y < height)
        {
            *(*(lvl + plat_y) + j) = '#';
        }
    }
}

// ============================================
// FUNCTION 11: Free Memory
// Concepts: Pointers, Loops
// ============================================
void free_level(char** lvl, const int height)
{
    for (int i = 0; i < height; i++)
    {
        delete[] lvl[i];
    }
    delete[] lvl;
}

// ============================================
// MAIN FUNCTION
// ============================================
int main()
{
    // Seed random generator
    srand(time(0));

    // Create window
    RenderWindow window(VideoMode(SCREEN_X, SCREEN_Y), "Tumble-POP Phase 1");
    window.setVerticalSyncEnabled(true);
    window.setFramerateLimit(60);

    // Initialize level using pointers
    char** lvl = initialize_level(HEIGHT, WIDTH);
    create_level_platforms(lvl, HEIGHT, WIDTH);

    // Textures and Sprites
    Texture bgTex, blockTexture, playerTexture;
    Sprite bgSprite, blockSprite, playerSprite;

    // Load background (with error check - selection)
    if (!bgTex.loadFromFile("Data/bg.png"))
    {
        cout << "ERROR: Cannot load Data/bg.png" << endl;
        free_level(lvl, HEIGHT);
        return -1;
    }
    bgSprite.setTexture(bgTex);
    bgSprite.setPosition(0, 0);

    // Load block texture (with error check)
    if (!blockTexture.loadFromFile("Data/block1.png"))
    {
        cout << "ERROR: Cannot load Data/block1.png" << endl;
        free_level(lvl, HEIGHT);
        return -1;
    }
    blockSprite.setTexture(blockTexture);

    // Load player texture (with error check)
    if (!playerTexture.loadFromFile("Data/player.png"))
    {
        cout << "ERROR: Cannot load Data/player.png" << endl;
        free_level(lvl, HEIGHT);
        return -1;
    }
    playerSprite.setTexture(playerTexture);
    playerSprite.setScale(3, 3);

    // Music initialization (using openFromFile as per SFML docs)
    Music lvlMusic;
    if (!lvlMusic.openFromFile("Data/mus.ogg"))
    {
        cout << "WARNING: Cannot load Data/mus.ogg (continuing without music)" << endl;
    }
    else
    {
        lvlMusic.setVolume(20);
        lvlMusic.setLoop(true);
        lvlMusic.play();
    }

    // Player variables
    float player_x = 500.0f;
    float player_y = 100.0f;
    const float speed = 5.0f;
    const float jumpStrength = -20.0f;
    const float gravity = 1.0f;
    const float terminal_Velocity = 20.0f;
    const int PlayerHeight = 102;
    const int PlayerWidth = 96;

    float offset_y = 0.0f;
    float velocityY = 0.0f;
    bool onGround = false;

    // Display statistics
    int total_blocks = count_blocks(lvl, HEIGHT, WIDTH);
    cout << "=== PHASE 1 GAME STARTED ===" << endl;
    cout << "Total blocks in level: " << total_blocks << endl;
    cout << "Controls: Arrow Keys=Move, Space=Jump, R=Random Platform, S=Save, Esc=Quit" << endl;

    Event ev;

    // Main game loop
    while (window.isOpen())
    {
        // Event polling loop
        while (window.pollEvent(ev))
        {
            // Selection: check event type
            if (ev.type == Event::Closed)
            {
                window.close();
            }

            // Selection: key press events
            if (ev.type == Event::KeyPressed)
            {
                // Switch selection for different keys
                if (ev.key.code == Keyboard::S)
                {
                    save_level("level_saved.txt", lvl, HEIGHT, WIDTH);
                }
                else if (ev.key.code == Keyboard::R)
                {
                    add_random_platform(lvl, HEIGHT, WIDTH);
                    cout << "Random platform added! Total blocks: " 
                         << count_blocks(lvl, HEIGHT, WIDTH) << endl;
                }
            }
        }

        // Selection: close on Escape
        if (Keyboard::isKeyPressed(Keyboard::Escape))
        {
            window.close();
        }

        // Update game logic
        handle_movement(lvl, player_x, player_y, speed, CELL_SIZE, 
                       PlayerHeight, PlayerWidth);
        handle_jump(velocityY, onGround, jumpStrength);
        player_gravity(lvl, offset_y, velocityY, onGround, gravity, 
                      terminal_Velocity, player_x, player_y, CELL_SIZE, 
                      PlayerHeight, PlayerWidth);

        // Update sprite position
        playerSprite.setPosition(player_x, player_y);

        // Render everything
        window.clear();
        display_level(window, lvl, bgSprite, blockSprite, HEIGHT, WIDTH, CELL_SIZE);
        window.draw(playerSprite);
        window.display();
    }

    // Cleanup
    lvlMusic.stop();
    free_level(lvl, HEIGHT);

    cout << "Game closed. Thanks for playing!" << endl;
    return 0;
}