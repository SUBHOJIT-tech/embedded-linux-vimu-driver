obj-m += v_imu.o

BR_DIR  := $(HOME)/projects/embedded-linux-bsp/buildroot-2024.02.9
KDIR    := $(BR_DIR)/output/build/linux-6.1.44
CC_PRE  := $(BR_DIR)/output/host/bin/arm-buildroot-linux-gnueabihf-

all:
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=arm CROSS_COMPILE=$(CC_PRE) modules
	$(CC_PRE)gcc -O2 -Wall imu_reader.c -o imu_reader

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=arm CROSS_COMPILE=$(CC_PRE) clean
	rm -f imu_reader
