[<img src="https://assets.signaloid.io/add-to-signaloid-cloud-logo-dark-latest.png#gh-dark-mode-only" alt="[Add to signaloid.io]" height="30">](https://signaloid.io/repositories?connect=https://github.com/signaloid/Signaloid-Demo-EDA-ngspice#gh-dark-mode-only)
[<img src="https://assets.signaloid.io/add-to-signaloid-cloud-logo-light-latest.png#gh-light-mode-only" alt="[Add to signaloid.io]" height="30">](https://signaloid.io/repositories?connect=https://github.com/signaloid/Signaloid-Demo-EDA-ngspice#gh-light-mode-only)

# Transistor-Level Circuit Simulation with ngspice

This application runs the open-source [ngspice](https://ngspice.sourceforge.io/) circuit simulator[^1] with process variation carried as probability distributions.

## Overview

Process variation shifts transistor parameters such as the threshold voltage (`vto`) and the mobility (`uo`) from one die to the next and from one transistor to the next.
Circuit designers usually estimate its effect with a Monte Carlo analysis, which runs the simulator hundreds or thousands of times with freshly drawn parameters.
On the Signaloid Cloud Compute Engine, the same program instead carries the variation as distributions and produces the distribution of each circuit output.

The application simulates three transistor-level circuits:

- a 2-bit all-NAND binary adder,
- ripple-carry adders built from the same one-bit cell, for 2, 8 and 16 bits,
- a current-mode CMOS bandgap reference.

The program draws one or two Gaussian process shifts outside ngspice and runs an ordinary deterministic ngspice simulation once for each support point of the shifts. Nothing inside ngspice is distributional, so this needs little memory, but the cost grows as the representation size raised to the number of sources.

## Getting started

### Cloning the Repository

The correct way to clone this repository to get the submodules is:

```sh
git clone --recursive git@github.com:signaloid/Signaloid-Demo-EDA-ngspice.git
```

If you forgot to clone with `--recursive` and end up with empty submodule directories, you can remedy this with:

```sh
git submodule update --init
```

## Running on Signaloid Cloud Developer Platform

To run this application on the [Signaloid Cloud Developer Platform](https://signaloid.io), you need a Signaloid account. You can sign up using [this link](https://get.signaloid.io).

Once you have an account, click the "add to signaloid.io" button at the top of this README to connect this repository to the platform and run the application.

For example, set the command-line arguments to `-S 0` to run the 2-bit adder.

## Running locally

You can compile and run this application locally as a native Monte Carlo implementation, using the GNU Scientific Library[^2] to draw samples for the input distributions.

### Prerequisites

The native build needs GNU Make, a C compiler, the GNU Scientific Library (GSL) and, to build ngspice, `autoconf`, `automake`, `libtool`, `bison` and `flex`.

On Linux (Debian/Ubuntu):

```bash
sudo apt-get install -y build-essential libgsl-dev autoconf automake libtool bison flex
```

On macOS, install the Xcode Command Line Tools and then the tools with [Homebrew](https://brew.sh), and put Homebrew's Bison and Flex first on `PATH` before building:

```bash
xcode-select --install
brew install autoconf automake libtool bison flex gsl
export PATH="$(brew --prefix bison)/bin:$(brew --prefix flex)/bin:$PATH"
```

### Compilation

From the repository root:

```bash
make local-build
```

This builds the native Monte Carlo executable `demo-native-mc` at the repository root, against the UxHw® compatibility shim in `submodules/compat`.
On a fresh clone, `make local-build` first runs `build-ngspice.sh`, which builds the patched ngspice tree into the static archive `ngspice-build/build-static/libngspice.a`.
That takes several minutes, and later builds reuse the archive. `make clean` removes the demo objects and binary, and `make clean-all` also removes the ngspice build.

### Execution

Run with Monte Carlo mode (required for local execution):

```bash
./demo-native-mc -S 0 -M 1000
```

This runs 1,000 ngspice simulations of the 2-bit adder sweep deck. The results are stored in `data.out`, where the first line contains the execution time in microseconds (μs) and the following lines contain the output samples.
Set `GSL_RNG_SEED` to make a native run repeatable. Without it the compatibility shim seeds from the clock.

## Command-line options

`./demo-native-mc -h` prints the options and the list of outputs.

### Common options

| Short  | Long                      | Type | Default | Description                                                                               |
| ------ | ------------------------- | ---- | ------- | ----------------------------------------------------------------------------------------- |
| `-S` | `--select-output`       | int  | 0       | Select one output (0 to 5), or 6 for all outputs                                          |
| `-M` | `--multiple-executions` | int  | 1       | Number of Monte Carlo iterations (only needed for local execution). Needs a single output |
| `-T` | `--time`                | flag | false   | Enable timing mode                                                                        |
| `-v` | `--verbose`             | flag | false   | Print each selected output's Ux string and its quantiles at 0.5 to 99.5 percent           |
| `-j` | `--json`                | flag | false   | Output results in JSON format                                                             |
| `-h` | `--help`                | flag | false   | Display help message                                                                      |

The program reads no input files. The circuit decks are compiled in, see [`inputs/netlists/README.md`](inputs/netlists/README.md).

### Cost-measurement options

These options time parts of a sweep and are not needed to run the demo.

| Short  | Long                    | Type   | Default | Description                                                                                                                                                      |
| ------ | ----------------------- | ------ | ------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `-X` | `--evaluate-at`       | string | -       | Run the selected sweep output at the given shifts, comma-separated, one per `.param process_shift` line. `-X -` reads one point per line from standard input |
| `-R` | `--repeat`            | int    | 1       | With `-X <shifts>`, run the point the given number of times                                                                                                    |
| `-D` | `--live-distribution` | flag   | false   | Keep one Gaussian distribution alive for the whole run                                                                                                           |
| `-H` | `--heap-report`       | flag   | false   | After each ngspice run, print the heap and the message traffic to stderr                                                                                         |
| `-P` | `--prefault`          | int    | 0       | Write and free the given number of MiB of heap once at startup                                                                                                   |
| `-A` | `--alter-model`       | flag   | false   | Ripple-carry outputs only. Load the deck once and set each point's thresholds with `altermod`                                                                  |

For example, `printf '0,0\n1,-1\n' | ./demo-native-mc -S 2 -X -` runs the 2-bit ripple-carry adder at two given points.

**Note**: When running on Signaloid's platform, you do not need to set `-M` greater than 1. The platform's distribution arithmetic provides distribution results in a single execution.

## Output types

Use the `-S` or `--select-output` option to choose which output to calculate. The times on a Signaloid core are for one run of `-j -S <n>` on Jupiter-4 with SDK 8.6.2 on an x86-64 workstation.

| `-S` | Circuit                   | Output                                                 | Sources | Jupiter-4 time |
| ------ | ------------------------- | ------------------------------------------------------ | ------: | -------------: |
| `0`  | 2-bit adder               | Sum bit 0, node 12, at 3 ns, in volts                  |       1 |      under 1 s |
| `1`  | Bandgap reference         | Reference voltage at 500 us, in volts                  |       1 |      under 1 s |
| `2`  | 2-bit ripple-carry adder  | Carry-in to carry-out delay, in ns                     |       2 |            1 s |
| `3`  | 2-bit ripple-carry adder  | Latest sum-bit settling time after the carry-in, in ns |       2 |            1 s |
| `4`  | 8-bit ripple-carry adder  | Carry-in to carry-out delay, in ns                     |       2 |            9 s |
| `5`  | 16-bit ripple-carry adder | Carry-in to carry-out delay, in ns                     |       2 |           35 s |
| `6`  | All                       | Every output above, one sweep each                     |         |           46 s |

The ripple-carry adders sweep two global sources, an NMOS and a PMOS threshold shift, so a sweep makes size² ngspice runs. Their cost also grows with the number of bits, which is what outputs 2, 4 and 5 show.


## Known limitations

- **The cost grows as the representation size raised to the number of sources.** That limits the sweep to at most four sources, so per-transistor (local) mismatch, with two sources per transistor, is out of reach.
- **Variation carried through ngspice's own arithmetic does not work on a Signaloid core yet.** With a distribution inside the solver, for example from an `agauss` expression, the transient stops with `Timestep too small`, because Newton step limiting, the convergence test and the time step are decided on the particle value. The demo therefore injects all variation through the process shifts outside ngspice, and its ngspice carries no patches for distributions inside the solver.
- **The build compiles only ten device models.** `ngspice-uxhw-modifications/dev.c` trims the device table to `mos3`, `bjt`, `res`, `cap`, `ind`, `vsrc`, `isrc`, `asrc`, `dio` and `urc`, and `src/config.mk` drops the other device sources. Adding a device back needs both the table entry and its sources.

## Changes to ngspice

Nothing inside ngspice holds a distribution, so the changes only make ngspice build and run on a Signaloid core. Each carries a `SIGNALOID UXHW MODIFICATION` comment block.

| File in `ngspice-uxhw-modifications/`                                                           | Change                                                                                         |
| ------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------- |
| `dev.c`                                                                                         | Trims the device table to the ten models above                                                 |
| `sharedspice.c`, `dvec.c`                                                                     | Initialize `pthread_cond_t` with `pthread_cond_init()`, which the Signaloid compiler needs |
| `dup2.c`, `dup2.h`                                                                            | Give a K&R function an explicit `int` return type                                            |
| `error.c`, `signal_handler.c`                                                                 | Rename ngspice's `fatal()`, which clashes with the one in `common.c`                       |
| `get_avail_mem_size.c`, `get_phys_mem_size.c`, `get_resident_set_size.c`, `posix_stubs.c` | Stubs for operating system calls that a Signaloid core does not provide                        |
| `hicumL2_stubs.c`                                                                               | C stubs for the C++ HICUM2 model                                                               |
| `uxhw-plain-memory.h`                                                                           | Plain loops for the C library memory routines, see `src/config.mk`                           |

`MANIFEST` lists the files that `build-ngspice.sh` overlays on the `submodules/ngspice` tree for the native build. `src/config.mk` lists every source of the Signaloid build, including the other files above.

## Repository layout

| Path                                                                                  | Role                                                                                                                                                          |
| ------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `src/`                                                                              | The application sources and the `config.mk` for the Signaloid build. See [`src/README.md`](src/README.md)                                                  |
| `inputs/netlists/`                                                                  | The circuit decks and the scripts that compile them into `src/main-sweep-decks.h`                                                                           |
| `ngspice-uxhw-modifications/`                                                       | The patched and added ngspice files                                                                                                                           |
| `ngspice-scce-generated/`, `ngspice-scce-include/`, `ngspice-scce-klu-complex/` | Files the Signaloid build needs that the native build generates or finds on the host: the `bison` parsers, system header stubs and the complex KLU wrappers |
| `submodules/ngspice/`                                                               | Upstream ngspice                                                                                                                                              |
| `build-ngspice.sh`                                                                | Build the native ngspice archive                                                                                                                              |
| `Makefile`                                                                          | `make local-build` builds `demo-native-mc`                                                                                                                |

## References

[^1]: ngspice, open-source mixed-signal circuit simulator. [https://ngspice.sourceforge.io/](https://ngspice.sourceforge.io/). User manual: [https://ngspice.sourceforge.io/docs/ngspice-manual.pdf](https://ngspice.sourceforge.io/docs/ngspice-manual.pdf).
    
[^2]: GNU Scientific Library. [https://www.gnu.org/software/gsl/](https://www.gnu.org/software/gsl/).
