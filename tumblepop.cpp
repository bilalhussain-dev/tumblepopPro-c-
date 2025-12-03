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
// CONSTANTS
// ============================================
const int SCREEN_X = 1136;
const int SCREEN_Y = 896;
const int CELL_SIZE = 64;
const int HEIGHT = 14;
const int WIDTH = 18;
const float PI = 3.14159265f;

// ============================================
// STRUCTS FOR GAME OBJECTS
// ============================================

// Enemy structure
struct Enemy {
    float x, y;           // Position
    float vx, vy;         // Velocity
    int type;             // 0=red, 1=orange
    bool active;          // Is enemy alive
    bool captured;        // Is captured by player
    bool rolling;         // Is rolling (projectile state)
    float roll_angle;     // Rolling rotation angle
};

// Projectile structure (for released enemies)
struct Projectile {
    float x, y;           // Position
    float vx, vy;         // Velocity
    float angle;          // Launch angle
    bool active;          // Is projectile active
    int enemy_type;       // Which enemy type
};

// Cloud platform structure
struct Cloud {
    float x, y;           // Position
    float vy;             // Vertical velocity
    bool moving_up;       // Direction
    bool has_producer;    // Has enemy producer on top
};

// Boss tentacle structure
struct Tentacle {
    float x, y;           // Position
    float lifetime;       // How long it stays
    bool active;          // Is visible
};

// Boss structure
struct Boss {
    float x, y;           // Position
    int health;           // Health (starts at 10)
    bool angry;           // Angry state (health <= 2)
    bool active;          // Boss level active
};

// ============================================
// GLOBAL GAME STATE VARIABLES
// ============================================

// Captured enemies (dynamic array)
Enemy** captured_enemies = nullptr;
int captured_count = 0;

// Active enemies on screen
Enemy* enemies = nullptr;
int enemy_count = 0;
int max_enemies = 10;

// Projectiles in flight
Projectile* projectiles = nullptr;
int projectile_count = 0;
int max_projectiles = 50;

// Boss tentacles (dynamic array)
Tentacle** tentacles = nullptr;
int tentacle_count = 0;

// Player rotation angle (for 360° aiming)
float player_angle = 0.0f;  // In degrees

// Lives system
int player_lives = 3;

// Boss instance
Boss boss;

// Cloud platform
Cloud cloud;

// ============================================
// FUNCTION 1: Initialize Dynamic Arrays
// Concepts: Pointers, Dynamic Memory
// ============================================
void initialize_game_arrays()
{
    // Allocate enemies array
    enemies = new Enemy[max_enemies];
    for (int i = 0; i < max_enemies; i++)
    {
        enemies[i].active = false;
    }

    // Allocate projectiles array
    projectiles = new Projectile[max_projectiles];
    for (int i = 0; i < max_projectiles; i++)
    {
        projectiles[i].active = false;
    }

    // Captured enemies starts as nullptr (no memory wasted)
    captured_enemies = nullptr;
    captured_count = 0;

    // Tentacles starts empty
    tentacles = nullptr;
    tentacle_count = 0;
}

// ============================================
// FUNCTION 2: Resize Captured Enemies Array
// Concepts: Pointers, Dynamic Memory, Loops
// ============================================
void resize_captured_array(int new_size)
{
    // Selection: if new size is 0, free everything
    if (new_size == 0)
    {
        // Loop to delete each enemy
        for (int i = 0; i < captured_count; i++)
        {
            delete captured_enemies[i];
        }
        delete[] captured_enemies;
        captured_enemies = nullptr;
        captured_count = 0;
        return;
    }

    // Create new array of pointers
    Enemy** new_array = new Enemy*[new_size];

    // Copy existing enemies (loop)
    int copy_count = (new_size < captured_count) ? new_size : captured_count;
    for (int i = 0; i < copy_count; i++)
    {
        new_array[i] = captured_enemies[i];
    }

    // Delete old array (but not the enemies themselves)
    if (captured_enemies != nullptr)
    {
        delete[] captured_enemies;
    }

    // Update pointer
    captured_enemies = new_array;
    captured_count = new_size;
}

// ============================================
// FUNCTION 3: Capture Enemy (Dynamic Resize)
// Concepts: Pointers, Dynamic Memory, LIFO Stack
// ============================================
void capture_enemy(Enemy* enemy)
{
    // Create new enemy copy
    Enemy* captured = new Enemy;
    captured->x = enemy->x;
    captured->y = enemy->y;
    captured->type = enemy->type;
    captured->active = true;
    captured->captured = true;
    captured->rolling = false;

    // Resize array to fit one more
    resize_captured_array(captured_count + 1);

    // Add to end (LIFO - Last In First Out)
    captured_enemies[captured_count - 1] = captured;

    // Deactivate original enemy
    enemy->active = false;

    cout << "Enemy captured! Total captured: " << captured_count << endl;
}

// ============================================
// FUNCTION 4: Release Enemy (Dynamic Resize)
// Concepts: Pointers, Dynamic Memory, Trigonometry
// ============================================
void release_enemy(float player_x, float player_y)
{
    // Selection: check if any enemies captured
    if (captured_count == 0)
    {
        return;
    }

    // Get last captured enemy (LIFO)
    Enemy* released = captured_enemies[captured_count - 1];

    // Find empty projectile slot (loop)
    for (int i = 0; i < max_projectiles; i++)
    {
        if (!projectiles[i].active)
        {
            // Calculate velocity from angle (trigonometry)
            float speed = 15.0f;
            float rad_angle = player_angle * PI / 180.0f;
            
            projectiles[i].x = player_x + 48;  // Center of player
            projectiles[i].y = player_y + 51;
            projectiles[i].vx = cos(rad_angle) * speed;
            projectiles[i].vy = sin(rad_angle) * speed;
            projectiles[i].angle = player_angle;
            projectiles[i].active = true;
            projectiles[i].enemy_type = released->type;

            cout << "Enemy released at angle: " << player_angle << " degrees" << endl;
            
            break;
        }
    }

    // Delete the released enemy
    delete released;

    // Resize array to be smaller
    resize_captured_array(captured_count - 1);
}

// ============================================
// FUNCTION 5: Update Player Rotation (360°)
// Concepts: Selections, Bitwise, Math
// ============================================
void update_player_rotation()
{
    // WASD keys control rotation angle
    float rotation_speed = 3.0f;

    // Bitwise flags for rotation direction
    int rotate_dir = 0;  // bit0=W, bit1=A, bit2=S, bit3=D

    if (Keyboard::isKeyPressed(Keyboard::W))
        rotate_dir |= 1;  // Up
    if (Keyboard::isKeyPressed(Keyboard::A))
        rotate_dir |= 2;  // Left
    if (Keyboard::isKeyPressed(Keyboard::S))
        rotate_dir |= 4;  // Down
    if (Keyboard::isKeyPressed(Keyboard::D))
        rotate_dir |= 8;  // Right

    // Selection: calculate angle based on keys
    if (rotate_dir & 1) {  // W - point up
        if (rotate_dir & 2)       // W+A - up-left
            player_angle = 135.0f;
        else if (rotate_dir & 8)  // W+D - up-right
            player_angle = 45.0f;
        else
            player_angle = 90.0f; // straight up
    }
    else if (rotate_dir & 4) {  // S - point down
        if (rotate_dir & 2)       // S+A - down-left
            player_angle = 225.0f;
        else if (rotate_dir & 8)  // S+D - down-right
            player_angle = 315.0f;
        else
            player_angle = 270.0f; // straight down
    }
    else if (rotate_dir & 2) {  // A - point left
        player_angle = 180.0f;
    }
    else if (rotate_dir & 8) {  // D - point right
        player_angle = 0.0f;
    }

    // Keep angle in 0-360 range (selection)
    if (player_angle < 0) player_angle += 360.0f;
    if (player_angle >= 360.0f) player_angle -= 360.0f;
}

// ============================================
// FUNCTION 6: Update Projectiles Physics
// Concepts: Loops, Selections, Pointers, Math
// ============================================
void update_projectiles(char** lvl, const int cell_size)
{
    // Loop through all projectiles
    for (int i = 0; i < max_projectiles; i++)
    {
        // Selection: skip inactive projectiles
        if (!projectiles[i].active)
            continue;

        // Update position
        projectiles[i].x += projectiles[i].vx;
        projectiles[i].y += projectiles[i].vy;

        // Apply gravity
        projectiles[i].vy += 0.5f;

        // Check collision with level (using pointer access)
        int grid_x = (int)projectiles[i].x / cell_size;
        int grid_y = (int)projectiles[i].y / cell_size;

        // Boundary checks (selections)
        if (grid_x < 0 || grid_x >= WIDTH || grid_y < 0 || grid_y >= HEIGHT)
        {
            projectiles[i].active = false;
            continue;
        }

        // Check if hit block
        if (*(*(lvl + grid_y) + grid_x) == '#')
        {
            projectiles[i].active = false;
            // TODO: Ball Breaker power-up (split projectile)
        }

        // Check if out of screen
        if (projectiles[i].y > SCREEN_Y || projectiles[i].x < 0 || projectiles[i].x > SCREEN_X)
        {
            projectiles[i].active = false;
        }
    }
}

// ============================================
// FUNCTION 7: Spawn Enemy
// Concepts: Loops, Selections, rand()
// ============================================
void spawn_enemy(float x, float y, int type)
{
    // Find empty slot (loop)
    for (int i = 0; i < max_enemies; i++)
    {
        // Selection: check if slot available
        if (!enemies[i].active)
        {
            enemies[i].x = x;
            enemies[i].y = y;
            enemies[i].vx = (rand() % 3 - 1) * 2.0f;  // Random direction
            enemies[i].vy = 0;
            enemies[i].type = type;
            enemies[i].active = true;
            enemies[i].captured = false;
            enemies[i].rolling = false;
            
            cout << "Enemy spawned at (" << x << ", " << y << ")" << endl;
            break;
        }
    }
}

// ============================================
// FUNCTION 8: Update Enemies AI
// Concepts: Loops, Selections, Pointers
// ============================================
void update_enemies(char** lvl, const int cell_size, float player_x, float player_y)
{
    // Loop through all enemies
    for (int i = 0; i < max_enemies; i++)
    {
        // Selection: skip inactive
        if (!enemies[i].active)
            continue;

        // Basic AI: random movement
        enemies[i].x += enemies[i].vx;
        enemies[i].y += enemies[i].vy;

        // Apply gravity
        enemies[i].vy += 0.5f;
        if (enemies[i].vy > 10) enemies[i].vy = 10;

        // Check collision with ground
        int grid_y = ((int)(enemies[i].y + 32)) / cell_size;
        int grid_x = ((int)enemies[i].x) / cell_size;

        if (grid_y >= 0 && grid_y < HEIGHT && grid_x >= 0 && grid_x < WIDTH)
        {
            if (*(*(lvl + grid_y) + grid_x) == '#')
            {
                enemies[i].vy = 0;
                enemies[i].y = grid_y * cell_size - 32;
            }
        }

        // Random direction change (rand())
        if (rand() % 100 < 2)  // 2% chance per frame
        {
            enemies[i].vx *= -1;
        }

        // TODO: Following mode when boss is angry
    }
}

// ============================================
// FUNCTION 9: Check Player-Enemy Collision
// Concepts: Loops, Selections, Math
// ============================================
bool check_collision(float x1, float y1, float w1, float h1,
                     float x2, float y2, float w2, float h2)
{
    // Rectangle collision (selections)
    if (x1 < x2 + w2 && x1 + w1 > x2 &&
        y1 < y2 + h2 && y1 + h1 > y2)
    {
        return true;
    }
    return false;
}

void check_player_enemy_collision(float player_x, float player_y, int& lives)
{
    // Loop through enemies
    for (int i = 0; i < max_enemies; i++)
    {
        if (!enemies[i].active)
            continue;

        // Check collision
        if (check_collision(player_x, player_y, 96, 102,
                           enemies[i].x, enemies[i].y, 32, 32))
        {
            // TODO: Check if player can capture (E key pressed)
            // For now, lose life
            lives--;
            enemies[i].active = false;
            cout << "Hit by enemy! Lives: " << lives << endl;
        }
    }
}

// ============================================
// FUNCTION 10: Display Level
// Concepts: Loops, Arrays, Pointers, Selections
// ============================================
void display_level(RenderWindow& window, char** lvl, Sprite& bgSprite,
                   Sprite& blockSprite, const int height, const int width,
                   const int cell_size)
{
    window.draw(bgSprite);

    // Loop through level grid
    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            // Selection: check block type using pointer
            if (*(*(lvl + i) + j) == '#')
            {
                blockSprite.setPosition(j * cell_size, i * cell_size);
                window.draw(blockSprite);
            }
        }
    }
}

// ============================================
// FUNCTION 11: Player Gravity
// (From Phase 1, kept for compatibility)
// ============================================
void player_gravity(char** lvl, float& offset_y, float& velocityY,
                    bool& onGround, const float gravity,
                    const float terminal_Velocity, const float player_x,
                    float& player_y, const int cell_size,
                    const int Pheight, const int Pwidth)
{
    offset_y = player_y;
    offset_y += velocityY;

    int bottom_y = ((int)(offset_y + Pheight)) / cell_size;
    int left_x = ((int)player_x) / cell_size;
    int right_x = ((int)(player_x + Pwidth)) / cell_size;
    int mid_x = ((int)(player_x + Pwidth / 2)) / cell_size;

    if (bottom_y >= HEIGHT) bottom_y = HEIGHT - 1;
    if (left_x >= WIDTH) left_x = WIDTH - 1;
    if (right_x >= WIDTH) right_x = WIDTH - 1;
    if (mid_x >= WIDTH) mid_x = WIDTH - 1;
    if (bottom_y < 0) bottom_y = 0;
    if (left_x < 0) left_x = 0;

    char bottom_left = *(*(lvl + bottom_y) + left_x);
    char bottom_right = *(*(lvl + bottom_y) + right_x);
    char bottom_mid = *(*(lvl + bottom_y) + mid_x);

    if (bottom_left == '#' || bottom_mid == '#' || bottom_right == '#')
    {
        onGround = true;
    }
    else
    {
        player_y = offset_y;
        onGround = false;
    }

    if (!onGround)
    {
        velocityY += gravity;
        if (velocityY >= terminal_Velocity)
            velocityY = terminal_Velocity;
    }
    else
    {
        velocityY = 0;
    }
}

// ============================================
// FUNCTION 12: Handle Movement (Phase 1)
// ============================================
void handle_movement(char** lvl, float& player_x, float& player_y,
                     const float speed, const int cell_size,
                     const int Pheight, const int Pwidth)
{
    float offset_x = player_x;

    int move_direction = 0;

    if (Keyboard::isKeyPressed(Keyboard::Left))
        move_direction |= 1;
    if (Keyboard::isKeyPressed(Keyboard::Right))
        move_direction |= 2;

    if (move_direction & 1)
        offset_x -= speed;
    else if (move_direction & 2)
        offset_x += speed;

    int mid_y = ((int)(player_y + Pheight / 2)) / cell_size;
    int new_left_x = ((int)offset_x) / cell_size;
    int new_right_x = ((int)(offset_x + Pwidth)) / cell_size;

    if (mid_y < 0) mid_y = 0;
    if (mid_y >= HEIGHT) mid_y = HEIGHT - 1;
    if (new_left_x < 0) new_left_x = 0;
    if (new_right_x >= WIDTH) new_right_x = WIDTH - 1;

    char left_check = *(*(lvl + mid_y) + new_left_x);
    char right_check = *(*(lvl + mid_y) + new_right_x);

    if (left_check != '#' && right_check != '#')
    {
        player_x = offset_x;
    }

    if (player_x < 0) player_x = 0;
    if (player_x > SCREEN_X - Pwidth) player_x = SCREEN_X - Pwidth;
}

// ============================================
// FUNCTION 13: Handle Jump
// ============================================
void handle_jump(float& velocityY, bool onGround, const float jumpStrength)
{
    if (Keyboard::isKeyPressed(Keyboard::Up) && onGround)
    {
        velocityY = jumpStrength;
    }
}

// ============================================
// FUNCTION 14: Initialize Level
// ============================================
char** initialize_level(const int height, const int width)
{
    char** lvl = new char*[height];

    for (int i = 0; i < height; i++)
    {
        lvl[i] = new char[width];

        for (int j = 0; j < width; j++)
        {
            *(*(lvl + i) + j) = '.';
        }
    }

    return lvl;
}

// ============================================
// FUNCTION 15: Create Platforms
// ============================================
void create_level_platforms(char** lvl, const int height, const int width)
{
    // Bottom floor
    for (int j = 0; j < width; j++)
    {
        *(*(lvl + (height - 1)) + j) = '#';
    }

    // Various platforms
    for (int j = 2; j < 6; j++)
        *(*(lvl + 10) + j) = '#';

    for (int j = 7; j < 10; j++)
        *(*(lvl + 7) + j) = '#';

    for (int j = 10; j < 14; j++)
        *(*(lvl + 9) + j) = '#';

    for (int j = 14; j < 17; j++)
        *(*(lvl + 6) + j) = '#';

    for (int j = 4; j < 8; j++)
        *(*(lvl + 4) + j) = '#';

    for (int j = 11; j < 15; j++)
        *(*(lvl + 3) + j) = '#';
}

// ============================================
// FUNCTION 16: Free Level Memory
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
// FUNCTION 17: Save Game State
// Concepts: File Handling, Loops, Pointers
// ============================================
void save_game_state(const char* filename, float player_x, float player_y,
                     int lives, int captured)
{
    ofstream file(filename);

    if (!file.is_open())
    {
        cout << "Could not save game" << endl;
        return;
    }

    // Write player data
    file << player_x << " " << player_y << "\n";
    file << lives << "\n";
    file << player_angle << "\n";
    file << captured << "\n";

    // Write captured enemies
    for (int i = 0; i < captured_count; i++)
    {
        file << captured_enemies[i]->type << " ";
    }
    file << "\n";

    // Write active enemies
    file << enemy_count << "\n";
    for (int i = 0; i < max_enemies; i++)
    {
        if (enemies[i].active)
        {
            file << enemies[i].x << " " << enemies[i].y << " "
                 << enemies[i].type << "\n";
        }
    }

    file.close();
    cout << "=== GAME SAVED ===" << endl;
}

// ============================================
// MAIN FUNCTION
// ============================================
int main()
{
    srand(time(0));

    RenderWindow window(VideoMode(SCREEN_X, SCREEN_Y), "Tumble-POP Phase 2");
    window.setVerticalSyncEnabled(true);
    window.setFramerateLimit(60);

    // Initialize dynamic arrays
    initialize_game_arrays();

    // Initialize level
    char** lvl = initialize_level(HEIGHT, WIDTH);
    create_level_platforms(lvl, HEIGHT, WIDTH);

    // Load textures
    Texture bgTex, blockTexture, playerTexture, enemyTex, projectileTex;
    Sprite bgSprite, blockSprite, playerSprite, enemySprite, projectileSprite;

    if (!bgTex.loadFromFile("Data/bg.png"))
    {
        cout << "ERROR: Cannot load bg.png" << endl;
        return -1;
    }
    bgSprite.setTexture(bgTex);

    if (!blockTexture.loadFromFile("Data/block1.png"))
    {
        cout << "ERROR: Cannot load block1.png" << endl;
        return -1;
    }
    blockSprite.setTexture(blockTexture);

    if (!playerTexture.loadFromFile("Data/player.png"))
    {
        cout << "ERROR: Cannot load player.png" << endl;
        return -1;
    }
    playerSprite.setTexture(playerTexture);
    playerSprite.setScale(3, 3);

    // Load enemy sprites
    if (!enemyTex.loadFromFile("Data/enemy1.png"))
    {
        cout << "WARNING: Cannot load enemy1.png" << endl;
    }
    else
    {
        enemySprite.setTexture(enemyTex);
        enemySprite.setScale(2, 2);
    }

    // Load projectile sprite
    if (!projectileTex.loadFromFile("Data/projectile.png"))
    {
        cout << "WARNING: Cannot load projectile.png" << endl;
    }
    else
    {
        projectileSprite.setTexture(projectileTex);
        projectileSprite.setScale(1.5, 1.5);
    }

    // Music
    Music lvlMusic;
    if (!lvlMusic.openFromFile("Data/mus.ogg"))
    {
        cout << "WARNING: Cannot load music" << endl;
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

    // Spawn some test enemies
    spawn_enemy(300, 200, 0);
    spawn_enemy(500, 200, 0);
    spawn_enemy(700, 200, 1);

    cout << "=== PHASE 2 STARTED ===" << endl;
    cout << "CONTROLS:" << endl;
    cout << "  Arrow Keys = Move/Jump" << endl;
    cout << "  WASD = Aim (360 degrees)" << endl;
    cout << "  E = Capture Enemy" << endl;
    cout << "  Q = Release Enemy" << endl;
    cout << "  P = Save Game" << endl;
    cout << "  Lives: " << player_lives << endl;

    Event ev;
    Clock game_clock;

    // Main game loop
    while (window.isOpen())
    {
        float delta_time = game_clock.restart().asSeconds();

        // Event polling
        while (window.pollEvent(ev))
        {
            if (ev.type == Event::Closed)
            {
                window.close();
            }

            if (ev.type == Event::KeyPressed)
            {
                // Capture enemy (E key)
                if (ev.key.code == Keyboard::E)
                {
                    // Check if near enemy
                    for (int i = 0; i < max_enemies; i++)
                    {
                        if (enemies[i].active)
                        {
                            if (check_collision(player_x, player_y, 96, 102,
                                              enemies[i].x, enemies[i].y, 32, 32))
                            {
                                capture_enemy(&enemies[i]);
                                break;
                            }
                        }
                    }
                }

                // Release enemy (Q key)
                if (ev.key.code == Keyboard::Q)
                {
                    release_enemy(player_x, player_y);
                }

                // Save game (P key)
                if (ev.key.code == Keyboard::P)
                {
                    save_game_state("save.txt", player_x, player_y,
                                   player_lives, captured_count);
                }
            }
        }

        if (Keyboard::isKeyPressed(Keyboard::Escape))
        {
            window.close();
        }

        // Update game logic
        update_player_rotation();
        handle_movement(lvl, player_x, player_y, speed, CELL_SIZE,
                       PlayerHeight, PlayerWidth);
        handle_jump(velocityY, onGround, jumpStrength);
        player_gravity(lvl, offset_y, velocityY, onGround, gravity,
                      terminal_Velocity, player_x, player_y, CELL_SIZE,
                      PlayerHeight, PlayerWidth);

        update_enemies(lvl, CELL_SIZE, player_x, player_y);
        update_projectiles(lvl, CELL_SIZE);
        check_player_enemy_collision(player_x, player_y, player_lives);

        // Check if game over
        if (player_lives <= 0)
        {
            cout << "GAME OVER!" << endl;
            window.close();
        }

        // Render
        window.clear();
        display_level(window, lvl, bgSprite, blockSprite, HEIGHT, WIDTH, CELL_SIZE);

        // Draw enemies
        for (int i = 0; i < max_enemies; i++)
        {
            if (enemies[i].active)
            {
                enemySprite.setPosition(enemies[i].x, enemies[i].y);
                window.draw(enemySprite);
            }
        }

        // Draw projectiles
        for (int i = 0; i < max_projectiles; i++)
        {
            if (projectiles[i].active)
            {
                projectileSprite.setPosition(projectiles[i].x, projectiles[i].y);
                window.draw(projectileSprite);
            }
        }

        // Draw player
        playerSprite.setPosition(player_x, player_y);
        window.draw(playerSprite);

        // TODO: Draw UI (lives, captured count, angle indicator)

        window.display();
    }

    // Cleanup
    lvlMusic.stop();
    free_level(lvl, HEIGHT);
    
    // Free dynamic arrays
    delete[] enemies;
    delete[] projectiles;
    resize_captured_array(0);  // Frees captured enemies
    
    cout << "Game closed." << endl;
    return 0;
}