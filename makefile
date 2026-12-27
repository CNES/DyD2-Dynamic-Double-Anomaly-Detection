#
# This is the MakeFile for Dynamic Double Anomaly Detection (DyD2) program.
#
#  make           build the program
#  make clean     delete the built files

CC = gcc
CFLAGS = -std=c11 -O2 -g -Wall -Wextra -Wshadow

# The detector (first line) can be embedded without the rest
OBJECTS = DyD2.o config.o uCluster.o math_HCE.o utility.o \
          inout.o experiment.o
HEADERS = $(wildcard sources/*.h)

# File deletion command: make falls back to cmd.exe (no rm) when no sh is found, e.g. when run from PowerShell.
# cmd's echo keeps the quotes, sh's echo removes them.
ifeq ($(shell echo "q"),"q")
RM = del /Q
else
RM = rm -f
endif


default : DyD2

DyD2 : main.o $(OBJECTS)
	$(CC) $(CFLAGS) main.o $(OBJECTS) -o DyD2 -lm

%.o : sources/%.c $(HEADERS)
	$(CC) $(CFLAGS) -c $<


.PHONY : default clean

# To start over from scratch, type 'make clean'.
clean:
	$(RM) *.o DyD2 DyD2.exe
