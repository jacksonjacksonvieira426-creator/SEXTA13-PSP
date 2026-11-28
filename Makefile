TARGET = SEXTA13
OBJS = src/gfx.o src/audio.o src/map.o src/game.o src/mp.o src/ui.o src/net_psp.o src/main_psp.o

CFLAGS = -O2 -G0 -Wall -Wno-unused-function -fsingle-precision-constant -std=gnu11
LIBS = -lpspnet -lpspnet_adhoc -lpspnet_adhocctl -lpspnet_adhocmatching -lpspwlan -lpspnet_inet -lpspaudio -lpspdisplay -lpspctrl -lpsputility -lpsppower -lpspge -lm

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = SEXTA-FEIRA 13
PSP_EBOOT_ICON = ICON0.PNG
PSP_EBOOT_PIC1 = PIC1.PNG

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

# ---- teste no PC (gcc) ----
HOSTSRC = src/gfx.c src/audio.c src/map.c src/game.c src/mp.c src/ui.c src/net_host.c src/main_host.c
host: $(HOSTSRC) src/game.h
	gcc -O1 -g -Wall -Wno-unused-function -o host_test $(HOSTSRC) -lm
