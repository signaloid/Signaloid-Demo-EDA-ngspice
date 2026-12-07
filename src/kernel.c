/*
 *	Authored 2026, Olle Hallqvist Elias.
 *
 *	Copyright (c) 2026, Signaloid.
 *
 *	Permission is hereby granted, free of charge, to any person obtaining a copy
 *	of this software and associated documentation files (the "Software"), to deal
 *	in the Software without restriction, including without limitation the rights
 *	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *	copies of the Software, and to permit persons to whom the Software is
 *	furnished to do so, subject to the following conditions:
 *
 *	The above copyright notice and this permission notice shall be included in all
 *	copies or substantial portions of the Software.
 *
 *	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *	SOFTWARE.
 */

/*
 *	NGSPICE UNDER A PROPAGATE-FUNCTION SWEEP.
 *
 *	A deck with `.param process_shift<n>` lines gets one distribution per
 *	line, injected in `ngspice-sweep-uxhw.c`, and `UxHwDoublePropagateFunction`
 *	invokes `sweepOneRealisation()` once per point of their joint support. Inside the
 *	kernel each value is a plain `double`, it is written into the netlist as
 *	a literal, and ngspice runs an ordinary deterministic simulation. Nothing
 *	inside ngspice ever holds a distribution, so this is cheap in memory. The
 *	cost is the representation size raised to the number of sources.
 *
 *	This file holds the deck handling and the ngspice driver that both modes
 *	share. `ngspice-sweep-uxhw.c` holds the UxHw sweep and
 *	`ngspice-sweep-monte-carlo.c` the native Monte Carlo loop, which draws
 *	one sample of the shifts per iteration and calls `sweepOneRealisation()`
 *	directly.
 *
 *	OUTPUTS, SELECTED WITH `-S`. Each entry of `kSweepOutputs` is one scalar
 *	observable of one deck, so `-S <n>` names the output variable the
 *	benchmarking automation reads back. Several outputs share a deck, and
 *	each output runs its own sweep of it. The decks are generated into `main-sweep-decks.h` from `inputs/netlists/`, so the
 *	program carries no runtime file dependency.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>
#include <stdint.h>
#include <unistd.h>
#include <uxhw.h>

/*
 *	The macOS allocator does not grow the program break, so there `-H`
 *	also reports the bytes in use from the default zone's statistics.
 */
#if defined(__APPLE__)
 #include <malloc/malloc.h>
#endif

#include "kernel.h"
#include "ngspice-sweep-uxhw.h"
#include "ngspice-sweep-monte-carlo.h"
#include "ngspice/sharedspice.h"
#include "main-sweep-decks.h"

enum
{
	kSweepMaxLineLength = 1024,
};

/*
 *	The 50 percent level of the 5 V supply, at which every ripple-carry
 *	crossing is taken.
 */
static const double kSweepRippleHalfSupplyVolts = 2.5;

/*
 *	The two models of the ripple-carry decks and how their threshold depends
 *	on the injected shifts, `vto = {0.7 + dvto_n}` with `dvto_n =
 *	{process_shift1 * 0.035}` and the PMOS twin. `-A` sets the thresholds
 *	directly with `altermod` and must compute them the same way.
 */
static const double kSweepRippleNmosNominalVtoVolts = 0.7;
static const double kSweepRippleNmosVtoSigmaVolts   = 0.035;
static const double kSweepRipplePmosNominalVtoVolts = -0.8;
static const double kSweepRipplePmosVtoSigmaVolts   = 0.04;

const SweepOutput kSweepOutputs[kSweepOutputCount] = {
	/*
	 *	2-bit all-NAND binary adder under the propagate sweep. One shared
	 *	standard-normal shift scales all four model-parameter offsets, so the
	 *	variation is global and fully correlated.
	 */
	[kSweepOutputAdderSweep] =           {
		.name                   = "adder",
		.deck                   = kSweepAdderDeck,
		.outputNode             = "v(12)",
		.outputScale            = 1.0,
		.variableName           = "adderSumBitZeroVolts",
		.variableDescription    = "2-bit adder sum bit 0, node 12, at 3 ns, in volts",
	},
	/*
	 *	Current-mode CMOS bandgap reference under the propagate sweep. The
	 *	dominant term is the threshold mismatch of the OTA load pair, split as
	 *	plus and minus half a shift across the two load devices.
	 */
	[kSweepOutputBandgapSweep] =         {
		.name                   = "bandgap",
		.deck                   = kSweepBandgapDeck,
		.outputNode             = "v(vref)",
		.outputScale            = 1.0,
		.variableName           = "bandgapReferenceVoltageVolts",
		.variableDescription    = "Bandgap reference voltage at 500 us, in volts",
	},
	/*
	 *	N-bit ripple-carry adders under the propagate sweep, chaining the
	 *	one-bit cell of the 2-bit adder. Two global sources, an NMOS and a
	 *	PMOS threshold shift, so the sweep makes size^2 runs. The decks
	 *	come from inputs/netlists/generate-ripple-carry-adders.py.
	 */
	[kSweepOutputRippleCarry2Delay] =    {
		.name                   = "ripple-carry-2",
		.deck                   = kSweepRippleCarry2Deck,
		.rippleObservable       = kSweepRippleObservableCarryDelay,
		.rippleBitCount         = 2,
		.outputScale            = 1e9,
		.variableName           = "rippleCarry2CarryDelayNs",
		.variableDescription    = "2-bit ripple-carry adder, global vto, carry-in to carry-out ripple delay, in ns",
	},
	[kSweepOutputRippleCarry2Settling] = {
		.name                   = "ripple-carry-2",
		.deck                   = kSweepRippleCarry2Deck,
		.rippleObservable       = kSweepRippleObservableSumSettling,
		.rippleBitCount         = 2,
		.outputScale            = 1e9,
		.variableName           = "rippleCarry2SumSettlingNs",
		.variableDescription    = "2-bit ripple-carry adder, global vto, latest sum-bit settling after carry-in, in ns",
	},
	[kSweepOutputRippleCarry8Delay] =    {
		.name                   = "ripple-carry-8",
		.deck                   = kSweepRippleCarry8Deck,
		.rippleObservable       = kSweepRippleObservableCarryDelay,
		.rippleBitCount         = 8,
		.outputScale            = 1e9,
		.variableName           = "rippleCarry8CarryDelayNs",
		.variableDescription    = "8-bit ripple-carry adder, global vto, carry-in to carry-out ripple delay, in ns",
	},
	[kSweepOutputRippleCarry16Delay] =   {
		.name                   = "ripple-carry-16",
		.deck                   = kSweepRippleCarry16Deck,
		.rippleObservable       = kSweepRippleObservableCarryDelay,
		.rippleBitCount         = 16,
		.outputScale            = 1e9,
		.variableName           = "rippleCarry16CarryDelayNs",
		.variableDescription    = "16-bit ripple-carry adder, global vto, carry-in to carry-out ripple delay, in ns",
	},
};

typedef struct
{
	char * *            circuit;
	const char *const * preparedDeck;
	size_t              shiftLineIndex[kSweepMaxSources];
	size_t              sourceCount;
	const SweepOutput * selected;
	size_t              invocationCount;

	/*
	 *	Cost-measurement options, see "Command-line options" in the
	 *	README. `-A` loads the deck once and
	 *	moves the two ripple-carry thresholds with `altermod`, `-H`
	 *	reports the heap after every run.
	 */
	bool        isAlterModelEnabled;
	bool        isHeapReportEnabled;
	uintptr_t   initialBreak;
	size_t      messageCount;
	size_t      messageByteCount;
} SweepContext;

static SweepContext gSweepContext;

/*
 *	`-D` keeps one distribution alive here for the whole run, so that plain
 *	ngspice runs, `-X`, execute in a program that holds a distribution, as
 *	they do inside the sweep.
 */
static uncertain double gSweepLiveDistribution = 0.0;

static int
sweepSendChar(char * message, int identifier, void *  userData)
{
	(void) identifier; (void) userData;

	gSweepContext.messageCount++;
	gSweepContext.messageByteCount += strlen(message);

	return 0;
}

static int
sweepSendStat(char * message, int identifier, void *  userData)
{
	(void) identifier; (void) userData;

	gSweepContext.messageCount++;
	gSweepContext.messageByteCount += strlen(message);

	return 0;
}

static int
sweepControlledExit(int status, bool immediate, bool quit, int identifier, void *  userData)
{
	(void) status; (void) immediate; (void) quit; (void) identifier; (void) userData;

	return 0;
}

/**
 *	@brief	Free a deck made by `sweepPrepareDeck`.
 *
 *	@param	lines	: The deck, NULL-terminated, or NULL.
 */
static void
sweepFreeDeck(char * * lines)
{
	if (lines == NULL)
	{
		return;
	}

	for (size_t lineIndex = 0; lines[lineIndex] != NULL; lineIndex++)
	{
		free(lines[lineIndex]);
	}

	free(lines);

	return;
}

/**
 *	@brief	Copy an embedded deck into writable storage and record which lines
 *		carry the injected shifts, so the kernel can rewrite exactly those
 *		lines per invocation.
 *
 *	@param	deck		: The embedded deck, NULL-terminated.
 *	@param	shiftLineIndex	: Filled with the index of each `.param process_shift` line.
 *	@param	sourceCount	: Filled with how many such lines the deck has.
 *	@return			: The writable copy, or NULL on failure.
 */
static char * *
sweepPrepareDeck(
	const char *const * deck,
	size_t *            shiftLineIndex,
	size_t *            sourceCount)
{
	size_t      lineCount = 0;
	char * *    lines;

	*sourceCount = 0;

	while (deck[lineCount] != NULL)
	{
		lineCount++;
	}

	lines = (char * *) calloc(lineCount + 1, sizeof(char *));

	if (lines == NULL)
	{
		return NULL;
	}

	for (size_t lineIndex = 0; lineIndex < lineCount; lineIndex++)
	{
		/*
		 *	Every `.param process_shift...` line is one injected source,
		 *	so the deck decides the joint dimension and one binary serves
		 *	them all. Those lines get a full-width buffer because the
		 *	kernel overwrites them with a 17-digit literal.
		 */
		if ((strncmp(deck[lineIndex], ".param process_shift", 20) == 0) && (*sourceCount < kSweepMaxSources))
		{
			shiftLineIndex[*sourceCount] = lineIndex;
			(*sourceCount)++;
			lines[lineIndex] = (char *) calloc(kSweepMaxLineLength, 1);
		}
		else
		{
			lines[lineIndex] = strdup(deck[lineIndex]);
		}

		if (lines[lineIndex] == NULL)
		{
			sweepFreeDeck(lines);

			return NULL;
		}
	}

	lines[lineCount] = NULL;

	return lines;
}

/**
 *	@brief	Print, to stderr, where the heap stands after a run: the program
 *		break and its growth since startup, the address a fresh 64-byte
 *		and a fresh 64 KiB block get, the bytes in use where the platform
 *		reports them (macOS, -1 elsewhere), and how many messages and
 *		bytes ngspice has sent through the callbacks so far. The SCCE
 *		toolchain has no `mallinfo`, so on SCCE the probe addresses show
 *		whether the allocator keeps handing out new memory.
 *
 *	@param	context	: Counts the runs and the messages.
 */
static void
sweepReportHeap(const SweepContext * context)
{
	const uintptr_t currentBreak    = (uintptr_t) sbrk(0);
	void *          smallProbe      = malloc(64);
	void *          largeProbe      = malloc(64 * 1024);
	long            inUseBytes      = -1;

#if defined(__APPLE__)
	malloc_statistics_t statistics;

	malloc_zone_statistics(NULL, &statistics);
	inUseBytes = (long) statistics.size_in_use;
#endif

	fprintf(
		stderr,
		"heap run=%zu break=%#lx breakGrowth=%ld small=%#lx large=%#lx inUse=%ld messages=%zu messageBytes=%zu\n",
		context->invocationCount,
		(unsigned long) currentBreak,
		(long) (currentBreak - context->initialBreak),
		(unsigned long) (uintptr_t) smallProbe,
		(unsigned long) (uintptr_t) largeProbe,
		inUseBytes,
		context->messageCount,
		context->messageByteCount
	);

	free(largeProbe);
	free(smallProbe);

	return;
}

/**
 *	@brief	Touch `mebibytes` of heap once and give it back to the allocator,
 *		so that later allocations reuse pages that were already written.
 *		A small block allocated after the large one is never freed, so the
 *		large one is not at the top of the heap and `free` cannot return it
 *		to the system.
 *
 *	@param	mebibytes	: How much to touch, 0 for nothing.
 */
static void
sweepPrefaultHeap(size_t mebibytes)
{
	const size_t    byteCount = mebibytes << 20;
	char *          block;
	void *          guard;

	if (byteCount == 0)
	{
		return;
	}

	block   = (char *) malloc(byteCount);
	guard   = malloc(16);

	if ((block == NULL) || (guard == NULL))
	{
		fprintf(stderr, "Error: could not pre-fault %zu MiB.\n", mebibytes);
		free(block);

		return;
	}

	memset(block, 1, byteCount);
	free(block);

	return;
}

/**
 *	@brief	Load the prepared deck into ngspice and run it.
 *
 *	@param	context	: Holds the prepared deck and counts the runs.
 */
static void
sweepSimulate(SweepContext * context)
{
	/*
	 *	ngspice holds the previous circuit until told otherwise. Measured
	 *	over 64 consecutive re-entries with plain doubles, this reproduces
	 *	bit-identical results at about half a kilobyte per pass, so the
	 *	repository's warning about sequential simulations does not apply
	 *	once no value carries a distribution.
	 */
	if (context->invocationCount > 0)
	{
		ngSpice_Command((char *) "destroy all");
		ngSpice_Command((char *) "remcirc");
	}

	ngSpice_Circ(context->circuit);
	ngSpice_Command((char *) "run");

	context->invocationCount++;

	if (context->isHeapReportEnabled)
	{
		sweepReportHeap(context);
	}

	return;
}

/**
 *	@brief	Run the circuit already in ngspice again with the ripple-carry
 *		thresholds moved to the given shifts by `altermod`, without
 *		loading the deck again. The threshold is computed as numparam
 *		computes it from the deck and printed as numparam prints it, with
 *		16 significant digits.
 *
 *	@param	context	: Counts the runs.
 *	@param	input	: The two shifts, NMOS then PMOS.
 */
static void
sweepAlterModelsAndSimulate(SweepContext * context, const double *  input)
{
	char            command[kSweepMaxLineLength];
	const double    nmosShift   = input[0] * kSweepRippleNmosVtoSigmaVolts;
	const double    pmosShift   = input[1] * kSweepRipplePmosVtoSigmaVolts;
	const double    nmosVto     = kSweepRippleNmosNominalVtoVolts + nmosShift;
	const double    pmosVto     = kSweepRipplePmosNominalVtoVolts + pmosShift;

	ngSpice_Command((char *) "destroy all");
	snprintf(command, sizeof(command), "altermod n1 vto = %.15" SignaloidParticleModifier "e", nmosVto);
	ngSpice_Command(command);
	snprintf(command, sizeof(command), "altermod p1 vto = %.15" SignaloidParticleModifier "e", pmosVto);
	ngSpice_Command(command);
	ngSpice_Command((char *) "run");

	context->invocationCount++;

	if (context->isHeapReportEnabled)
	{
		sweepReportHeap(context);
	}

	return;
}

/**
 *	@brief	The data of one vector of the current plot.
 *
 *		`ngGet_Vec_Info` fills one shared struct that every call
 *		overwrites, so take the data pointer before the next call. The data
 *		itself stays where ngspice stored it and is read in place.
 *
 *	@param	name	: The vector, for example `v(24)` or `time`.
 *	@param	length	: Filled with the number of samples, 0 on failure.
 *	@return		: The samples, or NULL if ngspice has no such vector.
 */
static const double *
sweepVectorData(const char * name, size_t *  length)
{
	pvector_info vectorInfo = ngGet_Vec_Info((char *) name);

	if ((vectorInfo == NULL) || (vectorInfo->v_realdata == NULL) || (vectorInfo->v_length <= 0))
	{
		fprintf(stderr, "Error: ngspice has no data for \"%s\".\n", name);
		*length = 0;

		return NULL;
	}

	*length = (size_t) vectorInfo->v_length;

	return vectorInfo->v_realdata;
}

/**
 *	@brief	The time at which a waveform makes the given crossing, linearly
 *		interpolated between the two samples that bracket it.
 *
 *		On a Signaloid core the comparisons choose the bracket from the
 *		particle values and the interpolation is distributional arithmetic,
 *		so the result is the first-order distribution of the crossing time.
 *		That is accurate while the spread in the crossing time is small
 *		against the duration of the edge.
 *
 *	@param	time		: The time axis.
 *	@param	values		: The waveform, sampled on `time`.
 *	@param	length		: Number of samples in both.
 *	@param	crossing	: Which crossing to find.
 *	@return			: The crossing time in seconds, or NAN if there is none.
 */
static double
sweepCrossingTime(const double * time, const double *  values, size_t length, const SweepCrossing *  crossing)
{
	size_t crossingCount = 0;

	for (size_t sampleIndex = 1; sampleIndex < length; sampleIndex++)
	{
		const double    before      = values[sampleIndex - 1];
		const double    after       = values[sampleIndex];
		const bool      isCrossing  = crossing->isRising
		                ? ((before < crossing->level) && (after >= crossing->level))
		                : ((before > crossing->level) && (after <= crossing->level));

		if ((time[sampleIndex] < crossing->delay) || !isCrossing)
		{
			continue;
		}

		crossingCount++;

		if (crossingCount == crossing->occurrence)
		{
			return time[sampleIndex - 1]
			       + (crossing->level - before) * (time[sampleIndex] - time[sampleIndex - 1]) / (after - before);
		}
	}

	fprintf(
		stderr,
		"Error: %s makes no %s crossing number %zu of %g after %g s.\n",
		crossing->node,
		crossing->isRising ? "rising" : "falling",
		crossing->occurrence,
		crossing->level,
		crossing->delay
	);

	return NAN;
}

/**
 *	@brief	The time of a waveform's last crossing of a level, in either
 *		direction, linearly interpolated between the two samples that
 *		bracket it.
 *
 *	@param	time	: The time axis.
 *	@param	values	: The waveform, sampled on `time`.
 *	@param	length	: Number of samples in both.
 *	@param	level	: The level.
 *	@return		: The crossing time in seconds, or NAN if there is none.
 */
static double
sweepLastCrossingTime(const double * time, const double *  values, size_t length, double level)
{
	for (size_t sampleIndex = length - 1; sampleIndex > 0; sampleIndex--)
	{
		const double    before  = values[sampleIndex - 1];
		const double    after   = values[sampleIndex];

		if ((before < level) != (after < level))
		{
			return time[sampleIndex - 1]
			       + (level - before) * (time[sampleIndex] - time[sampleIndex - 1]) / (after - before);
		}
	}

	return NAN;
}

/**
 *	@brief	Read a ripple-carry output off the waveforms of the last
 *		simulation, the carry delay or the latest sum-bit settling, both
 *		after the carry-in's rising 50 percent crossing.
 *
 *	@param	output	: Which output to read.
 *	@return		: The time in seconds times `outputScale`, or NAN.
 */
static double
sweepRippleObserve(const SweepOutput * output)
{
	const SweepCrossing carryInRise = {
		.node       = "v(cin)",
		.delay      = 0.0,
		.level      = kSweepRippleHalfSupplyVolts,
		.isRising   = true,
		.occurrence = 1,
	};
	char                nodeName[32];
	const double *      time;
	const double *      values;
	size_t              timeLength;
	size_t              valuesLength;
	double              carryInTime;
	double              latestTime = -INFINITY;

	time    = sweepVectorData("time", &timeLength);
	values  = sweepVectorData(carryInRise.node, &valuesLength);

	if ((time == NULL) || (values == NULL) || (valuesLength != timeLength))
	{
		return NAN;
	}

	carryInTime = sweepCrossingTime(time, values, timeLength, &carryInRise);

	if (output->rippleObservable == kSweepRippleObservableCarryDelay)
	{
		SweepCrossing carryOutRise = carryInRise;

		snprintf(nodeName, sizeof(nodeName), "v(c%zu)", output->rippleBitCount);
		carryOutRise.node   = nodeName;
		values              = sweepVectorData(nodeName, &valuesLength);

		if ((values == NULL) || (valuesLength != timeLength))
		{
			return NAN;
		}

		return output->outputScale * (sweepCrossingTime(time, values, timeLength, &carryOutRise) - carryInTime);
	}

	/*
	 *	EVERY VALUE HERE IS A PLAIN DOUBLE, so the max over the sum bits is
	 *	an ordinary comparison. It runs once per support point of the sweep.
	 */
	for (size_t bitIndex = 1; bitIndex <= output->rippleBitCount; bitIndex++)
	{
		double settlingTime;

		snprintf(nodeName, sizeof(nodeName), "v(s%zu)", bitIndex);
		values = sweepVectorData(nodeName, &valuesLength);

		if ((values == NULL) || (valuesLength != timeLength))
		{
			return NAN;
		}

		settlingTime = sweepLastCrossingTime(time, values, timeLength, kSweepRippleHalfSupplyVolts);

		if (isnan(settlingTime))
		{
			fprintf(stderr, "Error: %s never crosses %g V.\n", nodeName, kSweepRippleHalfSupplyVolts);

			return NAN;
		}

		if (settlingTime > latestTime)
		{
			latestTime = settlingTime;
		}
	}

	return output->outputScale * (latestTime - carryInTime);
}

/**
 *	@brief	Read one output off the waveforms of the last simulation.
 *
 *	@param	output	: Which output to read.
 *	@return		: The scaled observable, or NAN if it cannot be read.
 */
static double
sweepObserve(const SweepOutput * output)
{
	const double *  values;
	size_t          length;

	if (output->rippleObservable != kSweepRippleObservableNone)
	{
		return sweepRippleObserve(output);
	}

	values = sweepVectorData(output->outputNode, &length);

	return (values == NULL) ? NAN : values[length - 1] * output->outputScale;
}

/**
 *	@brief	One deterministic ngspice run, invoked once per point of the
 *		injected distribution's support.
 *
 *		EVERY VALUE IN HERE IS A PLAIN DOUBLE. That is the whole point.
 *		ngspice behaves exactly as it does natively, and the observable is
 *		recovered from the node voltages afterwards.
 */
void
sweepOneRealisation(
	void *      functionArguments,
	double *    input,
	size_t      sizeOfInput,
	double *    output,
	size_t      sizeOfOutput)
{
	SweepContext * context = (SweepContext *) functionArguments;

	(void) sizeOfInput;
	(void) sizeOfOutput;

	/*
	 *	`-A`: the first run loads the deck as below, every later one only
	 *	moves the thresholds of the circuit ngspice already holds.
	 */
	if (context->isAlterModelEnabled && (context->invocationCount > 0))
	{
		sweepAlterModelsAndSimulate(context, input);
		output[0] = sweepObserve(context->selected);

		return;
	}

	/*
	 *	THE PARTICLE MODIFIER IS NOT OPTIONAL. The sweep hands in a Dirac
	 *	delta rather than a bare double, so a plain conversion writes its
	 *	whole Ux string into the netlist, overruns the line and puts
	 *	distributional text back into numparam. Printing the particle is
	 *	the entire point of the wrap.
	 */
	for (size_t sourceCount = 0; sourceCount < context->sourceCount; sourceCount++)
	{
		snprintf(
			context->circuit[context->shiftLineIndex[sourceCount]],
			kSweepMaxLineLength,
			".param process_shift%zu = %.17" SignaloidParticleModifier "g",
			sourceCount + 1,
			input[sourceCount]
		);
	}

	sweepSimulate(context);

	output[0] = sweepObserve(context->selected);

	return;
}

/**
 *	@brief	Make the deck of an output the prepared one, unless it already is.
 *
 *	@param	outputIndex	: Which output to run.
 *	@return			: `kCommonConstantReturnTypeSuccess` on success.
 */
static CommonConstantReturnType
sweepSelectOutput(size_t outputIndex)
{
	const SweepOutput * output = &kSweepOutputs[outputIndex];

	gSweepContext.selected = output;

	if ((gSweepContext.circuit == NULL) || (gSweepContext.preparedDeck != output->deck))
	{
		sweepFreeDeck(gSweepContext.circuit);
		gSweepContext.preparedDeck  = output->deck;
		gSweepContext.circuit       = sweepPrepareDeck(
			output->deck,
			gSweepContext.shiftLineIndex,
			&gSweepContext.sourceCount
		);
	}

	if (gSweepContext.circuit == NULL)
	{
		fprintf(stderr, "Error: could not prepare the \"%s\" deck.\n", output->name);

		return kCommonConstantReturnTypeError;
	}

	if (gSweepContext.sourceCount == 0)
	{
		fprintf(stderr, "Error: the \"%s\" deck has no .param process_shift line to sweep.\n", output->name);

		return kCommonConstantReturnTypeError;
	}

	return kCommonConstantReturnTypeSuccess;
}

void *
sweepContext(void)
{
	return &gSweepContext;
}

size_t
sweepSourceCount(void)
{
	return gSweepContext.sourceCount;
}

CommonConstantReturnType
calculateOutputUxHw(
	const KernelParameters *    parameters,
	size_t                      outputIndex,
	uncertain double *          outputVariables)
{
	/*
	 *	`sweepInitialise()` has already taken the options it needs.
	 */
	(void) parameters;

	if (sweepSelectOutput(outputIndex) != kCommonConstantReturnTypeSuccess)
	{
		return kCommonConstantReturnTypeError;
	}

	outputVariables[outputIndex] = sweepOutputUxHw();

	return kCommonConstantReturnTypeSuccess;
}

CommonConstantReturnType
calculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      outputIndex,
	size_t                      numberOfMonteCarloIterations,
	double *                    monteCarloOutputSamples)
{
	/*
	 *	`sweepInitialise()` has already taken the options it needs.
	 */
	(void) parameters;

	if (sweepSelectOutput(outputIndex) != kCommonConstantReturnTypeSuccess)
	{
		return kCommonConstantReturnTypeError;
	}

	sweepOutputMonteCarlo(numberOfMonteCarloIterations, monteCarloOutputSamples);

	return kCommonConstantReturnTypeSuccess;
}

/**
 *	@brief	Read one point, the shift of each injected source, from text.
 *
 *	@param	text		: The shifts, separated by commas or white space.
 *	@param	shifts		: Filled with the shifts, at most `kSweepMaxSources`.
 *	@param	shiftCount	: Filled with how many shifts were read.
 *	@return			: True if the text held only numbers.
 */
static bool
sweepParsePoint(const char * text, double *  shifts, size_t *  shiftCount)
{
	const char * cursor = text;

	*shiftCount = 0;

	while (*cursor != '\0')
	{
		char * end;

		while ((*cursor == ',') || (*cursor == ' ') || (*cursor == '\t') || (*cursor == '\n') || (*cursor == '\r'))
		{
			cursor++;
		}

		if (*cursor == '\0')
		{
			break;
		}

		if (*shiftCount == kSweepMaxSources)
		{
			return false;
		}

		shifts[*shiftCount] = strtod(cursor, &end);

		if (end == cursor)
		{
			return false;
		}

		(*shiftCount)++;
		cursor = end;
	}

	return true;
}

/**
 *	@brief	Run the selected sweep deck at given shifts and print, for each
 *		point, its shifts and then the output, one point per line.
 *
 *		No value here carries a distribution. Each point is one ordinary
 *		ngspice run, the same run `sweepOneRealisation` makes for one
 *		support point of the sweep, so a point set chosen outside the
 *		program (a quadrature rule, a quasi-random sequence) drives the
 *		same simulation.
 *
 *	@param	parameters	: The demo options. `evaluateAtArgument` is one
 *				  point as comma-separated shifts, or "-" to read
 *				  one point per line from standard input, and
 *				  `repeatCount` is how many times to run a point
 *				  given on the command line, at least 1.
 *	@param	outputIndex	: Which output to run. Its deck must have
 *				  `.param process_shift` lines.
 *	@return			: `kCommonConstantReturnTypeSuccess` on success.
 */
CommonConstantReturnType
sweepEvaluateAtPoints(const KernelParameters * parameters, size_t outputIndex)
{
	const char *        pointList   = parameters->evaluateAtArgument;
	const size_t        repeatCount = parameters->repeatCount;
	const SweepOutput * output      = &kSweepOutputs[outputIndex];
	const bool          isFromInput = (strcmp(pointList, "-") == 0);
	char                line[kSweepMaxLineLength];
	double              shifts[kSweepMaxSources];
	size_t              shiftCount;
	double              value;
	size_t              runCount = 0;

	gSweepContext.selected      = output;
	gSweepContext.preparedDeck  = output->deck;
	gSweepContext.circuit       = sweepPrepareDeck(
		output->deck,
		gSweepContext.shiftLineIndex,
		&gSweepContext.sourceCount
	);

	if (gSweepContext.circuit == NULL)
	{
		fprintf(stderr, "Error: could not prepare the \"%s\" deck.\n", output->name);

		return kCommonConstantReturnTypeError;
	}

	if (gSweepContext.sourceCount == 0)
	{
		fprintf(stderr, "Error: the \"%s\" deck has no .param process_shift line to set.\n", output->name);

		return kCommonConstantReturnTypeError;
	}

	while (true)
	{
		if (isFromInput)
		{
			if (fgets(line, sizeof(line), stdin) == NULL)
			{
				break;
			}
		}
		else
		{
			snprintf(line, sizeof(line), "%s", pointList);
		}

		if (!sweepParsePoint(line, shifts, &shiftCount))
		{
			fprintf(stderr, "Error: could not read the shifts in \"%s\".\n", line);

			return kCommonConstantReturnTypeError;
		}

		if (shiftCount == 0)
		{
			continue;
		}

		if (shiftCount != gSweepContext.sourceCount)
		{
			fprintf(
				stderr,
				"Error: the \"%s\" deck has %zu sources, but %zu shifts were given.\n",
				output->name,
				gSweepContext.sourceCount,
				shiftCount
			);

			return kCommonConstantReturnTypeError;
		}

		sweepOneRealisation(&gSweepContext, shifts, shiftCount, &value, 1);

		for (size_t shiftIndex = 0; shiftIndex < shiftCount; shiftIndex++)
		{
			printf("%.17" SignaloidParticleModifier "g ", shifts[shiftIndex]);
		}

		printf("%.17" SignaloidParticleModifier "g\n", value);

		runCount++;

		if (!isFromInput && (runCount >= repeatCount))
		{
			break;
		}
	}

	return kCommonConstantReturnTypeSuccess;
}

CommonConstantReturnType
sweepInitialise(const KernelParameters * parameters)
{
	gSweepContext.isAlterModelEnabled   = parameters->isAlterModelEnabled;
	gSweepContext.isHeapReportEnabled   = parameters->isHeapReportEnabled;
	gSweepContext.initialBreak          = (uintptr_t) sbrk(0);

	sweepPrefaultHeap(parameters->prefaultMebibytes);

	if (parameters->isLiveDistributionEnabled)
	{
		gSweepLiveDistribution = UxHwDoubleGaussDist(0.0, 1.0);
	}

	if (ngSpice_Init(sweepSendChar, sweepSendStat, sweepControlledExit, NULL, NULL, NULL, NULL) != 0)
	{
		fprintf(stderr, "Error: ngSpice_Init failed.\n");

		return kCommonConstantReturnTypeError;
	}

	return kCommonConstantReturnTypeSuccess;
}

void
sweepReportLiveDistribution(void)
{
	fprintf(
		stderr,
		"live distribution variance %.6" SignaloidParticleModifier "g\n",
		UxHwDoubleNthMoment(gSweepLiveDistribution, 2)
	);

	return;
}

void
sweepFinish(void)
{
	sweepFreeDeck(gSweepContext.circuit);
	gSweepContext.circuit = NULL;

	return;
}
