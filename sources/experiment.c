#include "experiment.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#include "inout.h"


//Buffers of the experiment harness (offlinePhase, onlinePhase, validation, singleRun).
//They hold whole data sets and logs, so they are not needed by the detector itself (see dyd2State).
static float setFromFile[FILESIZEMAX][OUTERFEATURENUMBER + 1]; //Data file content: [time, observation]
static float trainingData[FILESIZEMAX][OUTERFEATURENUMBER]; //Observations of the training set
static float dataSave[FILESIZEMAX][OUTERFEATURENUMBER * 2]; // [raw data, scale raw data]
static float logSave[FILESIZEMAX][LOGROWDYD2]; // [iterationSave, timeSave, outerDetectionStatus, innerdetectionStatus, resetStatus]
static float faultLogSave[FILESIZEMAX][FAULTLOGROWDYD2]; // [faultIteration, faultTime, faultCodeValue]
static float testLabels[FILESIZEMAX][LABELNUMBERDYD2]; //Labels of the test set


//Returns false if there is not exactly one label per observation
static bool checkLabelNumber(char labelFile[], int labelNumber, int testSize)
{
	if (labelNumber != testSize)
	{
		fprintf(stderr, "ERROR: file %s has %i labels for %i observations\n", labelFile, labelNumber, testSize);
		return false;
	}
	return true;
}


bool saveMaps(struct map outerMap, struct map innerMap, char savePath[])
{
	char outerPath[MAXPATHLENGTH] = "";
	char innerPath[MAXPATHLENGTH] = "";

	strcat(outerPath, savePath);
	strcat(outerPath, "outerMap.txt");

	strcat(innerPath, savePath);
	strcat(innerPath, "innerMap.txt");


	printf("\nMap saving\n");
	if (saveMap(&outerMap, outerPath) != 0 || saveMap(&innerMap, innerPath) != 0)
	{
		return false;
	}
	printf("Outer map has %i uClusters\n", outerMap.uClNumber);

	printf("Inner map has %i uClusters\n", innerMap.uClNumber);

	printf("\nMap saving done\n");
	return true;
}


void dataAcquisition(int iteration, float data[][OUTERFEATURENUMBER+1], float dataSave[][OUTERFEATURENUMBER*2], float lastPoint[])
{
	for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
	{
		lastPoint[feat] = data[iteration][feat+1];
		dataSave[iteration][feat] = data[iteration][feat+1];

	}
}


int resultSave(char postMapPath[], char logFolderPath[], int faultIter, float dataSave[][OUTERFEATURENUMBER * 2], int dataSize, float logSave[][5], float faultLogSave[][3], const struct dyd2State* state, float execTime)
{
	char logPath[MAXPATHLENGTH] = "";
	char faultLogPath[MAXPATHLENGTH] = "";
	char postOuterPath[MAXPATHLENGTH] = "";
	char postInnerPath[MAXPATHLENGTH] = "";
	int faultID = 0;
	FILE* logFile, * faultLogFile;

	strcat(logPath, logFolderPath);
	strcat(logPath, "logDyD2.txt");

	strcat(faultLogPath, logFolderPath);
	strcat(faultLogPath, "faultLogDyD2.txt");

	strcat(postOuterPath, postMapPath);
	strcat(postOuterPath, "outerMapPost.txt");

	strcat(postInnerPath, postMapPath);
	strcat(postInnerPath, "innerMapPost.txt");

	//Log init
	logFile = fopen(logPath, "w");
	if (logFile == NULL)
	{
		printf("ERROR resultSave: error opening file %s\n", logPath);
		return 1;
	}
	fprintf(logFile, "Log of Dyd2\n");
	fprintf(logFile, "Training on train set: %s\n", TRAINFILE);
	fprintf(logFile, "Testing on test set: %s\n", TESTFILE);
	fprintf(logFile, "Window size: %i\n", WINDOWSIZE);
	fprintf(logFile, "UCL size rupture: %f\n", UCLSIZERUPT);
	fprintf(logFile, "UCL size outer: %f\n", UCLSIZEOUTER);
	fprintf(logFile, "UCL size inner: %f\n", UCLSIZEINNER);
	fprintf(logFile, "feature number: %i\n", INNERFEATURENUMBER);
	fprintf(logFile, "age threshold raw uCl: %i\n", OUTERDENSITYTHRESHOLD);
	fprintf(logFile, "age threshold precise uCl: %i\n", INNERDENSITYTHRESHOLD);
	fprintf(logFile, "score threshold: %f\n", 0.0); //Christoffel update, not implemented. Kept so that the header has always the same length
	fprintf(logFile, "age penalty: %f\n", AGEPENALTY);
	fprintf(logFile, "Iteration,Time(s),Value,Scaled_value,Code_Outer,Code_Inner,Reset_State\n");
	for (int i = 0; i < dataSize; i++)
	{
		fprintf(logFile, "%f,%f,%f,%f,%f,%f,%f\n", logSave[i][0], logSave[i][1], dataSave[i][0], dataSave[i][1], logSave[i][2], logSave[i][3], logSave[i][4]);

	}
	fclose(logFile);

	//Saving
	printf("\n%i faults were recorded for %i samples", faultIter, dataSize);
	printf("\n%f seconds past", execTime);
	printf("\nSave in progress...\n");

	faultLogFile = fopen(faultLogPath, "w");
	if (faultLogFile == NULL)
	{
		printf("ERROR resultSave: error opening file %s\n", faultLogPath);
		return 1;
	}
	fprintf(faultLogFile, "Fault log of Dyd2\n");
	fprintf(faultLogFile, "Iteration,Time(s),Value,Code\n");
	for (int i = 0; i < faultIter; i++)
	{
		faultID = faultLogSave[i][0];
		fprintf(faultLogFile, "%f,%f,%f,%f\n", faultLogSave[i][0], faultLogSave[i][1], dataSave[faultID][1], faultLogSave[i][2]);
	}
	fclose(faultLogFile);
	
	if (saveMap(&state->outerMap, postOuterPath) != 0 || saveMap(&state->innerMap, postInnerPath) != 0)
	{
		return 1;
	}

	printf("Save complete!\n");
	return 0;

}


//Data set must have time on first row !
bool offlinePhase(char trainingPath[], char mapSavePath[], struct map* outerMap, struct map* innerMap)
{
	int trainingSize;

	trainingSize = readTable(trainingPath, &setFromFile[0][0], FILESIZEMAX, ROWNUMBER, SKIPPINGLINE);
	if (trainingSize <= 0)
	{
		return false;
	}
	for (int i = 0; i < trainingSize; i++)
	{
		for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
		{
			trainingData[i][feat] = setFromFile[i][feat + FEATUREROW];
		}

	}
	printf("\nDyD2 training phase start\n");
	if (!training(trainingData, trainingSize, outerMap, innerMap))
	{
		printf("\nWARNING in offlinePhase: a map is full (%i uClusters), some of the training set is ignored\n", MAXUCLUSTERS);
	}
	printf("\nDyD2 training finished\n");
	//We set outer and inner maps dataNumber to the threhosl so they do not get erased when the online phase starts
	for (int i = 0; i < outerMap->uClNumber; i++)
	{
		if (outerMap->uCl[i].dataNumber < OUTERDENSITYTHRESHOLD)
		{
			outerMap->uCl[i].dataNumber = OUTERDENSITYTHRESHOLD;
		}
	}
	for (int i = 0; i < innerMap->uClNumber; i++)
	{
		if (innerMap->uCl[i].dataNumber < INNERDENSITYTHRESHOLD)
		{
			innerMap->uCl[i].dataNumber = INNERDENSITYTHRESHOLD;
		}
	}

	return saveMaps(*outerMap, *innerMap, mapSavePath);


}


int onlinePhase(struct dyd2State* state, char testPath[], float labels[][LABELNUMBERDYD2], char postMapSavePath[], char logPath[], float* execTime)
{
	int testSize = 0;
	int faultIter = 0;
	float date = 0;
	float label = 0;
	float lastPoint[OUTERFEATURENUMBER] = { 0 };
	float lastPointScaled[OUTERFEATURENUMBER] = { 0 };
	struct dyd2Result result;
	clock_t startTime, endTime;

	startTime = clock();

	//Clear the logs of any previous run (cross-validation calls onlinePhase several times)
	memset(logSave, 0, sizeof(logSave));
	memset(faultLogSave, 0, sizeof(faultLogSave));

	//OPTION1: Test data pre-recorded in a file
	testSize = readTable(testPath, &setFromFile[0][0], FILESIZEMAX, ROWNUMBER, SKIPPINGLINE);
	if (testSize <= 0)
	{
		return -1;
	}

	for (int iteration = 0; iteration < testSize; iteration++)
	{
		date = setFromFile[iteration][INDEX];

		//Getting new data point
		dataAcquisition(iteration, setFromFile, dataSave, lastPoint);

		//Scaled value, for the log file
		for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
		{
			lastPointScaled[feat] = lastPoint[feat];
		}
		scale(lastPointScaled, state->outerMap.trainMinMax[0], state->outerMap.trainMinMax[1], OUTERFEATURENUMBER);
		for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
		{
			dataSave[iteration][feat + OUTERFEATURENUMBER] = lastPointScaled[feat];
		}

		//Detection
		if (labels != NULL)
		{
			label = labels[iteration][LABELROW];
		}
		result = dyd2Step(state, date, lastPoint, label);
		if (!result.isValid)
		{
			printf("\nWARNING in onlinePhase: invalid observation ignored at iteration %i\n", iteration);
		}

		if (result.newAnomaly != 0)
		{
			faultLogSave[faultIter][0] = iteration;
			faultLogSave[faultIter][1] = date;
			faultLogSave[faultIter][2] = result.newAnomaly;
			faultIter++;
		}

		//Log file update
		logSave[iteration][0] = iteration;
		logSave[iteration][1] = date;
		logSave[iteration][2] = result.codeOuter;
		logSave[iteration][3] = result.codeInner;
		logSave[iteration][4] = result.reset ? 1 : 0;
	}

	//Result save
	endTime = clock();
	*execTime = (float)(endTime - startTime) / CLOCKS_PER_SEC;
	if (resultSave(postMapSavePath, logPath, faultIter, dataSave, testSize, logSave, faultLogSave, state, *execTime) != 0)
	{
		return -1;
	}

	return testSize;

}


void confusionMatrix(int results[4], float logData[][LOGROWDYD2], float testLabels[][LABELNUMBERDYD2], int trueLabelRow, int faultValue, int size, bool doAnomalyRemoval)
{
	// TP/FP/FN/TN
	bool isFaultPrediction = false;
	bool isFaultLabel = false;

	for (int i = 0; i < size; i++)
	{
		if (logData[i][2] == -1 || logData[i][3] == -2)
		{
			isFaultPrediction = true;
		}
		else
		{
			isFaultPrediction = false;
		}
		
		if (testLabels[i][trueLabelRow] == faultValue)
		{
			isFaultLabel = true;
		}
		else
		{
			isFaultLabel = false;
		}

		//TP
		if (isFaultPrediction == true && isFaultLabel == true) 
		{
			results[0]++;

			//Anomaly removal part: count the remaining consecutive fault labels of this anomaly as TP
			if (doAnomalyRemoval)
			{
				while (i + 1 < size && testLabels[i + 1][trueLabelRow] == faultValue)
				{
					i++;
					results[0]++;
				}
			}
			continue; //This observation is fully counted, do not evaluate it again below
		}
		
		
		//FP
		if (isFaultPrediction == true && isFaultLabel == false)
		{
			results[1]++;
		}

		//FN
		if (isFaultPrediction == false && isFaultLabel == true)
		{
			results[2]++;
		}

		//TN
		if (isFaultPrediction == false && isFaultLabel == false)
		{
			results[3]++;
		}
		
	}
}


void printResults(int results[4], float time[], char trainSet[], char testSet[], char labelSet[], int testIter)
{
	float resultsPercent[4] = { 0,0,0,0 };
	float sum = 0;
	float meanTime = 0;
	float totalTime = 0;


	printf("\n\nTraining on train set: %s\n", trainSet);
	printf("Testing on test set: %s\n", testSet);
	printf("Label file: %s\n", labelSet);
	printf("Window size: %i\n", WINDOWSIZE);
	printf("UCL size rupture: %f\n", UCLSIZERUPT);
	printf("UCL size outer: %f\n", UCLSIZEOUTER);
	printf("UCL size inner: %f\n", UCLSIZEINNER);
	printf("Outer feature number: %i\n", OUTERFEATURENUMBER);
	printf("Inner feature number: %i\n", INNERFEATURENUMBER);
	printf("Ageing threshold: %f\n", AGELIMIT);
	printf("Ageing penalty: %f\n", AGEPENALTY);
	printf("\nResults are (TP / FP / FN / TN): %i / %i / %i / %i\n", results[0], results[1], results[2], results[3]);
	sum = results[0] + results[1] + results[2] + results[3];
	resultsPercent[0] = (results[0] / sum) * 100.0;
	resultsPercent[1] = (results[1] / sum) * 100.0;
	resultsPercent[2] = (results[2] / sum) * 100.0;
	resultsPercent[3] = (results[3] / sum) * 100.0;
	printf("Results in %% are: %f%% / %f%% / %f%% / %f%%\n", resultsPercent[0], resultsPercent[1], resultsPercent[2], resultsPercent[3]);
	
	if (time[0] != -1) //Put time[0] parameter at -1 to not print
	{
		for (int i = 0; i < testIter; i++)
		{
			meanTime += time[i];
			totalTime += time[i];
		}
		meanTime = meanTime / testIter;
		printf("\nMean time (s): %f\n", meanTime);
		printf("Total time (s): %f\n\n", totalTime);
	}
	
	

}


bool validation(char trainFolder[], int trainIteration, char testFolder[], int testIteration, bool doAnomalyRemoval)
{
	//File parameters
	
	char trainFileName[] = "/normalCurrent.txt";
	char testFileName[] = "/dataSet.txt";
	char labelFileName[] = "/statusData.txt";
	char trainFile[500];
	char testFile[500];
	char labelFile[500];
	char trainNumber[10];
	char testNumber[10];
	char outerPath[500] = "";
	char innerPath[500] = "";

	//Trained maps and detector. Static because they are too large for the stack (about 110 KB per map)
	static struct map outerMap, innerMap;
	static struct dyd2State detector;

	//Results parameters
	int confMatrix[4] = { 0,0,0,0 };
	int testSize = 0;
	int labelNumber = 0;
	float execTime[100] = { -1 };

	//Map path initisalisation
	strcat(outerPath, MAPPATH);
	strcat(outerPath, "outerMap.txt");
	strcat(innerPath, MAPPATH);
	strcat(innerPath, "innerMap.txt");


	for (int trainingIt = 1; trainingIt <= trainIteration; trainingIt++)
	{
		//training folder name intialisation
		strcpy(trainFile, trainFolder); //C:training/datas
		sprintf(trainNumber, "%i", trainingIt);
		strcat(trainFile, trainNumber); //C:training/datas5

		strcat(trainFile, trainFileName); //C:training/datas5/normalData.txt
		printf("\nTraining %i/%i on file %s\n", trainingIt, trainIteration, trainFile);

		//Training
		if (!offlinePhase(trainFile, MAPPATH, &outerMap, &innerMap))
		{
			return false;
		}

		for (int testIt = 1; testIt <= testIteration; testIt++)
		{
			//Loading trained map
			if (loadMap(&outerMap, outerPath) != 0 || loadMap(&innerMap, innerPath) != 0)
			{
				return false;
			}

			//Testing folder name initialisation
			strcpy(testFile, testFolder); //C:test/datas
			sprintf(testNumber, "%i", testIt);
			strcat(testFile, testNumber); //C:test/datas5
			strcpy(labelFile, testFile);
			strcat(testFile, testFileName); //C:test/datas5/dataSet.txt
			strcat(labelFile, labelFileName); //C:test/datas5/status.txt

			printf("Testing %i/%i on file %s\n", testIt, testIteration, testFile);


			//Testing
			labelNumber = readTable(labelFile, &testLabels[0][0], FILESIZEMAX, LABELNUMBERDYD2, LABELSKIPPINGLINE);
			dyd2Init(&detector, &outerMap, &innerMap);
			testSize = onlinePhase(&detector, testFile, testLabels, POSTMAPPATH, LOGPATH, &execTime[testIt-1]);
			if (testSize < 0 || !checkLabelNumber(labelFile, labelNumber, testSize))
			{
				return false;
			}
			confusionMatrix(confMatrix, logSave, testLabels, LABELROW, FAULTVALUE, testSize, doAnomalyRemoval);
		}


	}
	printResults(confMatrix, execTime, trainFolder, testFolder, labelFileName, testIteration);
	return true;
}


bool singleRun(char trainFile[], char testFile[], char labelFile[])
{
	//Trained maps and detector. Static because they are too large for the stack (about 110 KB per map)
	static struct map outerMap, innerMap;
	static struct dyd2State detector;
	int confMatrix[4] = { 0,0,0,0 };
	int testSize = 0;
	int labelNumber = 0;
	float execTime[1] = { 0 };
	bool hasLabels = strcmp(labelFile, "NONE") != 0;

	printf("\nDyD2 Start training on file: %s", trainFile);
	if (!offlinePhase(trainFile, MAPPATH, &outerMap, &innerMap))
	{
		return false;
	}

	//Labels are loaded before testing so that the label-based reset policies can use them
	if (hasLabels)
	{
		labelNumber = readTable(labelFile, &testLabels[0][0], FILESIZEMAX, LABELNUMBERDYD2, LABELSKIPPINGLINE);
	}

	printf("\nDyD2 Start testing on file: %s", testFile);
	dyd2Init(&detector, &outerMap, &innerMap);
	testSize = onlinePhase(&detector, testFile, hasLabels ? testLabels : NULL, POSTMAPPATH, LOGPATH, &execTime[0]);

	if (testSize < 0 || (hasLabels && !checkLabelNumber(labelFile, labelNumber, testSize)))
	{
		return false;
	}
	if (hasLabels)
	{
		confusionMatrix(confMatrix, logSave, testLabels, LABELROW, FAULTVALUE, testSize, false);
		printResults(confMatrix, execTime, trainFile, testFile, labelFile, 1);
	}
	return true;
}
