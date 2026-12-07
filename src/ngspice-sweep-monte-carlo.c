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

#include <uxhw.h>
#include "ngspice-sweep-monte-carlo.h"

void
sweepOutputMonteCarlo(
	size_t      numberOfMonteCarloIterations,
	double *    monteCarloOutputSamples)
{
	const size_t    sourceCount = sweepSourceCount();

	for (size_t iterationCount = 0; iterationCount < numberOfMonteCarloIterations; iterationCount++)
	{
		double  shift[kSweepMaxSources];
		double  output[1] = { 0.0 };

		/*
		 *	Natively, `UxHwDoubleGaussDist` draws one sample from the
		 *	compatibility library's random number generator. The cast
		 *	keeps the Signaloid build, where the call returns a
		 *	distribution, from warning about the conversion.
		 */
		for (size_t sourceIndex = 0; sourceIndex < sourceCount; sourceIndex++)
		{
			shift[sourceIndex] = (double) UxHwDoubleGaussDist(0.0, 1.0);
		}

		sweepOneRealisation(sweepContext(), shift, sourceCount, output, 1);
		monteCarloOutputSamples[iterationCount] = output[0];
	}

	return;
}
