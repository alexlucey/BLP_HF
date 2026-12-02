#include "init.h"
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

#define STDIN_INDEX (0)
#define SERIAL_INDEX (1)

#define ERR(s) write(STDERR_FILENO, (s), strlen(s))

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
    buf[BUFLEN] = '\0';
    bool run = true;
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
        }
    }

    close(fd);

    return 0;
}