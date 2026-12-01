CC      = gcc
LIBS    = -lmingw32 -lSDL2main -lSDL2 -lSDL2_ttf -mconsole

SRC     = main.c ai.c engine.c utils.c gui.c gui_menu.c

CFLAGS_RELEASE = -O2 -Wall
CFLAGS_PROF = -O0 -g -fno-inline -Wall -finstrument-functions -DPROFILING

.PHONY: all clean prof

all: checkers.exe

checkers.exe: $(SRC)
	$(CC) $(CFLAGS_RELEASE) -o checkers.exe $(SRC) $(LIBS)

prof: checkers_prof.exe

checkers_prof.exe: $(SRC) prof.c
	$(CC) $(CFLAGS_PROF) -Wl,--disable-dynamicbase -o checkers_prof.exe $(SRC) prof.c $(LIBS)

clean:
	rm -f checkers.exe checkers_prof.exe *.o raw_profile.txt