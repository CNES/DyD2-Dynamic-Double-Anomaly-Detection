#include <stdlib.h>
#include "experiment.h"

#define WHICHDATASET 0 //Index in the scenarios array, see experiment.c


int main(void)
{
	struct dyd2Config config = dyd2DefaultConfig();
	struct summary result;

	if (!runScenario(&config, &scenarios[WHICHDATASET], "DyD2_logs", &result))
	{
		return EXIT_FAILURE;
	}
	printSummary(&config, &result);
	return EXIT_SUCCESS;
}
