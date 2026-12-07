# Source Code

## `main.c`
Entry point. Parses the command line, runs each selected output in UxHw® or
Monte Carlo mode, and prints the results. `signaloid.yaml` traces the
declaration of `outputVariables` in this file.

## `kernel.c` and `kernel.h`
The output index enum, the output table, `KernelParameters` and the ngspice
driver that both modes share: deck preparation, `sweepOneRealisation()`, which
runs ngspice once at given shifts, and the output observables.
`calculateOutputUxHw()` and `calculateOutputMonteCarlo()` select an output's
deck and call the mode-specific code below. `sweepEvaluateAtPoints()` serves
`-X`. The kernels take `KernelParameters` and never see the command-line
arguments.

## `ngspice-sweep-uxhw.c` and `ngspice-sweep-uxhw.h`
The UxHw sweep. `sweepOutputUxHw()` injects one Gaussian shift per
`.param process_shift<n>` line and runs `sweepOneRealisation()` through
`UxHwDoublePropagateFunction`, which on a Signaloid core gives the output's
distribution in one run.

## `ngspice-sweep-monte-carlo.c` and `ngspice-sweep-monte-carlo.h`
The native Monte Carlo loop. `sweepOutputMonteCarlo()` draws one sample of the
shifts per iteration and calls `sweepOneRealisation()` directly, one ngspice
run per sample.

## `main-sweep-decks.h`
Every deck as a string array, generated from `inputs/netlists/` by
`inputs/netlists/embed-decks.py`. Do not edit it by hand.

## `utilities.c` and `utilities.h`
The command-line arguments struct, which embeds `KernelParameters`, and the
parsing, checking and usage of the demo-specific command-line arguments. These
call `parseArgs()` from `common.c` for the arguments common to all demos. For
builds without an operating system (`NO_OS_AVAILABLE`),
`setNoOSCommandLineArguments()` sets the hard-coded arguments instead.
`printHumanConsumableOutputUxHw()` and `printJSONFormattedOutputUxHw()` print
UxHw-mode results with the outputs declared `uncertain`, so that with the
`uncertain` type modifier on each output still prints as its Ux string.

## `common.c` and `common.h`
These contain utility methods for parsing, setting, and reporting
the usage of command-line arguments common to all of our C/C++ demo applications,
as well as other methods that we commonly use across our
C/C++ demo applications, for example standard methods for I/O handling. These
source files are symlinks to the original files contained in the repository
[Signaloid-Demo-CommonUtilityRoutines](https://github.com/signaloid/Signaloid-Demo-CommonUtilityRoutines)
which is included as a submodule in `submodules/common`.

## `uxhw.c`
This contains methods that implement the probabilistic versions of the methods
in the UxHw API (for example `UxHwDoubleGaussDist`) and uses the GNU Scientific Library (GSL)
random number generators to achieve that. This allows building the demo
natively and running native Monte Carlo evaluations without modifying the source code.
It is a symlink to the original file in the repository
[Signaloid-Demo-UxHwCompatibilityForNativeExecution](https://github.com/signaloid/Signaloid-Demo-UxHwCompatibilityForNativeExecution)
which is included as a submodule in `submodules/compat`. There is no `uxhw.h`
here. The SCCE build environment provides it to the UxHw build, and native
builds take the compat submodule's copy through `-Isubmodules/compat/` in the
top-level `Makefile`.

## `config.mk`
Signaloid cores use this file to identify the source files they compile. It
lists the demo sources and the ngspice sources, which it reaches through the
symlinks beside it (`ngspice-sources`, `uxhw-modifications`, `scce-generated`
and `scce-klu-complex`), so that no source path escapes `src/`.
It sets `ENABLE_UNCERTAIN_TYPE_MODIFIER = ON`, so that only the injected shifts
and the swept output carry distributions, and routes the C library memory
routines to plain loops (`UXHW_PLAIN_MEMORY_LOOPS`).

# To Build Natively on Non-Signaloid Platforms

From the repository root, build with:
```
make local-build
```

This produces the native Monte Carlo executable `demo-native-mc` at the repository
root. The first build also builds ngspice into a static archive, see the
top-level `README.md`.
