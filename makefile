#
# This is the MakeFile for Dynamic Double Anomaly Detection (DyD2) program.
#
#  make           build the program
#  make test      build and run all the tests (add -j to run them in parallel)
#  make sanitize  same as make test, with memory and undefined behaviour checks
#  make clean     delete the built files

CC = gcc
CFLAGS = -std=c11 -O2 -g -Wall -Wextra -Wshadow
SANITIZE = -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer

# The detector (first line) can be embedded without the rest
OBJECTS = DyD2.o config.o uCluster.o math_HCE.o utility.o \
          inout.o experiment.o
LIBSOURCES = $(OBJECTS:%.o=sources/%.c)
HEADERS = $(wildcard sources/*.h)

REFERENCES = heavy_ion_default heavy_ion_tuned destructive small dynamic_destructive dynamic_small
TESTFOLDER = tests/output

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


# The tests need a Unix shell. They must be run from the root of the repository
test : unit.test $(REFERENCES:%=%.reference)

sanitize :
	$(MAKE) test TESTFOLDER=tests/output/sanitize CFLAGS="$(CFLAGS) $(SANITIZE)"

unit.test : $(TESTFOLDER)/test_unit
	$(TESTFOLDER)/test_unit $(TESTFOLDER)

%.reference : $(TESTFOLDER)/test_reference
	$(TESTFOLDER)/test_reference $* $(TESTFOLDER)

$(TESTFOLDER)/% : tests/%.c tests/test.h $(LIBSOURCES) $(HEADERS)
	mkdir -p $(TESTFOLDER)
	$(CC) $(CFLAGS) -Isources $< $(LIBSOURCES) -o $@ -lm

.PRECIOUS : $(TESTFOLDER)/%
.PHONY : default test sanitize clean unit.test

# To start over from scratch, type 'make clean'.
clean:
	$(RM) *.o DyD2 DyD2.exe
