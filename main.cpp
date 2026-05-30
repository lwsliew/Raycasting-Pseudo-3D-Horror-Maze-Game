#include "splashkit.h"
#include "raycaster.h"
#include <cmath>
#include <string>
#include <cstdlib> 
#include <ctime>   
#include <utility>

#define SCREEN_WIDTH 1200
#define SCREEN_HEIGHT 800

bool is_map_solvable(const Map &map, int start_x, int start_y, int goal_x, int goal_y) {

    DynamicArray<DynamicArray<bool>> visited(map.height, DynamicArray<bool>(map.width, false));

    CustomQueue<Point> search_queue;

    search_queue.push(Point{start_x, start_y});
    visited[start_y][start_x] = true;

    int move_x[] = {-1, 1, 0, 0};
    int move_y[] = {0, 0, -1, 1};

    while (!search_queue.empty()) {
        Point current = search_queue.front();
        search_queue.pop();

        if (current.x == goal_x && current.y == goal_y) {
            return true; 
        }

        for (int i = 0; i < 4; i++) {
            int next_x = current.x + move_x[i];
            int next_y = current.y + move_y[i];

            if (next_x >= 0 && next_x < map.width && next_y >= 0 && next_y < map.height) {
                if (map.grid[next_y][next_x] != 1 && !visited[next_y][next_x]) {
                    visited[next_y][next_x] = true;
                    search_queue.push(Point{next_x, next_y});
                }
            }
        }
    }
    return false; 
}

void generate_random_map(GameHub &game, int width, int height) {
    game.world_map.width = width;
    game.world_map.height = height;
    srand(time(NULL)); 

    bool valid_map_found = false;

    while (!valid_map_found) {
        game.world_map.grid = DynamicArray<DynamicArray<int>>(height, DynamicArray<int>(width, 0));

        // 1. Generate Walls
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (x == 0 || x == width - 1 || y == 0 || y == height - 1) {
                    game.world_map.grid[y][x] = 1;
                } 
                else if (rand() % 100 < 25) { 
                    game.world_map.grid[y][x] = 1;
                }
            }
        }


        game.world_map.grid[1][1] = 0;
        game.world_map.grid[1][2] = 0;
        game.world_map.grid[2][1] = 0;


        int goal_x = 1;
        int goal_y = 1;
        bool goal_placed = false;

        while (!goal_placed) {
            goal_x = rand() % (width - 2) + 1;
            goal_y = rand() % (height - 2) + 1;

            if (goal_x <= 5 && goal_y <= 5) continue;
            
            if (game.world_map.grid[goal_y][goal_x] == 0) {
                game.world_map.grid[goal_y][goal_x] = 2; 
                goal_placed = true;
            }
        }


        if (!is_map_solvable(game.world_map, 1, 1, goal_x, goal_y)) {
            continue;
        }


        bool enemy_placed = false;
        while (!enemy_placed) {
            int enemy_tile_x = rand() % (width - 2) + 1;
            int enemy_tile_y = rand() % (height - 2) + 1;

            if (enemy_tile_x <= 4 && enemy_tile_y <= 4) continue;
            
            if (game.world_map.grid[enemy_tile_y][enemy_tile_x] == 0) {
                if (is_map_solvable(game.world_map, enemy_tile_x, enemy_tile_y, 1, 1)) {
                    game.bad_guy.x = enemy_tile_x + 0.5; 
                    game.bad_guy.y = enemy_tile_y + 0.5;
                    game.bad_guy.is_alive = true;
                    enemy_placed = true;
                }
            }
        }

        valid_map_found = true; 
    }
}

void setup_application(GameHub &game) {

    if (!has_music("menu_music")) load_music("menu_music", "menu_music.mp3");
    if (!has_music("game_music")) load_music("game_music", "game_music.mp3");
    if (!has_sound_effect("walk_sound")) load_sound_effect("walk_sound", "walk_sound.wav");
    if (!has_sound_effect("shock")) load_sound_effect("shock", "shock.wav");
    if (!has_sound_effect("heartbeat")) load_sound_effect("heartbeat", "heartbeat.wav");
    if (!has_sound_effect("enemy_sound")) load_sound_effect("enemy_sound", "enemy_sound.wav");
    if (!has_sound_effect("jumpscare")) load_sound_effect("jumpscare", "jumpscare.wav");


    set_music_volume(0.4f);

    if (!has_bitmap("enemy")) {
        load_bitmap("enemy", "enemy.png");
    }

    if (!has_bitmap("enemy_mid")) {
        load_bitmap("enemy_mid", "enemy_mid.png");
    }

    if (!has_bitmap("enemy_far")) {
        load_bitmap("enemy_far", "enemy_far.png");
    }



    if (!has_font("title_font")) {
        load_font("title_font", "game-quotes.otf"); 
    }

    game.game_clock = create_timer("GameClock");
    game.current_time = 0.0;
    game.final_time = 0.0;
    game.best_easy = 0.0;
    game.best_medium = 0.0;
    game.best_hard = 0.0;

    game.is_running = true;
    game.status = MAIN_MENU; 
    play_music("menu_music", -1);
}

void start_round(GameHub &game) {
    generate_random_map(game, game.map_size, game.map_size);

    game.user.x = 1.5;
    game.user.y = 1.5;
    game.user.angle = 0.785; 
    game.user.fov = M_PI / 3.0;

    


    reset_timer(game.game_clock);
    start_timer(game.game_clock);
    game.current_time = 0.0;
    game.final_time = 0.0;



    game.heartbeat_cooldown = 0;  // ADD THIS
    game.enemy_sound_cooldown = 0;
    game.walk_cooldown = 0;

    // Reset shock effect for the new round
    game.shock_triggered = false;
    game.shock_frames = 0;

    // --- FIX: Halt old music before spinning up the new track ---
    stop_music();
    
    play_music(music_named("game_music"), -1,0.2);

    game.status = PLAYING;
}

void Player::update(GameHub &game) { 
    const double move_speed = 0.02;

    static double prev_mouse_x = mouse_x(); 
    double current_mouse_x = mouse_x();

    if (mouse_down(RIGHT_BUTTON)) {
        double delta_x = current_mouse_x - prev_mouse_x;
        const double mouse_sensitivity = 0.005; 
        angle += delta_x * mouse_sensitivity;
    }
    prev_mouse_x = current_mouse_x;

    double forward_dx = cos(angle) * move_speed;
    double forward_dy = sin(angle) * move_speed;
    double right_dx = cos(angle + M_PI / 2.0) * move_speed;
    double right_dy = sin(angle + M_PI / 2.0) * move_speed;

    bool is_moving = false; 

    if (key_down(W_KEY)) {
        int next_x = (int)(x + forward_dx);
        int next_y = (int)(y + forward_dy);
        if (game.world_map.grid[next_y][next_x] == 2) { game.status = WIN; return; }
        if (game.world_map.grid[(int)(y)][next_x] == 0) x += forward_dx;
        if (game.world_map.grid[next_y][(int)(x)] == 0) y += forward_dy;
        is_moving = true;
    }
    if (key_down(S_KEY)) {
        int next_x = (int)(x - forward_dx);
        int next_y = (int)(y - forward_dy);
        if (game.world_map.grid[next_y][next_x] == 2) { game.status = WIN; return; }
        if (game.world_map.grid[(int)(y)][next_x] == 0) x -= forward_dx;
        if (game.world_map.grid[next_y][(int)(x)] == 0) y -= forward_dy;
        is_moving = true;
    }
    if (key_down(D_KEY)) {
        int next_x = (int)(x + right_dx);
        int next_y = (int)(y + right_dy);
        if (game.world_map.grid[next_y][next_x] == 2) { game.status = WIN; return; }
        if (game.world_map.grid[(int)(y)][next_x] == 0) x += right_dx;
        if (game.world_map.grid[next_y][(int)(x)] == 0) y += right_dy;
        is_moving = true;
    }
    if (key_down(A_KEY)) {
        int next_x = (int)(x - right_dx);
        int next_y = (int)(y - right_dy);
        if (game.world_map.grid[next_y][next_x] == 2) { game.status = WIN; return; }
        if (game.world_map.grid[(int)(y)][next_x] == 0) x -= right_dx;
        if (game.world_map.grid[next_y][(int)(x)] == 0) y -= right_dy;
        is_moving = true;
    }

    if (game.walk_cooldown > 0) game.walk_cooldown--; 
    if (is_moving && game.walk_cooldown == 0) {
        play_sound_effect("walk_sound", 1, 0.5f); 
        game.walk_cooldown = 40; 
    }
}

void draw_minimap(const GameHub &game) {
    const int MAP_SCALE = 15;      // Size of each grid square
    const int VIEW_RADIUS = 6;     // How many blocks to show in each direction
    const double CENTER_X = 110.0; // The fixed screen X position of the radar
    const double CENTER_Y = 110.0; // The fixed screen Y position of the radar

    // 1. Draw a dark transparent background box for the radar UI
    double radar_size = (VIEW_RADIUS * 2) * MAP_SCALE;
    fill_rectangle(rgba_color(0, 0, 0, 180), CENTER_X - (radar_size / 2.0), CENTER_Y - (radar_size / 2.0), radar_size, radar_size);

    // 2. Calculate the grid boundaries to loop through based on player position
    int start_x = (int)(game.user.x - VIEW_RADIUS);
    int end_x   = (int)(game.user.x + VIEW_RADIUS);
    int start_y = (int)(game.user.y - VIEW_RADIUS);
    int end_y   = (int)(game.user.y + VIEW_RADIUS);

    // 3. Draw the localized map tiles
    for (int y = start_y; y <= end_y; y++) {
        for (int x = start_x; x <= end_x; x++) {
            
            // Safety check to ensure we don't look outside the actual array bounds!
            if (x >= 0 && x < game.world_map.width && y >= 0 && y < game.world_map.height) {
                
                // MATH: Translate World Coordinates into Local Screen Coordinates
                double offset_x = x - game.user.x;
                double offset_y = y - game.user.y;
                
                double screen_x = CENTER_X + (offset_x * MAP_SCALE);
                double screen_y = CENTER_Y + (offset_y * MAP_SCALE);

                if (game.world_map.grid[y][x] > 0) {
                    fill_rectangle(COLOR_LIGHT_GRAY, screen_x, screen_y, MAP_SCALE, MAP_SCALE);
                } else {
                    fill_rectangle(COLOR_BLACK, screen_x, screen_y, MAP_SCALE, MAP_SCALE);
                }
                if (game.world_map.grid[y][x] == 2) {
                    fill_rectangle(COLOR_GOLD, screen_x, screen_y, MAP_SCALE, MAP_SCALE);
                }
                
                // Subtle border
                draw_rectangle(COLOR_DIM_GRAY, screen_x, screen_y, MAP_SCALE, MAP_SCALE);
            }
        }
    }

    // 4. Draw the Enemy (Only if they are within the radar's view radius)
    if (game.bad_guy.is_alive) {
        double enemy_offset_x = game.bad_guy.x - game.user.x;
        double enemy_offset_y = game.bad_guy.y - game.user.y;

        if (std::abs(enemy_offset_x) <= VIEW_RADIUS && std::abs(enemy_offset_y) <= VIEW_RADIUS) {
            double enemy_screen_x = CENTER_X + (enemy_offset_x * MAP_SCALE);
            double enemy_screen_y = CENTER_Y + (enemy_offset_y * MAP_SCALE);
            fill_circle(COLOR_RED, enemy_screen_x, enemy_screen_y, 4);
        }
    }

    // 5. Draw the Player (Always locked exactly in the center of the radar)
    fill_circle(COLOR_GREEN, CENTER_X, CENTER_Y, 3);

    // 6. Draw the View Cone (Projecting outward from the center)
    double ray_end_x = CENTER_X + (cos(game.user.angle) * 20.0);
    double ray_end_y = CENTER_Y + (sin(game.user.angle) * 20.0);
    draw_line(COLOR_YELLOW, CENTER_X, CENTER_Y, ray_end_x, ray_end_y);
}

Point get_next_astar_step(const Map& map, int start_x, int start_y, int goal_x, int goal_y) {
    // If already in the same cell, don't pathfind
    if (start_x == goal_x && start_y == goal_y) return Point{start_x, start_y};

    int width = map.width;
    int height = map.height;

    // Create a 2D array of nodes mirroring the map size
    static DynamicArray<DynamicArray<AStarNode>> nodes;
    static int last_width = 0;

    // Only resize memory if the map size changes (e.g., swapping from Easy to Hard)
    if (last_width != width) {
        nodes = DynamicArray<DynamicArray<AStarNode>>(height, DynamicArray<AStarNode>(width));
        last_width = width;
    }

    // Fast manual reset of the grid instead of re-allocating memory
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            nodes[y][x].parent_x = -1;
            nodes[y][x].parent_y = -1;
            nodes[y][x].g = 1e9;
            nodes[y][x].f = 1e9;
            nodes[y][x].open = false;
            nodes[y][x].closed = false;
        }
    }

    // Initialize the starting node
    nodes[start_y][start_x].g = 0;
    nodes[start_y][start_x].f = std::abs(start_x - goal_x) + std::abs(start_y - goal_y); // Manhattan Distance H-cost
    nodes[start_y][start_x].open = true;

    int curr_x = -1, curr_y = -1;

    while (true) {
        // 1. Find the open node with the lowest F-cost
        double min_f = 1e9;
        curr_x = -1;
        curr_y = -1;

        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (nodes[y][x].open && nodes[y][x].f < min_f) {
                    min_f = nodes[y][x].f;
                    curr_x = x;
                    curr_y = y;
                }
            }
        }

        // If no path exists, or we reached the player, stop searching
        if (curr_x == -1) break; 
        if (curr_x == goal_x && curr_y == goal_y) break; 

        // Mark current node as evaluated
        nodes[curr_y][curr_x].open = false;
        nodes[curr_y][curr_x].closed = true;

        // 2. Check the 4 neighboring tiles (Up, Down, Left, Right)
        int dx[] = {0, 1, 0, -1};
        int dy[] = {-1, 0, 1, 0};

        for (int i = 0; i < 4; i++) {
            int nx = curr_x + dx[i];
            int ny = curr_y + dy[i];

            // Ensure within map bounds
            if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                // Ignore solid walls (1) and already closed nodes
                if (map.grid[ny][nx] == 1 || nodes[ny][nx].closed) continue; 

                double tentative_g = nodes[curr_y][curr_x].g + 1.0;

                // If we found a shorter path to this neighbor, update it
                if (!nodes[ny][nx].open || tentative_g < nodes[ny][nx].g) {
                    nodes[ny][nx].parent_x = curr_x;
                    nodes[ny][nx].parent_y = curr_y;
                    nodes[ny][nx].g = tentative_g;
                    // F = G + H (Manhattan distance to player)
                    nodes[ny][nx].f = tentative_g + (std::abs(nx - goal_x) + std::abs(ny - goal_y));
                    nodes[ny][nx].open = true;
                }
            }
        }
    }

    // 3. Backtrack to find the FIRST step the enemy needs to take
    if (!nodes[goal_y][goal_x].closed && (curr_x != goal_x || curr_y != goal_y)) {
        return Point{start_x, start_y}; // Path is blocked
    }

    int px = goal_x;
    int py = goal_y;

    // Trace the parents backward until we find the tile right next to the enemy
    while (nodes[py][px].parent_x != start_x || nodes[py][px].parent_y != start_y) {
        int temp_x = nodes[py][px].parent_x;
        int temp_y = nodes[py][px].parent_y;
        px = temp_x;
        py = temp_y;
    }

    return Point{px, py};
}

void Enemy::update(GameHub &game) {
    if (!is_alive) return;

    double speed = game.enemy_speed;
    double distance_to_player = sqrt(pow(x - game.user.x, 2) + pow(y - game.user.y, 2));
    
    if (distance_to_player < 0.40) { 
        game.status = JUMPSCARE; 
        game.jumpscare_timer = 120; 
        
        stop_music();
        if (sound_effect_playing("walk_sound")) stop_sound_effect("walk_sound");
        if (sound_effect_playing("heartbeat")) stop_sound_effect("heartbeat");
        if (sound_effect_playing("enemy_sound")) stop_sound_effect("enemy_sound");
        
        play_sound_effect("jumpscare", 1, 1.0f);
        return; 
    }
    
    int ex = (int)x;
    int ey = (int)y;
    int px = (int)game.user.x;
    int py = (int)game.user.y;

    Point next_step = get_next_astar_step(game.world_map, ex, ey, px, py);

    double target_x = next_step.x + 0.5;
    double target_y = next_step.y + 0.5;

    if (ex == px && ey == py) {
        target_x = game.user.x;
        target_y = game.user.y;
    }

    double dx = target_x - x;
    double dy = target_y - y;
    double dist = sqrt(dx * dx + dy * dy);

    if (dist > speed) {
        x += (dx / dist) * speed;
        y += (dy / dist) * speed;
    }
}

void render_frame(GameHub &game) {
    // ==========================================================
    // --- MENU OVERLAYS ---
    // ==========================================================
    double cx = SCREEN_WIDTH / 2.0;
    double cy = SCREEN_HEIGHT / 2.0;

    if (game.status == MAIN_MENU) {
        clear_screen(COLOR_BLACK);
        
        // Use the loaded font at Size 60!
        draw_text("Steal A Gold Block", COLOR_GOLD, "title_font", 80, cx - 330, cy - 120);
        draw_text("Without Getting Caught....", COLOR_RED, "title_font", 15, cx - 330, cy - 40);
        
        fill_rectangle(COLOR_WHITE, cx - 100, cy, 200, 50);
        draw_rectangle(COLOR_DIM_GRAY, cx - 100, cy, 200, 50, option_line_width(3));
        draw_text("START GAME", COLOR_BLACK, "title_font", 25, cx - 80, cy + 10);

        fill_rectangle(COLOR_WHITE, cx - 100, cy + 70, 200, 50);
        draw_rectangle(COLOR_DIM_GRAY, cx - 100, cy + 70, 200, 50, option_line_width(3));
        draw_text("LEADERBOARD", COLOR_BLACK, "title_font", 22, cx - 88, cy + 80);

        fill_rectangle(COLOR_WHITE, cx - 100, cy + 140, 200, 50);
        draw_rectangle(COLOR_DIM_GRAY, cx - 100, cy + 140, 200, 50, option_line_width(3));
        draw_text("QUIT GAME", COLOR_BLACK, "title_font", 22, cx - 72, cy + 150);
        
        refresh_screen(60);
        return; 
    }

    if (game.status == DIFFICULTY_SELECT) {
        clear_screen(COLOR_BLACK);
        draw_text("SELECT DIFFICULTY", COLOR_WHITE, "title_font", 40, cx - 200, cy - 120);
        fill_rectangle(COLOR_GREEN, cx - 100, cy - 60, 200, 50);
        draw_text("EASY", COLOR_BLACK, cx - 20, cy - 40);
        fill_rectangle(COLOR_ORANGE, cx - 100, cy + 10, 200, 50);
        draw_text("MEDIUM", COLOR_BLACK, cx - 25, cy + 30);
        fill_rectangle(COLOR_RED, cx - 100, cy + 80, 200, 50);
        draw_text("HARD", COLOR_BLACK, cx - 20, cy + 100);
        refresh_screen(60);
        return; 
    }

    if (game.status == LEADERBOARD) {
        clear_screen(COLOR_BLACK);
        draw_text("PERSONAL BEST TIMES", COLOR_GOLD, "title_font", 50, cx - 260, cy - 150);

        // Format time outputs dynamically
        string easy_txt = "EASY (12x12):   " + (game.best_easy == 0.0 ? "NO RECORD" : to_string(game.best_easy) + "s");
        string med_txt  = "MEDIUM (18x18): " + (game.best_medium == 0.0 ? "NO RECORD" : to_string(game.best_medium) + "s");
        string hard_txt = "HARD (25x25):   " + (game.best_hard == 0.0 ? "NO RECORD" : to_string(game.best_hard) + "s");

        draw_text(easy_txt, COLOR_LIGHT_GREEN, "title_font", 24, cx - 200, cy - 40);
        draw_text(med_txt, COLOR_ORANGE, "title_font", 24, cx - 200, cy + 10);
        draw_text(hard_txt, COLOR_RED, "title_font", 24, cx - 200, cy + 60);

        // BACK BUTTON
        fill_rectangle(COLOR_WHITE, cx - 100, cy + 160, 200, 50);
        draw_rectangle(COLOR_DIM_GRAY, cx - 100, cy + 160, 200, 50, option_line_width(3));
        draw_text("BACK", COLOR_BLACK, "title_font", 25, cx - 35, cy + 170);

        refresh_screen(60);
        return;
    }



    // ==========================================================
    // --- STATE: PLAYING (3D ENGINE RENDERING) ---
    // ==========================================================
    // FIX: Wipe the canvas clean so old frames can't leave ghost trails!
    clear_screen(COLOR_BLACK); 

    const double MAX_VISIBILITY = 7.0; 

    // 1. Draw Ceiling (Pitch Black Abyss)
    fill_rectangle(COLOR_BLACK, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT / 2);

    // 2. Draw Floor (Dim Gray fading seamlessly into the Fog!)
    for (int y = SCREEN_HEIGHT / 2; y < SCREEN_HEIGHT; y++) {
        double distance = (SCREEN_HEIGHT / 2.0) / (y - SCREEN_HEIGHT / 2.0 + 1.0);
        double intensity = 1.0 - (distance / MAX_VISIBILITY);
        if (intensity < 0.0) intensity = 0.0;
        
        int c = (int)(105 * intensity); 
        
        if (intensity > 0.0) {
            draw_line(rgba_color(c, c, c, 255), 0, y, SCREEN_WIDTH, y);
        }
    }

    static DynamicArray<double> z_buffer(SCREEN_WIDTH, 0.0);

    // ==========================================================
    // SHOCK SCREEN-SHAKE: compute a decaying angular wobble
    // shake_offset is added to the camera angle for both walls
    // and the sprite, so the whole view swings left-right.
    // ==========================================================
    double shake_offset = 0.0;
    if (game.shock_frames > 0) {
        double decay = (double)game.shock_frames / 45.0;          // 1.0 → 0.0 over 45 frames
        shake_offset = sin(game.shock_frames * 1.5) * 0.10 * decay; // oscillating wobble
    }

    // ==========================================================
    // 3. THE RAYCASTING LOOP (WALLS)
    // ==========================================================
    for (int x = 0; x < SCREEN_WIDTH; x++) {
        double camera_x = 2.0 * x / (double)SCREEN_WIDTH - 1.0; 
        double stripAngle = camera_x * (game.user.fov / 2.0); 
        double ray_angle = game.user.angle + shake_offset + stripAngle;

        double ray_dir_x = cos(ray_angle);
        double ray_dir_y = sin(ray_angle);

        int map_x = (int)game.user.x;
        int map_y = (int)game.user.y;

        double delta_dist_x = (ray_dir_x == 0) ? 1e30 : std::abs(1.0 / ray_dir_x);
        double delta_dist_y = (ray_dir_y == 0) ? 1e30 : std::abs(1.0 / ray_dir_y);

        int step_x, step_y;
        double side_dist_x, side_dist_y;

        if (ray_dir_x < 0) {
            step_x = -1;
            side_dist_x = (game.user.x - map_x) * delta_dist_x;
        } else {
            step_x = 1;
            side_dist_x = (map_x + 1.0 - game.user.x) * delta_dist_x;
        }

        if (ray_dir_y < 0) {
            step_y = -1;
            side_dist_y = (game.user.y - map_y) * delta_dist_y;
        } else {
            step_y = 1;
            side_dist_y = (map_y + 1.0 - game.user.y) * delta_dist_y;
        }

        bool hit = false;
        int hit_side = 0; 
        int hit_value = 0; 

        while (!hit) {
            if (side_dist_x < side_dist_y) {
                side_dist_x += delta_dist_x;
                map_x += step_x;
                hit_side = 0;
            } else {
                side_dist_y += delta_dist_y;
                map_y += step_y;
                hit_side = 1;
            }
            hit_value = game.world_map.grid[map_y][map_x];
            if (hit_value > 0) hit = true;
        }

        double perp_wall_dist = (hit_side == 0) ? (side_dist_x - delta_dist_x) : (side_dist_y - delta_dist_y);
        if (perp_wall_dist < 0.01) perp_wall_dist = 0.01;
        
        z_buffer[x] = perp_wall_dist;

        int line_height = (int)(SCREEN_HEIGHT / perp_wall_dist);
        int draw_start = -line_height / 2 + SCREEN_HEIGHT / 2;
        if (draw_start < 0) draw_start = 0;
        int draw_end = line_height / 2 + SCREEN_HEIGHT / 2;
        if (draw_end >= SCREEN_HEIGHT) draw_end = SCREEN_HEIGHT - 1;

        double intensity = 1.0 - (perp_wall_dist / MAX_VISIBILITY);
        if (intensity < 0.0) intensity = 0.0; 
        
        int r = 0, g = 0, b = 0;
        if (hit_value == 1) {
            r = 255; g = 0; b = 0; 
            if (hit_side == 1) r = 160; 
        } else if (hit_value == 2) {
            r = 255; g = 215; b = 0; 
            if (hit_side == 1) { r = 180; g = 150; }
        }

        r = (int)(r * intensity);
        g = (int)(g * intensity);
        b = (int)(b * intensity);

        if (intensity > 0.0) {
            draw_line(rgba_color(r, g, b, 255), x, draw_start, x, draw_end);
        }
    }

    // ==========================================================
    // 4. DRAW THE ENEMY SPRITE (Perfect Z-Buffer Clipping)
    // ==========================================================
    if (game.bad_guy.is_alive&& game.status != JUMPSCARE) {
        double sprite_x = game.bad_guy.x - game.user.x;
        double sprite_y = game.bad_guy.y - game.user.y;

        double raw_distance = sqrt(sprite_x * sprite_x + sprite_y * sprite_y);
        double sprite_angle = atan2(sprite_y, sprite_x);
        double angle_diff = sprite_angle - (game.user.angle + shake_offset);

        while (angle_diff < -M_PI) angle_diff += 2.0 * M_PI;
        while (angle_diff > M_PI) angle_diff -= 2.0 * M_PI;

        if (cos(angle_diff) > 0.0 && std::abs(angle_diff) < (game.user.fov / 2.0) + 0.5) {
            double correctDistance = raw_distance * cos(angle_diff);
            if (correctDistance < 0.2) correctDistance = 0.2;
            
            if (correctDistance < MAX_VISIBILITY) {
                double screen_ratio = angle_diff / (game.user.fov / 2.0);
                int enemy_screen_x = (int)((SCREEN_WIDTH / 2.0) * (1.0 + screen_ratio));

                int sprite_height = abs((int)(SCREEN_HEIGHT / correctDistance));
                int sprite_width = sprite_height; 

                int draw_start_x = enemy_screen_x - sprite_width / 2;
                int draw_end_x = enemy_screen_x + sprite_width / 2;


                // ==========================================================
                // --- NEW: THE DOOM METHOD (Distance-based sprite swapping) ---
                // ==========================================================
                bitmap bmp;
                if (correctDistance < 3.0) {
                    bmp = bitmap_named("enemy");         // Close: Full brightness
                } else if (correctDistance < 5.0) {
                    bmp = bitmap_named("enemy_mid");     // Mid: Darkened
                } else {
                    bmp = bitmap_named("enemy_far");     // Far: Very dark silhouette
                }
                
                if (bitmap_width(bmp) > 0 && bitmap_height(bmp) > 0) {
                    double scale_x = (double)sprite_width / bitmap_width(bmp);
                    double scale_y = (double)sprite_height / bitmap_height(bmp);

                    double final_draw_x = enemy_screen_x - (bitmap_width(bmp) / 2.0);
                    double final_draw_y = (SCREEN_HEIGHT / 2.0) - (bitmap_height(bmp) / 2.0);

                    bool is_visible = false;
                    int first_visible_stripe = -1;
                    int last_visible_stripe = -1;

                    // 1. Math only: figure out which parts of the enemy are visible
                    for (int stripe = draw_start_x; stripe < draw_end_x; stripe++) {
                        if (stripe >= 0 && stripe < SCREEN_WIDTH) {
                            if (correctDistance < z_buffer[stripe]) {
                                is_visible = true;
                                if (first_visible_stripe == -1) first_visible_stripe = stripe;
                                last_visible_stripe = stripe;
                            }
                        }
                    }

                    // 2. ONLY draw the bitmap ONCE, clipping it to the visible wall area
                    if (is_visible) {
                        // --- SHOCK: fire once the first time the enemy enters view ---
                        if (!game.shock_triggered) {
                            game.shock_triggered = true;
                            game.shock_frames = 45; // ~0.75 s of shake at 60 fps
                            play_sound_effect("shock", 1, 1.0f);
                        }

                        rectangle clip_area;
                        clip_area.x = first_visible_stripe;
                        clip_area.y = 0;
                        clip_area.width = (last_visible_stripe - first_visible_stripe) + 1;
                        clip_area.height = SCREEN_HEIGHT;
                        
                        set_clip(clip_area); 
                        draw_bitmap(bmp, final_draw_x, final_draw_y, option_scale_bmp(scale_x, scale_y));
                        

                    }
                    
                    // Reset the screen clipping so the UI draws correctly
                    rectangle full_screen;
                    full_screen.x = 0;
                    full_screen.y = 0;
                    full_screen.width = SCREEN_WIDTH;
                    full_screen.height = SCREEN_HEIGHT;
                    set_clip(full_screen);
                }
            }
        }
    }

    // ==========================================================
    // --- SHOCK: red vignette flash that fades during the shake ---
    // Only drawn during the first ~half of the shake duration.
    // ==========================================================
    if (game.shock_frames > 22) {
        int alpha = (int)((double)(game.shock_frames - 22) / 23.0 * 160);
        fill_rectangle(rgba_color(200, 0, 0, alpha), 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    }


    if (game.status == JUMPSCARE) {
        bitmap bmp = bitmap_named("enemy");
        
        // Calculate progress from 0.0 to 1.0 based on the 120 frame timer
        double progress = 1.0 - (game.jumpscare_timer / 120.0);
        
        // Math: Start at 300 pixels, scale up to 2500 pixels massive!
        double current_size = 300.0 + (2200.0 * progress);
        
        double scale_x = current_size / bitmap_width(bmp);
        double scale_y = current_size / bitmap_height(bmp);
        
        // Lock it dead in the center of the screen
        double draw_x = (SCREEN_WIDTH / 2.0) - (bitmap_width(bmp) / 2.0);
        double draw_y = (SCREEN_HEIGHT / 2.0) - (bitmap_height(bmp) / 2.0);
        
        draw_bitmap(bmp, draw_x, draw_y, option_scale_bmp(scale_x, scale_y));
        
        // Optional: Fade the screen to dark red as the scream finishes
        int alpha = (int)(255 * progress);
        if (alpha > 255) alpha = 255;
        fill_rectangle(rgba_color(150, 0, 0, alpha), 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    }

    // ==========================================================
    // --- STATE: GAME OVER / WIN OVERLAY ---
    // ==========================================================
    if (game.status == WIN || game.status == LOSE) {
        fill_rectangle(rgba_color(0, 0, 0, 200), 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);

        double cx = SCREEN_WIDTH / 2.0;
        double cy = SCREEN_HEIGHT / 2.0;

        // 1. Background and Title
        if (game.status == WIN) { 
            draw_text("YOU FOUND THE GOLD", COLOR_GOLD, "title_font", 60, cx - 300, cy - 180);
        } else {
            draw_text("GAME OVER", COLOR_RED, "title_font", 60, cx - 180, cy - 180);
        }

        // 2. Figure out which Personal Best to display based on the map size
        double current_pb = 0.0;
        string diff_name = "";
        if (game.map_size == 12) { current_pb = game.best_easy; diff_name = "EASY"; }
        else if (game.map_size == 18) { current_pb = game.best_medium; diff_name = "MEDIUM"; }
        else if (game.map_size == 25) { current_pb = game.best_hard; diff_name = "HARD"; }

        // 3. Draw the Stats under the title
        string time_text = (game.status == WIN ? "ESCAPE TIME: " : "SURVIVED FOR: ") + to_string((int)game.final_time) + "s";
        string pb_text = "BEST " + diff_name + " TIME: " + (current_pb == 0.0 ? "NONE" : to_string((int)current_pb) + "s");

        draw_text(time_text, COLOR_YELLOW, "title_font", 30, cx - 130, cy - 60);
        draw_text(pb_text, COLOR_WHITE, "title_font", 24, cx - 120, cy);

        // 4. Draw the Main Menu Button (Moved down to cy + 120)
        double btn_w = 240;
        double btn_h = 60;
        double btn_x = cx - (btn_w / 2.0);
        double btn_y = 520; // Physically drawn lower to match the new hitbox

        fill_rectangle(COLOR_WHITE, btn_x, btn_y, btn_w, btn_h);
        draw_rectangle(COLOR_BLACK, btn_x, btn_y, btn_w, btn_h, option_line_width(3));
        draw_text("MAIN MENU", COLOR_BLACK, "title_font", 25, btn_x + 40, btn_y + 15);

        double quit_y = 600;
        fill_rectangle(COLOR_WHITE, btn_x, quit_y, btn_w, btn_h);
        draw_rectangle(COLOR_BLACK, btn_x, quit_y, btn_w, btn_h, option_line_width(3));
        draw_text("QUIT GAME", COLOR_BLACK, "title_font", 25, btn_x + 45, quit_y + 15);

        refresh_screen(60);
        return;
    }

    if (game.status == PLAYING) {
        string time_string = "TIME: " + to_string((int)game.current_time) + "s";
        draw_text(time_string, COLOR_YELLOW, "title_font", 26, 220, 30);
        if (key_down(M_KEY)) {
            draw_minimap(game);
        }
    }

    if (game.status == PAUSED) {
        // Darken the screen slightly but leave the 3D game visible behind it
        fill_rectangle(rgba_color(0, 0, 0, 200), 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);

        double cx = SCREEN_WIDTH / 2.0;
        double cy = SCREEN_HEIGHT / 2.0;

        draw_text("GAME PAUSED", COLOR_WHITE, "title_font", 60, cx - 220, cy - 150);

        double btn_w = 240;
        double btn_h = 60;
        double btn_x = cx - (btn_w / 2.0);
        
        // Draw Main Menu Button
        double btn_y = cy - 20;
        fill_rectangle(COLOR_WHITE, btn_x, btn_y, btn_w, btn_h);
        draw_rectangle(COLOR_BLACK, btn_x, btn_y, btn_w, btn_h, option_line_width(3));
        draw_text("MAIN MENU", COLOR_BLACK, "title_font", 25, btn_x + 40, btn_y + 15);

        // Draw Quit Button
        double quit_y = btn_y + 80;
        fill_rectangle(COLOR_WHITE, btn_x, quit_y, btn_w, btn_h);
        draw_rectangle(COLOR_BLACK, btn_x, quit_y, btn_w, btn_h, option_line_width(3));
        draw_text("QUIT GAME", COLOR_BLACK, "title_font", 25, btn_x + 45, quit_y + 15);
        
        refresh_screen(60);
        return;
    }

    
    refresh_screen(60);
}

int main() {
    open_window("Raycasting Maze Explorer", SCREEN_WIDTH, SCREEN_HEIGHT);
    
    GameHub game;
    setup_application(game); // Launch into Main Menu

    while (!quit_requested() && game.is_running) {
            process_events();

            if (key_typed(ESCAPE_KEY)) {
                if (game.status == PLAYING) {
                    game.status = PAUSED;
                    pause_timer(game.game_clock); // Freezes the game time!
                } else if (game.status == PAUSED) {
                    game.status = PLAYING;
                    resume_timer(game.game_clock); // Resumes the game time!
                }
            }

            
            
            if (game.status == PLAYING) {
                game.user.update(game);
                game.bad_guy.update(game);
                game.current_time = timer_ticks(game.game_clock) / 1000.0;



                if (game.heartbeat_cooldown > 0) game.heartbeat_cooldown--;
                if (game.enemy_sound_cooldown > 0) game.enemy_sound_cooldown--;
                if (game.shock_frames > 0) game.shock_frames--;

                double dist_to_enemy = sqrt(pow(game.bad_guy.x - game.user.x, 2) + pow(game.bad_guy.y - game.user.y, 2));
                if (dist_to_enemy < 4.5 && game.bad_guy.is_alive) {
                    if (game.heartbeat_cooldown == 0) {
                        

                        
                        play_sound_effect("heartbeat", 1, 1.0f); 
                        game.heartbeat_cooldown = 100;
                    }
                }
                if (dist_to_enemy < 2.5 && game.bad_guy.is_alive) {
                    if (game.enemy_sound_cooldown == 0) {
                        

                        
                        play_sound_effect("enemy_sound", 1, 0.5f); 
                        game.enemy_sound_cooldown = 300;
                    }
                }



                // Handle completion tracking on Victory
                if (game.status == WIN) {
                    stop_timer(game.game_clock);
                    game.final_time = game.current_time;

                    stop_music();
                    

                    play_music(music_named("menu_music"), -1,0.5);

                    if (game.map_size == 12) {
                        if (game.best_easy == 0.0 || game.final_time < game.best_easy) game.best_easy = game.final_time;
                    } else if (game.map_size == 18) {
                        if (game.best_medium == 0.0 || game.final_time < game.best_medium) game.best_medium = game.final_time;
                    } else if (game.map_size == 25) {
                        if (game.best_hard == 0.0 || game.final_time < game.best_hard) game.best_hard = game.final_time;
                    }
                }
            }
            else if (game.status == JUMPSCARE) {
                game.jumpscare_timer--;
                
                    // Once 2 seconds are up, transition to the actual Game Over screen
                if (game.jumpscare_timer <= 0) {
                    game.status = LOSE;
                    stop_timer(game.game_clock);
                    game.final_time = game.current_time;
                        
                    play_music(music_named("menu_music"), -1, 0.5f);
                        

                }
            }
            else {
                // --- UI CLICK DETECTION ROUTINE ---
                if (mouse_clicked(LEFT_BUTTON)) {
                    double mx = mouse_x();
                    double my = mouse_y();
                    double cx = SCREEN_WIDTH / 2.0;
                    double cy = SCREEN_HEIGHT / 2.0;

                    if (game.status == MAIN_MENU) {
                        // Start Game Button Bounds
                        if (mx >= cx - 100 && mx <= cx + 100 && my >= cy && my <= cy + 50) {
                            game.status = DIFFICULTY_SELECT;

                        }
                        // NEW: Leaderboard Button Bounds
                        else if (mx >= cx - 100 && mx <= cx + 100 && my >= cy + 70 && my <= cy + 120) {
                            game.status = LEADERBOARD;

                        }
                        else if (mx >= cx - 100 && mx <= cx + 100 && my >= cy + 140 && my <= cy + 190) {
                            game.is_running = false; 
                        }
                    } 
                    else if (game.status == LEADERBOARD) {
                        // NEW: Back Button Bounds
                        if (mx >= cx - 100 && mx <= cx + 100 && my >= cy + 160 && my <= cy + 210) {
                            game.status = MAIN_MENU;
  
                        }
                    }
                    else if (game.status == DIFFICULTY_SELECT) { //
                        // Easy Button (Small map, slow enemy)
                        if (mx >= cx - 100 && mx <= cx + 100 && my >= cy - 60 && my <= cy - 10) { //
                            game.map_size = 12; //
                            game.enemy_speed = 0.010; //
                            start_round(game); //
                        }
                        // Medium Button (Standard map, standard enemy)
                        else if (mx >= cx - 100 && mx <= cx + 100 && my >= cy + 10 && my <= cy + 60) { //
                            game.map_size = 18; //
                            game.enemy_speed = 0.015; //
                            start_round(game); //
                        }
                        // Hard Button (Massive map, fast enemy!)
                        else if (mx >= cx - 100 && mx <= cx + 100 && my >= cy + 80 && my <= cy + 130) { //
                            game.map_size = 25; //
                            game.enemy_speed = 0.021; //
                            start_round(game); //
                        }
                    } 
                    else if (game.status == WIN || game.status == LOSE) {
                        // --- UPDATED: Moved the hitbox down to Y = 520 ---
                        double btn_w = 240;
                        double btn_h = 60;
                        double btn_x = (SCREEN_WIDTH - btn_w) / 2.0;
                        double btn_y = 520; // Pushed down to make room for the text!
                        double quit_y = 600;

                        if (mx >= btn_x && mx <= btn_x + btn_w && my >= btn_y && my <= btn_y + btn_h) {
                            game.status = MAIN_MENU; // Return to title screen

                            

                        }
                        else if (mx >= btn_x && mx <= btn_x + btn_w && my >= quit_y && my <= quit_y + btn_h) {
                            game.is_running = false;
                        }
                    }
                    else if (game.status == PAUSED) {
                        double btn_w = 240;
                        double btn_h = 60;
                        double btn_x = (SCREEN_WIDTH - btn_w) / 2.0;
                        double btn_y = cy - 20; 
                        double quit_y = btn_y + 80;

                        // Return to Main Menu
                        if (mx >= btn_x && mx <= btn_x + btn_w && my >= btn_y && my <= btn_y + btn_h) {
                            game.status = MAIN_MENU; 
                            stop_music();
                            play_music(music_named("menu_music"), -1, 0.5f);
                        }
                        // Quit Application
                        else if (mx >= btn_x && mx <= btn_x + btn_w && my >= quit_y && my <= quit_y + btn_h) {
                            game.is_running = false;
                        }
                    }
                }
            }
            
            render_frame(game); //
        }

        close_all_windows();
        return 0;
}