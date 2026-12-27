/*
Compare the detection codes of DyD² to the reference files of tests/reference, on all the provided data sets.
Any change in the behaviour of the detector is therefore visible, with the first observation concerned.
Usage: test_reference NAME OUTPUTFOLDER [record]
With "record", the reference file is replaced instead of being compared. Only use it after a wanted change of behaviour.

The reference files were recorded with the original version of the program (commit 4efabea), before any correction.
The only exception is heavy_ion_tuned, which was recorded again after two corrections that change some detections:
- the original version saved the trained maps with 6 decimals and loaded them again before each detection;
- its square root was not always rounded to the closest float.

Format: for each pair of train and test sets, "pair TRAIN TEST OBSERVATIONS", then one line each time a code changes:
"iteration outerCode innerCode reset".
*/

#include <stdlib.h>
#include <string.h>
#include "test.h"
#include "experiment.h"
#include "inout.h"

struct reference {
	const char* name;
	int scenarioID;
	const char* configFile;
	int confusion[4]; //TP / FP / FN / TN
};

static const struct reference references[] = {
	{ "heavy_ion_default", 0, "config/simulation.conf", { 1148, 1270, 0, 94544 } },
	{ "heavy_ion_tuned", 0, "config/heavy_ion.conf", { 1148, 19375, 0, 76439 } },
	{ "destructive", 1, "config/simulation.conf", { 1348, 36, 0, 6616 } },
	{ "small", 2, "config/simulation.conf", { 850, 53, 492, 6605 } },
	{ "dynamic_destructive", 3, "config/simulation.conf", { 3368, 1681, 0, 34951 } },
	{ "dynamic_small", 4, "config/simulation.conf", { 3912, 2566, 124, 33398 } }
};


//Writes a line in the reference file, or compares it to the next one. Returns false if they are different
static bool processLine(FILE* pFile, const char found[], bool isRecording)
{
	char line[100] = "end of file\n";

	if (isRecording)
	{
		return fputs(found, pFile) >= 0;
	}
	if (fgets(line, sizeof(line), pFile) == NULL || strcmp(line, found) != 0)
	{
		printf("first difference (iteration, outer code, inner code, reset)\n  reference: %s  found:     %s", line, found);
		return false;
	}
	return true;
}


//Processes the log of the last detection. Stops at the first difference
static bool processPair(FILE* pFile, int trainIt, int testIt, int size, bool isRecording)
{
	char line[100];
	const float* codes;
	const float* previous = NULL;

	snprintf(line, sizeof(line), "pair %i %i %i\n", trainIt, testIt, size);
	if (!processLine(pFile, line, isRecording))
	{
		return false;
	}
	for (int i = 0; i < size; i++)
	{
		codes = detectionLog()[i];
		if (previous == NULL || memcmp(&codes[2], &previous[2], 3 * sizeof(float)) != 0)
		{
			snprintf(line, sizeof(line), "%i %i %i %i\n", i, (int)codes[2], (int)codes[3], (int)codes[4]);
			if (!processLine(pFile, line, isRecording))
			{
				printf("in train %i, test %i\n", trainIt, testIt);
				return false;
			}
		}
		previous = codes;
	}
	return true;
}


static void testReference(const struct reference* reference, const char outputFolder[], bool isRecording)
{
	static struct map outerMap, innerMap, outerLoaded, innerLoaded;
	const struct scenario* scenario = &scenarios[reference->scenarioID];
	struct dyd2Config config;
	struct summary result = { 0 };
	char path[MAXPATHLENGTH], trainFile[MAXPATHLENGTH], testFile[MAXPATHLENGTH], labelFile[MAXPATHLENGTH];
	int previousNumber = 0;
	FILE* pFile;

	snprintf(path, sizeof(path), "tests/reference/%s.txt", reference->name);
	pFile = fopen(path, isRecording ? "w" : "r");
	CHECK(pFile != NULL);
	CHECK(loadConfig(&config, reference->configFile) == 0);
	if (failureNumber > 0)
	{
		return;
	}

	for (int trainIt = 1; trainIt <= scenario->trainNumber; trainIt++)
	{
		snprintf(trainFile, sizeof(trainFile), "%s%i/normalCurrent.txt", scenario->trainFolder, trainIt);
		CHECK(trainOnFile(&config, trainFile, &outerMap, &innerMap));

		//The detection uses maps that were saved then loaded, to check that nothing is lost
		snprintf(path, sizeof(path), "%s/%s_map.txt", outputFolder, reference->name);
		CHECK(saveMap(&outerMap, path) == 0 && loadMap(&outerLoaded, path) == 0);
		CHECK(saveMap(&innerMap, path) == 0 && loadMap(&innerLoaded, path) == 0);

		for (int testIt = 1; testIt <= scenario->testNumber; testIt++)
		{
			snprintf(testFile, sizeof(testFile), "%s%i/dataSet.txt", scenario->testFolder, testIt);
			snprintf(labelFile, sizeof(labelFile), "%s%i/statusData.txt", scenario->testFolder, testIt);
			CHECK(detectOnFile(&config, &outerLoaded, &innerLoaded, trainFile, testFile, labelFile, NULL, scenario->doAnomalyRemoval, &result));
			CHECK(processPair(pFile, trainIt, testIt, result.observationNumber - previousNumber, isRecording));
			previousNumber = result.observationNumber;
			if (failureNumber > 0)
			{
				fclose(pFile);
				return;
			}
		}
	}
	CHECK(isRecording || fgetc(pFile) == EOF);
	fclose(pFile);

	CHECK(result.invalidNumber == 0);
	CHECK(memcmp(result.confusion, reference->confusion, sizeof(result.confusion)) == 0);
	printf("%s: TP / FP / FN / TN = %i / %i / %i / %i\n", reference->name, result.confusion[0], result.confusion[1], result.confusion[2], result.confusion[3]);
}


int main(int argc, char* argv[])
{
	bool isRecording = argc == 4 && strcmp(argv[3], "record") == 0;

	if (argc != 3 && !isRecording)
	{
		printf("Usage: test_reference NAME OUTPUTFOLDER [record]\n");
		return EXIT_FAILURE;
	}
	for (size_t i = 0; i < sizeof(references) / sizeof(references[0]); i++)
	{
		if (strcmp(references[i].name, argv[1]) == 0)
		{
			testReference(&references[i], argv[2], isRecording);
			return testOutcome(argv[1]);
		}
	}
	printf("unknown reference %s\n", argv[1]);
	return EXIT_FAILURE;
}
