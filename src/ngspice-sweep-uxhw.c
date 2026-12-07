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
#include "ngspice-sweep-uxhw.h"

uncertain double
sweepOutputUxHw(void)
{
	/*
	 *	THE ONLY DISTRIBUTIONAL VALUES IN THE SWEEP. Marking them tells the
	 *	uncertainty pass to instrument these and leave every other double
	 *	alone, which is the whole of ngspice.
	 */
	uncertain double    injectedShift[kSweepMaxSources];
	uncertain double    sweptOutput[1] = { 0.0 };
	const size_t        sourceCount = sweepSourceCount();

	for (size_t sourceIndex = 0; sourceIndex < sourceCount; sourceIndex++)
	{
		injectedShift[sourceIndex] = UxHwDoubleGaussDist(0.0, 1.0);
	}

	UxHwDoublePropagateFunction(
		sweepOneRealisation,
		sweepContext(),
		injectedShift,
		sourceCount,
		sweptOutput,
		1
	);

	return sweptOutput[0];
}
