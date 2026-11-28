#include "test.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <asm/termbits.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define SERIAL_SPEED (115200)
#define BUFLEN (63)

#define ERR(s) write(STDERR_FILENO, (s), strlen(s))

int main(int argc, char* argv[]){
    test_function();
    for(int i = 1; i < argc; i++){
        printf("%s\n", argv[i]);
    }

    int fd = open(argv[1], O_RDWR);
    if (fd == -1) {
        perror(argv[1]);
        exit(EXIT_FAILURE);
    }

    // soros port beállítása
    struct termios2 serial;

    // aktuális beállítások kiolvasása
    if (ioctl(fd, TCGETS2, &serial) == -1) {
        perror("TCGETS2");
        exit(EXIT_FAILURE);
    }
    // 8-bites keretméret, vétel engedélyezése, modem control tiltása
    serial.c_cflag = CS8 | CREAD | CLOCAL;

    serial.c_iflag = 0;
    serial.c_oflag = 0;
    serial.c_lflag = 0; // Crucial: disables ECHO and ICANON

    // karakterenkénti olvasás engedélyezése
    serial.c_cc[VMIN] = 1; 

    // nem-kanonikus olvasás időlimitje tizedmásodpercben
    serial.c_cc[VTIME] = 5;

    // baud rate beállítása
    serial.c_ispeed = SERIAL_SPEED;
    serial.c_ospeed = SERIAL_SPEED;
    // új beállítások kiírása
    if (ioctl(fd, TCSETS2, &serial) == -1) {
        perror("TCSETS2");
        exit(EXIT_FAILURE);
    }
        // olvasás az soros port-ról
    char buf[BUFLEN + 1];
    buf[BUFLEN] = '\0';
    ssize_t n;
    while ((n = read(fd, buf, BUFLEN)) > 0) {
        // string lezárása
        buf[n] = '\0';
        // kiírás a soros portra
        if (write(STDOUT_FILENO, buf, n) != n) {
            ERR("Transmit error.");   
        }

        //write(STDOUT_FILENO, "\r\n", 2);
    }

    close(fd);

    return 0;
}