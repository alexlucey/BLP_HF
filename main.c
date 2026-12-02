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

#define BUFLEN (63)
#define LINEBUFLEN (256)
#define VALMAX (256)
#define X_MAX (8)
#define Y_MAX (3)

#define STDIN_INDEX (0)
#define SERIAL_INDEX (1)

#define ERR(s) write(STDERR_FILENO, (s), strlen(s))

static int values[VALMAX]; //pozíciókat tároló tömb
static int length;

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
        length = 0;
        return;
    }
    length = values[0];

    /* kiolvasott értékek tesztelése
    printf("vals (%d db):", count);
    for (int j = 0; j<count; j++) {
        printf(" [%d]=%d",j,values[j]);
    }
    printf("\n");
    */
}

void printSnake(){
    int gameboard[Y_MAX * X_MAX] = {0};

    for (int i = 1; i <= length; i++) {
        int x1,x2;
        int y1,y2;
        x1 = values[i]/7;
        x2 = x1;
            switch (values[i]%7) {
                case 0: y1 = 0; y2 = 0; x2 = x1 + 1; break;
                case 6:
                    y1 = 1;
                    y2 = 1;
                    x2 = x1 + 1;
                    break;
                case 3:
                    y1 = 2;
                    y2 = 2;
                    x2 = x1 + 1;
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
                printf("o ");
            }
            else {
                printf(". ");
            }
        }
        printf("\n");
    }
    printf("\n");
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

    close(fd);

    return 0;
}