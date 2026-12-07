/*
 *	SIGNALOID UXHW MODIFICATION
 *	===========================
 *	What:    Stub replacement for get_resident_set_size.c
 *	Why:     SCCE is bare-metal RISC-V; no OS memory query APIs available.
 *	How:     Returns 0 (no RSS tracking on SCCE).
 *	Source:  Original: submodules/ngspice/src/frontend/get_resident_set_size.c
 */

#include "ngspice/ngspice.h"

unsigned long long
getPeakRSS(void)
{
	return 0;
}

unsigned long long
getCurrentRSS(void)
{
	return 0;
}
