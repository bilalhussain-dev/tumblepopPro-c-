#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <cstring>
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
int CELL_SIZE = 64;
int HEIGHT = 14;
int WIDTH = 18;
const float PI = 3.14159265f;
const int MAX_NAME_LENGTH = 50;
const float GRAVITY = 0.5f;
const float JUMP_SPEED = -12.0f;

// ============================================
// STRUCTS FOR GAME OBJECTS
// ============================================

struct Enemy {
    float x, y;
    float vx, vy;
    int type;           // 0=normal enemy, 1=minion
    bool active;
    bool captured;
    bool rolling;
    float roll_speed;
    int animation_frame;
    bool following;     // For minion following mode
};

struct Projectile {
    float x, y;
    float vx, vy;
    float angle;
    bool active;
    int enemy_type;
    int bounces;        // For Ball Breaker power-up
    float original_speed;
};

struct Cloud {
    float x, y;
    float vy;
    bool moving_up;
    bool has_producer;
    int producer_health;
};

struct Tentacle {
    float x, y;
    float lifetime;
    bool active;
};

struct Boss {
    float x, y;
    int health;
    int max_health;
    bool angry;
    bool active;
    float spawn_timer;
};

struct PowerUp {
    float x, y;
    int type;           // 0=ball_breaker, 1=bonus_power, 2=rewind
    bool active;
    float lifetime;
};

struct LeaderboardEntry {
    char name[MAX_NAME_LENGTH];
    int score;
};

struct GameSnapshot {
    float px, py;
    float player_angle;
    int lives;
    int score;
    int boss_health;
    bool boss_angry;
    int captured_count;
    int* captured_types;
};

// ============================================
// GAME STATE
// ============================================

enum GameState {
    MENU,
    LEVEL_SELECT,
    PLAYING,
    PAUSED,
    BOSS_LEVEL,
    GAME_OVER,
    LEADERBOARD_SCREEN,
    CONTROLS_SCREEN
};

GameState current_state = MENU;
int current_level = 0;  // 0=tutorial, 1=level1, 2=boss

// Dynamic arrays
Enemy** captured_enemies = nullptr;
int captured_count = 0;

Enemy* enemies = nullptr;
int enemy_count = 0;
int max_enemies = 100;

Projectile* projectiles = nullptr;
int projectile_count = 0;
int max_projectiles = 200;

Tentacle** tentacles = nullptr;
int tentacle_count = 0;

PowerUp* powerups = nullptr;
int powerup_count = 0;
int max_powerups = 10;

LeaderboardEntry* leaderboard = nullptr;
int leaderboard_size = 7;

// Rewind system
GameSnapshot* rewind_buffer = nullptr;
int rewind_buffer_size = 600;  // 10 seconds at 60fps
int rewind_index = 0;
int rewind_tokens = 0;

// Player state
float player_x = 200.0f;
float player_y = 700.0f;
float player_vx = 0.0f;
float player_vy = 0.0f;
float player_angle = 0.0f;  // For Yellow Tumblepopper (360° rotation)
int player_direction = 0;    // For Green Tumblepopper (0=right, 1=up, 2=left, 3=down)
int player_lives = 3;
int player_score = 0;
char player_name[MAX_NAME_LENGTH] = "Player";
bool is_yellow_player = true;  // true=Yellow, false=Green
bool on_ground = false;

// Power-ups
bool ball_breaker_active = false;
float ball_breaker_timer = 0.0f;
bool bonus_power_active = false;
float bonus_power_timer = 0.0f;

// Boss state
Boss boss;
Cloud cloud;

// Power-up tracking
int consecutive_captures = 0;
int minions_hit_without_damage = 0;

// Blackout (30% chance at level 1)
bool blackout_mode = false;

// Menu state
int menu_selection = 0;  // 0=Start, 1=Load Game, 2=Controls, 3=Leaderboard, 4=Exit
int level_selection = 0; // 0=Level 0 (tutorial), 1=Level 1, 2=Boss Level

bool game_paused_for_save = false;

// ============================================
// FUNCTION PROTOTYPES
// ============================================
void initialize_game_arrays();
void resize_captured_array(int new_size);
void resize_tentacle_array(int new_size);
void capture_enemy(Enemy* enemy);
void release_enemy_yellow(float angle);
void release_enemy_green();
void update_player_rotation_yellow(bool w, bool a, bool s, bool d);
void update_player_direction_green(bool w, bool a, bool s, bool d);
void update_player_physics(char** lvl);
void update_projectiles(char** lvl);
void spawn_enemy(float x, float y, int type);
void update_enemies(char** lvl, bool boss_angry);
void update_boss();
void update_tentacles(float delta_time);
void spawn_tentacle();
void update_cloud(float delta_time);
void update_powerups(float delta_time);
void spawn_powerup(float x, float y, int type);
bool check_collision(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2);
void check_projectile_enemy_collision();
void check_projectile_boss_collision();
void check_player_enemy_collision();
void check_player_powerup_collision();
void save_game_state(const char* filename);
bool load_game_state(const char* filename);
void save_leaderboard(const char* filename);
void load_leaderboard(const char* filename);
void add_to_leaderboard(const char* name, int score);
void sort_leaderboard();
char** initialize_level(const int height, const int width);
void create_level_platforms(char** lvl, const int height, const int width, int level_num);
void resize_level_for_boss(char**& lvl);
void free_level(char** lvl, const int height);
void add_rewind_snapshot();
void use_rewind_token();
void initialize_rewind_buffer();
void free_rewind_buffer();

// ============================================
// FUNCTION IMPLEMENTATIONS
// ============================================

void initialize_game_arrays()
{
    enemies = new Enemy[max_enemies];
    for (int i = 0; i < max_enemies; i++)
    {
        enemies[i].active = false;
        enemies[i].animation_frame = 0;
        enemies[i].following = false;
    }

    projectiles = new Projectile[max_projectiles];
    for (int i = 0; i < max_projectiles; i++)
    {
        projectiles[i].active = false;
        projectiles[i].bounces = 0;
    }

    powerups = new PowerUp[max_powerups];
    for (int i = 0; i < max_powerups; i++)
    {
        powerups[i].active = false;
    }

    leaderboard = new LeaderboardEntry[leaderboard_size];
    for (int i = 0; i < leaderboard_size; i++)
    {
        strcpy(leaderboard[i].name, "---");
        leaderboard[i].score = 0;
    }

    captured_enemies = nullptr;
    captured_count = 0;
    tentacles = nullptr;
    tentacle_count = 0;
    
    initialize_rewind_buffer();
}

void initialize_rewind_buffer()
{
    rewind_buffer = new GameSnapshot[rewind_buffer_size];
    for (int i = 0; i < rewind_buffer_size; i++)
    {
        rewind_buffer[i].captured_types = nullptr;
        rewind_buffer[i].captured_count = 0;
    }
    rewind_index = 0;
}

void free_rewind_buffer()
{
    if (rewind_buffer)
    {
        for (int i = 0; i < rewind_buffer_size; i++)
        {
            if (rewind_buffer[i].captured_types)
            {
                delete[] rewind_buffer[i].captured_types;
            }
        }
        delete[] rewind_buffer;
        rewind_buffer = nullptr;
    }
}

void resize_captured_array(int new_size)
{
    if (new_size == 0)
    {
        for (int i = 0; i < captured_count; i++)
        {
            delete captured_enemies[i];
        }
        if (captured_enemies != nullptr)
        {
            delete[] captured_enemies;
        }
        captured_enemies = nullptr;
        captured_count = 0;
        return;
    }

    Enemy** new_array = new Enemy*[new_size];
    int copy_count = (new_size < captured_count) ? new_size : captured_count;
    
    for (int i = 0; i < copy_count; i++)
    {
        new_array[i] = captured_enemies[i];
    }

    if (captured_enemies != nullptr)
    {
        delete[] captured_enemies;
    }

    captured_enemies = new_array;
    captured_count = new_size;
}

void resize_tentacle_array(int new_size)
{
    if (new_size == 0)
    {
        for (int i = 0; i < tentacle_count; i++)
        {
            delete tentacles[i];
        }
        if (tentacles != nullptr)
        {
            delete[] tentacles;
        }
        tentacles = nullptr;
        tentacle_count = 0;
        return;
    }

    Tentacle** new_array = new Tentacle*[new_size];
    int copy_count = (new_size < tentacle_count) ? new_size : tentacle_count;
    
    for (int i = 0; i < copy_count; i++)
    {
        new_array[i] = tentacles[i];
    }

    if (tentacles != nullptr)
    {
        delete[] tentacles;
    }

    tentacles = new_array;
    tentacle_count = new_size;
}

void capture_enemy(Enemy* enemy)
{
    Enemy* captured = new Enemy;
    captured->x = enemy->x;
    captured->y = enemy->y;
    captured->type = enemy->type;
    captured->active = true;
    captured->captured = true;

    resize_captured_array(captured_count + 1);
    captured_enemies[captured_count - 1] = captured;

    enemy->active = false;
    consecutive_captures++;
    player_score += 100;
    
    // Check for bonus power-up activation (3 captures + 3 hits without damage)
    if (consecutive_captures >= 3 && minions_hit_without_damage >= 3 && current_state == BOSS_LEVEL)
    {
        bonus_power_active = true;
        bonus_power_timer = 10.0f;
        consecutive_captures = 0;
        minions_hit_without_damage = 0;
        cout << "Bonus Power activated! Can destroy tiles for 10 seconds!" << endl;
    }

    cout << "Captured! Total: " << captured_count << " | Score: " << player_score << endl;
}

void release_enemy_yellow(float angle)
{
    if (captured_count == 0) return;

    // LIFO - release last captured
    Enemy* released = captured_enemies[captured_count - 1];
    
    // Create projectile with angle
    for (int i = 0; i < max_projectiles; i++)
    {
        if (!projectiles[i].active)
        {
            projectiles[i].x = player_x + 48;
            projectiles[i].y = player_y + 51;
            projectiles[i].angle = angle;
            float speed = 8.0f;
            projectiles[i].vx = cos(angle) * speed;
            projectiles[i].vy = sin(angle) * speed;
            projectiles[i].active = true;
            projectiles[i].enemy_type = released->type;
            projectiles[i].bounces = 0;
            projectiles[i].original_speed = speed;
            break;
        }
    }

    delete released;
    resize_captured_array(captured_count - 1);
}

void release_enemy_green()
{
    if (captured_count == 0) return;

    Enemy* released = captured_enemies[captured_count - 1];
    
    // Create projectile based on direction (90° angles only)
    for (int i = 0; i < max_projectiles; i++)
    {
        if (!projectiles[i].active)
        {
            projectiles[i].x = player_x + 48;
            projectiles[i].y = player_y + 51;
            float speed = 8.0f;
            
            // Direction: 0=right, 1=up, 2=left, 3=down
            if (player_direction == 0) {
                projectiles[i].angle = 0;
                projectiles[i].vx = speed;
                projectiles[i].vy = 0;
            } else if (player_direction == 1) {
                projectiles[i].angle = -PI/2;
                projectiles[i].vx = 0;
                projectiles[i].vy = -speed;
            } else if (player_direction == 2) {
                projectiles[i].angle = PI;
                projectiles[i].vx = -speed;
                projectiles[i].vy = 0;
            } else {
                projectiles[i].angle = PI/2;
                projectiles[i].vx = 0;
                projectiles[i].vy = speed;
            }
            
            projectiles[i].active = true;
            projectiles[i].enemy_type = released->type;
            projectiles[i].bounces = 0;
            projectiles[i].original_speed = speed;
            break;
        }
    }

    delete released;
    resize_captured_array(captured_count - 1);
}

void update_player_rotation_yellow(bool w, bool a, bool s, bool d)
{
    // Rotate based on WASD
    float rotation_speed = 0.05f;
    
    if (w) player_angle -= rotation_speed;  // Rotate counter-clockwise
    if (s) player_angle += rotation_speed;  // Rotate clockwise
    if (a) player_angle -= rotation_speed;  // Rotate counter-clockwise
    if (d) player_angle += rotation_speed;  // Rotate clockwise
    
    // Normalize angle
    while (player_angle > 2 * PI) player_angle -= 2 * PI;
    while (player_angle < 0) player_angle += 2 * PI;
}

void update_player_direction_green(bool w, bool a, bool s, bool d)
{
    // Change direction in 90° increments
    if (w) player_direction = 1;  // Up
    if (s) player_direction = 3;  // Down
    if (a) player_direction = 2;  // Left
    if (d) player_direction = 0;  // Right
}

void update_player_physics(char** lvl)
{
    // Apply gravity
    player_vy += GRAVITY;
    
    // Limit fall speed
    if (player_vy > 15.0f) player_vy = 15.0f;
    
    // Apply velocity
    player_x += player_vx;
    player_y += player_vy;
    
    // Check ground collision
    on_ground = false;
    int player_width = 96;
    int player_height = 102;
    
    int grid_left = (int)(player_x / CELL_SIZE);
    int grid_right = (int)((player_x + player_width) / CELL_SIZE);
    int grid_top = (int)(player_y / CELL_SIZE);
    int grid_bottom = (int)((player_y + player_height) / CELL_SIZE);
    
    // Check below player
    if (player_vy > 0)
    {
        for (int x = grid_left; x <= grid_right; x++)
        {
            if (x >= 0 && x < WIDTH)
            {
                int y = grid_bottom;
                if (y >= 0 && y < HEIGHT && *(*(lvl + y) + x) == '#')
                {
                    player_y = y * CELL_SIZE - player_height;
                    player_vy = 0;
                    on_ground = true;
                }
            }
        }
    }
    
    // Check above player
    if (player_vy < 0)
    {
        for (int x = grid_left; x <= grid_right; x++)
        {
            if (x >= 0 && x < WIDTH)
            {
                int y = grid_top;
                if (y >= 0 && y < HEIGHT && *(*(lvl + y) + x) == '#')
                {
                    player_y = (y + 1) * CELL_SIZE;
                    player_vy = 0;
                }
            }
        }
    }
    
    // Check left/right
    if (player_vx != 0)
    {
        int check_x = player_vx > 0 ? grid_right : grid_left;
        for (int y = grid_top; y <= grid_bottom; y++)
        {
            if (y >= 0 && y < HEIGHT && check_x >= 0 && check_x < WIDTH)
            {
                if (*(*(lvl + y) + check_x) == '#')
                {
                    if (player_vx > 0)
                        player_x = check_x * CELL_SIZE - player_width;
                    else
                        player_x = (check_x + 1) * CELL_SIZE;
                    player_vx = 0;
                }
            }
        }
    }
    
    // Screen boundaries
    if (player_x < 0) player_x = 0;
    if (player_x + player_width > SCREEN_X) player_x = SCREEN_X - player_width;
    if (player_y < 0) player_y = 0;
    if (player_y + player_height > SCREEN_Y) player_y = SCREEN_Y - player_height;
}

void update_projectiles(char** lvl)
{
    for (int i = 0; i < max_projectiles; i++)
    {
        if (!projectiles[i].active) continue;
        
        // Apply angle-based physics (for yellow player)
        projectiles[i].x += projectiles[i].vx;
        projectiles[i].y += projectiles[i].vy;
        
        // Check wall collision
        int grid_x = (int)(projectiles[i].x / CELL_SIZE);
        int grid_y = (int)(projectiles[i].y / CELL_SIZE);
        
        if (grid_x < 0 || grid_x >= WIDTH || grid_y < 0 || grid_y >= HEIGHT)
        {
            if (ball_breaker_active && projectiles[i].bounces < 5)
            {
                // Reflect and split
                if (grid_x < 0 || grid_x >= WIDTH)
                {
                    projectiles[i].vx = -projectiles[i].vx;
                    projectiles[i].x = (grid_x < 0) ? 0 : (WIDTH - 1) * CELL_SIZE;
                }
                if (grid_y < 0 || grid_y >= HEIGHT)
                {
                    projectiles[i].vy = -projectiles[i].vy;
                    projectiles[i].y = (grid_y < 0) ? 0 : (HEIGHT - 1) * CELL_SIZE;
                }
                
                // Create split projectile
                for (int j = 0; j < max_projectiles; j++)
                {
                    if (!projectiles[j].active)
                    {
                        projectiles[j] = projectiles[i];
                        projectiles[j].vx *= 2.0f;  // Double speed
                        projectiles[j].bounces = projectiles[i].bounces + 1;
                        
                        projectiles[i].vx *= 0.5f;  // Half speed
                        projectiles[i].bounces++;
                        break;
                    }
                }
            }
            else
            {
                projectiles[i].active = false;
            }
            continue;
        }
        
        if (*(*(lvl + grid_y) + grid_x) == '#')
        {
            // Hit a wall
            if (bonus_power_active)
            {
                // Destroy tile
                *(*(lvl + grid_y) + grid_x) = '.';
                projectiles[i].active = false;
            }
            else if (ball_breaker_active && projectiles[i].bounces < 5)
            {
                // Reflect
                float dx = projectiles[i].x - grid_x * CELL_SIZE - CELL_SIZE/2;
                float dy = projectiles[i].y - grid_y * CELL_SIZE - CELL_SIZE/2;
                
                if (fabs(dx) > fabs(dy))
                {
                    projectiles[i].vx = -projectiles[i].vx;
                }
                else
                {
                    projectiles[i].vy = -projectiles[i].vy;
                }
                
                // Split
                for (int j = 0; j < max_projectiles; j++)
                {
                    if (!projectiles[j].active)
                    {
                        projectiles[j] = projectiles[i];
                        projectiles[j].vx *= 2.0f;
                        projectiles[j].vy *= 2.0f;
                        projectiles[j].bounces = projectiles[i].bounces + 1;
                        
                        projectiles[i].vx *= 0.5f;
                        projectiles[i].vy *= 0.5f;
                        projectiles[i].bounces++;
                        break;
                    }
                }
            }
            else
            {
                projectiles[i].active = false;
            }
        }
    }
}

void spawn_enemy(float x, float y, int type)
{
    for (int i = 0; i < max_enemies; i++)
    {
        if (!enemies[i].active)
        {
            enemies[i].x = x;
            enemies[i].y = y;
            enemies[i].type = type;
            enemies[i].vx = (rand() % 2 == 0) ? 2.0f : -2.0f;
            enemies[i].vy = 0;
            enemies[i].active = true;
            enemies[i].captured = false;
            enemies[i].rolling = false;
            enemies[i].following = false;
            enemy_count++;
            break;
        }
    }
}

void update_enemies(char** lvl, bool boss_angry)
{
    for (int i = 0; i < max_enemies; i++)
    {
        if (!enemies[i].active) continue;
        
        if (enemies[i].following)
        {
            // Follow player
            float dx = player_x - enemies[i].x;
            float dy = player_y - enemies[i].y;
            float dist = sqrt(dx*dx + dy*dy);
            
            if (dist > 0)
            {
                enemies[i].vx = (dx / dist) * 3.0f;
                enemies[i].vy = (dy / dist) * 3.0f;
            }
        }
        else
        {
            // Normal AI
            enemies[i].vy += GRAVITY;
            if (enemies[i].vy > 15.0f) enemies[i].vy = 15.0f;
        }
        
        enemies[i].x += enemies[i].vx;
        enemies[i].y += enemies[i].vy;
        
        // Collision with ground
        int grid_y = (int)((enemies[i].y + 32) / CELL_SIZE);
        int grid_x = (int)(enemies[i].x / CELL_SIZE);
        
        if (grid_y >= 0 && grid_y < HEIGHT && grid_x >= 0 && grid_x < WIDTH)
        {
            if (*(*(lvl + grid_y) + grid_x) == '#')
            {
                enemies[i].y = grid_y * CELL_SIZE - 32;
                enemies[i].vy = 0;
            }
        }
        
        // Reverse at edges
        if (enemies[i].x < 0 || enemies[i].x + 32 > SCREEN_X)
        {
            enemies[i].vx = -enemies[i].vx;
        }
    }
}

void update_boss()
{
    if (!boss.active) return;
    
    boss.spawn_timer -= 0.016f;
    
    // Spawn minions
    if (boss.spawn_timer <= 0)
    {
        int batch_size = boss.angry ? 5 : 3;
        for (int i = 0; i < batch_size; i++)
        {
            float spawn_x = boss.x + (rand() % 128);
            float spawn_y = boss.y + 128;
            spawn_enemy(spawn_x, spawn_y, 1);
        }
        boss.spawn_timer = boss.angry ? 3.0f : 5.0f;
    }
    
    // Check if boss should become angry
    if (boss.health <= 2 && !boss.angry)
    {
        boss.angry = true;
        
        // Make all minions follow player
        for (int i = 0; i < max_enemies; i++)
        {
            if (enemies[i].active && enemies[i].type == 1)
            {
                enemies[i].following = true;
            }
        }
        
        cout << "BOSS IS ANGRY! Minions are following you!" << endl;
    }
}

void update_tentacles(float delta_time)
{
    for (int i = 0; i < tentacle_count; i++)
    {
        tentacles[i]->lifetime -= delta_time;
        if (tentacles[i]->lifetime <= 0)
        {
            tentacles[i]->active = false;
        }
    }
    
    // Remove inactive tentacles
    int new_count = 0;
    for (int i = 0; i < tentacle_count; i++)
    {
        if (tentacles[i]->active)
        {
            new_count++;
        }
    }
    
    if (new_count < tentacle_count)
    {
        resize_tentacle_array(new_count);
    }
}

void spawn_tentacle()
{
    Tentacle* tent = new Tentacle;
    tent->x = rand() % SCREEN_X;
    tent->y = rand() % SCREEN_Y;
    tent->lifetime = 2.0f + (rand() % 30) / 10.0f;  // 2-5 seconds
    tent->active = true;
    
    resize_tentacle_array(tentacle_count + 1);
    tentacles[tentacle_count - 1] = tent;
}

void update_cloud(float delta_time)
{
    if (cloud.has_producer)
    {
        if (cloud.moving_up)
        {
            cloud.y -= cloud.vy * delta_time;
            if (cloud.y < 100) cloud.moving_up = false;
        }
        else
        {
            cloud.y += cloud.vy * delta_time;
            if (cloud.y > 300) cloud.moving_up = true;
        }
    }
}

void update_powerups(float delta_time)
{
    for (int i = 0; i < max_powerups; i++)
    {
        if (!powerups[i].active) continue;
        
        powerups[i].lifetime -= delta_time;
        if (powerups[i].lifetime <= 0)
        {
            powerups[i].active = false;
        }
    }
    
    // Update power-up timers
    if (ball_breaker_active)
    {
        ball_breaker_timer -= delta_time;
        if (ball_breaker_timer <= 0)
        {
            ball_breaker_active = false;
            cout << "Ball Breaker ended." << endl;
        }
    }
    
    if (bonus_power_active)
    {
        bonus_power_timer -= delta_time;
        if (bonus_power_timer <= 0)
        {
            bonus_power_active = false;
            cout << "Bonus Power ended." << endl;
        }
    }
}

void spawn_powerup(float x, float y, int type)
{
    for (int i = 0; i < max_powerups; i++)
    {
        if (!powerups[i].active)
        {
            powerups[i].x = x;
            powerups[i].y = y;
            powerups[i].type = type;
            powerups[i].active = true;
            powerups[i].lifetime = 10.0f;
            break;
        }
    }
}

bool check_collision(float x1, float y1, float w1, float h1,
                     float x2, float y2, float w2, float h2)
{
    return (x1 < x2 + w2 && x1 + w1 > x2 &&
            y1 < y2 + h2 && y1 + h1 > y2);
}

void check_projectile_enemy_collision()
{
    for (int i = 0; i < max_projectiles; i++)
    {
        if (!projectiles[i].active) continue;
        
        for (int j = 0; j < max_enemies; j++)
        {
            if (!enemies[j].active) continue;
            
            if (check_collision(projectiles[i].x, projectiles[i].y, 32, 32,
                               enemies[j].x, enemies[j].y, 32, 32))
            {
                enemies[j].active = false;
                projectiles[i].active = false;
                player_score += 50;
                enemy_count--;
                
                if (current_state == BOSS_LEVEL && enemies[j].type == 1)
                {
                    minions_hit_without_damage++;
                }
                
                // 10% chance to drop rewind token
                if (rand() % 10 == 0)
                {
                    spawn_powerup(enemies[j].x, enemies[j].y, 2);
                }
                
                break;
            }
        }
    }
}

void check_projectile_boss_collision()
{
    if (!boss.active) return;
    
    for (int i = 0; i < max_projectiles; i++)
    {
        if (!projectiles[i].active) continue;
        
        if (check_collision(projectiles[i].x, projectiles[i].y, 32, 32,
                           boss.x, boss.y, 128, 128))
        {
            boss.health--;
            projectiles[i].active = false;
            player_score += 200;
            
            cout << "Boss hit! Health: " << boss.health << endl;
            
            if (boss.health <= 0)
            {
                boss.active = false;
                cout << "BOSS DEFEATED!" << endl;
                current_state = GAME_OVER;
            }
        }
    }
    
    // Check tentacles
    for (int i = 0; i < max_projectiles; i++)
    {
        if (!projectiles[i].active) continue;
        
        for (int j = 0; j < tentacle_count; j++)
        {
            if (!tentacles[j]->active) continue;
            
            if (check_collision(projectiles[i].x, projectiles[i].y, 32, 32,
                               tentacles[j]->x, tentacles[j]->y, 64, 64))
            {
                // Minion reborn at tentacle location
                if (projectiles[i].enemy_type == 1)
                {
                    spawn_enemy(tentacles[j]->x, tentacles[j]->y, 1);
                }
                projectiles[i].active = false;
                break;
            }
        }
    }
}

void check_player_enemy_collision()
{
    for (int i = 0; i < max_enemies; i++)
    {
        if (!enemies[i].active) continue;
        
        if (check_collision(player_x, player_y, 96, 102,
                           enemies[i].x, enemies[i].y, 32, 32))
        {
            if (Keyboard::isKeyPressed(Keyboard::Space))
            {
                // Capture enemy
                capture_enemy(&enemies[i]);
            }
            else
            {
                // Take damage
                player_lives--;
                consecutive_captures = 0;
                minions_hit_without_damage = 0;
                enemies[i].active = false;
                
                cout << "Hit! Lives remaining: " << player_lives << endl;
                
                if (player_lives <= 0)
                {
                    current_state = GAME_OVER;
                }
            }
        }
    }
}

void check_player_powerup_collision()
{
    for (int i = 0; i < max_powerups; i++)
    {
        if (!powerups[i].active) continue;
        
        if (check_collision(player_x, player_y, 96, 102,
                           powerups[i].x, powerups[i].y, 32, 32))
        {
            if (powerups[i].type == 0)  // Ball Breaker
            {
                ball_breaker_active = true;
                ball_breaker_timer = 10.0f;
                cout << "Ball Breaker activated!" << endl;
            }
            else if (powerups[i].type == 2)  // Rewind token
            {
                rewind_tokens++;
                cout << "Rewind token collected! Total: " << rewind_tokens << endl;
            }
            
            powerups[i].active = false;
        }
    }
}

void add_rewind_snapshot()
{
    GameSnapshot& snap = rewind_buffer[rewind_index];
    
    // Free old data
    if (snap.captured_types)
    {
        delete[] snap.captured_types;
    }
    
    // Save current state
    snap.px = player_x;
    snap.py = player_y;
    snap.player_angle = player_angle;
    snap.lives = player_lives;
    snap.score = player_score;
    snap.boss_health = boss.health;
    snap.boss_angry = boss.angry;
    snap.captured_count = captured_count;
    
    if (captured_count > 0)
    {
        snap.captured_types = new int[captured_count];
        for (int i = 0; i < captured_count; i++)
        {
            snap.captured_types[i] = captured_enemies[i]->type;
        }
    }
    else
    {
        snap.captured_types = nullptr;
    }
    
    rewind_index = (rewind_index + 1) % rewind_buffer_size;
}

void use_rewind_token()
{
    if (rewind_tokens <= 0) return;
    
    // Go back 10 seconds (600 frames at 60fps)
    int target_index = (rewind_index - 600 + rewind_buffer_size) % rewind_buffer_size;
    GameSnapshot& snap = rewind_buffer[target_index];
    
    player_x = snap.px;
    player_y = snap.py;
    player_angle = snap.player_angle;
    player_lives = snap.lives;
    player_score = snap.score;
    boss.health = snap.boss_health;
    boss.angry = snap.boss_angry;
    
    // Restore captured enemies
    resize_captured_array(snap.captured_count);
    for (int i = 0; i < snap.captured_count; i++)
    {
        captured_enemies[i] = new Enemy;
        captured_enemies[i]->type = snap.captured_types[i];
    }
    
    rewind_tokens--;
    cout << "Rewound 10 seconds! Tokens remaining: " << rewind_tokens << endl;
}

void save_game_state(const char* filename)
{
    ofstream file(filename);
    if (!file.is_open()) return;
    
    file << player_x << " " << player_y << "\n";
    file << player_angle << "\n";
    file << player_lives << " " << player_score << " " << current_level << "\n";
    file << is_yellow_player << "\n";
    file << captured_count << "\n";
    
    for (int i = 0; i < captured_count; i++)
    {
        file << captured_enemies[i]->type << " ";
    }
    file << "\n";
    
    file << boss.health << " " << boss.angry << " " << boss.active << "\n";
    file << rewind_tokens << "\n";
    
    file.close();
    cout << "Game saved!" << endl;
}

bool load_game_state(const char* filename)
{
    ifstream file(filename);
    if (!file.is_open()) return false;
    
    file >> player_x >> player_y;
    file >> player_angle;
    file >> player_lives >> player_score >> current_level;
    file >> is_yellow_player;
    
    int cap_count;
    file >> cap_count;
    
    resize_captured_array(cap_count);
    for (int i = 0; i < cap_count; i++)
    {
        int type;
        file >> type;
        captured_enemies[i] = new Enemy;
        captured_enemies[i]->type = type;
    }
    
    file >> boss.health >> boss.angry >> boss.active;
    file >> rewind_tokens;
    
    file.close();
    cout << "Game loaded!" << endl;
    return true;
}

void load_leaderboard(const char* filename)
{
    ifstream file(filename);
    if (!file.is_open())
    {
        for (int i = 0; i < leaderboard_size; i++)
        {
            strcpy(leaderboard[i].name, "---");
            leaderboard[i].score = 0;
        }
        return;
    }
    
    for (int i = 0; i < leaderboard_size; i++)
    {
        file >> leaderboard[i].name >> leaderboard[i].score;
    }
    file.close();
}

void save_leaderboard(const char* filename)
{
    ofstream file(filename);
    if (!file.is_open()) return;
    
    for (int i = 0; i < leaderboard_size; i++)
    {
        file << leaderboard[i].name << " " << leaderboard[i].score << "\n";
    }
    file.close();
}

void add_to_leaderboard(const char* name, int score)
{
    for (int i = 0; i < leaderboard_size; i++)
    {
        if (score > leaderboard[i].score)
        {
            // Shift down
            for (int j = leaderboard_size - 1; j > i; j--)
            {
                leaderboard[j] = leaderboard[j - 1];
            }
            
            strcpy(leaderboard[i].name, name);
            leaderboard[i].score = score;
            break;
        }
    }
    
    save_leaderboard("leaderboard.txt");
}

void sort_leaderboard()
{
    for (int i = 0; i < leaderboard_size - 1; i++)
    {
        for (int j = i + 1; j < leaderboard_size; j++)
        {
            if (leaderboard[j].score > leaderboard[i].score)
            {
                LeaderboardEntry temp = leaderboard[i];
                leaderboard[i] = leaderboard[j];
                leaderboard[j] = temp;
            }
        }
    }
}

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

void create_level_platforms(char** lvl, const int height, const int width, int level_num)
{
    // Floor
    for (int j = 0; j < width; j++)
    {
        *(*(lvl + (height - 1)) + j) = '#';
    }
    
    if (level_num == 0)  // Tutorial level
    {
        for (int j = 5; j < 13; j++)
            *(*(lvl + 10) + j) = '#';
        for (int j = 3; j < 8; j++)
            *(*(lvl + 7) + j) = '#';
        
        // Spawn a few enemies for tutorial
        spawn_enemy(400, 600, 0);
        spawn_enemy(500, 600, 0);
    }
    else if (level_num == 1)  // Main level
    {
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
        
        // Spawn enemies
        for (int i = 0; i < 10; i++)
        {
            spawn_enemy(rand() % 900 + 100, 400, 0);
        }
        
        // Setup cloud with producer
        cloud.x = 500;
        cloud.y = 200;
        cloud.vy = 50;
        cloud.moving_up = false;
        cloud.has_producer = true;
        cloud.producer_health = 10;
        
        // 30% chance for blackout
        if (rand() % 100 < 30)
        {
            blackout_mode = true;
            cout << "BLACKOUT MODE ACTIVATED!" << endl;
        }
    }
    else if (level_num == 2)  // Boss level
    {
        // More platforms for boss level
        for (int j = 0; j < width; j += 4)
        {
            for (int k = 0; k < 2; k++)
            {
                if (j + k < width)
                    *(*(lvl + 10) + (j + k)) = '#';
            }
        }
        
        // Initialize boss
        boss.x = SCREEN_X / 2 - 64;
        boss.y = 100;
        boss.health = 10;
        boss.max_health = 10;
        boss.angry = false;
        boss.active = true;
        boss.spawn_timer = 5.0f;
    }
}

void resize_level_for_boss(char**& lvl)
{
    // Free old level
    for (int i = 0; i < HEIGHT; i++)
    {
        delete[] lvl[i];
    }
    delete[] lvl;
    
    // Resize by 1.5x
    int old_height = HEIGHT;
    int old_width = WIDTH;
    HEIGHT = (int)(HEIGHT * 1.5);
    WIDTH = (int)(WIDTH * 1.5);
    CELL_SIZE = SCREEN_X / WIDTH;
    
    lvl = initialize_level(HEIGHT, WIDTH);
    create_level_platforms(lvl, HEIGHT, WIDTH, 2);
    
    cout << "Level resized: " << WIDTH << "x" << HEIGHT << " (Cell: " << CELL_SIZE << ")" << endl;
}

void free_level(char** lvl, const int height)
{
    for (int i = 0; i < height; i++)
    {
        delete[] lvl[i];
    }
    delete[] lvl;
}

// ============================================
// MAIN GAME LOOP
// ============================================

int main()
{
    srand(time(0));
    
    RenderWindow window(VideoMode(SCREEN_X, SCREEN_Y), "TumblePop - Phase 2");
    window.setFramerateLimit(60);
    
    // Initialize
    initialize_game_arrays();
    load_leaderboard("leaderboard.txt");
    
    // Load textures
    Texture bg_tex, player_tex, enemy_tex, block_tex, projectile_tex;
    Texture octopus_tex, minion_tex, revolve_tex;
    
    if (!bg_tex.loadFromFile("/mnt/user-data/uploads/bg.png")) cout << "Failed to load bg" << endl;
    if (!player_tex.loadFromFile("/mnt/user-data/uploads/player.png")) cout << "Failed to load player" << endl;
    if (!enemy_tex.loadFromFile("/mnt/user-data/uploads/enemy1.png")) cout << "Failed to load enemy" << endl;
    if (!block_tex.loadFromFile("/mnt/user-data/uploads/block1.png")) cout << "Failed to load block" << endl;
    if (!projectile_tex.loadFromFile("/mnt/user-data/uploads/projectile.png")) cout << "Failed to load projectile" << endl;
    if (!octopus_tex.loadFromFile("/mnt/user-data/uploads/Octopus.png")) cout << "Failed to load octopus" << endl;
    if (!minion_tex.loadFromFile("/mnt/user-data/uploads/min2.png")) cout << "Failed to load minion" << endl;
    if (!revolve_tex.loadFromFile("/mnt/user-data/uploads/revolve.png")) cout << "Failed to load revolve" << endl;
    
    Sprite bg_sprite(bg_tex);
    Sprite player_sprite(player_tex);
    Sprite enemy_sprite(enemy_tex);
    Sprite block_sprite(block_tex);
    Sprite projectile_sprite(projectile_tex);
    Sprite octopus_sprite(octopus_tex);
    Sprite minion_sprite(minion_tex);
    Sprite revolve_sprite(revolve_tex);
    
    // Load music
    Music music;
    if (!music.openFromFile("/mnt/user-data/uploads/mus.ogg"))
    {
        cout << "Failed to load music" << endl;
    }
    else
    {
        music.setLoop(true);
        music.play();
    }
    
    // Font
    Font font;
    if (!font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"))
    {
        cout << "Failed to load font" << endl;
    }
    
    char** level = nullptr;
    Clock clock;
    
    while (window.isOpen())
    {
        Event event;
        while (window.pollEvent(event))
        {
            if (event.type == Event::Closed)
                window.close();
            
            if (event.type == Event::KeyPressed)
            {
                if (current_state == MENU)
                {
                    if (event.key.code == Keyboard::Up)
                    {
                        menu_selection = (menu_selection - 1 + 5) % 5;
                    }
                    else if (event.key.code == Keyboard::Down)
                    {
                        menu_selection = (menu_selection + 1) % 5;
                    }
                    else if (event.key.code == Keyboard::Enter)
                    {
                        if (menu_selection == 0)  // Start Game
                        {
                            current_state = LEVEL_SELECT;
                        }
                        else if (menu_selection == 1)  // Load Game
                        {
                            if (load_game_state("savegame.txt"))
                            {
                                if (level) free_level(level, HEIGHT);
                                level = initialize_level(HEIGHT, WIDTH);
                                create_level_platforms(level, HEIGHT, WIDTH, current_level);
                                current_state = (current_level == 2) ? BOSS_LEVEL : PLAYING;
                            }
                        }
                        else if (menu_selection == 2)  // Controls
                        {
                            current_state = CONTROLS_SCREEN;
                        }
                        else if (menu_selection == 3)  // Leaderboard
                        {
                            current_state = LEADERBOARD_SCREEN;
                        }
                        else if (menu_selection == 4)  // Exit
                        {
                            window.close();
                        }
                    }
                }
                else if (current_state == LEVEL_SELECT)
                {
                    if (event.key.code == Keyboard::Up)
                    {
                        level_selection = (level_selection - 1 + 3) % 3;
                    }
                    else if (event.key.code == Keyboard::Down)
                    {
                        level_selection = (level_selection + 1) % 3;
                    }
                    else if (event.key.code == Keyboard::Enter)
                    {
                        current_level = level_selection;
                        player_x = 200;
                        player_y = 700;
                        player_vx = 0;
                        player_vy = 0;
                        player_lives = 3;
                        player_score = 0;
                        
                        if (level) free_level(level, HEIGHT);
                        
                        if (current_level == 2)
                        {
                            resize_level_for_boss(level);
                            current_state = BOSS_LEVEL;
                        }
                        else
                        {
                            level = initialize_level(HEIGHT, WIDTH);
                            create_level_platforms(level, HEIGHT, WIDTH, current_level);
                            current_state = PLAYING;
                        }
                    }
                    else if (event.key.code == Keyboard::Escape)
                    {
                        current_state = MENU;
                    }
                }
                else if (current_state == PLAYING || current_state == BOSS_LEVEL)
                {
                    if (event.key.code == Keyboard::P || event.key.code == Keyboard::Escape)
                    {
                        current_state = PAUSED;
                        save_game_state("savegame.txt");
                    }
                    else if (event.key.code == Keyboard::R)
                    {
                        use_rewind_token();
                    }
                }
                else if (current_state == PAUSED)
                {
                    if (event.key.code == Keyboard::P || event.key.code == Keyboard::Enter)
                    {
                        current_state = (current_level == 2) ? BOSS_LEVEL : PLAYING;
                    }
                    else if (event.key.code == Keyboard::Escape)
                    {
                        current_state = MENU;
                    }
                }
                else if (current_state == CONTROLS_SCREEN || current_state == LEADERBOARD_SCREEN)
                {
                    if (event.key.code == Keyboard::Escape || event.key.code == Keyboard::Enter)
                    {
                        current_state = MENU;
                    }
                }
                else if (current_state == GAME_OVER)
                {
                    if (event.key.code == Keyboard::Enter)
                    {
                        add_to_leaderboard(player_name, player_score);
                        current_state = MENU;
                    }
                }
            }
        }
        
        float delta_time = clock.restart().asSeconds();
        
        // Update game state
        if (current_state == PLAYING || current_state == BOSS_LEVEL)
        {
            // Player input
            bool w = Keyboard::isKeyPressed(Keyboard::W);
            bool a = Keyboard::isKeyPressed(Keyboard::A);
            bool s = Keyboard::isKeyPressed(Keyboard::S);
            bool d = Keyboard::isKeyPressed(Keyboard::D);
            bool space = Keyboard::isKeyPressed(Keyboard::Space);
            bool left = Keyboard::isKeyPressed(Keyboard::Left);
            bool right = Keyboard::isKeyPressed(Keyboard::Right);
            bool up = Keyboard::isKeyPressed(Keyboard::Up);
            
            // Movement
            if (left) player_vx = -5.0f;
            else if (right) player_vx = 5.0f;
            else player_vx = 0;
            
            if (up && on_ground) player_vy = JUMP_SPEED;
            
            // Rotation/direction
            if (is_yellow_player)
            {
                update_player_rotation_yellow(w, a, s, d);
            }
            else
            {
                update_player_direction_green(w, a, s, d);
            }
            
            // Release enemy
            static bool space_pressed = false;
            if (space && !space_pressed)
            {
                if (is_yellow_player)
                    release_enemy_yellow(player_angle);
                else
                    release_enemy_green();
                space_pressed = true;
            }
            if (!space) space_pressed = false;
            
            // Update
            update_player_physics(level);
            update_projectiles(level);
            update_enemies(level, boss.angry);
            update_powerups(delta_time);
            check_player_enemy_collision();
            check_player_powerup_collision();
            check_projectile_enemy_collision();
            
            if (current_state == BOSS_LEVEL)
            {
                update_boss();
                update_tentacles(delta_time);
                update_cloud(delta_time);
                check_projectile_boss_collision();
                
                // Spawn tentacles randomly
                if (rand() % 120 == 0)
                {
                    spawn_tentacle();
                }
                
                // Check collision with tentacles and boss
                for (int i = 0; i < tentacle_count; i++)
                {
                    if (tentacles[i]->active)
                    {
                        if (check_collision(player_x, player_y, 96, 102,
                                           tentacles[i]->x, tentacles[i]->y, 64, 64))
                        {
                            player_lives--;
                            tentacles[i]->active = false;
                            if (player_lives <= 0) current_state = GAME_OVER;
                        }
                    }
                }
                
                if (boss.active && check_collision(player_x, player_y, 96, 102,
                                                   boss.x, boss.y, 128, 128))
                {
                    player_lives--;
                    if (player_lives <= 0) current_state = GAME_OVER;
                }
            }
            
            // Add rewind snapshot every frame
            add_rewind_snapshot();
        }
        
        // Render
        window.clear();
        
        if (current_state == MENU)
        {
            window.draw(bg_sprite);
            
            Text title("TUMBLE POP - PHASE 2", font, 60);
            title.setPosition(SCREEN_X/2 - 350, 100);
            title.setFillColor(Color::Yellow);
            window.draw(title);
            
            const char* menu_items[] = {"Start Game", "Load Game", "Controls", "Leaderboard", "Exit"};
            for (int i = 0; i < 5; i++)
            {
                Text item(menu_items[i], font, 40);
                item.setPosition(SCREEN_X/2 - 150, 300 + i * 80);
                item.setFillColor(i == menu_selection ? Color::Yellow : Color::White);
                window.draw(item);
            }
        }
        else if (current_state == LEVEL_SELECT)
        {
            window.draw(bg_sprite);
            
            Text title("SELECT LEVEL", font, 50);
            title.setPosition(SCREEN_X/2 - 200, 100);
            title.setFillColor(Color::Yellow);
            window.draw(title);
            
            const char* levels[] = {"Level 0 (Tutorial)", "Level 1 (Main)", "Boss Level"};
            for (int i = 0; i < 3; i++)
            {
                Text item(levels[i], font, 40);
                item.setPosition(SCREEN_X/2 - 200, 300 + i * 80);
                item.setFillColor(i == level_selection ? Color::Yellow : Color::White);
                window.draw(item);
            }
        }
        else if (current_state == CONTROLS_SCREEN)
        {
            window.draw(bg_sprite);
            
            Text title("CONTROLS", font, 50);
            title.setPosition(SCREEN_X/2 - 150, 50);
            title.setFillColor(Color::Yellow);
            window.draw(title);
            
            Text controls(
                "Arrow Keys: Move\n"
                "Up Arrow: Jump\n"
                "WASD: Rotate/Aim (Yellow) or Direction (Green)\n"
                "Space: Capture/Release Enemy\n"
                "R: Use Rewind Token\n"
                "P / ESC: Pause\n"
                "\nPress ESC to return to menu",
                font, 30
            );
            controls.setPosition(100, 200);
            controls.setFillColor(Color::White);
            window.draw(controls);
        }
        else if (current_state == LEADERBOARD_SCREEN)
        {
            window.draw(bg_sprite);
            
            Text title("LEADERBOARD", font, 50);
            title.setPosition(SCREEN_X/2 - 200, 50);
            title.setFillColor(Color::Yellow);
            window.draw(title);
            
            for (int i = 0; i < leaderboard_size; i++)
            {
                char buffer[100];
                sprintf(buffer, "%d. %s - %d", i+1, leaderboard[i].name, leaderboard[i].score);
                Text entry(buffer, font, 35);
                entry.setPosition(200, 200 + i * 60);
                entry.setFillColor(Color::White);
                window.draw(entry);
            }
            
            Text back("Press ESC to return", font, 30);
            back.setPosition(SCREEN_X/2 - 200, 700);
            back.setFillColor(Color::Green);
            window.draw(back);
        }
        else if (current_state == PLAYING || current_state == BOSS_LEVEL || current_state == PAUSED)
        {
            // Draw game
            window.draw(bg_sprite);
            
            // Blackout effect
            if (blackout_mode && current_level == 1)
            {
                RectangleShape blackout(Vector2f(SCREEN_X, SCREEN_Y));
                blackout.setFillColor(Color(0, 0, 0, 200));
                window.draw(blackout);
                
                CircleShape light(200);
                light.setPosition(player_x - 100, player_y - 150);
                light.setFillColor(Color(255, 255, 200, 100));
                window.draw(light);
            }
            
            // Draw level
            for (int i = 0; i < HEIGHT; i++)
            {
                for (int j = 0; j < WIDTH; j++)
                {
                    if (*(*(level + i) + j) == '#')
                    {
                        block_sprite.setPosition(j * CELL_SIZE, i * CELL_SIZE);
                        block_sprite.setScale((float)CELL_SIZE / block_tex.getSize().x,
                                             (float)CELL_SIZE / block_tex.getSize().y);
                        window.draw(block_sprite);
                    }
                }
            }
            
            // Draw cloud
            if (cloud.has_producer)
            {
                RectangleShape cloud_rect(Vector2f(128, 64));
                cloud_rect.setPosition(cloud.x, cloud.y);
                cloud_rect.setFillColor(Color(200, 200, 255));
                window.draw(cloud_rect);
                
                // Draw producer
                RectangleShape producer(Vector2f(64, 64));
                producer.setPosition(cloud.x + 32, cloud.y - 64);
                producer.setFillColor(Color(150, 100, 50));
                window.draw(producer);
            }
            
            // Draw enemies
            for (int i = 0; i < max_enemies; i++)
            {
                if (enemies[i].active)
                {
                    if (enemies[i].type == 1)
                    {
                        minion_sprite.setPosition(enemies[i].x, enemies[i].y);
                        window.draw(minion_sprite);
                    }
                    else
                    {
                        enemy_sprite.setPosition(enemies[i].x, enemies[i].y);
                        window.draw(enemy_sprite);
                    }
                }
            }
            
            // Draw projectiles
            for (int i = 0; i < max_projectiles; i++)
            {
                if (projectiles[i].active)
                {
                    projectile_sprite.setPosition(projectiles[i].x, projectiles[i].y);
                    projectile_sprite.setRotation(projectiles[i].angle * 180 / PI);
                    window.draw(projectile_sprite);
                }
            }
            
            // Draw boss
            if (boss.active)
            {
                octopus_sprite.setPosition(boss.x, boss.y);
                if (boss.angry)
                {
                    octopus_sprite.setColor(Color::Red);
                }
                window.draw(octopus_sprite);
                
                // Health bar
                RectangleShape health_bar(Vector2f(128 * boss.health / boss.max_health, 10));
                health_bar.setPosition(boss.x, boss.y - 20);
                health_bar.setFillColor(Color::Red);
                window.draw(health_bar);
            }
            
            // Draw tentacles
            for (int i = 0; i < tentacle_count; i++)
            {
                if (tentacles[i]->active)
                {
                    CircleShape tent(32);
                    tent.setPosition(tentacles[i]->x, tentacles[i]->y);
                    tent.setFillColor(Color(255, 100, 100));
                    window.draw(tent);
                }
            }
            
            // Draw power-ups
            for (int i = 0; i < max_powerups; i++)
            {
                if (powerups[i].active)
                {
                    CircleShape powerup_circle(16);
                    powerup_circle.setPosition(powerups[i].x, powerups[i].y);
                    if (powerups[i].type == 0)
                        powerup_circle.setFillColor(Color::Magenta);
                    else if (powerups[i].type == 2)
                        powerup_circle.setFillColor(Color::Cyan);
                    window.draw(powerup_circle);
                }
            }
            
            // Draw player
            player_sprite.setPosition(player_x, player_y);
            if (is_yellow_player)
            {
                player_sprite.setRotation(player_angle * 180 / PI);
            }
            window.draw(player_sprite);
            
            // Draw rotation indicator for yellow player
            if (is_yellow_player)
            {
                revolve_sprite.setPosition(player_x + 48, player_y + 51);
                revolve_sprite.setOrigin(revolve_tex.getSize().x / 2, revolve_tex.getSize().y / 2);
                revolve_sprite.setRotation(player_angle * 180 / PI);
                window.draw(revolve_sprite);
            }
            
            // HUD
            char hud_buffer[200];
            sprintf(hud_buffer, "Lives: %d | Score: %d | Captured: %d | Rewind Tokens: %d",
                    player_lives, player_score, captured_count, rewind_tokens);
            Text hud(hud_buffer, font, 25);
            hud.setPosition(10, 10);
            hud.setFillColor(Color::White);
            window.draw(hud);
            
            if (ball_breaker_active)
            {
                Text bb("Ball Breaker Active!", font, 25);
                bb.setPosition(10, 50);
                bb.setFillColor(Color::Magenta);
                window.draw(bb);
            }
            
            if (bonus_power_active)
            {
                Text bp("Bonus Power Active!", font, 25);
                bp.setPosition(10, 80);
                bp.setFillColor(Color::Yellow);
                window.draw(bp);
            }
            
            if (current_state == PAUSED)
            {
                RectangleShape overlay(Vector2f(SCREEN_X, SCREEN_Y));
                overlay.setFillColor(Color(0, 0, 0, 150));
                window.draw(overlay);
                
                Text paused("PAUSED", font, 80);
                paused.setPosition(SCREEN_X/2 - 150, SCREEN_Y/2 - 100);
                paused.setFillColor(Color::Yellow);
                window.draw(paused);
                
                Text resume("Press P to Resume\nPress ESC for Menu", font, 30);
                resume.setPosition(SCREEN_X/2 - 150, SCREEN_Y/2 + 50);
                resume.setFillColor(Color::White);
                window.draw(resume);
            }
        }
        else if (current_state == GAME_OVER)
        {
            window.draw(bg_sprite);
            
            Text game_over("GAME OVER", font, 80);
            game_over.setPosition(SCREEN_X/2 - 250, 200);
            game_over.setFillColor(Color::Red);
            window.draw(game_over);
            
            char score_buffer[100];
            sprintf(score_buffer, "Final Score: %d", player_score);
            Text final_score(score_buffer, font, 50);
            final_score.setPosition(SCREEN_X/2 - 200, 350);
            final_score.setFillColor(Color::White);
            window.draw(final_score);
            
            Text press_enter("Press ENTER to continue", font, 30);
            press_enter.setPosition(SCREEN_X/2 - 200, 500);
            press_enter.setFillColor(Color::Green);
            window.draw(press_enter);
        }
        
        window.display();
    }
    
    // Cleanup
    if (level) free_level(level, HEIGHT);
    
    for (int i = 0; i < captured_count; i++)
    {
        delete captured_enemies[i];
    }
    if (captured_enemies) delete[] captured_enemies;
    
    for (int i = 0; i < tentacle_count; i++)
    {
        delete tentacles[i];
    }
    if (tentacles) delete[] tentacles;
    
    delete[] enemies;
    delete[] projectiles;
    delete[] powerups;
    delete[] leaderboard;
    free_rewind_buffer();
    
    return 0;
}