#
#	Top-level Makefile for native Monte Carlo builds.
#
#	Build the native Monte Carlo executable with:
#
#		make local-build
#
#	This builds the demo against the host toolchain and the UxHw
#	compatibility shim in `submodules/compat`, rather than against the
#	Signaloid cloud compiler. On a fresh clone it first builds ngspice
#	into a static archive with `build-ngspice.sh`, which takes 15 to 20
#	minutes. Later builds reuse that archive.
#
#	`src/config.mk` is not included here, because its source list is the
#	whole ngspice tree for the Signaloid cloud build. The native build
#	links the archive instead.
#

NGSPICE_BUILD_DIR	= ngspice-build/build-static
NGSPICE_INCLUDE_DIR	= ngspice-build/src/include
NGSPICE_STATIC_LIB	= $(NGSPICE_BUILD_DIR)/libngspice.a

#
#	Native builds only. The SCCE build environment provides `uxhw.h` to
#	the UxHw build, so the repository does not ship one in `src/`.
#
COMPAT_DIR		= submodules/compat

CC		= gcc
CFLAGS_EXTRA	=
#
#	ngspice's misc/error.c and the demo's common.c both define `fatal()`.
#	The Signaloid cloud build renames the ngspice one (see
#	ngspice-uxhw-modifications/error.c). The native build links the
#	unmodified ngspice archive, so it renames the demo's one instead.
#	This works with every linker, including the macOS one.
#
CFLAGS		= -O2 -Wall -Wextra -DHAVE_CONFIG_H -DSHARED_MODULE -Dfatal=demoFatal -Isrc/ -I$(NGSPICE_INCLUDE_DIR)/ -I$(COMPAT_DIR)/ $(CFLAGS_EXTRA)
LDFLAGS		=
LDLIBS		= -lgsl -lgslcblas -lm -lpthread -lstdc++

#
#	macOS: GSL is not on the default compiler search path. Ask gsl-config
#	(MacPorts, Homebrew) or Homebrew where it is.
#
ifeq ($(shell uname),Darwin)
    GSL_PREFIX := $(shell gsl-config --prefix 2>/dev/null || brew --prefix gsl 2>/dev/null)
    ifneq ($(GSL_PREFIX),)
        CFLAGS  += -I$(GSL_PREFIX)/include
        LDFLAGS += -L$(GSL_PREFIX)/lib
    endif
endif

BINARY		= demo-native-mc
SRC_DIR		= src

#
#	The UxHw build gets `uxhw.c` from the Signaloid cloud compiler. The
#	native Monte Carlo build has to compile the compatibility shim in.
#
PROJECT_C	= $(addprefix $(SRC_DIR)/,main.c utilities.c kernel.c ngspice-sweep-uxhw.c ngspice-sweep-monte-carlo.c common.c uxhw.c)

PROJECT_C_OBJ	= $(PROJECT_C:.c=.o)

$(BINARY): $(PROJECT_C_OBJ) $(NGSPICE_STATIC_LIB)
	$(CC) $(LDFLAGS) -o $@ $(PROJECT_C_OBJ) $(NGSPICE_STATIC_LIB) $(LDLIBS)

$(SRC_DIR)/%.o: $(SRC_DIR)/%.c $(wildcard $(SRC_DIR)/*.h) | $(NGSPICE_STATIC_LIB)
	$(CC) $(CFLAGS) -c $< -o $@

$(NGSPICE_STATIC_LIB):
	./build-ngspice.sh

.PHONY: local-build ngspice clean clean-all

local-build: $(BINARY)

ngspice: $(NGSPICE_STATIC_LIB)

clean:
	rm -f $(PROJECT_C_OBJ) $(BINARY)

clean-all: clean
	rm -rf $(NGSPICE_BUILD_DIR)
