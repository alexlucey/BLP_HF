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

static int values[VALMAX]; //pozíciókat tároló tömb
static int length;
static int food;
extern char username[NAME_MAX + 1];

void scoreBoard(){
    FILE * fp = fopen("scoreboard.txt", "a");
    if (fp == NULL) {
        ERR("Failed to open scoreboard.txt");
        exit(EXIT_FAILURE);
    }
    char line[128];
    int n = snprintf(line, sizeof(line),"%s: %d\n",username,length);
    if (n > 0) {
        int x = fwrite(line, 1, n, fp);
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

//soros porton érkező adatok feldolgozása
static void lineDivide(char * line){
    //Megkeresi a sor lezárását és a végére lezáró 0-t rak
    size_t end_pos = strcspn(line, "\r\n");
    line[end_pos] = '\0';
    if (line[0] == '\0') {
        return; //üres sor érkezett
    }

    int count = 0;      //érkezett elemek száma
    size_t start = 0;   //honnan kezdje vizsgálni a sort
    for (size_t i = 0; ; i++) {
        if (line[i] == ' ' || line[i] == '\0') {
            if (i > start && count < VALMAX) {
                char saved = line[i];           // elmenti a szóközt vagy a lezáró 0-t
                line[i] = '\0';                 //az atoi függvény miatt kell
                char * part = &line[start];     //átadjuk azt a memóriacímet ahonnan kezdve ki kell olvasni a stringet
                int value = atoi(part);   // a stringet számmá alakítja
                values[count] = value;
                count++;
                line[i] = saved;
            }
            if (line[i] == '\0') {
                break;
            }
            start = i + 1;
        }
    }
    
    if (count < 3 || values[0] <= 0) {
        return;
    }

    if (values[0] > 0) {
        length = values[0];
        food = values[length+1];
    }
}

void xyConvert(int i, int *xn, int *yn){
    int col,row,isHorizontal;
        isHorizontal = (values[i]%7 == 0 || values[i]%7 == 3 || values[i]%7 == 6);
        if (values[i] == 43 || values[i] == 44) {
            col = 14;
        }
        else if (isHorizontal) {
            col = (values[i]/7 *2) + 1;
        }
        else {
            col = (values[i]/7 *2);
        }
            switch (values[i]%7) {
                case 0: row = 0; break;
                case 1: row = 1; break;
                case 2: row = 3; break;
                case 3: row = 4; break;
                case 4: row = 3; break;
                case 5: row = 1; break;
                case 6: row = 2;  break;
                default: row = -1; break;
            }
        if (xn != NULL) {
            *xn = col;
        }
        if (yn != NULL) {
            *yn = row;
        }
}

void printSnake(){
    /*
    int gameboard[Y_MAX * X_MAX] = {0};
    if (length > 0) {
        for (int i = 1; i <= length; i++) {
        int x1,x2;
        int y1,y2;
        x1 = (values[i] == 43 || values[i] == 44) ? 7 : values[i]/7;
        x2 = x1;
            switch (values[i]%7) {
                case 0: y1 = 0; y2 = 0; x2 = x1 + 1; break;
                case 1: y1 = 0; y2 = 1; break;
                case 2: y1 = 1; y2 = 2; break;
                case 6:
                    y1 = 1;
                    y2 = 1;
                    //x2 = x1 + 1;
                    break;
                case 3:
                    y1 = 2;
                    y2 = 2;
                    //x2 = x1 + 1;
                    break;
                case 4:
                    y1 = 1;
                    y2 = 2;
                    break;
                case 5:
                    y1 = 0;
                    y2 = 1;
                    break;
                default: 
                    y1 = -1;
                    y2 = -1;
                    break;
            }
            

            if (0 <= y1 && y1 < Y_MAX) {
                if (0 <= x1 && x1 < X_MAX) {
                    gameboard[y1*X_MAX + x1] = 1;
                }
            }
            if (0 <= y2 && y2 < Y_MAX) {
                if (0 <= x2 && x2 < X_MAX) {
                    gameboard[y2*X_MAX + x2] = 1;
                }
            }
        
    }
    for (int i = 0; i < Y_MAX; i++) {
        for (int j = 0; j < X_MAX; j++) {
            int state = gameboard[i*X_MAX + j];
            if (state == 1) {
                printf("= ");
            }
            else {
                printf(". ");
            }
        }
        printf("\n");
    }
    printf("\n");
    }
    */
    
    int gameboard[Y_MAX * X_MAX] = {0};
    int prev_x = -1, prev_y = -1;
    int xn, yn;
    if (length > 0){
        for (int i = 1; i <= length; i++) {
        xyConvert(i, &xn, &yn);
            if (0 <= yn && yn < Y_MAX && 0 <= xn && xn < X_MAX) {
                if (xn == prev_x && prev_y != -1 && abs(yn - prev_y)<=2) {
                    int start_y = (prev_y < yn) ? prev_y : yn;
                    int end_y = (prev_y > yn) ? prev_y : yn;
                    for (int y = start_y; y <= end_y; y++) {
                        gameboard[y*X_MAX + xn] = 1;
                    }
                }
                if (yn == prev_y && prev_x != -1  && abs(xn - prev_x)<=2) {
                    int start_x = (prev_x < xn) ? prev_x : xn;
                    int end_x = (prev_x > xn) ? prev_x : xn;
                    for (int x = start_x; x <= end_x; x++) {
                        gameboard[yn*X_MAX + x] = 1;
                    }
                }
                gameboard[yn*X_MAX + xn] = 1;
                prev_x = xn;
                prev_y = yn;
            }
        }
        xyConvert(length+1, &xn, &yn);
        gameboard[yn*X_MAX + xn] = 2;
    
    int n = 0;
    char buf[4096];
    buf[4095] = '\0';

    write(STDOUT_FILENO, CLEAR, strlen(CLEAR));

    printf("%sSCORE: %d%s\n", BLUE, length, RESET);

    for (int y = 0; y < Y_MAX-1; y++) {
        for (int x = 0; x < X_MAX-1; x++) {
            int state = gameboard[y*X_MAX + x];
            if (state == 1) {
                n += sprintf(&buf[n], GREEN"o "RESET);
            }
            else if (state == 2) {
                n += sprintf(&buf[n], RED"X "RESET);
            }
            else {
                n += sprintf(&buf[n], GRAY". "RESET);
            }
        }
        buf[n++] = '\n';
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
        if(pfd[SERIAL_INDEX].revents & POLLIN){
            ssize_t m = read(fd, buf, BUFLEN);
            if(m != -1){
                write(STDOUT_FILENO, buf, m);
            }
            if(m > 0){
                for (ssize_t i = 0; i < m; i++) {
                    char c = buf[i];
                    if (c == '\n') {
                        linebuf[line_pos] = '\0';
                        line_pos = 0;
                        lineDivide(linebuf);
                        if((strcmp(linebuf, "GAME OVER")) == 0){
                            run = false;
                        }
                        printSnake();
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
    scoreBoard();
    close(fd);

    system("chmod +x leaderboard.sh");
    system("./leaderboard.sh");

    return 0;
}