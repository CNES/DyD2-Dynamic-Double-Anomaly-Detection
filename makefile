#
# This is the MakeFile for Dynamic Double Anomaly Detection (DyD2) program.
#
#  -g    adds debugging information to the executable file
#  -Wall turns on most, but not all, compiler warnings

# The C compiler is gcc
CFLAGS  = -g -Wall

# File deletion command: make falls back to cmd.exe (no rm) when no sh is found, e.g. when run from PowerShell.
# cmd's echo keeps the quotes, sh's echo removes them.
ifeq ($(shell echo "q"),"q")
RM = del /Q
else
RM = rm -f
endif


default : DyD2

DyD2 : main.o DyD2.o uCluster.o math_HCE.o utility.o inout.o experiment.o
	gcc $(CFLAGS) main.o DyD2.o uCluster.o math_HCE.o utility.o inout.o experiment.o -o DyD2 -lm


%.o : sources/%.c 
	gcc $(CFLAGS) -c $<

main.o : sources/parameters.h sources/experiment.h sources/DyD2.h
experiment.o : sources/experiment.h sources/DyD2.h sources/parameters.h sources/uCluster.h sources/inout.h
DyD2.o : sources/DyD2.h sources/parameters.h sources/uCluster.h
uCluster.o : sources/uCluster.h sources/math_HCE.h
math_HCE.o : sources/math_HCE.h sources/utility.h
utility.o : sources/utility.h sources/parameters.h
inout.o : sources/inout.h sources/parameters.h sources/uCluster.h

# To start over from scratch, type 'make clean'.
clean: 
	$(RM) *.o DyD2 DyD2.exe