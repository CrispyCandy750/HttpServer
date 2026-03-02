#include <unistd.h>

#include "libfile.h"

bool transfer_stream(int source_fd, int target_fd) {
    char buf[1024];
    int read_byte, write_byte, total;

    while ((read_byte = read(source_fd, buf, 1024)) > 0) {
        total = 0;
        while (total < read_byte) {
            write_byte = write(target_fd, buf + total, read_byte - total);
            if (write_byte < 0) return false;
            total += write_byte;
        }
        
    }

    return true;
    
}