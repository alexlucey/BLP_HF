#include "init.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <asm/termbits.h>
#include <fcntl.h>
#include <sys/poll.h>
#include <unistd.h>
#include <poll.h>
#include <stdbool.h>
#include <string.h>

#define BUFLEN (63)
#define LINEBUFLEN (256)
#define VALMAX (256)
#define X_MAX (16)
#define Y_MAX (6)
#define NAME_MAX (50)

#define STDIN_INDEX (0)
#define SERIAL_INDEX (1)

#define CLEAR "\033[2J\033[H"
#define GREEN "\033[32m"
#define RED   "\033[31m"
#define GRAY  "\033[90m"
#define BLUE  "\033[34m"
#define RESET "\033[0m"

#define ERR(s) write(STDERR_FILENO, (s), strlen(s))

static int values[VALMAX];           // az indexeket tároló tömb (index = 7*karakter + szegmens)
static int length;                   // a kígyó hossza
static int food;                     // az étel indexe
static int gameboard[Y_MAX * X_MAX]; // a játéktér elemeit tároló tömb : 0-szabad 1-kígyó 2-étel
extern char username[NAME_MAX + 1];

//Az eredmények fájlba írása
void scoreboard(){
    FILE * fp = fopen("scoreboard.txt", "a");   //fájl megnyitása, a -> írás a fájl végére
    if (fp == NULL) {
        ERR("Failed to open scoreboard.txt");
        exit(EXIT_FAILURE);
    }
    char line[128];
    int n = snprintf(line, sizeof(line),"%s: %d\n",username,length);    //formázott szöveg biztonságos eltárolása
    if (n > 0) {
        int x = fwrite(line, 1, n, fp); //nyers fájlba írás
        if (x < n) {
            ERR("Failed to write scoreboard.txt");
            fflush(fp);
            fclose(fp);
            exit(EXIT_FAILURE);
        }
    }
    fflush(fp);
    fclose(fp);
}

//Soros porton érkező adatok feldolgozása
static void lineDivide(char * line){
    //Megkeresi a sor végét és oda lezáró 0-t rak
    int end_pos = strcspn(line, "\r\n");
    line[end_pos] = '\0';
    if (line[0] == '\0') {
        return; //üres sor érkezett
    }

    int count = 0;      //az érkezett elemek száma
    int start = 0;      //honnan kezdje vizsgálni a sort
    for (int i = 0; ; i++) {
        if (line[i] == ' ' || line[i] == '\0') {
            if (i > start && count < VALMAX) {
                char saved = line[i];           // elmenti a szóközt vagy a lezáró 0-t
                line[i] = '\0';                 // az atoi függvény miatt kell
                char * part = &line[start];     // átadjuk azt a memóriacímet ahonnan kezdve ki kell olvasni a stringet
                int value = atoi(part);   // a stringet int típusúvá alakítja
                values[count] = value;         // elmenti a megfeleő helyre
                count++;
                line[i] = saved;                // visszaállítja az eredeti állapotot
            }
            if (line[i] == '\0') {
                break;
            }
            start = i + 1;
        }
    }
    
    //Ha nem érkezett valid érték visszatér
    if (count < 3 || values[0] <= 0) {
        return;     
    }

    if (values[0] > 0) {
        length = values[0];
        food = values[length+1];
    }
}

//Adott index x,y koordinátává alakítása
void xyConvert(int i, int *x, int *y){
    int col,row,isHorizontal,seg,character;
    seg = values[i]%7;
    character = values[i]/7;
        isHorizontal = (seg == 0 || seg == 3 || seg == 6);
        if (values[i] == 43 || values[i] == 44) {   //kivételek az utolsó karakteren
            col = 14;
        }
        else if (isHorizontal) {    //vízszintes szegmensegek a páratlan x koordinátákon
            col = (character *2) + 1;
        }
        else {                      //függőleges szegmensek a páros x koordinátákon
            col = (character *2);
        }
            switch (seg) {
                case 0: row = 0; break;
                case 1: row = 1; break;
                case 2: row = 3; break;
                case 3: row = 4; break;
                case 4: row = 3; break;
                case 5: row = 1; break;
                case 6: row = 2;  break;
                default: row = -1; break;
            }
        if (x != NULL) {
            *x = col;
        }
        if (y != NULL) {
            *y = row;
        }
}

//A játéktér betöltése
void loadGame(){
    memset(gameboard, 0, sizeof(gameboard));    //a játéktér kinullázása
    int prev_x = -1, prev_y = -1;
    int x, y;
    //A kígyó testrészeinek betöltése
    for (int i = 1; i <= length; i++) {
        xyConvert(i, &x, &y);
            if (0 <= y && y < Y_MAX && 0 <= x && x < X_MAX) {
                //A vízszintes "üres" helyek feltöltése
                if (y == prev_y && prev_x != -1  && abs(x - prev_x)<=2) {
                    // A kezdő és záró pozíciók meghatározása mindkét két irány esetén
                    int start_x = (prev_x < x) ? prev_x : x;
                    int end_x = (prev_x > x) ? prev_x : x;
                    for (int ix = start_x; ix <= end_x; ix++) {
                        gameboard[y*X_MAX + ix] = 1;
                    }
                }
                //A függőleges "üres" helyek feltöltése
                if (x == prev_x && prev_y != -1  && abs(y - prev_y)<=2) {
                    // A kezdő és záró pozíciók meghatározása mindkét két irány esetén
                    int start_y = (prev_y < y) ? prev_y : y;
                    int end_y = (prev_y > y) ? prev_y : y;
                    for (int iy = start_y; iy <= end_y; iy++) {
                        gameboard[iy*X_MAX + x] = 1;
                    }
                }
                gameboard[y*X_MAX + x] = 1; //kígyó státusz beállítása

                //korábbi pozíciók frissítése
                prev_x = x;
                prev_y = y;
            }
        }
        xyConvert(length+1, &x, &y);
        gameboard[y*X_MAX + x] = 2;         //étel státusz beállítása
}

// A játéktér kirajzolása
void printGame(){
if (length > 0){
    loadGame();
    int n = 0;
    char buf[4096];
    buf[4095] = '\0';

    write(STDOUT_FILENO, CLEAR, strlen(CLEAR));
    
    printf("%sSCORE: %d%s\n", BLUE, length, RESET); //A pontszám kiírása

    //A játékelemek kiírása
    for (int jy = 0; jy < Y_MAX-1; jy++) {
        for (int jx = 0; jx < X_MAX-1; jx++) {
            int state = gameboard[jy*X_MAX + jx];
            if (state == 1) {
                n += sprintf(&buf[n], GREEN"o "RESET);  //zöld kígyó
            }
            else if (state == 2) {
                n += sprintf(&buf[n], RED"X "RESET);    //piros étel
            }
            else {
                n += sprintf(&buf[n], GRAY". "RESET);   //szürke szabad mező
            }
        }
        buf[n++] = '\n';    //A sorvégeken (15 elem után) sortörés
    }
    buf[n++] = '\n';

    write(STDOUT_FILENO, buf, n);
}    
}

int main(int argc, char* argv[]){
    
    int fd = setup_snake(argc, argv);
    if (fd == -1) {
        exit(EXIT_FAILURE);
    }

    init_STDDIN();

    // fájldescriptorok listája
    struct pollfd pfd[2] = {
        [STDIN_INDEX] = {
            .fd = STDIN_FILENO,
            .events = POLLIN
        },
        [SERIAL_INDEX] = {
            .fd = fd,
            .events = POLLIN
        }
    };

    int n;
    char buf[BUFLEN + 1];
    char linebuf[LINEBUFLEN + 1];
    linebuf[LINEBUFLEN] = '\0';
    buf[BUFLEN] = '\0';
    bool run = true;
    size_t line_pos = 0;
    while(run && ((n = poll(pfd, 2, 1000)) != -1)){
        if(pfd[STDIN_INDEX].revents & POLLIN){
            char command;
            ssize_t m = read(STDIN_FILENO, &command, 1);
            // '~' karakter jelezze a játék végét
            if(command == '~'){
                run = false;
            }
            if(m == 1){
                write(fd, &command, m);
            }
        }
        //A soros porton érkező adatok feldolgozása
        if(pfd[SERIAL_INDEX].revents & POLLIN){
            ssize_t m = read(fd, buf, BUFLEN);
            if(m != -1){
                write(STDOUT_FILENO, buf, m);
            }
            if(m > 0){
                for (ssize_t i = 0; i < m; i++) {
                    char c = buf[i];
                    //bejött egy sor
                    if (c == '\n') {
                        linebuf[line_pos] = '\0';
                        line_pos = 0;
                        lineDivide(linebuf);
                        //leállási feltétel
                        if((strcmp(linebuf, "GAME OVER")) == 0){
                            run = false;
                        }
                        printGame();
                    }
                    else if (line_pos < LINEBUFLEN) {
                        linebuf[line_pos] = c;
                        line_pos++;
                    }
                    else {
                        line_pos = 0;
                    }
                }
            }
            
        }
        
    }
    scoreboard();
    close(fd);

    //script futtathatóvá tétele és futtatása
    system("chmod +x leaderboard.sh");
    system("./leaderboard.sh");

    return 0;
}