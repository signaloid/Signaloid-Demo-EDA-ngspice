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

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "utilities.h"
#include "kernel.h"

void
printUsage(void)
{
	fprintf(stderr, "Transistor-level circuits simulated by ngspice inside a\n");
	fprintf(stderr, "UxHwDoublePropagateFunction sweep.\n");
	fprintf(stderr, "\n");
	fprintf(stderr, "Usage: Valid command-line arguments are:\n");
	fprintf(
		stderr,
		"\t[-S, --select-output <output : int (Default: 0)>] (Compute 0-indexed output. Calculate all possible outputs if equal to %d.)\n"
		"\t[-M, --multiple-executions <Number of executions : int (Default: 1)>] (Repeatedly execute kernel for Monte Carlo. Also enables timing.)\n"
		"\t[-T, --time] (Timing mode: Times and prints the timing of the kernel execution.)\n"
		"\t[-v, --verbose] (Print each selected output's Ux string and its quantiles at 0.5 to 99.5 percent.)\n"
		"\t[-j, --json] (Print output in JSON format.)\n"
		"\t[-h, --help] (Display this help message.)\n"
		"\t[-X, --evaluate-at <shifts : str>] (Run the selected output at these shifts, comma-separated, one per\n"
		"\t\t.param process_shift line, and print the shifts and the output. -X - reads one point per line\n"
		"\t\tfrom standard input.)\n"
		"\t[-R, --repeat <n : int (Default: 1)>] (With -X <shifts>, run the point n times, one ngspice run each.)\n"
		"\t[-D, --live-distribution] (Keep one Gaussian distribution alive in a global for the whole run.)\n"
		"\t[-H, --heap-report] (After each ngspice run print the heap and the message traffic to stderr.)\n"
		"\t[-P, --prefault <MiB : int (Default: 0)>] (Write and free that much heap once at startup, so later runs reuse it.)\n"
		"\t[-A, --alter-model] (Ripple-carry decks: load the deck once and set each point's two thresholds\n"
		"\t\twith altermod instead of loading it again.)\n",
		kSweepOutputCount
	);
	fprintf(stderr, "\n");
	fprintf(stderr, "Outputs for -S:\n");

	for (size_t outputIndex = 0; outputIndex < (size_t) kSweepOutputCount; outputIndex++)
	{
		fprintf(
			stderr,
			"\t%2zu = %-20s %s\n",
			outputIndex,
			kSweepOutputs[outputIndex].name,
			kSweepOutputs[outputIndex].variableDescription
		);
	}

	fprintf(stderr, "\t%d = all outputs, no -S = output 0\n", kSweepOutputCount);
	fprintf(stderr, "\n");

	return;
}

CommonConstantReturnType
setDefaultCommandLineArguments(CommandLineArguments * arguments)
{
	/*
	 *	Older GCC versions have a bug which gives a spurious warning for
	 *	the C universal zero initializer `{0}`. See
	 *	https://gcc.gnu.org/bugzilla/show_bug.cgi?id=53119.
	 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-braces"

	*arguments = (CommandLineArguments)
	{
		.common             = (CommonCommandLineArguments) { 0 },
		.kernelParameters   = (KernelParameters) {
			.evaluateAtArgument         = NULL,
			.repeatCount                = 1,
			.prefaultMebibytes          = 0,
			.isLiveDistributionEnabled  = false,
			.isHeapReportEnabled        = false,
			.isAlterModelEnabled        = false,
		},
	};
#pragma GCC diagnostic pop

	return kCommonConstantReturnTypeSuccess;
}

#ifdef NO_OS_AVAILABLE
CommonConstantReturnType
setNoOSCommandLineArguments(CommandLineArguments * arguments)
{
	if (arguments == NULL)
	{
		fputs("Error: The provided pointer to arguments is NULL.\n", stderr);

		return kCommonConstantReturnTypeError;
	}

	/*
	 *	Start from the defaults so that every demo-specific field is
	 *	initialized, then override the ones the no-OS build fixes. The
	 *	`common` sub-struct is zeroed by this call, so it is set explicitly
	 *	below. Output 0, the 2-bit adder sweep, is the cheapest output.
	 */
	if (setDefaultCommandLineArguments(arguments) != kCommonConstantReturnTypeSuccess)
	{
		return kCommonConstantReturnTypeError;
	}

	arguments->common.numberOfMonteCarloIterations  = 1;
	arguments->common.outputSelect                  = kSweepOutputAdderSweep;
	arguments->common.isTimingEnabled               = false;
	arguments->common.isMonteCarloMode              = false;
	arguments->common.isOutputJSONMode              = false;
	arguments->common.isWriteToFileEnabled          = false;

	return kCommonConstantReturnTypeSuccess;
}
#endif

CommonConstantReturnType
getCommandLineArguments(int argc, char *  argv[], CommandLineArguments *  arguments)
{
#ifdef NO_OS_AVAILABLE
	/*
	 *	The no-OS build has no command line to parse, so ignore `argc` and
	 *	`argv` and use the hard-coded configuration instead.
	 */
	(void) argc;
	(void) argv;

	puts("Using hard coded command line arguments");

	return setNoOSCommandLineArguments(arguments);

#else
	const char *    repeatArgument      = NULL;
	const char *    prefaultArgument    = NULL;
	bool            isSingleOutputSelected;

	if (arguments == NULL)
	{
		fprintf(stderr, "Error: The provided pointer to arguments is NULL.\n");

		return kCommonConstantReturnTypeError;
	}

	if (setDefaultCommandLineArguments(arguments) != kCommonConstantReturnTypeSuccess)
	{
		return kCommonConstantReturnTypeError;
	}

	DemoOption demoSpecificOptions[] = {
		{ "evaluate-at",       "X", true,  &arguments->kernelParameters.evaluateAtArgument, NULL                                                   },
		{ "repeat",            "R", true,  &repeatArgument,                                 NULL                                                   },
		{ "live-distribution", "D", false, NULL,                                            &arguments->kernelParameters.isLiveDistributionEnabled },
		{ "heap-report",       "H", false, NULL,                                            &arguments->kernelParameters.isHeapReportEnabled       },
		{ "prefault",          "P", true,  &prefaultArgument,                               NULL                                                   },
		{ "alter-model",       "A", false, NULL,                                            &arguments->kernelParameters.isAlterModelEnabled       },
		{ ZERO_STRUCT_INIT }
	};

	if (parseArgs(argc, argv, &arguments->common, demoSpecificOptions) != kCommonConstantReturnTypeSuccess)
	{
		fprintf(stderr, "Error: Parsing command line arguments failed.\n");
		printUsage();

		return kCommonConstantReturnTypeError;
	}

	if (arguments->common.isHelpEnabled)
	{
		printUsage();

		exit(EXIT_SUCCESS);
	}

	/*
	 *	The decks are compiled in, so there is no input file to read, and
	 *	the outputs go to stdout only.
	 */
	if (arguments->common.isInputFromFileEnabled)
	{
		fprintf(stderr, "Error: Reading inputs from a CSV file (-i) is not supported.\n");

		return kCommonConstantReturnTypeError;
	}

	if (arguments->common.isWriteToFileEnabled)
	{
		fprintf(stderr, "Error: Writing outputs to a CSV file (-o) is not supported.\n");

		return kCommonConstantReturnTypeError;
	}

	/*
	 *	`-S <n>` selects output `n` and `-S kSweepOutputCount` selects every
	 *	output. With no `-S` the common argument parser leaves the
	 *	selection at 0. This is the same convention the benchmarking
	 *	automation uses to isolate one output variable.
	 */
	if (arguments->common.outputSelect > (size_t) kSweepOutputCount)
	{
		fprintf(
			stderr,
			"Error: Output select value (-S option) is greater than the possible number of outputs: Provided %zu. Max: %d\n",
			arguments->common.outputSelect,
			kSweepOutputCount
		);

		return kCommonConstantReturnTypeError;
	}

	isSingleOutputSelected = (arguments->common.outputSelect < (size_t) kSweepOutputCount);

	/*
	 *	Monte Carlo mode builds a distribution of one scalar observable, so
	 *	it needs exactly one output.
	 */
	if (arguments->common.isMonteCarloMode && !isSingleOutputSelected)
	{
		fprintf(
			stderr,
			"Error: Monte Carlo mode requires a single selected output (-S 0..%d).\n",
			kSweepOutputCount - 1
		);
		printUsage();

		return kCommonConstantReturnTypeError;
	}

	if (repeatArgument != NULL)
	{
		arguments->kernelParameters.repeatCount = (size_t) strtoul(repeatArgument, NULL, 10);

		if (arguments->kernelParameters.repeatCount == 0)
		{
			fprintf(stderr, "Error: -R needs a count of at least 1.\n");

			return kCommonConstantReturnTypeError;
		}
	}

	if (arguments->kernelParameters.isAlterModelEnabled
	    && (!isSingleOutputSelected
	        || (kSweepOutputs[arguments->common.outputSelect].rippleObservable == kSweepRippleObservableNone)))
	{
		fprintf(
			stderr,
			"Error: -A needs a single ripple-carry output (-S %d..%d).\n",
			kSweepOutputRippleCarry2Delay,
			kSweepOutputCount - 1
		);

		return kCommonConstantReturnTypeError;
	}

	/*
	 *	`-X <shifts>` runs the selected deck at given shift values instead
	 *	of drawing them, so it needs one output and no `-M`.
	 */
	if ((arguments->kernelParameters.evaluateAtArgument != NULL) && (arguments->common.isMonteCarloMode || !isSingleOutputSelected))
	{
		fprintf(stderr, "Error: -X needs a single selected output (-S 0..%d) and no -M.\n", kSweepOutputCount - 1);

		return kCommonConstantReturnTypeError;
	}

	if (prefaultArgument != NULL)
	{
		arguments->kernelParameters.prefaultMebibytes = (size_t) strtoul(prefaultArgument, NULL, 10);
	}

	return kCommonConstantReturnTypeSuccess;

#endif
}

void
printHumanConsumableOutputUxHw(
	CommonCommandLineArguments *    arguments,
	size_t                          numberOfOutputVariables,
	uncertain double *              outputVariables,
	const char *                    outputVariableDescriptions[])
{
	size_t  outputIndexLow;
	size_t  outputIndexHigh;

	determineIndexRangeOfSelectedOutputs(arguments, numberOfOutputVariables, &outputIndexLow, &outputIndexHigh);

	for (size_t outputIndex = outputIndexLow; outputIndex < outputIndexHigh; outputIndex++)
	{
		printf(
			"%s: %" SignaloidUncertainModifier "lf\n",
			outputVariableDescriptions[outputIndex],
			outputVariables[outputIndex]
		);
	}

	return;
}

/*
 *	Write a string with JSON string-content escaping, as the common
 *	routines do, without the surrounding double quotes.
 */
static void
printJSONEscapedStringUxHw(const char * string)
{
	if (string == NULL)
	{
		return;
	}

	for (const unsigned char * character = (const unsigned char *) string; *character != '\0'; character++)
	{
		if ((*character == '"') || (*character == '\\'))
		{
			printf("\\%c", *character);
		}
		else if (*character < 0x20)
		{
			printf("\\u%04x", *character);
		}
		else
		{
			putchar(*character);
		}
	}

	return;
}

void
printJSONFormattedOutputUxHw(
	CommonCommandLineArguments *    arguments,
	size_t                          numberOfOutputVariables,
	uncertain double *              outputVariables,
	const char *                    outputVariableDescriptions[],
	const char *                    description)
{
	size_t  outputIndexLow;
	size_t  outputIndexHigh;

	determineIndexRangeOfSelectedOutputs(arguments, numberOfOutputVariables, &outputIndexLow, &outputIndexHigh);

	printf("{\n");
	printf("\t\"description\": \"");
	printJSONEscapedStringUxHw(description);
	printf("\",\n");
	printf("\t\"plots\": [\n");

	for (size_t outputIndex = outputIndexLow; outputIndex < outputIndexHigh; outputIndex++)
	{
		printf("\t\t{\n");
		printf("\t\t\t\"variableID\": \"outputVariables[%zu]\",\n", outputIndex);
		printf("\t\t\t\"variableSymbol\": \"outputVariables[%zu]\",\n", outputIndex);
		printf("\t\t\t\"variableDescription\": \"");
		printJSONEscapedStringUxHw(outputVariableDescriptions[outputIndex]);
		printf("\",\n");
		printf("\t\t\t\"values\": [\n");
		printf("\t\t\t\t\"%" SignaloidUncertainModifier "f\"\n", outputVariables[outputIndex]);
		printf("\t\t\t],\n");
		printf("\t\t\t\"particleValues\": [\n");
		printf("\t\t\t\t% " SignaloidParticleModifier "f\n", (double) outputVariables[outputIndex]);
		printf("\t\t\t],\n");
		printf("\t\t\t\"meanValues\": [\n");
		printf("\t\t\t\t% " SignaloidParticleModifier "f\n", UxHwDoubleNthMoment(outputVariables[outputIndex], 1));
		printf("\t\t\t],\n");
		printf("\t\t\t\"stdDevValues\": [\n");
		printf("\t\t\t\t% " SignaloidParticleModifier "f\n", sqrt(UxHwDoubleNthMoment(outputVariables[outputIndex], 2)));
		printf("\t\t\t]\n");
		printf("\t\t}");

		if (outputIndex + 1 < outputIndexHigh)
		{
			printf(",");
		}
		printf("\n");
	}

	printf("\t]\n");
	printf("}\n");

	return;
}
