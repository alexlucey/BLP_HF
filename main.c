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

#define STDIN_INDEX (0)
#define SERIAL_INDEX (1)

#define ERR(s) write(STDERR_FILENO, (s), strlen(s))

static void lineDivide(char * line){
    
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