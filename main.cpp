/******************************************************************
 *  简易贪吃蛇（Console 版）– 增加排行榜、重复游戏与开始菜单
 *
 *  新增功能：
 *    1. 自主选择开始：启动后显示菜单，可选开始游戏、查看排行榜、退出。
 *    2. 排行榜：游戏结束后输入姓名，分数保存到文件，可查看前10名。
 *    3. 重复游戏：每局结束后返回主菜单，无需重启程序。
 *
 ******************************************************************/

#include <iostream>
#include <deque>
#include <ctime>
#include <cstdlib>
#include <conio.h>          // _kbhit, _getch
#include <windows.h>        // SetConsoleCursorPosition, SetConsoleTextAttribute
#include <fstream>          // 文件读写
#include <string>           // 字符串
#include <vector>           // 动态数组
#include <algorithm>        // 排序

using namespace std;

/* ----------------------- 常量 & 类型 ----------------------- */
const int WIDTH = 40;       // 游戏区域宽（包括边框）
const int HEIGHT = 20;      // 游戏区域高（包括边框）

const char WALL_CHAR = '#';
const char SNAKE_HEAD = '@';
const char SNAKE_BODY = 'o';
const char FOOD_CHAR = '*';
const char EMPTY_CHAR = ' ';

enum Direction { UP, DOWN, LEFT, RIGHT };

// 排行榜条目结构
struct ScoreEntry {
    string name;
    int score;
    // 可加入时间，此处简化
};

/* ----------------------- 工具函数 ----------------------- */
void GotoXY(int x, int y) {
    COORD coord = { static_cast<SHORT>(x), static_cast<SHORT>(y) };
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

void SetColor(WORD color) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

// 隐藏控制台光标
void HideCursor() {
    CONSOLE_CURSOR_INFO cursorInfo;
    cursorInfo.bVisible = FALSE;
    cursorInfo.dwSize = 1;
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &cursorInfo);
}

// 显示控制台光标
void ShowCursor() {
    CONSOLE_CURSOR_INFO cursorInfo;
    cursorInfo.bVisible = TRUE;
    cursorInfo.dwSize = 20;
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &cursorInfo);
}

/* ----------------------- 排行榜管理 ----------------------- */
const string RANK_FILE = "snake_ranking.txt";

// 从文件加载排行榜，返回按分数降序排列的 vector
vector<ScoreEntry> LoadRanking() {
    vector<ScoreEntry> entries;
    ifstream file(RANK_FILE);
    if (file.is_open()) {
        string name;
        int score;
        while (file >> name >> score) {
            entries.push_back({ name, score });
        }
        file.close();
    }
    // 按分数降序排序
    sort(entries.begin(), entries.end(), [](const ScoreEntry& a, const ScoreEntry& b) {
        return a.score > b.score;
        });
    return entries;
}

// 保存排行榜（只保留前10名）
void SaveRanking(const vector<ScoreEntry>& entries) {
    ofstream file(RANK_FILE);
    if (file.is_open()) {
        int count = 0;
        for (const auto& e : entries) {
            if (count++ >= 10) break;  // 只保留前10
            file << e.name << " " << e.score << endl;
        }
        file.close();
    }
}

// 添加一个新分数到排行榜（自动排序并截断）
void AddScoreToRanking(const string& name, int score) {
    vector<ScoreEntry> entries = LoadRanking();
    entries.push_back({ name, score });
    // 重新排序
    sort(entries.begin(), entries.end(), [](const ScoreEntry& a, const ScoreEntry& b) {
        return a.score > b.score;
        });
    // 只保留前10
    if (entries.size() > 10) entries.resize(10);
    SaveRanking(entries);
}

// 显示排行榜（在当前位置输出）
void DisplayRanking() {
    system("cls");
    SetColor(11); // 青色
    cout << "================ 排行榜 ================\n";
    cout << "排名  姓名           分数\n";
    cout << "----------------------------------------\n";
    SetColor(7);

    vector<ScoreEntry> entries = LoadRanking();
    if (entries.empty()) {
        cout << "暂无记录，快去创造高分吧！\n";
    }
    else {
        for (size_t i = 0; i < entries.size(); ++i) {
            SetColor(14); // 黄色
            cout.width(4);
            cout << left << i + 1;
            SetColor(7);
            cout << "  ";
            cout.width(15);
            cout << left << entries[i].name;
            cout << entries[i].score << endl;
        }
    }

    SetColor(11);
    cout << "========================================\n";
    SetColor(7);
    cout << "按任意键返回主菜单...";
    _getch();
}

/* ----------------------- 游戏类 -------------------------- */
class SnakeGame
{
public:
    SnakeGame() {
        srand(static_cast<unsigned>(time(nullptr)));
        // 初始化时不启动游戏，等待外部调用 StartNewGame
    }

    // 开始一局新游戏（重置所有状态）
    void StartNewGame() {
        // 初始化蛇：长度 3，位于中心附近
        snake.clear();
        int startX = WIDTH / 2;
        int startY = HEIGHT / 2;
        snake.push_back({ startX, startY });
        snake.push_back({ startX - 1, startY });
        snake.push_back({ startX - 2, startY });

        dir = RIGHT;
        gameOver = false;
        score = 0;
        speed = 150;          // 初始速度：150ms/帧
        lastTail = { -1, -1 }; // 重置上次尾巴

        placeFood();

        // 清屏并绘制边框
        system("cls");
        drawBorder();
    }

    // 运行一局游戏，返回最终得分
    int Run() {
        while (!gameOver) {
            if (_kbhit())
                processInput();
            moveSnake();
            draw();
            Sleep(speed);
        }
        // 游戏结束后显示结束信息并返回得分
        GotoXY(0, HEIGHT + 2);
        SetColor(12); // 红色
        cout << "Game Over! Your score: " << score << endl;
        SetColor(7);
        return score;
    }

private:
    deque<pair<int, int>> snake;   // 蛇的每个节点 (x, y)，front 为头部
    pair<int, int> food;           // 食物坐标
    Direction dir;                 // 当前移动方向
    bool gameOver;
    int score;
    int speed;                     // 每帧毫秒数，越小越快
    pair<int, int> lastTail;       // 上一帧的尾巴坐标（用于擦除）

    /* ---------- 食物生成 ---------- */
    void placeFood() {
        while (true) {
            int fx = rand() % (WIDTH - 2) + 1;   // 1~WIDTH-2（留边框）
            int fy = rand() % (HEIGHT - 2) + 1;
            // 确保不生成在蛇身上
            bool onSnake = false;
            for (auto& p : snake)
                if (p.first == fx && p.second == fy) { onSnake = true; break; }
            if (!onSnake) {
                food = { fx, fy };
                break;
            }
        }
    }

    /* ---------- 键盘处理 ---------- */
    void processInput() {
        int ch = _getch();
        if (ch == 0 || ch == 224) {
            int arrow = _getch();
            switch (arrow) {
            case 72: if (dir != DOWN) dir = UP;    break; // 上
            case 80: if (dir != UP)   dir = DOWN;  break; // 下
            case 75: if (dir != RIGHT) dir = LEFT; break; // 左
            case 77: if (dir != LEFT) dir = RIGHT; break; // 右
            }
        }
        else if (ch == 27) {   // ESC 退出游戏
            gameOver = true;
        }
    }

    /* ---------- 蛇的移动 ---------- */
    void moveSnake() {
        // 计算新头部坐标
        int nx = snake.front().first;
        int ny = snake.front().second;
        switch (dir) {
        case UP:    ny--; break;
        case DOWN:  ny++; break;
        case LEFT:  nx--; break;
        case RIGHT: nx++; break;
        }

        // 检查碰撞：墙体
        if (nx == 0 || nx == WIDTH - 1 || ny == 0 || ny == HEIGHT - 1) {
            gameOver = true;
            return;
        }
        // 检查碰撞：自己
        for (auto& p : snake)
            if (p.first == nx && p.second == ny) {
                gameOver = true;
                return;
            }

        // 把新坐标加入头部
        snake.push_front({ nx, ny });

        // 检查是否吃到食物
        if (nx == food.first && ny == food.second) {
            score++;
            // 提高难度：每得5分速度加快10ms（最小50ms）
            if (score % 5 == 0 && speed > 50) speed -= 10;
            placeFood();
        }
        else {
            // 没吃到则删掉尾巴
            snake.pop_back();
        }
    }

    /* ---------- 绘制函数 ---------- */
    void drawBorder() {
        SetColor(10); // 绿色
        // 顶部 & 底部
        for (int x = 0; x < WIDTH; ++x) {
            GotoXY(x, 0);          cout << WALL_CHAR;
            GotoXY(x, HEIGHT - 1); cout << WALL_CHAR;
        }
        // 左右两边
        for (int y = 0; y < HEIGHT; ++y) {
            GotoXY(0, y);          cout << WALL_CHAR;
            GotoXY(WIDTH - 1, y);  cout << WALL_CHAR;
        }
        SetColor(7);
    }

    void draw() {
        // 1) 绘制食物
        SetColor(14); // 黄色
        GotoXY(food.first, food.second);
        cout << FOOD_CHAR;
        SetColor(7);

        // 2) 绘制蛇头
        SetColor(12); // 红色
        GotoXY(snake.front().first, snake.front().second);
        cout << SNAKE_HEAD;
        SetColor(7);

        // 3) 绘制蛇身（除了头部）
        for (size_t i = 1; i < snake.size(); ++i) {
            SetColor(11); // 青色
            GotoXY(snake[i].first, snake[i].second);
            cout << SNAKE_BODY;
            SetColor(7);
        }

        // 4) 擦除上一帧的尾巴（如果存在且没有被新蛇身覆盖）
        if (lastTail.first != -1) {
            GotoXY(lastTail.first, lastTail.second);
            cout << EMPTY_CHAR;
        }
        // 更新 lastTail 为当前尾巴（下一帧擦除）
        if (!snake.empty()) {
            lastTail = snake.back();
        }

        // 5) 在左上角显示得分
        SetColor(15);
        GotoXY(2, HEIGHT);
        cout << " Score: " << score << "   Speed: " << (200 - speed) / 10 << " ";
        SetColor(7);
    }
};

/* ----------------------- 菜单与主程序 ----------------------- */
int main() {
    HideCursor();  // 隐藏光标（游戏区内）

    SnakeGame game;
    bool exitProgram = false;

    while (!exitProgram) {
        // 显示主菜单
        system("cls");
        SetColor(10); // 绿色
        cout << "========================================\n";
        cout << "          贪 吃 蛇  ( 控 制 台 )        \n";
        cout << "========================================\n";
        SetColor(7);
        cout << "1. 开始游戏\n";
        cout << "2. 查看排行榜\n";
        cout << "3. 退出\n";
        cout << "请选择 (1-3): ";

        char choice = _getch();
        cout << choice << endl; // 回显

        if (choice == '1') {
            // 开始新游戏
            game.StartNewGame();
            int finalScore = game.Run();

            // 游戏结束后，如果得分 >0 才记录（可选）
            if (finalScore > 0) {
                // 输入玩家姓名
                GotoXY(0, HEIGHT + 3);
                SetColor(14);
                cout << "请输入你的名字 (最多10字符): ";
                SetColor(7);
                string playerName;
                getline(cin, playerName); // 注意前面可能遗留换行，用 getline 处理
                if (playerName.empty()) playerName = "匿名";
                if (playerName.length() > 10) playerName = playerName.substr(0, 10);

                // 加入排行榜
                AddScoreToRanking(playerName, finalScore);

                // 显示排行榜
                DisplayRanking();
            }
            else {
                // 得分为0，可能没开始就结束，直接返回菜单
            }
        }
        else if (choice == '2') {
            DisplayRanking();
        }
        else if (choice == '3') {
            exitProgram = true;
        }
        else {
            // 无效输入，忽略并继续循环
        }
    }

    // 恢复光标可见（退出前）
    ShowCursor();
    system("cls");
    cout << "感谢游玩！再见。\n";
    return 0;
}

