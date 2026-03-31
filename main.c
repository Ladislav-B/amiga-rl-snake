/*
 * Snake AI Q-Learning pro Commodore Amiga - Laboratory Edition
 * Jazyk: Amiga C (vbcc)
 * Strategie: Table-based Q-Learning (mnohem efektivnější než perceptron)
 */

#include <exec/types.h>
#include <graphics/gfx.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/dos.h>

// --- KONSTANTY PRO HRU ---
#define GRID_WIDTH  20
#define GRID_HEIGHT 20
#define BLOCK_SIZE  10
#define WIN_WIDTH   (GRID_WIDTH * BLOCK_SIZE)
#define WIN_HEIGHT  (GRID_HEIGHT * BLOCK_SIZE)
#define STAT_WIDTH  200
#define STAT_HEIGHT 200

// --- Q-LEARNING KONSTANTY ---
#define NUM_STATES   64     // 2^6 (3 bity zdi, 3 bity jídlo)
#define NUM_ACTIONS  3      // 0:Vlevo, 1:Rovně, 2:Vpravo
#define ALPHA        64     // Learning rate (fixed point 256, tj. 0.25)
#define GAMMA        200    // Discount factor (fixed point 256, tj. 0.8)
#define EPSILON      10     // 10% průzkum

#define Abs(x) ((x) < 0 ? -(x) : (x))

typedef struct {
    BYTE x, y;
} SnakePoint;

// Globální stav
struct Window *win_game = NULL;
struct Window *win_stat = NULL;
struct Window *win_avg  = NULL;

// Q-Tabulka: Paměť zkušeností hrdiny
WORD q_table[NUM_STATES][NUM_ACTIONS];

SnakePoint snake[GRID_WIDTH * GRID_HEIGHT];
WORD snake_len = 3;
SnakePoint food;
BYTE current_dir = 1;

// Statistiky
ULONG episode = 0;
LONG current_score = 0;
LONG total_score = 0;
LONG high_score = 0;
WORD score_history[STAT_WIDTH];
WORD history_idx = 0;
WORD avg_history[STAT_WIDTH];
WORD avg_history_idx = 0;
LONG bucket_sum = 0;
WORD bucket_count = 0;
BOOL turbo_mode = FALSE;

ULONG seed = 12345;
WORD MyRand(WORD max) {
    seed = seed * 1103515245 + 12345;
    return (WORD)((seed / 65536) % max);
}

// Inicializace Q-tabulky nulami
void InitAI() {
    int s, a;
    for (s = 0; s < NUM_STATES; s++) {
        for (a = 0; a < NUM_ACTIONS; a++) q_table[s][a] = 0;
    }
}

BOOL IsObstacle(WORD x, WORD y) {
    int i;
    if (x < 0 || x >= GRID_WIDTH || y < 0 || y >= GRID_HEIGHT) return TRUE;
    for (i = 0; i < snake_len; i++) {
        if (snake[i].x == x && snake[i].y == y) return TRUE;
    }
    return FALSE;
}

/*
 * Zakódování situace do jednoho čísla (0-63)
 */
WORD GetState() {
    BYTE dx[] = {0, 1, 0, -1};
    BYTE dy[] = {-1, 0, 1, 0};
    BYTE left_dir = (current_dir + 3) % 4;
    BYTE right_dir = (current_dir + 1) % 4;

    WORD state = 0;
    // 3 bity pro překážky
    if (IsObstacle(snake[0].x + dx[left_dir], snake[0].y + dy[left_dir])) state |= 1;
    if (IsObstacle(snake[0].x + dx[current_dir], snake[0].y + dy[current_dir])) state |= 2;
    if (IsObstacle(snake[0].x + dx[right_dir], snake[0].y + dy[right_dir])) state |= 4;

    // 3 bity pro jídlo (vlevo, vpravo, vpředu)
    WORD rel_x = food.x - snake[0].x;
    WORD rel_y = food.y - snake[0].y;
    WORD local_food_x, local_food_y;
    
    if (current_dir == 0) { local_food_x = rel_x; local_food_y = rel_y; }
    else if (current_dir == 1) { local_food_x = rel_y; local_food_y = -rel_x; }
    else if (current_dir == 2) { local_food_x = -rel_x; local_food_y = -rel_y; }
    else { local_food_x = -rel_y; local_food_y = rel_x; }

    if (local_food_x < 0) state |= 8;  // Jídlo vlevo
    if (local_food_x > 0) state |= 16; // Jídlo vpravo
    if (local_food_y < 0) state |= 32; // Jídlo vpředu
    
    return state;
}

void SpawnFood() {
    food.x = MyRand(GRID_WIDTH);
    food.y = MyRand(GRID_HEIGHT);
}

void ResetGame() {
    if (episode > 0) {
        total_score += current_score;
        if (current_score > high_score) high_score = current_score;
        score_history[history_idx % STAT_WIDTH] = (WORD)current_score;
        history_idx++;
        bucket_sum += current_score;
        bucket_count++;
        if (bucket_count >= 50) {
            avg_history[avg_history_idx % STAT_WIDTH] = (WORD)(bucket_sum / 50);
            avg_history_idx++;
            bucket_sum = 0; bucket_count = 0;
        }
    }
    episode++;
    current_score = 0;
    snake_len = 3;
    snake[0].x = GRID_WIDTH / 2;
    snake[0].y = GRID_HEIGHT / 2;
    for (int i = 1; i < snake_len; i++) {
        snake[i].x = snake[0].x - i;
        snake[i].y = snake[0].y;
    }
    current_dir = 1;
    SpawnFood();
}

void UpdateAI() {
    WORD state = GetState();
    WORD action;

    // Epsilon-Greedy: Průzkum nebo využití znalostí
    if (MyRand(100) < EPSILON) {
        action = MyRand(NUM_ACTIONS);
    } else {
        action = 0;
        for (int a = 1; a < NUM_ACTIONS; a++) {
            if (q_table[state][a] > q_table[state][action]) action = a;
        }
    }

    // Provedení akce
    BYTE old_dir = current_dir;
    if (action == 0) current_dir = (current_dir + 3) % 4;
    else if (action == 2) current_dir = (current_dir + 1) % 4;

    BYTE dx[] = {0, 1, 0, -1};
    BYTE dy[] = {-1, 0, 1, 0};
    SnakePoint next_head = {snake[0].x + dx[current_dir], snake[0].y + dy[current_dir]};
    
    // Vyhodnocení odměny
    WORD reward = -1; // Malý trest za každý krok (motivace k rychlosti)
    BOOL died = IsObstacle(next_head.x, next_head.y);

    if (died) {
        reward = -500;
    } else if (next_head.x == food.x && next_head.y == food.y) {
        reward = 500; // Velká odměna za jídlo
        current_score++;
        snake_len++;
        SpawnFood();
    } else {
        // Pomocná odměna za směr k jídlu
        WORD old_dist = Abs(snake[0].x - food.x) + Abs(snake[0].y - food.y);
        WORD new_dist = Abs(next_head.x - food.x) + Abs(next_head.y - food.y);
        if (new_dist < old_dist) reward = 10;
    }

    // Q-Learning Update: Q(s,a) = Q(s,a) + alpha * (reward + gamma * max(Q(s',a')) - Q(s,a))
    WORD next_state = GetState();
    WORD max_next_q = q_table[next_state][0];
    for (int a = 1; a < NUM_ACTIONS; a++) {
        if (q_table[next_state][a] > max_next_q) max_next_q = q_table[next_state][a];
    }

    LONG target = (LONG)reward + ((LONG)GAMMA * max_next_q / 256);
    LONG error = target - q_table[state][action];
    q_table[state][action] += (WORD)(ALPHA * error / 256);

    if (!died) {
        for (int i = snake_len - 1; i > 0; i--) snake[i] = snake[i-1];
        snake[0] = next_head;
    } else {
        ResetGame();
    }
}

void RenderGame() {
    struct RastPort *rp = win_game->RPort;
    SetAPen(rp, 0); RectFill(rp, 0, 0, WIN_WIDTH - 1, WIN_HEIGHT - 1);
    SetAPen(rp, 2); 
    RectFill(rp, food.x * BLOCK_SIZE, food.y * BLOCK_SIZE, (food.x + 1) * BLOCK_SIZE - 1, (food.y + 1) * BLOCK_SIZE - 1);
    SetAPen(rp, 1);
    for (int i = 0; i < snake_len; i++) {
        RectFill(rp, snake[i].x * BLOCK_SIZE, snake[i].y * BLOCK_SIZE, (snake[i].x + 1) * BLOCK_SIZE - 1, (snake[i].y + 1) * BLOCK_SIZE - 1);
    }
}

WORD MyStrLen(STRPTR s) {
    WORD len = 0; while (*s++) len++; return len;
}

static const UWORD putch_asm[] = { 0x16c0, 0x4e75 };
void MyFormat(STRPTR buf, STRPTR fmt, APTR args) {
    RawDoFmt(fmt, args, (void (*)())putch_asm, buf);
}

void RenderStats() {
    struct RastPort *rp = win_stat->RPort;
    char buf[64]; LONG args[4];
    SetAPen(rp, 0); RectFill(rp, 0, 0, STAT_WIDTH - 1, STAT_HEIGHT - 1);
    SetAPen(rp, 1);
    args[0] = episode; MyFormat(buf, "Epizoda: %ld", args);
    Move(rp, 10, 15); Text(rp, buf, MyStrLen(buf));
    args[0] = current_score; args[1] = high_score; MyFormat(buf, "Skore: %ld (Max: %ld)", args);
    Move(rp, 10, 30); Text(rp, buf, MyStrLen(buf));
    args[0] = (LONG)EPSILON; MyFormat(buf, "Epsilon: %ld%%", args);
    Move(rp, 10, 45); Text(rp, buf, MyStrLen(buf));
    args[0] = (LONG)(turbo_mode ? "ON" : "OFF"); MyFormat(buf, "Turbo: %s (T)", args);
    Move(rp, 10, 60); Text(rp, buf, MyStrLen(buf));
    SetAPen(rp, 2); WORD g_base = STAT_HEIGHT - 10;
    for (WORD i = 0; i < STAT_WIDTH && i < history_idx; i++) {
        WORD val = score_history[i % STAT_WIDTH];
        WritePixel(rp, i, g_base - (val > 50 ? 50 : val));
    }
}

void RenderAvgGraph() {
    struct RastPort *rp = win_avg->RPort;
    char buf[64]; LONG args[1];
    SetAPen(rp, 0); RectFill(rp, 0, 0, STAT_WIDTH - 1, STAT_HEIGHT - 1);
    SetAPen(rp, 1);
    args[0] = 50; MyFormat(buf, "Avg skore za %ld epizod", args);
    Move(rp, 10, 15); Text(rp, buf, MyStrLen(buf));
    SetAPen(rp, 3); WORD g_base = STAT_HEIGHT - 10;
    for (WORD i = 0; i < STAT_WIDTH && i < avg_history_idx; i++) {
        WORD val = avg_history[i % STAT_WIDTH];
        WritePixel(rp, i, g_base - (val > 50 ? 50 : val));
    }
}

int main() {
    if (win_game = OpenWindowTags(NULL,
        WA_Title, "Snake Q-Learning Battle", WA_InnerWidth, WIN_WIDTH, WA_InnerHeight, WIN_HEIGHT,
        WA_Flags, WFLG_CLOSEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_ACTIVATE | WFLG_GIMMEZEROZERO,
        WA_IDCMP, IDCMP_CLOSEWINDOW | IDCMP_VANILLAKEY, TAG_DONE)) {
        if (win_stat = OpenWindowTags(NULL,
            WA_Title, "Historie", WA_Left, WIN_WIDTH + 10, WA_InnerWidth, STAT_WIDTH, WA_InnerHeight, STAT_HEIGHT,
            WA_Flags, WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_GIMMEZEROZERO,
            WA_IDCMP, IDCMP_CLOSEWINDOW, TAG_DONE)) {
            if (win_avg = OpenWindowTags(NULL,
                WA_Title, "Graf uceni (Avg 50)", WA_Left, WIN_WIDTH + STAT_WIDTH + 20, WA_InnerWidth, STAT_WIDTH, WA_InnerHeight, STAT_HEIGHT,
                WA_Flags, WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_GIMMEZEROZERO,
                WA_IDCMP, IDCMP_CLOSEWINDOW, TAG_DONE)) {

                InitAI(); ResetGame();
                BOOL running = TRUE; struct IntuiMessage *msg;
                while (running) {
                    while (msg = (struct IntuiMessage *)GetMsg(win_game->UserPort)) {
                        if (msg->Class == IDCMP_CLOSEWINDOW) running = FALSE;
                        if (msg->Class == IDCMP_VANILLAKEY && (msg->Code == 't' || msg->Code == 'T')) turbo_mode = !turbo_mode;
                        ReplyMsg((struct Message *)msg);
                    }
                    UpdateAI();
                    if (!turbo_mode) {
                        RenderGame(); RenderStats(); RenderAvgGraph(); Delay(1);
                    } else if (episode % 50 == 0) {
                        RenderStats(); RenderAvgGraph();
                    }
                }
                CloseWindow(win_avg);
            }
            CloseWindow(win_stat);
        }
        CloseWindow(win_game);
    }
    return 0;
}
