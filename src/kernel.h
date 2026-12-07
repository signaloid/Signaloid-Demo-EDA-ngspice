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

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <uxhw.h>
#include "common.h"

/*
 *	`uncertain` is a real type qualifier when the toolchain is built with
 *	ENABLE_UNCERTAIN_TYPE_MODIFIER, and an empty macro otherwise. Guard it so
 *	the same source still compiles natively against the compatibility shim,
 *	which does not define it.
 */
#ifndef uncertain
 #define uncertain
#endif
#ifndef SignaloidUncertainModifier
 #define SignaloidUncertainModifier ""
#endif

/*
 *	One entry per output. `-S <n>` selects the output whose index is `n`, and
 *	`outputVariables[n]` carries its answer. `-S kSweepOutputCount` selects
 *	every output.
 */
typedef enum
{
	kSweepOutputAdderSweep = 0,
	kSweepOutputBandgapSweep,
	kSweepOutputRippleCarry2Delay,
	kSweepOutputRippleCarry2Settling,
	kSweepOutputRippleCarry8Delay,
	kSweepOutputRippleCarry16Delay,
	kSweepOutputCount,
} SweepOutputIndex;

enum
{
	/*
	 *	The most `.param process_shift<n>` lines a deck may have. The sweep
	 *	costs the representation size raised to the number of injected
	 *	sources, so this is a hard ceiling rather than a starting point.
	 */
	kSweepMaxSources = 4,
};

/*
 *	What a ripple-carry output reads off its run. Both are times after the
 *	carry-in's rising 50 percent crossing.
 *
 *	CARRY DELAY. The carry-out of the last bit, `v(c<N>)`, crossing 50
 *	percent on its rise.
 *
 *	SUM SETTLING. The latest of the sum bits' last 50 percent crossings,
 *	in either direction, over `v(s1)` to `v(s<N>)`. Inside the sweep
 *	kernel every value is a plain double, so this is an ordinary max.
 */
typedef enum
{
	kSweepRippleObservableNone = 0,
	kSweepRippleObservableCarryDelay,
	kSweepRippleObservableSumSettling,
} SweepRippleObservable;

/*
 *	One level crossing, as HSPICE's `.meas` TRIG and TARG name it. Crossings
 *	before `delay` are ignored and the `occurrence`-th one in the given
 *	direction is taken.
 */
typedef struct
{
	const char *    node;
	double          delay;
	double          level;
	bool            isRising;
	size_t          occurrence;
} SweepCrossing;

/*
 *	An output is either the last sample of `outputNode` or, for a
 *	ripple-carry deck, the time `rippleObservable` names.
 */
typedef struct
{
	const char *            name;
	const char *const *     deck;
	const char *            outputNode;
	SweepRippleObservable   rippleObservable;
	size_t                  rippleBitCount;

	double                  outputScale;
	const char *            variableName;
	const char *            variableDescription;
} SweepOutput;

/*
 *	The output table, one entry per `-S` value. `printUsage()` lists it.
 */
extern const SweepOutput kSweepOutputs[kSweepOutputCount];

/**
 *	@brief	Demo options consumed by the kernels. The command-line parser
 *		sets the defaults and fills it in, so the kernels do not depend
 *		on the command-line parsing.
 */
typedef struct
{
	/*
	 *	`-X`: if not NULL, run the selected deck at these shifts, one point
	 *	as comma-separated shifts, or "-" to read one point per line from
	 *	standard input. See `sweepEvaluateAtPoints()`.
	 */
	const char * evaluateAtArgument;

	/*
	 *	`-R`: how many times `-X` runs a point given on the command line,
	 *	at least 1.
	 */
	size_t repeatCount;

	/*
	 *	`-P`: MiB of heap to write and free once at startup, so later runs
	 *	reuse it.
	 */
	size_t prefaultMebibytes;

	/*
	 *	`-D`: keep one Gaussian distribution alive in a global for the whole
	 *	run (see `sweepReportLiveDistribution()`).
	 */
	bool isLiveDistributionEnabled;

	/*
	 *	`-H`: after each ngspice run, print the heap and the message traffic
	 *	to stderr.
	 */
	bool isHeapReportEnabled;

	/*
	 *	`-A`: ripple-carry decks: load the deck once and set each point's
	 *	two thresholds with `altermod` instead of loading it again.
	 */
	bool isAlterModelEnabled;
} KernelParameters;

/**
 *	@brief	Set up the sweep state and start ngspice. Call once, before any
 *		other function in this file.
 *
 *	@param	parameters	: The demo options. Takes `prefaultMebibytes`,
 *				  `isLiveDistributionEnabled`, `isHeapReportEnabled`
 *				  and `isAlterModelEnabled`.
 *	@return			: `kCommonConstantReturnTypeSuccess` on success.
 */
CommonConstantReturnType
sweepInitialise(const KernelParameters * parameters);

/**
 *	@brief	One deterministic ngspice run of the selected output's deck at the
 *		given shifts, in the form `UxHwDoublePropagateFunction` takes.
 *		Every value in it is a plain double.
 *
 *	@param	functionArguments	: The sweep state that `sweepContext()` returns.
 *	@param	input			: One shift per `.param process_shift<n>` line.
 *	@param	sizeOfInput		: Number of shifts.
 *	@param	output			: Filled with the selected output, one value.
 *	@param	sizeOfOutput		: 1.
 */
void
sweepOneRealisation(
	void *      functionArguments,
	double *    input,
	size_t      sizeOfInput,
	double *    output,
	size_t      sizeOfOutput);

/**
 *	@brief	The sweep state that `sweepOneRealisation()` takes.
 *
 *	@return	: The sweep state.
 */
void *
sweepContext(void);

/**
 *	@brief	How many shifts the selected output's deck takes, one per
 *		`.param process_shift<n>` line, at most `kSweepMaxSources`.
 *
 *	@return	: The number of shifts.
 */
size_t
sweepSourceCount(void);

/**
 *	@brief	UxHw-mode calculation kernel. Evaluates one output once and
 *		writes it to `outputVariables[outputIndex]`. On a Signaloid core
 *		the result is a distribution. Natively it is one Monte Carlo
 *		sample.
 *
 *	@param	parameters	: The demo options. Unused: `sweepInitialise()`
 *				  has already taken the ones the runs need.
 *	@param	outputIndex	: Which output to run.
 *	@param	outputVariables	: Array of size `kSweepOutputCount`.
 *	@return			: `kCommonConstantReturnTypeSuccess` on success.
 */
CommonConstantReturnType
calculateOutputUxHw(
	const KernelParameters *    parameters,
	size_t                      outputIndex,
	uncertain double *          outputVariables);

/**
 *	@brief	Monte Carlo calculation kernel. Evaluates one output
 *		`numberOfMonteCarloIterations` times into
 *		`monteCarloOutputSamples`. Every evaluation runs ngspice again.
 *
 *	@param	parameters			: The demo options. Unused: `sweepInitialise()`
 *						  has already taken the ones the runs need.
 *	@param	outputIndex			: Which output to run.
 *	@param	numberOfMonteCarloIterations	: Number of Monte Carlo iterations to run.
 *	@param	monteCarloOutputSamples		: Array of `numberOfMonteCarloIterations` doubles, filled with samples.
 *	@return					: `kCommonConstantReturnTypeSuccess` on success.
 */
CommonConstantReturnType
calculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      outputIndex,
	size_t                      numberOfMonteCarloIterations,
	double *                    monteCarloOutputSamples);

/**
 *	@brief	Run the selected sweep deck at given shifts and print, for each
 *		point, its shifts and then the output, one point per line.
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
sweepEvaluateAtPoints(const KernelParameters * parameters, size_t outputIndex);

/**
 *	@brief	Print, to stderr, the variance of the distribution `-D` keeps
 *		alive. Reading it after the runs keeps it alive across them.
 */
void
sweepReportLiveDistribution(void);

/**
 *	@brief	Free the prepared deck.
 */
void
sweepFinish(void);
