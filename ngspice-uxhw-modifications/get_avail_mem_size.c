/*
 *	SIGNALOID UXHW MODIFICATION
 *	===========================
 *	What:    Stub replacement for get_avail_mem_size.c
 *	Why:     SCCE is bare-metal RISC-V; no OS memory query APIs available.
 *	How:     Returns a fixed 64 MB (matches signaloid.yaml MemorySize).
 *	Source:  Original: submodules/ngspice/src/frontend/get_avail_mem_size.c
 */

#include "ngspice/ngspice.h"

unsigned long long
getAvailableMemorySize(void)
{
	return 64ULL * 1024ULL * 1024ULL;
}
