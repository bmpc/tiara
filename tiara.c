#include <stdio.h>
#include <stdbool.h>
#include <time.h>
#include <memory.h>
#include <stdint.h>
#include <math.h>
#include "raylib.h"
#include "raymath.h"
  
#define WINDOW_WIDTH 900 
#define WINDOW_HEIGHT 600 
#define BACKGROUND_COLOR CLITERAL(Color){ 12, 13, 14, 255 }
#define GRID_COLOR CLITERAL(Color){ 30, 31, 32, 255 }

#define WIDTH 10
#define HEIGHT 20
#define CELL_SIZE 25

#define GRID_WIDTH WIDTH * CELL_SIZE
#define GRID_HEIGHT HEIGHT * CELL_SIZE

#define PREVIEW_WIDTH 4 * CELL_SIZE
#define PREVIEW_HEIGHT 4 * CELL_SIZE

#define CLEARING_LINES_INTERVAL 0.2f
#define CONTROL_INTERVAL 0.2f
#define CONTROL_REPEAT_INTERVAL 0.05f

#define BUTTON_WIDTH 160.0f
#define BUTTON_HEIGHT 40.0f
#define BUTTON_FONT_SIZE 18

// assets
Sound game_over_sound;
Sound music_sound;
Sound click_sound;
Sound level_up_sound;
Sound rotate_sound;
Sound landed_sound;
Sound single_sound;
Sound double_sound;
Sound triple_sound;
Sound tetris_sound;

enum TetrominoType {
    TT__ = 0,
    TT_I,
    TT_O,
    TT_T,
    TT_S, 
    TT_Z,
    TT_J,
    TT_L
};

enum Status {
    DEFAULT,
    PLAYING,
    PAUSED,
    OVER,
    EXIT
};

typedef struct Tetromino {
    int blocks[4][4];
    enum TetrominoType type;
    Color color;
} Tetromino;

static const Tetromino TETROMINOS[] = {
    {
        .type = TT_I,
        .color = (Color){ 0x59, 0xA4, 0xC7, 0xFF }, 
        .blocks = { 
            { 0, 0, 0, 0 },
            { 1, 1, 1, 1 },
            { 0, 0, 0, 0 },
            { 0, 0, 0, 0 },
        }
    },
    {
        .type = TT_O,
        .color = (Color){ 0xB9, 0xC6, 0x5C, 0xFF }, 
        .blocks = { 
            { 0, 0, 0, 0 },
            { 0, 1, 1, 0 },
            { 0, 1, 1, 0 },
            { 0, 0, 0, 0 },
        }
    },
    {
        .type = TT_T,
        .color = (Color){ 0xB4, 0x5B, 0xC1, 0xFF }, 
        .blocks = { 
            { 0, 1, 0, 0 },
            { 1, 1, 1, 0 },
            { 0, 0, 0, 0 },
            { 0, 0, 0, 0 },
        }
    },
    {
        .type = TT_S,
        .color = (Color){ 0x6A, 0xC3, 0x5B, 0xFF }, 
        .blocks = { 
            { 0, 1, 1, 0 },
            { 1, 1, 0, 0 },
            { 0, 0, 0, 0 },
            { 0, 0, 0, 0 },
        }
    },
    {
        .type = TT_Z,
        .color = (Color){ 0xDD, 0x4A, 0x69, 0xFF }, 
        .blocks = { 
            { 1, 1, 0, 0 },
            { 0, 1, 1, 0 },
            { 0, 0, 0, 0 },
            { 0, 0, 0, 0 },
        }
    },
    {
        .type = TT_J,
        .color = (Color){ 0x5B, 0x63, 0xBD, 0xFF }, 
        .blocks = { 
            { 1, 0, 0, 0 },
            { 1, 1, 1, 0 },
            { 0, 0, 0, 0 },
            { 0, 0, 0, 0 },
        }
    },
    {
        .type = TT_L,
        .color = (Color){ 0xBD, 0x8A, 0x5E, 0xFF }, 
        .blocks = { 
            { 0, 0, 1, 0 },
            { 1, 1, 1, 0 },
            { 0, 0, 0, 0 },
            { 0, 0, 0, 0 },
        }
    }

};

typedef struct Piece {
    Tetromino tetro;
    Vector2 pos;
} Piece;

typedef struct Button {
    bool hovering;
    bool down;
    bool pressed;
} Button;

typedef struct Input {
    Button play_btn;
    Button pause_btn;
    Button exit_btn;
    size_t button_pressed;
    float key_down_timer;
    int key_down;
    int key_pressed;
    bool should_exit;
} Input;

Rectangle menu;
Rectangle play_btn_rect;
Rectangle pause_btn_rect;
Rectangle exit_btn_rect;

// Game state
typedef struct Game {
    enum TetrominoType board[HEIGHT][WIDTH];
    Piece piece;
    enum TetrominoType next_tetro;
    uint32_t score;
    uint32_t total_lines;
    uint8_t level;
    int8_t clearing_lines[4];
    float clearing_lines_timer;
    float fall_timer;
    float fall_interval;
    enum Status status;
} Game;

// The position of each piece in the board is calculated based on the top left corner of the piece
// The position of the piece might be outside the board as long as the piece blocks are within the board.
// This is because we use blocks of 4x4 for all the pieces
Vector2 get_block_position_in_board(Piece *piece, int bx, int by) {
    return (Vector2){ .x = bx + piece->pos.x, .y = by + piece->pos.y }; 
}

Piece spawn_piece(enum TetrominoType type) {
    switch (type) {
        case TT_I:
        case TT_O:
            return (Piece){ .tetro = TETROMINOS[(int)type - 1], .pos = (Vector2) { .x = 3, .y = -1 } };
        default:
            return (Piece){ .tetro = TETROMINOS[(int)type - 1], .pos = (Vector2) { .x = 3, .y = 0 } };
    }
}

bool rotate(Game *game) {
    int blocks[4][4] = {0};

    int size = game->piece.tetro.type < 3 ? 4 : 3;

    for (int row = 0; row < size; row++) {
        for (int col = 0; col < size; col++) {
            blocks[col][size - 1 - row] = game->piece.tetro.blocks[row][col];
            if (blocks[col][size - 1 - row] == 1) {
                Vector2 pos = get_block_position_in_board(&(game->piece), size - 1 - row, col);
                if (pos.y >= HEIGHT || pos.y < 0 || pos.x >= WIDTH || pos.x < 0 
                        || game->board[(int)pos.y][(int)pos.x] != TT__) {
                    return false;
                }
            }
        }
    }

    memcpy(game->piece.tetro.blocks, blocks, sizeof(blocks));

    PlaySound(rotate_sound);
    return true;
}

bool move_left(Game *game) {
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (game->piece.tetro.blocks[row][col] == 1) {
                Vector2 pos = get_block_position_in_board(&(game->piece), col, row);
                if (pos.x - 1 < 0 || game->board[(int)pos.y][(int)pos.x - 1] != TT__) {
                    return false;
                }
            }
        }
    }
    game->piece.pos.x--;
    return true;
}

bool move_right(Game *game) {
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (game->piece.tetro.blocks[row][col] == 1) {
                Vector2 pos = get_block_position_in_board(&(game->piece), col, row);
                if (pos.x + 1 >= WIDTH || game->board[(int)pos.y][(int)pos.x + 1] != TT__) {
                    return false;
                }
            }
        }
    }
    game->piece.pos.x++;
    return true;
}

bool check_piece_landed(Game *game) {
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (game->piece.tetro.blocks[row][col] == 1) {
                Vector2 pos = get_block_position_in_board(&(game->piece), col, row);
                if (pos.y == HEIGHT || game->board[(int)pos.y][(int)pos.x] != TT__) {
                    return true;
                }
            }
        }
    }
    return false;
}

void add_piece_to_board(Game *game) {
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (game->piece.tetro.blocks[row][col] == 1) {
                Vector2 pos = get_block_position_in_board(&(game->piece), col, row);
                game->board[(int)pos.y - 1][(int)pos.x] = game->piece.tetro.type; 
            }
        }
    }
}

void check_clear_lines(Game *game) {
    // Single, Double, Triple, Tetris
    uint8_t il = 0;

    for (uint8_t row = 0; row < HEIGHT; row++) {
        bool clear = true;
        for (int col = 0; col < WIDTH; col++) {
            if (game->board[row][col] == TT__) {
               clear = false;
               break;
            }
        }
        if (clear) {
            game->clearing_lines_timer = 0;
            game->clearing_lines[il++] = row;
        }
    }
   
    if (il > 0) {
        switch(il) {
            case 1: // Single
                game->score += 40 * (game->level + 1);
                PlaySound(single_sound);
                break;
            case 2: // Double
                game->score += 100 * (game->level + 1);
                PlaySound(double_sound);
                break;
            case 3: // Triple
                game->score += 300 * (game->level + 1);
                PlaySound(triple_sound);
                break;
            case 4: // Tetris
                game->score += 1200 * (game->level + 1);
                PlaySound(tetris_sound);
                break;
        }
        game->total_lines += il;

        uint8_t level = game->total_lines / 10; 
        if (game->level != level) {
            PlaySound(level_up_sound);

            game->level = level;
        }

        game->fall_interval = 1.0f * powf(0.8f, game->level);
    }
}

// Returns false if the game is over
bool move_down(Game *game) {
    // Move the active tetromino down one cell
    game->piece.pos.y++;

    // Handle collision / locking here
    if (check_piece_landed(game)) {
        add_piece_to_board(game);      
        check_clear_lines(game);

        Piece new_piece = spawn_piece(game->next_tetro);
        game->piece = new_piece;
        game->next_tetro = GetRandomValue(1, 7);
    
        PlaySound(landed_sound);
        
        // upon spawning a new piece, if it is coliding, the game is over
        if (check_piece_landed(game)) {
            game->status = OVER;
            
            StopSound(music_sound);
            PlaySound(game_over_sound);
            return false; 
        }
    }

    return true;
}


void clear_line(Game *game, int line) {
    for (int i = line; i >= 0; i--) {
        memcpy(game->board[i], game->board[i - 1], sizeof(game->board[i]));
    } 
    // add a new empty line at the top
    enum TetrominoType reset[WIDTH] = {0};
    memcpy(game->board[0], reset, sizeof(reset));
}

void finish_clearing_lines(Game *game) {
    int8_t reset_lines[4] = {-1};

    // clear lines in board
    for (int i = 0; i < 4; i++) {
        if (game->clearing_lines[i] > -1) {
            clear_line(game, game->clearing_lines[i]);
        }
    }

    memcpy(game->clearing_lines, reset_lines, sizeof(game->clearing_lines)); 
}

bool is_clearing_lines(Game *game) {
    for (uint8_t i = 0; i < 4; i++) {
        if (game->clearing_lines[i] > 0) {
            return true;
        }
    }

    return false;
}

bool clearing_lines_contains(Game *game, uint8_t row) {
    for (uint8_t i = 0; i < 4; i++) {
        if (game->clearing_lines[i] == row) {
            return true;
        }
    }

    return false;
}


void new_game(Game *game, bool start) {
    memset(game, 0, sizeof(Game));

    game->next_tetro = GetRandomValue(1, 7);
    game->piece = spawn_piece(GetRandomValue(1, 7));
    game->fall_interval = 1.0f;

    game->status = start ? PLAYING : DEFAULT;

    PlaySound(music_sound);
}

bool is_hovering_button(Rectangle btn_rect, Vector2 mouse_pos) {
    return ((mouse_pos.x > btn_rect.x && mouse_pos.x < btn_rect.x + BUTTON_WIDTH)
            && (mouse_pos.y > btn_rect.y && mouse_pos.y < btn_rect.y + BUTTON_HEIGHT));
}

int update_key_down_repeat(Input *input) {
    static const int repeat_keys[] = { KEY_LEFT, KEY_RIGHT, KEY_DOWN };

    for (size_t i = 0; i < 3; i++) {
        if (IsKeyPressed(repeat_keys[i])) {
            input->key_down = repeat_keys[i];
            input->key_down_timer = CONTROL_INTERVAL;
            return input->key_down;
        }
    }

    if (input->key_down== KEY_NULL) return KEY_NULL;

    if (!IsKeyDown(input->key_down)) {
        input->key_down = KEY_NULL;
        input->key_down_timer = 0;
        return KEY_NULL;
    }

    input->key_down_timer -= GetFrameTime();
    if (input->key_down_timer <= 0) {
        input->key_down_timer += CONTROL_REPEAT_INTERVAL;
        return input->key_down;
    }

    return KEY_NULL;
}

void update_key_pressed(Input *input) {
    int repeat_key = update_key_down_repeat(input);
    input->key_pressed = repeat_key != KEY_NULL ? repeat_key : GetKeyPressed();
}

void update_button_input(Button *btn, Rectangle btn_rect, Vector2 mouse_pos) {
    if (is_hovering_button(btn_rect, mouse_pos)) {
        btn->down = IsMouseButtonDown(MOUSE_BUTTON_LEFT); 
        btn->pressed = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
        btn->hovering = true;
    } else {
        btn->down = false;
        btn->pressed = false;
        btn->hovering = false;
    }
}

void update_input(Game *game, Input *input) {
    // NOTE: there was a problem where the first key press never registered if 
    // it was quick enough. This is why we are handling key presses 
    // with GetKeyPressed() as opposed to isKeyPressed()
    
    //update hovering buttons
    Vector2 mouse_pos = GetMousePosition();
    if (game->status == OVER || game->status == DEFAULT || game->status == PAUSED) {
        update_button_input(&(input->play_btn), play_btn_rect, mouse_pos);
        update_button_input(&(input->exit_btn), exit_btn_rect, mouse_pos);
    }

    if (game->status == PLAYING) {
        update_button_input(&(input->pause_btn), pause_btn_rect, mouse_pos);
    }
    
    update_key_pressed(input);
    input->should_exit = WindowShouldClose();
}

void update_game_state(Game *game, Input *input) {
    if (input->should_exit || input->exit_btn.pressed) {
        game->status = EXIT;
        return;
    }

    if (game->status == DEFAULT || game->status == OVER) {
        bool is_new_game = input->key_pressed == KEY_N || input->play_btn.pressed;
        if (is_new_game) {
            new_game(game, true);
        }
    } else {
        bool is_pause_resume = input->key_pressed == KEY_P || (game->status == PAUSED && input->play_btn.pressed) || input->pause_btn.pressed;
        if (is_pause_resume) {
            game->status = game->status == PLAYING ? PAUSED : PLAYING;
        }
    }
}

void update_game_logic(Game *game, Input *input) {
    if (game->status != PLAYING) return;

    float dt = GetFrameTime();
    switch (input->key_pressed) {
        case KEY_LEFT:  move_left(game);  break;
        case KEY_RIGHT: move_right(game); break;
        case KEY_SPACE: rotate(game);     break;
        case KEY_DOWN: {
            if (!move_down(game)) return; 
        } 
    }
    
    game->clearing_lines_timer += dt;
    game->fall_timer += dt;

    if (is_clearing_lines(game) && game->clearing_lines_timer > CLEARING_LINES_INTERVAL) {
        finish_clearing_lines(game);
    }

    if (game->fall_timer >= game->fall_interval) {
        game->fall_timer = 0;

        if (!move_down(game)) return; 
    }
}

void update_audio(Game *game) {
    if (game->status == PLAYING) {
        // if the game is playing and the sound has stopped, just loop
        if(!IsSoundPlaying(music_sound)) {
            PlaySound(music_sound);
        }
    } else {
        StopSound(music_sound);
    }
}

Vector2 get_block_position_in_view(Vector2 pos) {
    int start_x = (WINDOW_WIDTH / 2) - (GRID_WIDTH / 2); 
    int start_y = (WINDOW_HEIGHT / 2) - (GRID_HEIGHT / 2); 
    Vector2 ref = { .x = start_x, .y = start_y };
    return Vector2Add(ref, Vector2Multiply(pos, (Vector2) { .x = CELL_SIZE, .y = CELL_SIZE })); 
}

Vector2 get_block_position_in_preview(Vector2 pos, bool is_io) {
    int start_x = (WINDOW_WIDTH / 2) + (GRID_WIDTH / 2) + (CELL_SIZE * 2); 
    int start_y = (WINDOW_HEIGHT / 2) - (GRID_HEIGHT / 2); 
    if (!is_io) {
        start_x += CELL_SIZE / 2;
        start_y += CELL_SIZE;
    }
    Vector2 ref = { .x = start_x, .y = start_y };
    return Vector2Add(ref, Vector2Multiply(pos, (Vector2) { .x = CELL_SIZE, .y = CELL_SIZE })); 
}

void draw_piece(Game *game) {
    if (game->piece.tetro.type == 0) return;

    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (game->piece.tetro.blocks[row][col] == 1) {
                Vector2 p = get_block_position_in_board(&(game->piece), col, row);
                if (p.x > -1 && p.y > -1) {
                    Vector2 view_pos = get_block_position_in_view(p);
                    DrawRectangleV(Vector2Add(view_pos, (Vector2){ .x = 2, .y = 2 }), (Vector2){ .x = CELL_SIZE - 2, .y = CELL_SIZE - 2 }, game->piece.tetro.color);
                }
            }
        }
    }
}

void draw_locked_pieces(Game *game) {
    for (int row = 0; row < HEIGHT; row++) {
        bool clearing = clearing_lines_contains(game, row);
        for (int col = 0; col < WIDTH; col++) {
            enum TetrominoType tt = game->board[row][col];
            if (tt != TT__) {
                Color c = TETROMINOS[tt - 1].color;
                Vector2 view_pos = get_block_position_in_view((Vector2) { .x = col, .y = row });
                // apply an alpha to clearing lines
                if (clearing) {
                    c.r = c.r + (255 - c.r) * 0.8; 
                    c.g = c.g + (255 - c.g) * 0.8; 
                    c.b = c.b + (255 - c.b) * 0.8; 
                }
                // taint all locked pieces red when game over
                if (game->status == OVER) {
                    c = RED; 
                }
                
                DrawRectangleV(Vector2Add(view_pos, (Vector2){ .x = 2, .y = 2 }), (Vector2){ .x = CELL_SIZE - 2, .y = CELL_SIZE - 2 }, c);
            }
        }
    }
}

void draw_next_piece(Game *game) {
    // Initial position of the preview grid
    int start_x = (WINDOW_WIDTH / 2) + (GRID_WIDTH / 2) + CELL_SIZE * 2; 
    int start_y = (WINDOW_HEIGHT / 2) - (GRID_HEIGHT / 2); 

    Vector2 border_rect_pos = { .x = start_x - (CELL_SIZE / 2), .y = start_y - (CELL_SIZE / 2)};
    Vector2 border_rect_size = { .x = PREVIEW_WIDTH + CELL_SIZE, .y = PREVIEW_HEIGHT + CELL_SIZE };
    
    Vector2 grid_rect_pos = { .x = start_x, .y = start_y};
    Vector2 grid_rect_size = { .x = PREVIEW_WIDTH, .y = PREVIEW_HEIGHT };

    DrawRectangleV(border_rect_pos, border_rect_size, GRID_COLOR);
    DrawRectangleV(grid_rect_pos, grid_rect_size, BACKGROUND_COLOR);

    if (game->next_tetro == 0) return;

    Tetromino next = TETROMINOS[game->next_tetro - 1];
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (next.blocks[row][col] == 1) {
                Vector2 view_pos = get_block_position_in_preview((Vector2) { .x = col,.y = row }, next.type == TT_I || next.type == TT_O);
                DrawRectangleV(Vector2Add(view_pos, (Vector2){ .x = 2, .y = 2 }), (Vector2){ .x = CELL_SIZE - 2, .y = CELL_SIZE - 2 }, next.color);
            }
        }
    }
}

void draw_grid() {
    int start_x = (WINDOW_WIDTH / 2) - (GRID_WIDTH / 2); 
    int start_y = (WINDOW_HEIGHT / 2) - (GRID_HEIGHT / 2); 

    int end_x = (WINDOW_WIDTH / 2) + (GRID_WIDTH / 2);
    int end_y = (WINDOW_HEIGHT / 2) - (GRID_HEIGHT / 2); 

    Vector2 border_rect_pos = { .x = start_x - (CELL_SIZE / 2), .y = start_y - (CELL_SIZE / 2)};
    Vector2 border_rect_size = { .x = GRID_WIDTH + CELL_SIZE, .y = GRID_HEIGHT + CELL_SIZE };
    
    Vector2 grid_rect_pos = { .x = start_x, .y = start_y};
    Vector2 grid_rect_size = { .x = GRID_WIDTH, .y = GRID_HEIGHT };
    
    DrawRectangleV(border_rect_pos, border_rect_size, GRID_COLOR);
    DrawRectangleV(grid_rect_pos, grid_rect_size, BACKGROUND_COLOR);

    for (int i = 0; i <= HEIGHT; i++) {
        DrawLine(start_x, start_y, end_x, end_y, GRID_COLOR);
        start_y += CELL_SIZE; 
        end_y += CELL_SIZE;
    }
    
    start_x = (WINDOW_WIDTH / 2) - (GRID_WIDTH / 2); 
    start_y = (WINDOW_HEIGHT / 2) - (GRID_HEIGHT / 2); 

    end_x = (WINDOW_WIDTH / 2) - (GRID_WIDTH / 2);
    end_y = (WINDOW_HEIGHT / 2) + (GRID_HEIGHT / 2); 

    for (int i = 0; i <= WIDTH; i++) {
        DrawLine(start_x, start_y, end_x, end_y, GRID_COLOR);
        start_x += CELL_SIZE;
        end_x += CELL_SIZE;
    }
}

void draw_button(Button btn, Rectangle btn_rect, const char *text) {
    Color c = GRID_COLOR; 
    if (btn.down) {
        c = GRAY;
    } else {
        if (btn.hovering) {
            c.a = c.a - 100;
        }
    }
    DrawRectangleRounded(btn_rect, 0.2f, 10, c);
    int text_size = MeasureText(text, BUTTON_FONT_SIZE);
    DrawText(text, btn_rect.x + (BUTTON_WIDTH / 2) - text_size/2, btn_rect.y + BUTTON_HEIGHT/2 - BUTTON_FONT_SIZE/2, BUTTON_FONT_SIZE, WHITE);
}

void draw_menus(Game *game, Input *input) {
    if (game->status != PLAYING) {
        DrawRectangleRounded(menu, 0.1f, 5, BACKGROUND_COLOR);
        char* txt;
        if (game->status == PAUSED) {
            txt = "paused";
        } else {
            if (game->status == DEFAULT) {
                txt = "Tiava";
            } else { // game over
                txt = "Game Over"; 
            }
        }
 
        int txt_size = MeasureText(txt, 26);
        DrawText(txt, menu.x + CELL_SIZE + BUTTON_WIDTH/2 - txt_size/2, menu.y + CELL_SIZE, 26, LIGHTGRAY);
        draw_button(input->play_btn, play_btn_rect, game->status == PAUSED ? "Resume": "Play");
        draw_button(input->exit_btn, exit_btn_rect, "Exit");
    } else {
        draw_button(input->pause_btn, pause_btn_rect, "Pause");
    }

    bool hovering = input->play_btn.hovering || input->exit_btn.hovering || input->pause_btn.hovering;
    if (hovering) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    } else {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }

}

void draw_score(Game *game) {
    char buf[50] = {0};
    
    float pos_x = (WINDOW_WIDTH / 2) - (GRID_WIDTH / 2) - BUTTON_WIDTH - CELL_SIZE * 2;
    float pos_y = (WINDOW_HEIGHT / 2) - (GRID_HEIGHT / 2);

    sprintf(buf, "Score: %d", game->score);
    DrawText(buf, pos_x, pos_y, 20, LIGHTGRAY);

    sprintf(buf, "Level: %u", game->level + 1);
    DrawText(buf, pos_x, pos_y + CELL_SIZE, 20, LIGHTGRAY);

    sprintf(buf, "Lines: %d", game->total_lines);
    DrawText(buf, pos_x, pos_y + CELL_SIZE*2, 20, LIGHTGRAY);
}

void draw(Game *game, Input *input) {
    BeginDrawing();
    ClearBackground(BACKGROUND_COLOR);

    draw_grid();
    draw_locked_pieces(game);
    draw_piece(game);
    draw_next_piece(game);

    draw_score(game);
    draw_menus(game, input);

    EndDrawing();
}

void init_menus() {
    float menu_x = (WINDOW_WIDTH / 2) - BUTTON_WIDTH / 2 - CELL_SIZE;
    float menu_y = (WINDOW_HEIGHT / 2) - (BUTTON_HEIGHT*2 + CELL_SIZE); 
    
    menu = (Rectangle){ .x = menu_x, .y = menu_y, .width = BUTTON_WIDTH + CELL_SIZE*2, .height = (BUTTON_HEIGHT + CELL_SIZE) * 3 };

    play_btn_rect = (Rectangle) { 
        .x = menu_x + CELL_SIZE, 
        .y = menu_y + BUTTON_HEIGHT + CELL_SIZE, 
        .width = BUTTON_WIDTH, 
        .height = BUTTON_HEIGHT
    }; 

    exit_btn_rect = (Rectangle) { 
        .x = menu_x + CELL_SIZE, 
        .y = menu_y + BUTTON_HEIGHT*2 + CELL_SIZE * 1.5, 
        .width = BUTTON_WIDTH, 
        .height = BUTTON_HEIGHT
    }; 

    pause_btn_rect = (Rectangle) {
        .x = WINDOW_WIDTH / 2 + GRID_WIDTH / 2 + CELL_SIZE * 2,
        .y = WINDOW_HEIGHT / 2 + GRID_HEIGHT / 2 - BUTTON_HEIGHT,
        .width = BUTTON_WIDTH,
        .height = BUTTON_HEIGHT 
    };
}

int main(void) {
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Tiara");
    SetTargetFPS(60);
    SetRandomSeed((unsigned int)time(NULL));
    InitAudioDevice();

    // load assets
    game_over_sound  = LoadSound("assets/game_over.mp3");
    music_sound      = LoadSound("assets/music1.mp3");
    click_sound      = LoadSound("assets/click.mp3");
    level_up_sound   = LoadSound("assets/level_up.mp3");
    rotate_sound     = LoadSound("assets/rotate.mp3");
    landed_sound     = LoadSound("assets/landed.mp3");
    single_sound     = LoadSound("assets/single.mp3");
    double_sound     = LoadSound("assets/double.mp3");
    triple_sound     = LoadSound("assets/triple.mp3");
    tetris_sound     = LoadSound("assets/tetris.mp3");

    SetSoundVolume(music_sound, 0.05f);

    Game game = {0};
    Input input = {0};

    init_menus();

    while (game.status != EXIT) {
        input = (Input) { .key_down = input.key_down, .key_down_timer = input.key_down_timer };
        update_input(&game, &input);
        update_game_state(&game, &input);
        if (game.status == EXIT) {
            break;
        }
        update_game_logic(&game, &input);
        update_audio(&game);
        draw(&game, &input);
    }

    if (IsSoundPlaying(music_sound)) {
        StopSound(music_sound);
    }

    CloseWindow();

    UnloadSound(game_over_sound);
    UnloadSound(music_sound);
    UnloadSound(click_sound);
    UnloadSound(level_up_sound);
    UnloadSound(landed_sound);
    UnloadSound(rotate_sound);
    UnloadSound(single_sound);
    UnloadSound(double_sound);
    UnloadSound(triple_sound);
    UnloadSound(tetris_sound);
    CloseAudioDevice();

    return 0;
}

