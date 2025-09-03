#
TARGET = hufei_hps_gpio

#
CROSS_COMPILE = arm-linux-gnueabihf-
CFLAGS = -g -Wall  -I ../intel-socfpga-hwlib/armv7a/hwlib/include -Dsoc_cv_av  -I ../intel-socfpga-hwlib/armv7a/hwlib/include/soc_cv_av \
		 -mgeneral-regs-only -marm
PRE = -E

LDFLAGS =  -g -Wall 
CC = $(CROSS_COMPILE)gcc
ARCH= arm

pre:
	$(CC) $(CFLAGS) $(PRE)   -c alt_ethernet.c  -o  alt_ethernet.i

#eth: 
#	$(CC)  -c alt_ethernet.c  -o  alt_ethernet.o

build: $(TARGET)

$(TARGET): main.o alt_ethernet.o  alt_eth_phy_ksz9031.o #alt_interrupt.o
	$(CC) $(LDFLAGS)   $^ -o $@ 

%.o : %.c
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: clean
clean:
	rm -f $(TARGET) *.a *.o *~
