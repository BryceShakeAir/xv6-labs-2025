#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int validPrev(char *buf, int idx) {
    if (idx < 0) return 1;
    if (buf[idx] == ' ' || buf[idx] == '\n' || buf[idx] == '\t' || buf[idx] == '-'
        || buf[idx] == '.' || buf[idx] == ',' || buf[idx] == '/' || buf[idx] == '\r'
        || (buf[idx] <= '9' && buf[idx] >= '0' )
    ) return 1;
    return 0;
}

int main() {

    int fd = open("sixfive.txt", 0); // Open a file (read-only mode)
    if (fd < 0) {
        fprintf(2, "Error: cannot open sixfive.txt\n");
        exit(1);
    }

    char buffer[100];
    int n = read(fd, buffer, sizeof(buffer)-1); // Read from the file
    if (n < 0) {
        fprintf(2, "Error: cannot read from sixfive.txt\n");
        close(fd);
        exit(1);
    }

    int num = 0;

    for (int i=0;i<100;i++) {
        if ( (buffer[i] >= '0' && buffer[i] <= '9') && validPrev(buffer, i-1) ) {
            num = num * 10 + (buffer[i] - '0');
        } else {
            if ((num != 0) && (num%6==0 || num%5==0) ) {
                printf("%d\n", num); // Print the number
            }
            num = 0;
        }
    }

    exit(0);
}