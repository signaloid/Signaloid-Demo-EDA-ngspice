/*************
 * Header file for dup2.c
 * 1999 E. Rouat
 ************/

#ifndef ngspice_DUP2_H
#define ngspice_DUP2_H

#ifndef HAVE_DUP2

/*
 * SIGNALOID UXHW MODIFICATION
 * ===========================
 * What:    Added explicit 'int' return type.
 * Why:     C0Pro-L toolchain (Clang, C99+) rejects implicit int.
 * How:     K&R implicit int -> explicit int return type.
 * Source:  ISO C99 6.7.2
 */
int dup2(int oldd, int newd);

#endif

#endif
