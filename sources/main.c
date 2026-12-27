#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "experiment.h"
#include "inout.h"


static void printUsage(FILE* stream)
{
	fprintf(stream,
		"Usage:\n"
		"  DyD2 [--config FILE] [--output FOLDER] [--scenario NUMBER]\n"
		"  DyD2 [--config FILE] [--output FOLDER] --train FILE --test FILE [--labels FILE]\n"
		"\n"
		"  --config FILE      settings of the algorithm (default: the ones of config/simulation.conf)\n"
		"  --output FOLDER    existing folder where the logs and the maps are written (default: DyD2_logs)\n"
		"  --scenario NUMBER  data sets to use (default: 0)\n");
	for (int i = 0; i < SCENARIONUMBER; i++)
	{
		fprintf(stream, "                       %i: %s\n", i, scenarios[i].description);
	}
	fprintf(stream,
		"  --train FILE       train set, with normal observations only\n"
		"  --test FILE        test set\n"
		"  --labels FILE      labels of the test set, to get the confusion matrix\n"
		"  --help             print this message\n");
}


static int usageError(const char message[], const char argument[])
{
	fprintf(stderr, "ERROR: %s %s\n\n", message, argument);
	printUsage(stderr);
	return EXIT_FAILURE;
}


int main(int argc, char* argv[])
{
	const char* configFile = NULL;
	const char* outputFolder = "DyD2_logs";
	const char* scenarioText = NULL;
	const char* trainFile = NULL;
	const char* testFile = NULL;
	const char* labelFile = NULL;
	const char** option;
	struct dyd2Config config = dyd2DefaultConfig();
	struct summary result;
	int scenarioID = 0;
	bool isDone;

	for (int i = 1; i < argc; i++)
	{
		if (strcmp(argv[i], "--help") == 0)
		{
			printUsage(stdout);
			return EXIT_SUCCESS;
		}
		option = strcmp(argv[i], "--config") == 0 ? &configFile
			: strcmp(argv[i], "--output") == 0 ? &outputFolder
			: strcmp(argv[i], "--scenario") == 0 ? &scenarioText
			: strcmp(argv[i], "--train") == 0 ? &trainFile
			: strcmp(argv[i], "--test") == 0 ? &testFile
			: strcmp(argv[i], "--labels") == 0 ? &labelFile
			: NULL;
		if (option == NULL)
		{
			return usageError("unknown option", argv[i]);
		}
		if (i + 1 >= argc)
		{
			return usageError("a value is missing after", argv[i]);
		}
		i++;
		*option = argv[i];
	}

	if ((trainFile == NULL) != (testFile == NULL))
	{
		return usageError("--train and --test", "must be used together");
	}
	if (labelFile != NULL && testFile == NULL)
	{
		return usageError("--labels", "needs --train and --test");
	}
	if (scenarioText != NULL)
	{
		if (trainFile != NULL)
		{
			return usageError("--scenario", "cannot be used with --train and --test");
		}
		if (strlen(scenarioText) != 1 || scenarioText[0] < '0' || scenarioText[0] >= '0' + SCENARIONUMBER)
		{
			return usageError("unknown scenario", scenarioText);
		}
		scenarioID = scenarioText[0] - '0';
	}
	if (configFile != NULL && loadConfig(&config, configFile) != 0)
	{
		return EXIT_FAILURE;
	}

	if (trainFile != NULL)
	{
		isDone = runSingle(&config, trainFile, testFile, labelFile, outputFolder, &result);
	}
	else
	{
		isDone = runScenario(&config, &scenarios[scenarioID], outputFolder, &result);
	}
	if (!isDone)
	{
		return EXIT_FAILURE;
	}
	printSummary(&config, &result);
	return EXIT_SUCCESS;
}
