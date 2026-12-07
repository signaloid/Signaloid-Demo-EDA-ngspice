# Netlists

## The decks

These files are the source of every deck `src/kernel.c` runs. The program
does not read them at run time. `embed-decks.py` compiles each one into
`src/main-sweep-decks.h` as a `static const char * const` array of lines, so the
binary has no runtime file dependency and no working directory assumption.
`ngSpice_Circ` takes that array of lines directly.

Edit a deck, then regenerate the header.

```
./inputs/netlists/embed-decks.py
./inputs/netlists/embed-decks.py --check    # exits 1 if the header is stale
```

| File | Outputs (`-S`) | Swept sources |
|---|---|---|
| `adder.spice` | 0 | One shared shift of the nmos and pmos `vto` and `uo` |
| `bandgap.spice` | 1 | One threshold mismatch of the OTA load pair |
| `adder-ripple-carry-2.spice` | 2, 3 | Two global threshold shifts |
| `adder-ripple-carry-8.spice` | 4 | Two global threshold shifts |
| `adder-ripple-carry-16.spice` | 5 | Two global threshold shifts |

Every deck has one `.param process_shift<n>` line per swept source. The kernel
rewrites those lines with a literal before every ngspice run, so they also
decide the joint dimension, at most four sources.

## The 2-bit adder

`adder.spice` is the 2-bit all-NAND adder of the SPICE3f5 demo's `m2bit_mc.sp`
with the same level-3 `n1` and `p1` models. One standard-normal shift scales
all four model-parameter offsets (35 mV and 40 mV of `vto`, 5 and 4 of `uo`), so
the variation is global and fully correlated. The output is sum bit 0, node
12, at the end of the 3 ns transient.

## The ripple-carry adders

`generate-ripple-carry-adders.py` writes `adder-ripple-carry-2.spice`, `-8` and
`-16`. Do not edit them, edit the script and run it, then `embed-decks.py`.
With `--check` the script exits 1 if a deck on disk is stale.

```
./inputs/netlists/generate-ripple-carry-adders.py
./inputs/netlists/generate-ripple-carry-adders.py --check
./inputs/netlists/embed-decks.py
```

| Deck | Bits | Transistors | `.tran` stop | `-S` |
|---|---:|---:|---:|---|
| `adder-ripple-carry-2.spice` | 2 | 72 | 8 ns | 2 (delay), 3 (settling) |
| `adder-ripple-carry-8.spice` | 8 | 288 | 22 ns | 4 (delay) |
| `adder-ripple-carry-16.spice` | 16 | 576 | 40 ns | 5 (delay) |

**Circuit.** Each bit is the `onebit` cell of `adder.spice`, nine `nand`
cells, with the same `n1` and `p1` level-3 models, the 5 V supply, ideal input
sources and no load capacitance. Bit i takes its carry from bit i-1.

**Stimulus, the worst-case ripple.** Every `a_i` is 5 V and every `b_i` is 0 V,
so `a_i XOR b_i = 1` in every bit, and the carry-in ramps from 0 to 5 V between
1 and 2 ns. The carry has to travel through every bit. Every carry rises and
every sum bit falls.

**Variation, two global sources.** `process_shift1` scales the nmos vto shift
and `process_shift2` the pmos one, with the sigmas of the HSPICE
`.global_variation` block of the SPICE3f5 demo's `m2bit_mc.sp`, 35 mV for `n1`
and 40 mV for `p1`. Mobility
stays nominal. The sweep injects each shift as an independent N(0, 1).

**Outputs.** Both are times after the carry-in's rising 2.5 V crossing. The
demo reads the carry delay of every width and the sum settling of the 2-bit
deck.

| Output | Definition |
|---|---|
| Carry delay | `v(c<N>)` rising through 2.5 V |
| Sum settling | the latest, over `v(s1)` to `v(s<N>)`, of each sum bit's last 2.5 V crossing in either direction |

**Two deck settings, both checked natively.**

- `.options abstol=1e-10`. At the default 1e-12 A, some shift points stopped
  at about 0.03 ps with `timestep too small` on a source branch. Examples
  were the 8-bit deck at shifts (-0.18, 0.74). With 1e-10 A every point of a
  7 by 7 grid of shifts from -4.5 to 4.5 runs on the 2- to 16-bit decks and
  both outputs. The nominal times move by under 0.002 ns.
- The stop times leave room after the last sum-bit crossing on that same
  grid. The latest crossing is at 6.6, 19.1 and 35.8 ns for 2, 8 and 16
  bits, against stops of 8, 22 and 40 ns.

`.tran 2ps <stop> 0 10ps` keeps the 10 ps step limit of the 2-bit decks.

## The bandgap

`bandgap.spice` is a current-mode CMOS bandgap reference. The swept source is
the threshold mismatch of the OTA load pair, 3.36 mV per unit shift, split as
plus and minus half a shift across the two load devices. The output is the
reference voltage at the end of the 500 us transient, after the supply has
ramped up.
