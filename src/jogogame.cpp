#include <windows.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <cstdio>
#include <ctime>
#include <cstdlib>

struct RectObject {
    int x, y, w, h;
};

static const int WIDTH = 640;
static const int HEIGHT = 480;
static const char* WEB_GAME_URL = "https://mini-w--ghosto.on.websim.com/";
static HWND g_window;
static RectObject player{300, 220, 24, 24};
static RectObject coin{120, 100, 18, 18};
static std::vector<RectObject> enemies{
    {80, 80, 22, 22},
    {520, 350, 22, 22},
    {520, 100, 22, 22}
};
static int coinCount = 0;
static int lives = 3;
static bool keys[256] = {};
static bool gameOver = false;
static bool won = false;

static void openWebGame() {
    HINSTANCE result = ShellExecuteA(nullptr, "open", WEB_GAME_URL, nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(result) <= 32) {
        MessageBoxA(g_window, "Nao foi possivel abrir o jogo web. Verifique a conexao e o navegador.",
                    "JogoGame", MB_OK | MB_ICONERROR);
    }
}

static int randomRange(int max) {
    return rand() % max;
}

static void placeCoin() {
    coin.x = 40 + randomRange(WIDTH - 80);
    coin.y = 50 + randomRange(HEIGHT - 100);
}

static bool overlaps(const RectObject& a, const RectObject& b) {
    return a.x < b.x + b.w && a.x + a.w > b.x &&
           a.y < b.y + b.h && a.y + a.h > b.y;
}

static void resetGame() {
    player = {300, 220, 24, 24};
    coinCount = 0;
    lives = 3;
    gameOver = false;
    won = false;
    enemies[0] = {80, 80, 22, 22};
    enemies[1] = {520, 350, 22, 22};
    enemies[2] = {520, 100, 22, 22};
    placeCoin();
}

static void updateGame() {
    if (gameOver || won) {
        if (keys['R']) resetGame();
        return;
    }

    int speed = 4;
    if (keys[VK_LEFT] || keys['A']) player.x -= speed;
    if (keys[VK_RIGHT] || keys['D']) player.x += speed;
    if (keys[VK_UP] || keys['W']) player.y -= speed;
    if (keys[VK_DOWN] || keys['S']) player.y += speed;
    if (player.x < 0) player.x = 0;
    if (player.y < 28) player.y = 28;
    if (player.x + player.w > WIDTH) player.x = WIDTH - player.w;
    if (player.y + player.h > HEIGHT) player.y = HEIGHT - player.h;

    for (size_t i = 0; i < enemies.size(); ++i) {
        int enemySpeed = 2 + i;
        if (enemies[i].x < player.x) enemies[i].x += enemySpeed;
        if (enemies[i].x > player.x) enemies[i].x -= enemySpeed;
        if (enemies[i].y < player.y) enemies[i].y += enemySpeed;
        if (enemies[i].y > player.y) enemies[i].y -= enemySpeed;

        if (overlaps(player, enemies[i])) {
            --lives;
            player = {300, 220, 24, 24};
            if (lives <= 0) gameOver = true;
            break;
        }
    }

    if (overlaps(player, coin)) {
        ++coinCount;
        if (coinCount >= 10) won = true;
        else placeCoin();
    }
}

static void paintWindow(HDC hdc) {
    HBRUSH background = CreateSolidBrush(RGB(18, 24, 38));
    RECT full{0, 0, WIDTH, HEIGHT};
    FillRect(hdc, &full, background);
    DeleteObject(background);

    HBRUSH coinBrush = CreateSolidBrush(RGB(255, 198, 40));
    HBRUSH playerBrush = CreateSolidBrush(RGB(64, 180, 255));
    HBRUSH enemyBrush = CreateSolidBrush(RGB(255, 78, 90));

    RECT playerRect{player.x, player.y, player.x + player.w, player.y + player.h};
    FillRect(hdc, &playerRect, playerBrush);

    RECT coinRect{coin.x, coin.y, coin.x + coin.w, coin.y + coin.h};
    FillRect(hdc, &coinRect, coinBrush);

    for (const RectObject& enemy : enemies) {
        RECT enemyRect{enemy.x, enemy.y, enemy.x + enemy.w, enemy.y + enemy.h};
        FillRect(hdc, &enemyRect, enemyBrush);
    }

    DeleteObject(playerBrush);
    DeleteObject(enemyBrush);
    DeleteObject(coinBrush);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    char text[128];
    std::snprintf(text, sizeof(text),
                  "JogoGame  |  Moedas: %d/10  |  Vidas: %d",
                  coinCount, lives);
    TextOutA(hdc, 12, 8, text, static_cast<int>(strlen(text)));

    HBRUSH buttonBrush = CreateSolidBrush(RGB(42, 116, 196));
    RECT buttonRect{455, 3, 632, 26};
    FillRect(hdc, &buttonRect, buttonBrush);
    DeleteObject(buttonBrush);
    SetTextColor(hdc, RGB(255, 255, 255));
    const char* buttonText = "Abrir jogo web";
    TextOutA(hdc, 490, 8, buttonText, static_cast<int>(strlen(buttonText)));

    if (won || gameOver) {
        const char* title = won ? "VITORIA!" : "FIM DE JOGO";
        const char* hint = "Pressione R para jogar novamente";
        SetTextAlign(hdc, TA_CENTER);
        SetTextColor(hdc, RGB(255, 255, 255));
        TextOutA(hdc, WIDTH / 2, HEIGHT / 2 - 20, title, static_cast<int>(strlen(title)));
        TextOutA(hdc, WIDTH / 2, HEIGHT / 2 + 10, hint, static_cast<int>(strlen(hint)));
        SetTextAlign(hdc, TA_LEFT);
    }
}

static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE:
            SetTimer(hwnd, 1, 16, nullptr);
            return 0;
        case WM_TIMER:
            updateGame();
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_KEYDOWN:
            keys[wParam & 255] = true;
            if (wParam == 'E' && (lParam & (1L << 30)) == 0) openWebGame();
            return 0;
        case WM_KEYUP:
            keys[wParam & 255] = false;
            return 0;
        case WM_LBUTTONUP: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            if (x >= 455 && x <= 632 && y >= 3 && y <= 26) openWebGame();
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            paintWindow(hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            KillTimer(hwnd, 1);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, message, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    srand(static_cast<unsigned>(time(nullptr)));
    placeCoin();

    WNDCLASSA wc{};
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = "JogoGameWindow";
    RegisterClassA(&wc);

    RECT area{0, 0, WIDTH, HEIGHT};
    AdjustWindowRect(&area, WS_OVERLAPPEDWINDOW, FALSE);
    g_window = CreateWindowA(
        wc.lpszClassName,
        "JogoGame",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        area.right - area.left, area.bottom - area.top,
        nullptr, nullptr, instance, nullptr);

    if (!g_window) return 1;
    ShowWindow(g_window, showCommand);
    UpdateWindow(g_window);

    MSG message;
    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return 0;
}
