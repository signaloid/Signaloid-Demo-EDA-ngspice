/*
 * KLU complex wrapper — compiles klu_extract.c with KLU_COMPLEX defined.
 * ngspice requires both real and complex versions of KLU routines.
 * Since SCCE config.mk cannot compile the same file twice with different flags,
 * we use this wrapper to include the source with the complex flag set.
 */
#define COMPLEX
#include "../submodules/ngspice/src/maths/KLU/klu_extract.c"
