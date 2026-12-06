#include <stdio.h>
#include <sys/ioctl.h>
#include <asm/termbits.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <fcntl.h>
#include <stdbool.h>

//eredeti stdin
struct termios2 original;
//Új stdin
struct termios2 new_stdin;

#define SERIAL_SPEED (115200)
#define PORT_MAX (50) //soros port maximális hossza pl: /dev/ttyACM0
#define BUFLEN (63)
#define NAME_MAX (50)

char username[NAME_MAX + 1];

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
    serial.c_lflag &= ~ECHO; //ECHO kikapcsolása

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

void print_help(void){
    printf("Usage: snake [OPTIONS], [COMMANDS]\n\n");
    printf("Options:\n");
    printf("  -u <user>   Username\n");
    printf("  -p <port>   Serial port device path (e.g., /dev/ttyACM0)\n");
    printf("  -s <speed>  Communication speed:\n");
    printf("                s - slow\n");
    printf("                m - medium\n");
    printf("                f - fast\n");
    printf("  -h          Show this help message and exit\n\n");
    printf("Example:\n");
    printf("  snake -p /dev/ttyACM0 -s f -u MyUsername\n\n");
    printf("Commands:\n");
    printf("                b -  turn snake left (relative to current direction)\n");
    printf("                j -  turn snake right (relative to current direction)\n");
    printf("                p -  pause game\n");
    printf("                ~ -  exit game\n\n");
}

//Feldolgozza kapcsolókat és beállítja a játékot.
//A visszatérési érték a soros port filedescriptora.
int setup_snake(int argc, char* argv[]){
    char port_name[PORT_MAX + 1];
    port_name[PORT_MAX] = '\0';
    char speed;
    int opt;
    while((opt = getopt(argc, argv, "u:p:s:h")) != -1){
        switch (opt) {
            case 'u':
                strncpy(username, optarg, NAME_MAX);
                username[NAME_MAX] = '\0';
                break;
            case 'p':
                strcpy(port_name, optarg);
                break;
            case 's':
                speed = *optarg;
                //Ha a választott sebesség  invalid akkor alapértelmezetten közepes sebesség
                if ((speed != 's') && (speed != 'm') && (speed != 'f')) {
                    printf("Default speed selected (medium)\n");
                }
                break;
            case 'h':
                print_help();
                return -1;
                break;
            default:
                return -1;
        }
    }
    int fd = open(port_name, O_RDWR);
    if (fd == -1) {
        return -1;
    }
    //Itt már be kell állítani a soros portot mert olvsni, és írni fogunk
    init_serial(fd);
    //stk3700 resetelése
    write(fd, "~", 1);

    char buf[BUFLEN + 1];
    buf[BUFLEN] = '\0';
    int n;
    bool setting_up = true;
    while(setting_up && (n = read(fd, buf, BUFLEN)) > 0){
        buf[n] = '\0';
        if((strcmp(buf, "Select speed (s-slow, m-medium, f-fast):\r\n")) == 0){
            //sebesség beállítása
            write(fd, &speed, 1);
            setting_up = false;
        }
    }

    return fd;
}