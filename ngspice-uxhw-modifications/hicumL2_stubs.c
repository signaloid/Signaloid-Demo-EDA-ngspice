/*
 *	SIGNALOID UXHW MODIFICATION
 *	===========================
 *	What:	C stubs for HICUM2 load/temp functions originally in hicumL2.cpp
 *	Why:	hicumL2.cpp requires C++ stdlib (std::log1p etc.) unavailable on SCCE.
 *		These stubs allow the HICUM2 device model to compile and link. The
 *		functions return OK so ngspice can initialize, but HICUM2 simulations
 *		will not produce correct results.
 *	How:	Provides minimal implementations returning OK (0) for all functions
 *		declared in hicumL2.hpp that were defined in hicumL2.cpp.
 */

#include "ngspice/ngspice.h"
#include "ngspice/cktdefs.h"
#include "ngspice/devdefs.h"
#include "hicum2/hicum2defs.h"

int
HICUMload(GENmodel *inModel, CKTcircuit *ckt)
{
	(void)inModel;
	(void)ckt;
	return (OK);
}

int
HICUMtemp(GENmodel *inModel, CKTcircuit *ckt)
{
	(void)inModel;
	(void)ckt;
	return (OK);
}

void
hicum_diode(double T, double IS, double UM1, double U, double *Iz, double *Gz, double *Tz)
{
	(void)T;
	(void)IS;
	(void)UM1;
	(void)U;
	if (Iz) *Iz = 0.0;
	if (Gz) *Gz = 0.0;
	if (Tz) *Tz = 0.0;
}

void
hicum_qjmodf(double T, double c_0, double u_d, double z, double a_j, double U_cap,
	      double *C, double *C_dU, double *C_dvt, double *Qz, double *Qz_dU, double *Qz_dvt)
{
	(void)T;
	(void)c_0;
	(void)u_d;
	(void)z;
	(void)a_j;
	(void)U_cap;
	if (C) *C = 0.0;
	if (C_dU) *C_dU = 0.0;
	if (C_dvt) *C_dvt = 0.0;
	if (Qz) *Qz = 0.0;
	if (Qz_dU) *Qz_dU = 0.0;
	if (Qz_dvt) *Qz_dvt = 0.0;
}

void
hicum_thermal_update(HICUMmodel *model, HICUMinstance *here, double *Temp, double *Tdev_Vrth)
{
	(void)model;
	(void)here;
	(void)Temp;
	(void)Tdev_Vrth;
}
