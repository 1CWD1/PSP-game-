#include <pspkernel.h>
#include <pspctrl.h>
#include <SDL/SDL.h>
#include <SDL/SDL_image.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <string.h>

PSP_MODULE_INFO("FemmeSouleBar2D", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define SCREEN_W 480
#define SCREEN_H 272

typedef struct {
    char name[20];
    int dmg;
    int used;
    int revealed;
    Uint32 color;
} Shot;

int p1Drunk = 0, p2Drunk = 0;
int roundNum = 1;
int cursor = 0;
int doubleNext = 0;
int cardCheckUsed = 0, cardLimeUsed = 0, cardDoubleUsed = 0;
Shot shots[3];

SDL_Surface *screen = NULL;
SDL_Surface *bg1 = NULL;
SDL_Surface *bg2 = NULL;
SDL_Surface *bg3 = NULL;

void fillRect(int x, int y, int w, int h, Uint32 color) {
    SDL_Rect r = {x, y, w, h};
    SDL_FillRect(screen, &r, color);
}

void drawBorder(int x, int y, int w, int h, int t, Uint32 color) {
    fillRect(x, y, w, t, color);
    fillRect(x, y + h - t, w, t, color);
    fillRect(x, y, t, h, color);
    fillRect(x + w - t, y, t, h, color);
}

void drawScaledBG(SDL_Surface *src) {
    if (!src) return;
    SDL_Surface *conv = SDL_DisplayFormat(src);
    if (!conv) conv = src;

    for (int y = 0; y < SCREEN_H; y++) {
        int sy = y * conv->h / SCREEN_H;
        Uint8 *srcRow = (Uint8 *)conv->pixels + sy * conv->pitch;
        Uint8 *dstRow = (Uint8 *)screen->pixels + y * screen->pitch;
        int bpp = conv->format->BytesPerPixel;
        for (int x = 0; x < SCREEN_W; x++) {
            int sx = x * conv->w / SCREEN_W;
            memcpy(dstRow + x * bpp, srcRow + sx * bpp, bpp);
        }
    }
    if (conv != src) SDL_FreeSurface(conv);
}

void setupRound() {
    doubleNext = 0;
    cardCheckUsed = 0;
    cardLimeUsed = 0;
    cardDoubleUsed = 0;
    cursor = 0;

    Shot pool[3] = {
        {"VODA", 0, 0, 0, SDL_MapRGB(screen->format, 60, 190, 255)},
        {"KOKTEIL", 25, 0, 0, SDL_MapRGB(screen->format, 240, 80, 200)},
        {"ABSENT", 50, 0, 0, SDL_MapRGB(screen->format, 60, 255, 110)}
    };

    for (int i = 2; i > 0; i--) {
        int j = rand() % (i + 1);
        Shot temp = pool[i];
        pool[i] = pool[j];
        pool[j] = temp;
    }
    for (int i = 0; i < 3; i++) shots[i] = pool[i];
}

void renderScene() {
    Uint32 bgDark = SDL_MapRGB(screen->format, 18, 8, 32);
    Uint32 neonPink = SDL_MapRGB(screen->format, 235, 45, 130);
    Uint32 barBg = SDL_MapRGB(screen->format, 12, 6, 22);
    Uint32 white = SDL_MapRGB(screen->format, 255, 255, 255);
    Uint32 gold = SDL_MapRGB(screen->format, 255, 205, 50);

    SDL_Surface *currentBG = bg1;
    if (p2Drunk >= 100 && bg3) {
        currentBG = bg3;
    } else if (p2Drunk >= 50 && bg2) {
        currentBG = bg2;
    }

    if (currentBG) {
        drawScaledBG(currentBG);
    } else {
        fillRect(0, 0, SCREEN_W, SCREEN_H, bgDark);
    }

    fillRect(14, 10, 190, 22, barBg);
    drawBorder(14, 10, 190, 22, 2, SDL_MapRGB(screen->format, 70, 180, 255));
    int p1W = (p1Drunk > 100 ? 100 : p1Drunk) * 182 / 100;
    if (p1W > 0) fillRect(18, 14, p1W, 14, SDL_MapRGB(screen->format, 50, 170, 255));

    fillRect(276, 10, 190, 22, barBg);
    drawBorder(276, 10, 190, 22, 2, neonPink);
    int p2W = (p2Drunk > 100 ? 100 : p2Drunk) * 182 / 100;
    if (p2W > 0) fillRect(280, 14, p2W, 14, neonPink);

    if (doubleNext) {
        fillRect(218, 10, 44, 22, gold);
        drawBorder(218, 10, 44, 22, 2, white);
    }

    for (int i = 0; i < 3; i++) {
        int sx = 120 + i * 95;
        int sy = 148;

        if (cursor == i) {
            drawBorder(sx - 6, sy - 6, 52, 46, 3, gold);
        }

        if (!shots[i].used) {
            fillRect(sx + 6, sy, 28, 34, barBg);
            drawBorder(sx + 6, sy, 28, 34, 2, white);
            Uint32 liq = shots[i].revealed ? shots[i].color : SDL_MapRGB(screen->format, 160, 70, 230);
            fillRect(sx + 9, sy + 10, 22, 21, liq);
        } else {
            drawBorder(sx + 4, sy + 18, 32, 16, 2, SDL_MapRGB(screen->format, 130, 130, 140));
        }
    }

    Uint32 cardColors[3] = {
        SDL_MapRGB(screen->format, 40, 160, 220),
        SDL_MapRGB(screen->format, 70, 200, 90),
        SDL_MapRGB(screen->format, 230, 150, 30)
    };
    int cardUsed[3] = {cardCheckUsed, cardLimeUsed, cardDoubleUsed};

    for (int c = 0; c < 3; c++) {
        int cx = 75 + c * 118;
        int cy = 206;

        if (cursor == 3 + c) {
            drawBorder(cx - 5, cy - 5, 104, 58, 3, gold);
        }

        if (cardUsed[c]) {
            fillRect(cx, cy, 94, 48, SDL_MapRGB(screen->format, 30, 20, 35));
            drawBorder(cx, cy, 94, 48, 2, SDL_MapRGB(screen->format, 90, 80, 100));
        } else {
            fillRect(cx, cy, 94, 48, cardColors[c]);
            drawBorder(cx, cy, 94, 48, 2, white);
            fillRect(cx + 10, cy + 10, 74, 28, barBg);
            fillRect(cx + 32, cy + 17, 30, 14, cardColors[c]);
        }
    }

    if (p1Drunk >= 100 || p2Drunk >= 100) {
        Uint32 endCol = (p2Drunk >= 100) ? SDL_MapRGB(screen->format, 50, 220, 100) : SDL_MapRGB(screen->format, 230, 40, 60);
        fillRect(110, 95, 260, 42, barBg);
        drawBorder(110, 95, 260, 42, 4, endCol);
        fillRect(130, 110, 220, 12, endCol);
    }

    SDL_Flip(screen);
}

void aiTurn() {
    int avail[3], count = 0;
    for (int i = 0; i < 3; i++) {
        if (!shots[i].used) avail[count++] = i;
    }
    if (count == 0) return;

    int pick = avail[rand() % count];
    shots[pick].used = 1;
    int dmg = shots[pick].dmg * (doubleNext ? 2 : 1);
    doubleNext = 0;
    p2Drunk += dmg;
}

int main(int argc, char *argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
    screen = SDL_SetVideoMode(SCREEN_W, SCREEN_H, 32, SDL_SWSURFACE);
    srand(time(NULL));

    const char *p1[] = {"bg1.png.JPG", "bg1.png", "bg1.jpg", "ms0:/PSP/GAME/FemmeSoul/bg1.png.JPG", "ms0:/PSP/GAME/FemmeSoul/bg1.png", NULL};
    const char *p2[] = {"bg2.png.JPG", "bg2.png", "bg2.jpg", "ms0:/PSP/GAME/FemmeSoul/bg2.png.JPG", "ms0:/PSP/GAME/FemmeSoul/bg2.png", NULL};
    const char *p3[] = {"bg3.png.JPG", "bg3.png", "bg3.jpg", "ms0:/PSP/GAME/FemmeSoul/bg3.png.JPG", "ms0:/PSP/GAME/FemmeSoul/bg3.png", NULL};
    for (int i = 0; p1[i] && !bg1; i++) bg1 = IMG_Load(p1[i]);
    for (int i = 0; p2[i] && !bg2; i++) bg2 = IMG_Load(p2[i]);
    for (int i = 0; p3[i] && !bg3; i++) bg3 = IMG_Load(p3[i]);

    SceCtrlData pad;
    u32 oldButtons = 0;
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    setupRound();

    while (1) {
        renderScene();

        sceCtrlReadBufferPositive(&pad, 1);
        u32 pressed = pad.Buttons & ~oldButtons;
        oldButtons = pad.Buttons;

        if (pressed & PSP_CTRL_START) {
            p1Drunk = 0; p2Drunk = 0; roundNum = 1;
            setupRound();
        }

        if (p1Drunk < 100 && p2Drunk < 100) {
            if (pressed & PSP_CTRL_RIGHT) cursor = (cursor + 1) % 6;
            if (pressed & PSP_CTRL_LEFT) cursor = (cursor + 5) % 6;
            if (pressed & PSP_CTRL_DOWN && cursor < 3) cursor += 3;
            if (pressed & PSP_CTRL_UP && cursor >= 3) cursor -= 3;

            if (pressed & PSP_CTRL_CROSS) {
                if (cursor < 3 && !shots[cursor].used) {
                    shots[cursor].used = 1;
                    int dmg = shots[cursor].dmg * (doubleNext ? 2 : 1);
                    doubleNext = 0;
                    p1Drunk += dmg;
                    renderScene();
                    SDL_Delay(800);

                    if (p1Drunk < 100) {
                        if (shots[0].used && shots[1].used && shots[2].used) {
                            roundNum++;
                            setupRound();
                        } else {
                            aiTurn();
                            renderScene();
                            if (p2Drunk < 100 && shots[0].used && shots[1].used && shots[2].used) {
                                SDL_Delay(800);
                                roundNum++;
                                setupRound();
                            }
                        }
                    }
                } else if (cursor == 3 && !cardCheckUsed) {
                    cardCheckUsed = 1;
                    for (int i = 0; i < 3; i++) {
                        if (!shots[i].used && !shots[i].revealed) {
                            shots[i].revealed = 1;
                            break;
                        }
                    }
                } else if (cursor == 4 && !cardLimeUsed) {
                    cardLimeUsed = 1;
                    p1Drunk = (p1Drunk >= 20) ? (p1Drunk - 20) : 0;
                } else if (cursor == 5 && !cardDoubleUsed) {
                    cardDoubleUsed = 1;
                    doubleNext = 1;
                }
            }
        }
        SDL_Delay(16);
    }

    IMG_Quit();
    SDL_Quit();
    return 0;
}
