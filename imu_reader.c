#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

#define VIMU_IOC_MAGIC  'V'
#define VIMU_IOC_RESET  _IO(VIMU_IOC_MAGIC, 0)
#define VIMU_IOC_RATE   _IOW(VIMU_IOC_MAGIC, 1, uint32_t)

struct imu_packet {
    uint32_t seq;
    int32_t  accel_x_mg;
    int32_t  accel_y_mg;
    int32_t  accel_z_mg;
    int32_t  temp_c_x100;
};

int main(int argc, char *argv[])
{
    uint32_t rate_ms = (argc > 1) ? (uint32_t)atoi(argv[1]) : 200;
    int fd = open("/dev/v_imu0", O_RDONLY);
    if (fd < 0) {
        perror("Failed to open /dev/v_imu0");
        return 1;
    }

    if (ioctl(fd, VIMU_IOC_RATE, &rate_ms) < 0) {
        perror("IOCTL VIMU_IOC_RATE failed");
        close(fd);
        return 1;
    }
    printf("[USER-SPACE] Configured driver rate to %u ms via IOCTL\n", rate_ms);

    struct imu_packet pkt;
    for (int i = 0; i < 10; i++) {
        ssize_t n = read(fd, &pkt, sizeof(pkt));
        if (n == sizeof(pkt)) {
            printf("PKT #%u | Accel(mg): X=%d, Y=%d, Z=%d | Temp: %d.%02d C\n",
                   pkt.seq, pkt.accel_x_mg, pkt.accel_y_mg, pkt.accel_z_mg,
                   pkt.temp_c_x100 / 100, pkt.temp_c_x100 % 100);
        }
    }

    close(fd);
    return 0;
}
