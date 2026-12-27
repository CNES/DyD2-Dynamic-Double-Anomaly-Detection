#include "DyD2.h"

#include <math.h>


//Buffers of the experiment harness (offlinePhase, onlinePhase, validation, singleRun).
//They hold whole data sets and logs, so they are not needed by the detector itself (see dyd2State).
static float setFromFile[FILESIZEMAX][OUTERFEATURENUMBER + 1]; //Data file content: [time, observation]
static float trainingData[FILESIZEMAX][OUTERFEATURENUMBER]; //Observations of the training set
static float dataSave[FILESIZEMAX][OUTERFEATURENUMBER * 2]; // [raw data, scale raw data]
static float logSave[FILESIZEMAX][LOGROWDYD2]; // [iterationSave, timeSave, outerDetectionStatus, innerdetectionStatus, resetStatus]
static float faultLogSave[FILESIZEMAX][FAULTLOGROWDYD2]; // [faultIteration, faultTime, faultCodeValue]
static float testLabels[FILESIZEMAX][LABELNUMBERDYD2]; //Labels of the test set






void training(float trainingSet[][OUTERFEATURENUMBER], int trainingSize, struct map* outerMap, struct map* innerMap)
{
	float outerMinMax[2] = { 0,0 };
	float innerMinMax[2] = { 100000,0 };
	float tempMinMax[2] = { 0,0 };
	float tempOuter[OUTERFEATURENUMBER] = { 0 };
	float tempInner[INNERFEATURENUMBER] = { 0 };
	struct sample S;
	struct uCluster uCl;
	float sizeOuter[OUTERFEATURENUMBER] = { 0 }, sizeInner[INNERFEATURENUMBER] = {0};
	bool isReach = false;
	int reachSize = 0;
	int reachablesID[MAXUCLUSTERS] = { 0 };
	float tempWindow[WINDOWSIZE] = { 0 };
	float window[WINDOWSIZE][OUTERFEATURENUMBER] = { { 0 } }; //Sliding time window of raw observations


	printf("\nDyD2 training phase start\n");


	//Min and max of the training set, used to scale each observation for the outer map
	minMax2D(outerMinMax, trainingSet, trainingSize, OUTERFEATURENUMBER);


	//Getting maps size
	for (int i = 0; i < OUTERFEATURENUMBER; i++)
	{
		sizeOuter[i] = UCLSIZEOUTER;
	}
	for (int i = 0; i < INNERFEATURENUMBER; i++)
	{
		sizeInner[i] = UCLSIZEINNER;
	}



	//training for outerMap
	initMap(outerMap);
	for (int i = 0; i < trainingSize; i++)
	{
		//Initialisaiton of Sp
		for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
		{
			tempOuter[feat] = trainingSet[i][feat];
		}
		scale(tempOuter, outerMinMax[0], outerMinMax[1], OUTERFEATURENUMBER);
		initSample(&S, OUTERFEATURENUMBER, i, tempOuter);

		//We have to see if the sample is inside existing uCluster
		isReach = isReachable(*outerMap, S);
		if (isReach)
		{
			reachSize = reachableMap(reachablesID, *outerMap, S);
			for (int i = 0; i < reachSize; i++)
			{
				//updateUCluster(&outerMap->uCl[reachablesID[i]], S);
				setUClusterDensity(&outerMap->uCl[reachablesID[i]], outerMap->uCl[reachablesID[i]].dataNumber + 1, S.date);
			}
		}
		else
		{
			initUCluster(&uCl, S, sizeOuter);
			addMap(outerMap, uCl);
		}
	}
	outerMap->trainMinMax[0] = outerMinMax[0];
	outerMap->trainMinMax[1] = outerMinMax[1];


	//training for innerMap
	initMap(innerMap);

	//Find inner minMax
	for (int i = 0; i < trainingSize; i++)
	{
		if (i < WINDOWSIZE)
		{
			for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
			{
				window[i][feat] = trainingSet[i][feat];
			}

		}
		else
		{
			//For now, the feature extraction is only done for one outer features
			for (int p = 0; p < WINDOWSIZE; p++)
			{
				tempWindow[p] = window[p][0];
			}
			featureExtraction(tempWindow, &S, i);
			for (int feat = 0; feat < INNERFEATURENUMBER; feat++)
			{
				tempInner[feat] = S.features[feat];
			}
			minMax(tempMinMax, tempInner, INNERFEATURENUMBER);
			if (tempMinMax[0] < innerMinMax[0])
			{
				innerMinMax[0] = tempMinMax[0];
			}
			if (tempMinMax[1] > innerMinMax[1])
			{
				innerMinMax[1] = tempMinMax[1];
			}

			for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
			{
				tempOuter[feat] = trainingSet[i][feat];
			}
			shift2DOuter(window, WINDOWSIZE, tempOuter);
		}
	}
	innerMap->trainMinMax[0] = innerMinMax[0];
	innerMap->trainMinMax[1] = innerMinMax[1];

	//Perform inner map training
	for (int i = 0; i < trainingSize; i++)
	{
		if (i < WINDOWSIZE)
		{
			for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
			{
				window[i][feat] = trainingSet[i][feat];
			}

		}
		else
		{
			//For now, the feature extraction is only done for one outer features
			for (int p = 0; p < WINDOWSIZE; p++)
			{
				tempWindow[p] = window[p][0];
			}
			featureExtractionScaled(tempWindow, &S, i,innerMinMax);

			//We have to see if the sample is inside existing uCluster
			isReach = isReachable(*innerMap, S);
			if (isReach)
			{
				reachSize = reachableMap(reachablesID, *innerMap, S);
				for (int i = 0; i < reachSize; i++)
				{
					//updateUCluster(&innerMap->uCl[reachablesID[i]], S);
					setUClusterDensity(&innerMap->uCl[reachablesID[i]], innerMap->uCl[reachablesID[i]].dataNumber + 1, S.date);

				}
			}
			else
			{
				initUCluster(&uCl, S, sizeInner);
				addMap(innerMap, uCl);
			}

			for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
			{
				tempOuter[feat] = trainingSet[i][feat];
			}
			shift2DOuter(window, WINDOWSIZE, tempOuter);

			
		}
	}
	
	

	/*
	for (int i = 0; i < outerMap.uClNumber; i++)
	{
		outerMap.uCl[i].lastUpdate = 1;
	}


	for (int i = 0; i < innerMap.uClNumber; i++)
	{
		innerMap.uCl[i].lastUpdate = 1;
	}
	*/

	//iteration = -1; //We put -1 because we update iterations at the beginning and want to start at 0

	printf("\nDyD2 training finished\n");
}


void saveMaps(struct map outerMap, struct map innerMap, char savePath[])
{
	char outerPath[MAXPATHLENGTH] = "";
	char innerPath[MAXPATHLENGTH] = "";

	strcat(outerPath, savePath);
	strcat(outerPath, "outerMap.txt");

	strcat(innerPath, savePath);
	strcat(innerPath, "innerMap.txt");


	printf("\nMap saving\n");
	saveMap(outerMap, outerPath, outerMap.trainMinMax);
	printf("Outer map has %i uClusters\n", outerMap.uClNumber);

	saveMap(innerMap, innerPath, innerMap.trainMinMax);
	printf("Inner map has %i uClusters\n", innerMap.uClNumber);

	printf("\nMap saving done\n");

}

void dataAcquisition(int iteration, float data[][OUTERFEATURENUMBER+1], float dataSave[][OUTERFEATURENUMBER*2], float lastPoint[])
{
	for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
	{
		lastPoint[feat] = data[iteration][feat+1];
		dataSave[iteration][feat] = data[iteration][feat+1];

	}
}

bool changePointDetection(struct sample Sp, struct uCluster* uClRupt)
{
	bool rupt = false;
	float distance;
	distance = reachable(*uClRupt, Sp);
	if (distance < 0) //If data point not in uCluster
	{
		rupt = true;
		initUCluster(uClRupt, Sp, uClRupt->size);
	}
	else
	{
		rupt = false;
		updateUCluster(uClRupt, Sp);

	}
	return rupt;

}

bool anomalyDetection(struct sample S, struct map map)
{
	//Return true if sample not reachable => An anomaly is detected
	return !isReachable(map, S);	
}


void featureExtraction(float window[], struct sample* Sw, float date)
{
	float features[MAXFEATURES];
	float minMaxRes[2];

	minMax(minMaxRes, window, WINDOWSIZE);

	features[0] = mean(window, WINDOWSIZE);
	features[1] = variance(window, WINDOWSIZE);
	features[2] = strdDev(window, WINDOWSIZE);
	features[3] = MAD(window, WINDOWSIZE);
	features[4] = minMaxRes[0];
	features[5] = minMaxRes[1];
	//features[6] = skewness(window, WINDOWSIZE);
	//features[7] = kurtosis(window, WINDOWSIZE);





	initSample(Sw, INNERFEATURENUMBER, date, features);
	
}

void featureExtractionScaled(float window[], struct sample* Sw,  float date, float dataMinMax[2])
{
	float features[MAXFEATURES];
	float minMaxRes[2];

	minMax(minMaxRes, window, WINDOWSIZE);

	features[0] = mean(window, WINDOWSIZE);
	features[1] = variance(window, WINDOWSIZE);
	features[2] = strdDev(window, WINDOWSIZE);
	features[3] = MAD(window, WINDOWSIZE);
	features[4] = minMaxRes[0];
	features[5] = minMaxRes[1];
	//features[6] = skewness(window, WINDOWSIZE);
	//features[7] = kurtosis(window, WINDOWSIZE);

	scale(features, dataMinMax[0], dataMinMax[1], INNERFEATURENUMBER);
	initSample(Sw, INNERFEATURENUMBER, date, features);

}


void mapUpdate(struct sample S, struct map* map, float date, float ageThreshold, float agePenalty, float dataNumberMin, float scoreThreshold, char christoffelObjectPath[])
{
	struct uCluster uCl;
	int reachSize;
	int closestuClID;
	int reachablesID[MAXUCLUSTERS];


	//OPTION1: Update only closest uCluster from sample (Note: we still have to update lastUpdate from reachable uCluster to avoid execessive ageing)
	closestuClID = closestUCl(*map, S);
	updateUCluster(&map->uCl[closestuClID], S);
	reachSize = reachableMap(reachablesID, *map, S);
	if (reachSize != 0)
	{
		for (int i = 0; i < reachSize; i++)
		{
			if (reachablesID[i] != closestuClID)
			{
				int b = reachablesID[i];
				setUClusterDensity(&map->uCl[reachablesID[i]], map->uCl[reachablesID[i]].dataNumber + 1, S.date);
			}
		}

	}
	

	
	//OPTION2: Update all reachable uClusters positions
	/*
	closestuClID = closestUCl(*map, S);
	reachSize = reachableMap(reachablesID, *map, S);
	if (reachSize == 0)
	{
		closestuClID = closestUCl(*map, S);
		updateUCluster(&map->uCl[closestuClID], S);
	}
	else
	{
		
		for (int i = 0; i < reachSize; i++)
		{
			updateUCluster(&map->uCl[reachablesID[i]], S);
		}
		
	}
	*/

	//Ageing process
	mapAgeing(map, date, ageThreshold, agePenalty);

	if ((int)date % 100 == 0)
	{
		//printf("\ndate %f\n", date);
		//fitChristoffel(map, BATPATH, CHRISTOFFELMAPPATH, "predict", christoffelObjectPath);
		//mapScoring(map, SCORETHRESHOLD);
	}
	

	//Replacing obsolete uClusters
	for (int i = 0; i < map->uClNumber; i++)
	{
		//Density check
		if (map->uCl[i].dataNumber <= dataNumberMin)
		{
			//printf("\nuCluster %i replaced because not dense enough\n" , i);
			initUCluster(&(map->uCl[i]), S, map->uCl[0].size);
			setUClusterDensity(&(map->uCl[i]), REPLACEDUCLDATANUMBER, S.date);
			//replaceUCluster(map, uCl, i);

		}

		//Christoffel check
		if(map->uCl[i].score > scoreThreshold)
		{
			//printf("\nuCluster %i replaced because of christoffel score\n", i);
			initUCluster(&(map->uCl[i]), S, map->uCl[0].size);
			setUClusterDensity(&(map->uCl[i]), dataNumberMin+1, S.date);
			//replaceUCluster(map, uCl, i);
		}
	}
	int a = 1;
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
	createFile(logPath, true);
	logFile = fopen(logPath, "a");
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
	fprintf(logFile, "score threshold: %f\n", (float)SCORETHRESHOLD);
	fprintf(logFile, "age penalty: %f\n", AGEPENALTY);
	fprintf(logFile, "Iteration,Time(s),Value,Scaled_value,Code_Outer,Code_Inner,Reset_State\n");
	for (int i = 0; i < dataSize; i++)
	{
		//printf("Log: %i / %i\n", i, testSize);
		//fprintf(logFile, "%i\t%f\t%f\t%f\t%i\t%i\t%i\n", RADiterationSave[i], RADtimeTest[i], RADdata[i], RADdataScale[i], RADcodeOuterSave[i], RADcodeInnerSave[i], RADresetSave[i]);
		fprintf(logFile, "%f,%f,%f,%f,%f,%f,%f\n", logSave[i][0], logSave[i][1], dataSave[i][0], dataSave[i][1], logSave[i][2], logSave[i][3], logSave[i][4]);

	}
	fclose(logFile);

	createFile(faultLogPath, true);
	writeFile(faultLogPath, "Fault log of Dyd2\n");
	writeFile(faultLogPath, "Iteration,Time(s),Value,Code\n");

	//Saving
	printf("\n%i faults were recorded for %i samples", faultIter, dataSize);
	printf("\n%f seconds past", execTime);
	printf("\nSave in progress...\n");
	
	

	faultLogFile = fopen(faultLogPath, "a");
	if (faultLogFile == NULL)
	{
		printf("ERROR resultSave: error opening file %s\n", faultLogPath);
		return 1;
	}
	for (int i = 0; i < faultIter; i++)
	{
		faultID = faultLogSave[i][0];
		//printf("Fault Log: %i / %i\n", i, faultIter);
		//fprintf(faultLogFile, "%i\t%f\t%f\t%i\n", RADfaultIteration[i], RADfaultTime[i], RADfaultData[i], RADfaultCode[i]);
		fprintf(faultLogFile, "%f,%f,%f,%f\n", faultLogSave[i][0], faultLogSave[i][1], dataSave[faultID][1], faultLogSave[i][2]);
	}
	fclose(faultLogFile);
	
	//saveMap takes a non-const min/max array, so pass a copy
	float outerMinMax[2] = { state->outerMap.trainMinMax[0], state->outerMap.trainMinMax[1] };
	float innerMinMax[2] = { state->innerMap.trainMinMax[0], state->innerMap.trainMinMax[1] };
	saveMap(state->outerMap, postOuterPath, outerMinMax);
	saveMap(state->innerMap, postInnerPath, innerMinMax);

	printf("Save complete!\n");
	return 0;

}

//Clears the detection memory of DyD2 and leaves standby. Shared by all reset policies.
static void clearDetection(struct dyd2State* state)
{
	state->interrupt = false;
	state->codeOuter = 0;
	state->codeInner = 0;
	for (int i = 0; i < WINDOWSIZE; i++)
	{
		state->codeOuterMemory[i] = 0;
		state->codeInnerMemory[i] = 0;
	}
}

//Here we always reset DyD2. This option is mostly used when no anomalies are present in the test set.
bool resetDyD2Version0(struct dyd2State* state)
{
	bool isReset = false;
	if (state->interrupt)
	{
		isReset = true;
		clearDetection(state);
	}
	return isReset;
}


//Here we use DyD2 to determine when it has to reset. When the next sample is reachable by outerMap, DyD2 is reset.
bool resetDyD2Version1(struct dyd2State* state, float lastPoint[])
{
	struct sample S;
	bool isReset = false;
	if (state->interrupt)
	{
		initSample(&S, OUTERFEATURENUMBER, 0, lastPoint);
		if (isReachable(state->outerMap, S))
		{
			isReset = true;
			clearDetection(state);
		}
	}
	return isReset;
}

//Here we use the set labels. While the fault is still active, we interrupt DyD2.
bool resetDyD2Version2(struct dyd2State* state, float label, float faultValue)
{
	bool isReset = false;
	if (state->interrupt)
	{
		if (label != faultValue)
		{
			isReset = true;
			clearDetection(state);
		}
	}
	return isReset;
}

//Combination of method 1 and 2: the observation must be normal and reachable by outerMap.
bool resetDyD2Version3(struct dyd2State* state, float lastPoint[], float label, float faultValue)
{
	struct sample S;
	bool isReset = false;
	if (state->interrupt)
	{
		initSample(&S, OUTERFEATURENUMBER, 0, lastPoint);
		if (label != faultValue && isReachable(state->outerMap, S))
		{
			isReset = true;
			clearDetection(state);
		}
	}
	return isReset;
}

//Data set must have time on first row !
void offlinePhase(char trainingPath[], char mapSavePath[], struct map* outerMap, struct map* innerMap)
{
	int trainingSize;

	trainingSize = readData(setFromFile, trainingPath, ROWNUMBER, SKIPPINGLINE);
	for (int i = 0; i < trainingSize; i++)
	{
		for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
		{
			trainingData[i][feat] = setFromFile[i][feat + FEATUREROW];
		}

	}
	training(trainingData, trainingSize, outerMap, innerMap);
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

	//Christoffel part
	//fitChristoffel(outerMap, BATPATH, CHRISTOFFELMAPPATH, "fit", OUTERCHRISTOFFELPATH);
	//fitChristoffel(innerMap, BATPATH, CHRISTOFFELMAPPATH, "fit", INNERCHRISTOFFELPATH);

	saveMaps(*outerMap, *innerMap, mapSavePath);


}


void dyd2Init(struct dyd2State* state, const struct map* outerMap, const struct map* innerMap)
{
	memset(state, 0, sizeof(*state));
	state->outerMap = *outerMap;
	state->innerMap = *innerMap;
}


//Copies the time window into a 1D array for feature extraction.
//For now, the feature extraction is only done for one outer features
static void windowToArray(const struct dyd2State* state, float result[WINDOWSIZE])
{
	for (int p = 0; p < WINDOWSIZE; p++)
	{
		result[p] = state->window[p][0];
	}
}


struct dyd2Result dyd2Step(struct dyd2State* state, float date, float observation[], float label)
{
	struct dyd2Result result = { state->codeOuter, state->codeInner, false, 0, false };
	struct sample Sp, Sw;
	float lastPoint[OUTERFEATURENUMBER];
	float lastPointScaled[OUTERFEATURENUMBER];
	float ruptSize[OUTERFEATURENUMBER];
	float tempWindow[WINDOWSIZE];
	float delayedDate; //Date of the observation WINDOWSIZE steps ago, which is the first observation of the time window
	bool codeRupt = false;

	//An invalid observation would corrupt the window and the maps
	for (int i = 0; i < OUTERFEATURENUMBER; i++)
	{
		if (!isfinite(date) || !isfinite(observation[i]))
		{
			return result;
		}
	}
	result.isValid = true;

	//Scaling of current observation
	for (int i = 0; i < OUTERFEATURENUMBER; i++)
	{
		lastPoint[i] = observation[i];
		lastPointScaled[i] = observation[i];
	}
	scale(lastPointScaled, state->outerMap.trainMinMax[0], state->outerMap.trainMinMax[1], OUTERFEATURENUMBER);

	shiftArray(state->dates, WINDOWSIZE + 1, date);
	delayedDate = state->dates[0];


	//Initialisation of window: the first WINDOWSIZE observations only fill the time window
	if (state->warmUpCount < WINDOWSIZE)
	{
		for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
		{
			state->window[state->warmUpCount][feat] = lastPoint[feat];
		}
		state->warmUpCount++;

		if (state->warmUpCount == WINDOWSIZE)
		{
			//Rupture map init with the last observation of the window
			for (int i = 0; i < OUTERFEATURENUMBER; i++)
			{
				ruptSize[i] = UCLSIZERUPT;
			}
			initSample(&Sp, OUTERFEATURENUMBER, date, lastPointScaled);
			initUCluster(&state->ruptCluster, Sp, ruptSize);

			//Init maps parameter lastUpdate: current date for the outer map, date of the first observation of the window for the inner map
			setLastUpdate(&state->outerMap, date);
			setLastUpdate(&state->innerMap, state->dates[1]);
		}
		return result;
	}


	//Stop DYD2 in case of anomaly
	if (state->codeOuter == -1 || state->codeInner == -2)
	{
		state->interrupt = true;
	}

	if (!state->interrupt)
	{

		//Change point detection
		initSample(&Sp, OUTERFEATURENUMBER, date, lastPointScaled);
		state->codeOuter = 0;
		state->codeInner = 0;

		//Change point detection
		codeRupt = changePointDetection(Sp, &state->ruptCluster);
		if (codeRupt) //Rupture is detected
		{
			//Outer anomaly detection
			if (anomalyDetection(Sp, state->outerMap))
			{
				//Outer anomaly detected
				state->codeOuter = -1;
				result.newAnomaly = -1;
			}
			else
			{
				//No outer anomaly detected
				state->codeOuter = 1;
			}
		}
		shiftIntArray(state->codeOuterMemory, WINDOWSIZE, state->codeOuter);


		//Inner anomaly detection
		if (state->codeOuter != -1)
		{
			shift2DOuter(state->window, WINDOWSIZE, lastPoint);
			if (state->codeOuterMemory[0] == 1)
			{
				//Rupture without outer anomaly detected previously

				//Feature extraction phase
				windowToArray(state, tempWindow);
				featureExtractionScaled(tempWindow, &Sw, delayedDate, state->innerMap.trainMinMax);

				//Inner anomaly detection phase
				if (anomalyDetection(Sw, state->innerMap))
				{
					//Inner anomaly detected
					state->codeInner = -2;
					result.newAnomaly = -2;
				}
				else
				{
					//No inner anomaly detected
					state->codeInner = 2;
				}
			}
			//End of detection
		}
		shiftIntArray(state->codeInnerMemory, WINDOWSIZE, state->codeInner);



		//Maps update

		//Outer map update with current data point and inner map with first point of window
		if (state->codeOuter == 0 && state->codeInner == 0)
		{
			mapUpdate(Sp, &state->outerMap, date, AGELIMIT, AGEPENALTY, OUTERDENSITYTHRESHOLD, SCORETHRESHOLD, OUTERCHRISTOFFELPATH);
		}


		//Update of inner map at each non fault (ALWAYS UPDATE MODE)
		//!!! Have to add the case when a fault occured during the time window !!!
		if (state->codeInner == 0)
		{
			for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
			{
				lastPoint[feat] = state->window[0][feat];
			}
			windowToArray(state, tempWindow);
			featureExtractionScaled(tempWindow, &Sw, delayedDate, state->innerMap.trainMinMax);
			mapUpdate(Sw, &state->innerMap, delayedDate, AGELIMIT, AGEPENALTY, INNERDENSITYTHRESHOLD, SCORETHRESHOLD, INNERCHRISTOFFELPATH);

		}


		//Update of both maps from earlier normal data point
		if (state->codeInner == 2) //We update both map, as it means that codeOuter == 1 when the point arrived at the current iteration and raw map wasn't updated
		{
			for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
			{
				lastPoint[feat] = state->window[0][feat];
				lastPointScaled[feat] = lastPoint[feat];
			}
			scale(lastPointScaled, state->outerMap.trainMinMax[0], state->outerMap.trainMinMax[1], OUTERFEATURENUMBER);
			initSample(&Sp, OUTERFEATURENUMBER, delayedDate, lastPointScaled);
			mapUpdate(Sp, &state->outerMap, delayedDate, AGELIMIT, AGEPENALTY, OUTERDENSITYTHRESHOLD, SCORETHRESHOLD, OUTERCHRISTOFFELPATH);
			windowToArray(state, tempWindow);
			featureExtractionScaled(tempWindow, &Sw, delayedDate, state->innerMap.trainMinMax);
			mapUpdate(Sw, &state->innerMap, delayedDate, AGELIMIT, AGEPENALTY, INNERDENSITYTHRESHOLD, SCORETHRESHOLD, INNERCHRISTOFFELPATH);
		}
	}



	//Reset the aglorithm in case of anomaly (keep one policy active)
	//result.reset = resetDyD2Version0(state); //Always reset
	result.reset = resetDyD2Version1(state, lastPointScaled); //Reset with outermap
	//result.reset = resetDyD2Version2(state, label, FAULTVALUE); //Reset with labels
	//result.reset = resetDyD2Version3(state, lastPoint, label, FAULTVALUE); //Reset with labels and outer map
	(void)label; //Only used by the label-based reset policies

	result.codeOuter = state->codeOuter;
	result.codeInner = state->codeInner;
	return result;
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
	testSize = readData(setFromFile, testPath, ROWNUMBER, SKIPPINGLINE);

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
	resultSave(postMapSavePath, logPath, faultIter, dataSave, testSize, logSave, faultLogSave, state, *execTime);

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
	//printf("age threshold raw uCl: %i\n", OUTERDENSITYTHRESHOLD);
	//printf("age threshold precise uCl: %i\n", INNERDENSITYTHRESHOLD);
	//printf("score threshold: %f\n", SCORETHRESHOLD);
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


void validation(char trainFolder[], int trainIteration, char testFolder[], int testIteration, bool doAnomalyRemoval)
{
	//File parameters
	
	char trainFileName[] = "/normalCurrent.txt";
	char testNormalFileName[] = "/normalCurrent.txt";
	char testFileName[] = "/dataSet.txt";
	char labelFileName[] = "/statusData.txt";
	char mkdirStart[] = "mkdir ";
	char trainFile[500];
	char testFile[500];
	char normalTestFileDyD2[500];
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
		offlinePhase(trainFile, MAPPATH, &outerMap, &innerMap);

		for (int testIt = 1; testIt <= testIteration; testIt++)
		{
			//Loading trained map
			loadMap(&outerMap, outerPath, outerMap.trainMinMax);
			loadMap(&innerMap, innerPath, innerMap.trainMinMax);

			//Testing folder name initialisation
			strcpy(testFile, testFolder); //C:test/datas
			sprintf(testNumber, "%i", testIt);
			strcat(testFile, testNumber); //C:test/datas5
			strcpy(labelFile, testFile);
			strcpy(normalTestFileDyD2, testFile);
			strcat(testFile, testFileName); //C:test/datas5/dataSet.txt
			strcat(labelFile, labelFileName); //C:test/datas5/status.txt
			strcat(normalTestFileDyD2, testNormalFileName);  //C:test/datas5/normalCurrent.txt

			printf("Testing %i/%i on file %s\n", testIt, testIteration, testFile);


			//Testing
			getLabels(labelFile, testLabels, LABELNUMBERDYD2, LABELSKIPPINGLINE);
			dyd2Init(&detector, &outerMap, &innerMap);
			testSize = onlinePhase(&detector, testFile, testLabels, POSTMAPPATH, LOGPATH, &execTime[testIt-1]);
			confusionMatrix(confMatrix, logSave, testLabels, LABELROW, FAULTVALUE, testSize, doAnomalyRemoval);
		}


	}
	printResults(confMatrix, execTime, trainFolder, testFolder, labelFileName, testIteration);
}


void singleRun(char trainFile[], char testFile[], char labelFile[])
{
	//Trained maps and detector. Static because they are too large for the stack (about 110 KB per map)
	static struct map outerMap, innerMap;
	static struct dyd2State detector;
	int confMatrix[4] = { 0,0,0,0 };
	int testSize = 0;
	float execTime[1] = { 0 };
	bool hasLabels = strcmp(labelFile, "NONE") != 0;

	printf("\nDyD2 Start training on file: %s", trainFile);
	offlinePhase(trainFile, MAPPATH, &outerMap, &innerMap);

	//Labels are loaded before testing so that the label-based reset policies can use them
	if (hasLabels)
	{
		getLabels(labelFile, testLabels, LABELNUMBERDYD2, LABELSKIPPINGLINE);
	}

	printf("\nDyD2 Start testing on file: %s", testFile);
	dyd2Init(&detector, &outerMap, &innerMap);
	testSize = onlinePhase(&detector, testFile, hasLabels ? testLabels : NULL, POSTMAPPATH, LOGPATH, &execTime[0]);

	if (hasLabels)
	{
		confusionMatrix(confMatrix, logSave, testLabels, LABELROW, FAULTVALUE, testSize, false);
		printResults(confMatrix, execTime, trainFile, testFile, labelFile, 1);
	}
}
