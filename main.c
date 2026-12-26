#include <pspkernel.h>
#include <stdio.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

PSP_MODULE_INFO("FemmeSouleBar", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define printf pspDebugScreenPrintf

int exit_callback(int arg1, int arg2, void *common) {
    sceKernelExitGame();
    return 0;
}
int CallbackThread(SceSize args, void *argp) {
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}
int SetupCallbacks(void) {
    int thid = sceKernelCreateThread("update_thread", CallbackThread, 0x11, 0xFA0, 0, 0);
    if(thid >= 0) sceKernelStartThread(thid, 0, 0);
    return thid;
}

typedef struct {
    char name[20];
    int dmg;
    int used;
    int revealed;
} Shot;

int p1Drunk = 0, p2Drunk = 0;
int roundNum = 1;
int cursor = 0;
int doubleNext = 0;
int cardCheckUsed = 0, cardLimeUsed = 0, cardDoubleUsed = 0;
char statusMsg[100] = "Viberi ryumku ili kartochku ulovki!";
Shot shots[3];

void setupRound() {
    doubleNext = 0;
    cardCheckUsed = 0;
    cardLimeUsed = 0;
    cardDoubleUsed = 0;
    cursor = 0;

    Shot pool[3] = {
        {"VODA (0%)", 0, 0, 0},
        {"KOKTEIL (25%)", 25, 0, 0},
        {"ABSENT (50%)", 50, 0, 0}
    };

    for (int i = 2; i > 0; i--) {
        int j = rand() % (i + 1);
        Shot temp = pool[i];
        pool[i] = pool[j];
        pool[j] = temp;
    }
    for (int i = 0; i < 3; i++) shots[i] = pool[i];
}

void drawUI() {
    pspDebugScreenClear();
    pspDebugScreenSetXY(15, 1);
    printf("=== FEMME SOULE BAR (PSP EDITION) ===");
    
    pspDebugScreenSetXY(2, 3);
    printf("RAUND: %d", roundNum);
    
    pspDebugScreenSetXY(2, 5);
    printf("[TY (GOST)]        Opyanenie: %d / 100%%", p1Drunk);
    pspDebugScreenSetXY(2, 6);
    printf("[FEMME SOULE]      Opyanenie: %d / 100%%", p2Drunk);

    pspDebugScreenSetXY(2, 9);
    printf("--- NA STOLE 3 RYUMKI ---");
    for (int i = 0; i < 3; i++) {
        pspDebugScreenSetXY(4, 11 + i);
        char prefix = (cursor == i) ? '>' : ' ';
        if (shots[i].used) {
            printf("%c Ryumka #%d: [PUSTO]", prefix, i + 1);
        } else if (shots[i].revealed) {
            printf("%c Ryumka #%d: [%s]", prefix, i + 1, shots[i].name);
        } else {
            printf("%c Ryumka #%d: [??? SKRYTO ???]", prefix, i + 1);
        }
    }

    pspDebugScreenSetXY(2, 15);
    printf("--- TVOI KARTY ULOVOK ---");
    pspDebugScreenSetXY(4, 17);
    printf("%c [Karta 1] Proverka ryumki %s", (cursor == 3) ? '>' : ' ', cardCheckUsed ? "(ISPOLZOVANO)" : "");
    pspDebugScreenSetXY(4, 18);
    printf("%c [Karta 2] Laim (-20%% opyaneniya) %s", (cursor == 4) ? '>' : ' ', cardLimeUsed ? "(ISPOLZOVANO)" : "");
    pspDebugScreenSetXY(4, 19);
    printf("%c [Karta 3] Dvoinoi shot (x2 uron) %s", (cursor == 5) ? '>' : ' ', cardDoubleUsed ? "(ISPOLZOVANO)" : "");

    pspDebugScreenSetXY(2, 22);
    printf("SOBYTIE: %s", statusMsg);

    pspDebugScreenSetXY(2, 25);
    printf("UPRAVLENIE: [Vverh/Vniz] Vybor  |  [X] Podtverdit  |  [START] Zanovo");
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
    sprintf(statusMsg, "Femme Soule vypila Ryumku #%d: %s (+%d%%)!", pick + 1, shots[pick].name, dmg);
}

int main() {
    SetupCallbacks();
    pspDebugScreenInit();
    srand(time(NULL));

    SceCtrlData pad;
    u32 oldButtons = 0;
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    setupRound();

    while (1) {
        drawUI();
        
        if (p1Drunk >= 100 || p2Drunk >= 100) {
            pspDebugScreenSetXY(10, 23);
            if (p1Drunk >= 100) printf("TY OTKLUCHILSYA! POBEDA FEMME SOULE! Nazhmi START.");
            else printf("POBEDA! FEMME SOULE PEREBRALA! Nazhmi START.");
        }

        while (1) {
            sceCtrlReadBufferPositive(&pad, 1);
            u32 pressed = pad.Buttons & ~oldButtons;
            oldButtons = pad.Buttons;

            if (pressed & PSP_CTRL_START) {
                p1Drunk = 0; p2Drunk = 0; roundNum = 1;
                strcpy(statusMsg, "Novaya igra nachalas!");
                setupRound();
                break;
            }

            if (p1Drunk >= 100 || p2Drunk >= 100) continue;

            if (pressed & PSP_CTRL_DOWN) {
                cursor = (cursor + 1) % 6;
                break;
            }
            if (pressed & PSP_CTRL_UP) {
                cursor = (cursor + 5) % 6;
                break;
            }
            if (pressed & PSP_CTRL_CROSS) {
                if (cursor < 3) {
                    if (shots[cursor].used) {
                        strcpy(statusMsg, "Eta ryumka uzhe pusta!");
                    } else {
                        shots[cursor].used = 1;
                        int dmg = shots[cursor].dmg * (doubleNext ? 2 : 1);
                        doubleNext = 0;
                        p1Drunk += dmg;
                        sprintf(statusMsg, "Ty vypil Ryumku #%d: %s (+%d%%)!", cursor + 1, shots[cursor].name, dmg);
                        drawUI();
                        sceKernelDelayThread(1200000);

                        if (p1Drunk < 100) {
                            if (shots[0].used && shots[1].used && shots[2].used) {
                                roundNum++;
                                strcpy(statusMsg, "Novyi raund! Barmen nalil novye ryumki.");
                                setupRound();
                            } else {
                                aiTurn();
                                if (p2Drunk < 100 && shots[0].used && shots[1].used && shots[2].used) {
                                    sceKernelDelayThread(1200000);
                                    roundNum++;
                                    strcpy(statusMsg, "Novyi raund! Barmen nalil novye ryumki.");
                                    setupRound();
                                }
                            }
                        }
                    }
                } else if (cursor == 3 && !cardCheckUsed) {
                    cardCheckUsed = 1;
                    for (int i = 0; i < 3; i++) {
                        if (!shots[i].used && !shots[i].revealed) {
                            shots[i].revealed = 1;
                            sprintf(statusMsg, "Proverka: Ryumka #%d eto %s!", i + 1, shots[i].name);
                            break;
                        }
                    }
                } else if (cursor == 4 && !cardLimeUsed) {
                    cardLimeUsed = 1;
                    p1Drunk = (p1Drunk >= 20) ? (p1Drunk - 20) : 0;
                    strcpy(statusMsg, "Ty syel laim! Opyanenie snizheno na 20%%.");
                } else if (cursor == 5 && !cardDoubleUsed) {
                    cardDoubleUsed = 1;
                    doubleNext = 1;
                    strcpy(statusMsg, "Dvoinoi shot aktivirovan! (x2 uron)");
                }
                break;
            }
            sceKernelDelayThread(10000);
        }
    }
    return 0;
}
