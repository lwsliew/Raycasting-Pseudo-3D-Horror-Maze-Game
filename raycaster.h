#ifndef RAYCASTER_H
#define RAYCASTER_H

#include "splashkit.h"

// =========================================================================
// 1. CUSTOM DYNAMIC ARRAY (Replaces std::vector)
// =========================================================================
template <typename T>
class DynamicArray {
private:
    T* _data;
    int _capacity;
    int _size;

    void resize(int new_capacity) {
        T* new_data = new T[new_capacity];
        for (int i = 0; i < _size; i++) {
            new_data[i] = _data[i]; // Copy existing elements over
        }
        delete[] _data; // Free old heap memory
        _data = new_data;
        _capacity = new_capacity;
    }

public:
    DynamicArray() : _data(nullptr), _capacity(0), _size(0) {}

    // Overloaded Constructor for fixed initialization (e.g., DynamicArray(width, defaultValue))
    DynamicArray(int initial_size, T default_value = T()) : _data(nullptr), _capacity(0), _size(0) {
        resize(initial_size);
        _size = initial_size;
        for (int i = 0; i < _size; i++) {
            _data[i] = default_value;
        }
    }

    // Copy Constructor (Crucial for 2D arrays to prevent double-free dangling pointers!)
    DynamicArray(const DynamicArray& other) {
        _capacity = other._capacity;
        _size = other._size;
        _data = new T[_capacity];
        for (int i = 0; i < _size; i++) {
            _data[i] = other._data[i];
        }
    }

    // Overloaded Assignment Operator
    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            delete[] _data;
            _capacity = other._capacity;
            _size = other._size;
            _data = new T[_capacity];
            for (int i = 0; i < _size; i++) {
                _data[i] = other._data[i];
            }
        }
        return *this;
    }

    // Destructor to clean up heap usage safely
    ~DynamicArray() {
        delete[] _data;
    }

    void push_back(T value) {
        if (_capacity == 0) resize(4);
        else if (_size >= _capacity) resize(_capacity * 2);
        _data[_size++] = value;
    }

    int size() const { return _size; }

    // Subscript Operators for element access
    T& operator[](int index) { return _data[index]; }
    const T& operator[](int index) const { return _data[index]; }
};

// =========================================================================
// 2. CUSTOM POINT (Replaces std::pair<int, int>)
// =========================================================================
struct Point {
    int x;
    int y;
};

// =========================================================================
// 3. CUSTOM QUEUE NODE & LINKED QUEUE (Replaces std::queue)
// =========================================================================
template <typename T>
struct QueueNode {
    T data;
    QueueNode* next;
};

template <typename T>
class CustomQueue {
private:
    QueueNode<T>* _front;
    QueueNode<T>* _rear;
    int _count;

public:
    CustomQueue() : _front(nullptr), _rear(nullptr), _count(0) {}

    ~CustomQueue() {
        while (!empty()) {
            pop();
        }
    }

    void push(T value) {
        QueueNode<T>* temp = new QueueNode<T>{value, nullptr};
        if (_rear == nullptr) {
            _front = _rear = temp;
        } else {
            _rear->next = temp;
            _rear = temp;
        }
        _count++;
    }

    void pop() {
        if (_front == nullptr) return;
        QueueNode<T>* temp = _front;
        _front = _front->next;
        if (_front == nullptr) _rear = nullptr;
        delete temp;
        _count--;
    }

    T front() const { return _front->data; }
    bool empty() const { return _count == 0; }
    int size() const { return _count; }
};

// =========================================================================
// GAME CONFIGURATION AND CORE STRUCTS
// =========================================================================

enum GameStatus { MAIN_MENU, DIFFICULTY_SELECT, PLAYING, WIN, LOSE, LEADERBOARD, PAUSED, JUMPSCARE };

struct Map {
    // Swapped from std::vector<std::vector<int>>
    DynamicArray<DynamicArray<int>> grid; 
    int width;
    int height;
};

// Forward declare GameHub so our classes know it exists
struct GameHub; 

// 1. THE BASE CLASS (Inheritance)
class Entity {
public:
    double x;
    double y;

    Entity(double start_x = 0.0, double start_y = 0.0) : x(start_x), y(start_y) {}
    virtual ~Entity() = default;

    // 2. POLYMORPHISM (Virtual Function)
    virtual void update(GameHub &game) = 0; 
};

// 3. THE SUBCLASSES
class Player : public Entity {
    public:
        double angle; 
        double fov;   

    Player() : Entity(0.0, 0.0), angle(0.0), fov(0.0) {}
    
    // Replaces your old handle_input global function
    void update(GameHub &game) override;
};

class Enemy : public Entity {
    public:
        bool is_alive;

    Enemy() : Entity(0.0, 0.0), is_alive(false) {}

    // Replaces your old update_enemy global function
    void update(GameHub &game) override;
};

struct RayResult {
    double distance;
    int hit_side; 
};

struct GameHub {
    Map world_map;
    Player user;
    Enemy bad_guy;
    bool is_running;
    GameStatus status;
    double enemy_speed;
    int map_size;

    timer game_clock;
    double current_time;
    double final_time;
    double best_easy;
    double best_medium; 
    double best_hard;

    int heartbeat_cooldown;
    int enemy_sound_cooldown;
    int walk_cooldown;

    bool shock_triggered; // Has the shock fired yet for this round?
    int shock_frames;
    
    int jumpscare_timer;
};

// A* Pathfinding Node
struct AStarNode {
    int parent_x, parent_y; // Used to trace the path back
    double g, f;
    bool closed; // Have we fully evaluated this tile?
    bool open;   // Is this tile currently a candidate to explore?
    
    // Default constructor for DynamicArray initialization
    AStarNode() : parent_x(-1), parent_y(-1), g(1e9), f(1e9), closed(false), open(false) {}
};

// Core Prototypes
void setup_application(GameHub &game); 
void start_round(GameHub &game);
void handle_input(Player &player, const Map &world_map, GameStatus &status, int &walk_cooldown);
void render_frame(GameHub &game);

#endif