#include <stdio.h>
#include <sys/ioctl.h>
#include <asm/termbits.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>

//eredeti stdin
struct termios2 original;
//Új stdin
struct termios2 new_stdin;

#define SERIAL_SPEED (115200)

//visszaállítja stdin eredeti beállításait
void restore_stdin(void) {
    ioctl(STDIN_FILENO, TCSETS2, &original);
}

void handle_signal(int sig) {
    (void)sig;
    exit(0); // Forces atexit(restore_stdin) and atexit(close_serial) to run!
}

 void init_STDDIN(void){
    if (ioctl(STDIN_FILENO, TCGETS2, &original) == -1) {
        perror("TCGETS2 stdin");
        exit(EXIT_FAILURE);
    }
    atexit(restore_stdin);
    // A program "szépen" lépjen ki, állítsa vissza a STDIN-t
    signal(SIGINT, handle_signal);   // Ctrl+C
    signal(SIGTERM, handle_signal);  // Standard termination signal
    struct termios2 new_stdin = original;
    new_stdin.c_lflag &= ~(ICANON | ECHO);
    new_stdin.c_cc[VMIN] = 1; //byte-onként olvasunk
    new_stdin.c_cc[VTIME] = 0;

    if (ioctl(STDIN_FILENO, TCSETS2, &new_stdin) == -1) {
        perror("TCSETS2 stdin");
        exit(EXIT_FAILURE);
    }
}

void init_serial(int fd){
    // soros port beállítása
    struct termios2 serial;
    

    // aktuális beállítások kiolvasása
    if (ioctl(fd, TCGETS2, &serial) == -1) {
        perror("TCGETS2 serial");
        exit(EXIT_FAILURE);
    }
    // 8-bites keretméret, vétel engedélyezése, modem control tiltása
    serial.c_cflag = CS8 | CREAD | CLOCAL;

    serial.c_iflag = 0;
    serial.c_oflag = 0;
    serial.c_lflag &= ~ECHO; // Crucial: disables ECHO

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
}