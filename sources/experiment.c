#include "experiment.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "DyD2.h"
#include "inout.h"


const struct scenario scenarios[SCENARIONUMBER] = {
	{ "experimental heavy ion data sets with destructive anomalies", "datas/trainSet/heavyIon/datas", 2, "datas/testSet/heavyIon/datas", 3, false },
	{ "simulated stationary destructive anomalies", "datas/trainSet/simulation/datas", 2, "datas/testSet/destructiveAnomalies/datas", 4, false },
	{ "simulated stationary non-destructive anomalies", "datas/trainSet/simulation/datas", 2, "datas/testSet/smallAnomalies/datas", 4, true },
	{ "simulated dynamic destructive anomalies", "datas/trainSet/simulation/datas", 2, "datas/testSet/dynamicDestructiveAnomalies/datas", 2, false },
	{ "simulated dynamic non-destructive anomalies", "datas/trainSet/simulation/datas", 2, "datas/testSet/dynamicSmallAnomalies/datas", 2, true }
};

//Buffers holding whole data sets and logs. Static because they are too large for the stack
static float fileData[FILESIZEMAX][ROWNUMBER]; //Data file content: [date, observation]
static float trainingData[FILESIZEMAX][OUTERFEATURENUMBER]; //Observations of the training set
static float labelData[FILESIZEMAX][LABELNUMBERDYD2]; //Label file content
static float logSave[FILESIZEMAX][LOGROWDYD2]; //See LOGROWDYD2
static bool faultPredictions[FILESIZEMAX];
static bool faultLabels[FILESIZEMAX];


float (*detectionLog(void))[LOGROWDYD2]
{
	return logSave;
}


//Builds the path of a file in a folder. Returns false if it is too long
static bool buildPath(char path[MAXPATHLENGTH], const char folder[], const char fileName[])
{
	size_t length = strlen(folder);
	const char* separator = (length == 0 || folder[length - 1] == '/' || folder[length - 1] == '\\') ? "" : "/";
	int written = snprintf(path, MAXPATHLENGTH, "%s%s%s", folder, separator, fileName);

	if (written < 0 || written >= MAXPATHLENGTH)
	{
		fprintf(stderr, "ERROR: the path of folder %s is too long\n", folder);
		return false;
	}
	return true;
}


//Builds the path of a file of a scenario, for example "datas/testSet/heavyIon/datas" + 1 + "dataSet.txt"
static bool buildScenarioPath(char path[MAXPATHLENGTH], const char folder[], int number, const char fileName[])
{
	int written = snprintf(path, MAXPATHLENGTH, "%s%i/%s", folder, number, fileName);

	if (written < 0 || written >= MAXPATHLENGTH)
	{
		fprintf(stderr, "ERROR: the path of folder %s is too long\n", folder);
		return false;
	}
	return true;
}


//Reads a data file in fileData. Returns the number of observations, or a value <= 0 in case of error
static int readDataFile(const char fileName[])
{
	int size = readTable(fileName, &fileData[0][0], FILESIZEMAX, ROWNUMBER, SKIPPINGLINE);
	if (size == 0)
	{
		fprintf(stderr, "ERROR: file %s contains no data\n", fileName);
	}
	return size;
}


bool trainOnFile(const struct dyd2Config* config, const char trainFile[], struct map* outerMap, struct map* innerMap)
{
	enum dyd2Status status;
	int trainingSize = readDataFile(trainFile);

	if (trainingSize <= 0)
	{
		return false;
	}
	for (int i = 0; i < trainingSize; i++)
	{
		for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
		{
			trainingData[i][feat] = fileData[i][feat + FEATUREROW];
		}
	}
	status = training(config, trainingData, trainingSize, outerMap, innerMap);
	if (status != DYD2_OK)
	{
		fprintf(stderr, "ERROR: training on file %s failed: %s\n", trainFile, dyd2StatusText(status));
		return false;
	}
	return true;
}


//Reads a label file in labelData, and checks that there is one label per observation
static bool readLabelFile(const char fileName[], int expectedSize)
{
	int size = readTable(fileName, &labelData[0][0], FILESIZEMAX, LABELNUMBERDYD2, SKIPPINGLINE);

	if (size < 0)
	{
		return false;
	}
	if (size != expectedSize)
	{
		fprintf(stderr, "ERROR: file %s has %i labels for %i observations\n", fileName, size, expectedSize);
		return false;
	}
	for (int i = 0; i < size; i++)
	{
		if (!isfinite(labelData[i][LABELROW]))
		{
			fprintf(stderr, "ERROR: file %s, line %i: the label is missing\n", fileName, i + 1 + SKIPPINGLINE);
			return false;
		}
	}
	return true;
}


//Value of the first outer feature, scaled as in the detector
static float scaledValue(const struct map* outerMap, int iteration)
{
	float value = fileData[iteration][FEATUREROW];
	scale(&value, outerMap->trainMinMax[0], outerMap->trainMinMax[1], 1);
	return value;
}


static FILE* openLog(const char path[])
{
	FILE* pFile = fopen(path, "w");
	if (pFile == NULL)
	{
		fprintf(stderr, "ERROR: cannot create file %s. Check that the folder exists\n", path);
	}
	return pFile;
}


static bool closeLog(FILE* pFile, const char path[])
{
	bool isWritten = !ferror(pFile);
	if (fclose(pFile) != 0 || !isWritten)
	{
		fprintf(stderr, "ERROR: cannot write file %s\n", path);
		return false;
	}
	return true;
}


//Writes one line per observation. Only working for a single outer feature
static bool saveLog(const char outputFolder[], const struct dyd2State* state, const char trainFile[], const char testFile[], int size)
{
	const struct dyd2Config* config = &state->config;
	char path[MAXPATHLENGTH];
	FILE* pFile;

	if (!buildPath(path, outputFolder, "logDyD2.txt") || (pFile = openLog(path)) == NULL)
	{
		return false;
	}
	fprintf(pFile, "Log of Dyd2\n");
	fprintf(pFile, "Training on train set: %s\n", trainFile);
	fprintf(pFile, "Testing on test set: %s\n", testFile);
	fprintf(pFile, "Window size: %i\n", config->windowSize);
	fprintf(pFile, "UCL size rupture: %f\n", config->uClSizeRupture);
	fprintf(pFile, "UCL size outer: %f\n", config->uClSizeOuter);
	fprintf(pFile, "UCL size inner: %f\n", config->uClSizeInner);
	fprintf(pFile, "feature number: %i\n", config->innerFeatureNumber);
	fprintf(pFile, "age threshold raw uCl: %i\n", config->outerDensityThreshold);
	fprintf(pFile, "age threshold precise uCl: %i\n", config->innerDensityThreshold);
	fprintf(pFile, "score threshold: %f\n", 0.0); //Christoffel update, not implemented. Kept so that the header has always the same length
	fprintf(pFile, "age penalty: %f\n", config->agePenalty);
	fprintf(pFile, "Iteration,Time(s),Value,Scaled_value,Code_Outer,Code_Inner,Reset_State\n");
	for (int i = 0; i < size; i++)
	{
		fprintf(pFile, "%f,%f,%f,%f,%f,%f,%f\n", logSave[i][0], logSave[i][1], fileData[i][FEATUREROW], scaledValue(&state->outerMap, i), logSave[i][2], logSave[i][3], logSave[i][4]);
	}
	return closeLog(pFile, path);
}


//Writes one line per anomaly, when it is detected
static bool saveFaultLog(const char outputFolder[], const struct dyd2State* state, const signed char newAnomaly[], int size)
{
	char path[MAXPATHLENGTH];
	FILE* pFile;

	if (!buildPath(path, outputFolder, "faultLogDyD2.txt") || (pFile = openLog(path)) == NULL)
	{
		return false;
	}
	fprintf(pFile, "Fault log of Dyd2\n");
	fprintf(pFile, "Iteration,Time(s),Value,Code\n");
	for (int i = 0; i < size; i++)
	{
		if (newAnomaly[i] != 0)
		{
			fprintf(pFile, "%f,%f,%f,%f\n", logSave[i][0], logSave[i][1], scaledValue(&state->outerMap, i), (float)newAnomaly[i]);
		}
	}
	return closeLog(pFile, path);
}


static bool saveMaps(const char outputFolder[], const struct map* outerMap, const char outerName[], const struct map* innerMap, const char innerName[])
{
	char outerPath[MAXPATHLENGTH], innerPath[MAXPATHLENGTH];

	return buildPath(outerPath, outputFolder, outerName) && buildPath(innerPath, outputFolder, innerName)
		&& saveMap(outerMap, outerPath) == 0 && saveMap(innerMap, innerPath) == 0;
}


bool detectOnFile(const struct dyd2Config* config, const struct map* outerMap, const struct map* innerMap, const char trainFile[], const char testFile[], const char labelFile[], const char outputFolder[], bool doAnomalyRemoval, struct summary* result)
{
	static struct dyd2State detector; //Static because it is too large for the stack
	static signed char newAnomaly[FILESIZEMAX];
	enum dyd2Status status;
	struct dyd2Result step;
	clock_t startTime;
	float label = 0;
	int firstInvalid = -1, invalidNumber = 0;
	int testSize = readDataFile(testFile);

	if (testSize <= 0 || (labelFile != NULL && !readLabelFile(labelFile, testSize)))
	{
		return false;
	}
	if (labelFile == NULL && (config->resetPolicy == RESET_LABEL || config->resetPolicy == RESET_LABEL_AND_OUTER_MAP))
	{
		fprintf(stderr, "ERROR: this reset_policy needs a label file\n");
		return false;
	}
	status = dyd2Init(&detector, config, outerMap, innerMap);
	if (status != DYD2_OK)
	{
		fprintf(stderr, "ERROR: the detector cannot start: %s\n", dyd2StatusText(status));
		return false;
	}

	startTime = clock();
	for (int i = 0; i < testSize; i++)
	{
		if (labelFile != NULL)
		{
			label = labelData[i][LABELROW];
		}
		step = dyd2Step(&detector, fileData[i][INDEX], &fileData[i][FEATUREROW], label);

		if (!step.isValid)
		{
			firstInvalid = invalidNumber == 0 ? i : firstInvalid;
			invalidNumber++;
		}
		newAnomaly[i] = (signed char)step.newAnomaly;
		result->anomalyNumber += step.newAnomaly != 0;
		logSave[i][0] = i;
		logSave[i][1] = fileData[i][INDEX];
		logSave[i][2] = step.codeOuter;
		logSave[i][3] = step.codeInner;
		logSave[i][4] = step.reset;
	}
	result->detectionTime += (double)(clock() - startTime) / CLOCKS_PER_SEC;
	result->observationNumber += testSize;
	result->invalidNumber += invalidNumber;

	if (invalidNumber > 0)
	{
		fprintf(stderr, "WARNING: file %s: %i invalid observations ignored, the first one at line %i\n", testFile, invalidNumber, firstInvalid + 1 + SKIPPINGLINE);
	}
	if (labelFile != NULL)
	{
		for (int i = 0; i < testSize; i++)
		{
			faultPredictions[i] = logSave[i][2] == -1 || logSave[i][3] == -2;
			faultLabels[i] = labelData[i][LABELROW] == FAULTVALUE;
		}
		confusionMatrix(result->confusion, faultPredictions, faultLabels, testSize, doAnomalyRemoval);
		result->hasLabels = true;
	}
	if (outputFolder != NULL)
	{
		return saveLog(outputFolder, &detector, trainFile, testFile, testSize)
			&& saveFaultLog(outputFolder, &detector, newAnomaly, testSize)
			&& saveMaps(outputFolder, &detector.outerMap, "outerMapPost.txt", &detector.innerMap, "innerMapPost.txt");
	}
	return true;
}


void confusionMatrix(int results[4], const bool isFaultPredicted[], const bool isFaultLabelled[], int size, bool doAnomalyRemoval)
{
	for (int i = 0; i < size; i++)
	{
		if (isFaultPredicted[i] && isFaultLabelled[i]) //TP
		{
			results[0]++;

			//Anomaly removal part: count the remaining consecutive fault labels of this anomaly as TP
			while (doAnomalyRemoval && i + 1 < size && isFaultLabelled[i + 1])
			{
				i++;
				results[0]++;
			}
		}
		else if (isFaultPredicted[i]) //FP
		{
			results[1]++;
		}
		else if (isFaultLabelled[i]) //FN
		{
			results[2]++;
		}
		else //TN
		{
			results[3]++;
		}
	}
}


bool runScenario(const struct dyd2Config* config, const struct scenario* scenario, const char outputFolder[], struct summary* result)
{
	static struct map outerMap, innerMap; //Static because they are too large for the stack (about 110 KB per map)
	char trainFile[MAXPATHLENGTH], testFile[MAXPATHLENGTH], labelFile[MAXPATHLENGTH];

	memset(result, 0, sizeof(*result));
	for (int trainIt = 1; trainIt <= scenario->trainNumber; trainIt++)
	{
		if (!buildScenarioPath(trainFile, scenario->trainFolder, trainIt, "normalCurrent.txt"))
		{
			return false;
		}
		printf("Training %i/%i on file %s\n", trainIt, scenario->trainNumber, trainFile);
		if (!trainOnFile(config, trainFile, &outerMap, &innerMap) || !saveMaps(outputFolder, &outerMap, "outerMap.txt", &innerMap, "innerMap.txt"))
		{
			return false;
		}
		printf("Outer map has %i uClusters, inner map has %i uClusters\n", outerMap.uClNumber, innerMap.uClNumber);

		for (int testIt = 1; testIt <= scenario->testNumber; testIt++)
		{
			if (!buildScenarioPath(testFile, scenario->testFolder, testIt, "dataSet.txt") || !buildScenarioPath(labelFile, scenario->testFolder, testIt, "statusData.txt"))
			{
				return false;
			}
			printf("Testing %i/%i on file %s\n", testIt, scenario->testNumber, testFile);
			if (!detectOnFile(config, &outerMap, &innerMap, trainFile, testFile, labelFile, outputFolder, scenario->doAnomalyRemoval, result))
			{
				return false;
			}
		}
	}
	return true;
}


bool runSingle(const struct dyd2Config* config, const char trainFile[], const char testFile[], const char labelFile[], const char outputFolder[], struct summary* result)
{
	static struct map outerMap, innerMap; //Static because they are too large for the stack (about 110 KB per map)

	memset(result, 0, sizeof(*result));
	return trainOnFile(config, trainFile, &outerMap, &innerMap)
		&& saveMaps(outputFolder, &outerMap, "outerMap.txt", &innerMap, "innerMap.txt")
		&& detectOnFile(config, &outerMap, &innerMap, trainFile, testFile, labelFile, outputFolder, false, result);
}


void printSummary(const struct dyd2Config* config, const struct summary* result)
{
	const int* confusion = result->confusion;
	double toPercent = 100.0 / result->observationNumber;

	printf("\nWindow size: %i\n", config->windowSize);
	printf("UCL size rupture: %f\n", config->uClSizeRupture);
	printf("UCL size outer: %f\n", config->uClSizeOuter);
	printf("UCL size inner: %f\n", config->uClSizeInner);
	printf("Outer feature number: %i\n", OUTERFEATURENUMBER);
	printf("Inner feature number: %i\n", config->innerFeatureNumber);
	printf("Ageing threshold: %f\n", config->ageLimit);
	printf("Ageing penalty: %f\n", config->agePenalty);

	printf("\n%i anomalies were detected in %i observations\n", result->anomalyNumber, result->observationNumber);
	if (result->invalidNumber > 0)
	{
		printf("%i invalid observations were ignored\n", result->invalidNumber);
	}
	if (result->hasLabels)
	{
		printf("Results are (TP / FP / FN / TN): %i / %i / %i / %i\n", confusion[0], confusion[1], confusion[2], confusion[3]);
		printf("Results in %% are: %f%% / %f%% / %f%% / %f%%\n", confusion[0] * toPercent, confusion[1] * toPercent, confusion[2] * toPercent, confusion[3] * toPercent);
	}
	printf("Detection time (s): %f\n", result->detectionTime);
}
