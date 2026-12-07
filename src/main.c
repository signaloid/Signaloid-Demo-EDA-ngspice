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
#include <stdbool.h>
#include <time.h>
#include <stdint.h>
#include <uxhw.h>
#include "utilities.h"
#include "kernel.h"
#include "common.h"

int
main(int argc, char *  argv[])
{
	CommandLineArguments        arguments;
	const char *                outputVariableNames[kSweepOutputCount];
	const char *                outputVariableDescriptions[kSweepOutputCount];
	kOutputVariableTypeIndex    outputVariableTypes[kSweepOutputCount];
	/*
	 *	SIGNALOID TRACE POINT. `signaloid.yaml` names the DECLARATION line
	 *	below, not a use site, because that is what the uncertainty pass
	 *	resolves a trace against. Point it at a use site and the tracing
	 *	database comes back empty with no error. Keep the two in step.
	 */
	uncertain double    outputVariables[kSweepOutputCount]  = { 0 };
	double *            monteCarloOutputSamples             = NULL;
	size_t              outputIndexLow;
	size_t              outputIndexHigh;
	clock_t             start                   = 0;
	clock_t             end                     = 0;
	double              cpuTimeUsedInSeconds    = 0.0;
	const char *        runDescription          = "ngspice transistor circuits under a propagate sweep";

	for (size_t outputIndex = 0; outputIndex < (size_t) kSweepOutputCount; outputIndex++)
	{
		outputVariableNames[outputIndex]        = kSweepOutputs[outputIndex].variableName;
		outputVariableDescriptions[outputIndex] = kSweepOutputs[outputIndex].variableDescription;
		outputVariableTypes[outputIndex]        = kOutputVariableTypeDistribution;
	}

	if (getCommandLineArguments(argc, argv, &arguments) != kCommonConstantReturnTypeSuccess)
	{
		return EXIT_FAILURE;
	}

	determineIndexRangeOfSelectedOutputs(&arguments.common, kSweepOutputCount, &outputIndexLow, &outputIndexHigh);

	if (sweepInitialise(&arguments.kernelParameters) != kCommonConstantReturnTypeSuccess)
	{
		return EXIT_FAILURE;
	}

	/*
	 *	`-X <shifts>` runs the selected deck at given shift values instead
	 *	of drawing them, one shift per `.param process_shift` line, and `-X -`
	 *	reads one such point per line from standard input.
	 */
	if (arguments.kernelParameters.evaluateAtArgument != NULL)
	{
		CommonConstantReturnType result;

		start   = clock();
		result  = sweepEvaluateAtPoints(&arguments.kernelParameters, outputIndexLow);
		end     = clock();

		if (arguments.common.isTimingEnabled)
		{
			fprintf(stderr, "CPU time used: %lf seconds\n", ((double) (end - start)) / CLOCKS_PER_SEC);
		}

		if (arguments.kernelParameters.isLiveDistributionEnabled)
		{
			sweepReportLiveDistribution();
		}

		sweepFinish();

		return (result == kCommonConstantReturnTypeSuccess) ? EXIT_SUCCESS : EXIT_FAILURE;
	}

	if (arguments.common.isMonteCarloMode)
	{
		monteCarloOutputSamples = (double *) checkedMalloc(
			arguments.common.numberOfMonteCarloIterations * sizeof(double),
			__FILE__,
			__LINE__
		);
	}

	if (arguments.common.isTimingEnabled)
	{
		start = clock();
	}

	/*
	 *	Dispatch to the mode-specific kernel. The Monte Carlo loop lives
	 *	inside `calculateOutputMonteCarlo`. UxHw mode evaluates each
	 *	selected output once inside `calculateOutputUxHw`.
	 */
	for (size_t outputIndex = outputIndexLow; outputIndex < outputIndexHigh; outputIndex++)
	{
		if (arguments.common.isMonteCarloMode)
		{
			if (calculateOutputMonteCarlo(
					&arguments.kernelParameters,
					outputIndex,
					arguments.common.numberOfMonteCarloIterations,
					monteCarloOutputSamples
			    ) != kCommonConstantReturnTypeSuccess)
			{
				return EXIT_FAILURE;
			}

			outputVariables[outputIndex] = calculateMeanAndVarianceOfDoubleSamples(
				monteCarloOutputSamples,
				arguments.common.numberOfMonteCarloIterations
			).mean;
		}
		else if (calculateOutputUxHw(&arguments.kernelParameters, outputIndex, outputVariables) != kCommonConstantReturnTypeSuccess)
		{
			return EXIT_FAILURE;
		}
	}

	if (arguments.common.isTimingEnabled)
	{
		end = clock();
		cpuTimeUsedInSeconds = ((double) (end - start)) / CLOCKS_PER_SEC;
	}

	/*
	 *	The common printers take plain `double *`, so with the uncertain
	 *	type modifier on, as `src/config.mk` sets it, they would see only each
	 *	output's particle. The UxHw-mode printers take the outputs as
	 *	`uncertain` and keep their distributions.
	 */
	if (arguments.common.isMonteCarloMode && arguments.common.isOutputJSONMode)
	{
		printJSONFormattedOutput(
			&arguments.common,
			monteCarloOutputSamples,
			(double *) outputVariables,
			outputVariableDescriptions,
			kSweepOutputCount,
			runDescription,
			outputVariableTypes
		);
	}
	else if (arguments.common.isMonteCarloMode)
	{
		printHumanConsumableOutput(
			&arguments.common,
			kSweepOutputCount,
			(double *) outputVariables,
			outputVariableNames,
			outputVariableDescriptions,
			monteCarloOutputSamples,
			outputVariableTypes
		);
	}
	else if (arguments.common.isOutputJSONMode)
	{
		printJSONFormattedOutputUxHw(
			&arguments.common,
			kSweepOutputCount,
			outputVariables,
			outputVariableDescriptions,
			runDescription
		);
	}
	else
	{
		printHumanConsumableOutputUxHw(
			&arguments.common,
			kSweepOutputCount,
			outputVariables,
			outputVariableDescriptions
		);
	}

	if (arguments.common.isTimingEnabled)
	{
		printf("\nCPU time used: %lf seconds\n", cpuTimeUsedInSeconds);
	}

	/*
	 *	`-v` prints each selected output's whole distribution, which the
	 *	JSON and plain outputs do not: its Ux string, and its quantiles at
	 *	0.5 to 99.5 percent in steps of 1 percent. A Wasserstein distance
	 *	to a Monte Carlo reference needs one of the two. Natively both are
	 *	the single sample.
	 */
	if (arguments.common.isVerbose && !arguments.common.isMonteCarloMode)
	{
		for (size_t outputIndex = outputIndexLow; outputIndex < outputIndexHigh; outputIndex++)
		{
			/*
			 *	With the uncertain type modifier on, %lf prints the particle value
			 *	only: SignaloidUncertainModifier asks for the Ux string.
			 */
			printf("uxString[%zu] = %" SignaloidUncertainModifier "lf\n", outputIndex, outputVariables[outputIndex]);

			for (size_t percentile = 0; percentile < 100; percentile++)
			{
				const double probability = (percentile + 0.5) / 100.0;

				printf(
					"quantile[%zu] %.3f %.9" SignaloidParticleModifier "g\n",
					outputIndex,
					probability,
					UxHwDoubleQuantile(outputVariables[outputIndex], probability)
				);
			}
		}
	}

	if (arguments.common.isMonteCarloMode)
	{
		saveMonteCarloDoubleDataToDataDotOutFile(
			monteCarloOutputSamples,
			(uint64_t) (cpuTimeUsedInSeconds * 1000000),
			arguments.common.numberOfMonteCarloIterations
		);
		free(monteCarloOutputSamples);
	}

	sweepFinish();

#ifdef NO_OS_AVAILABLE
	returnZeroNoOS();
#endif

	return EXIT_SUCCESS;
}
