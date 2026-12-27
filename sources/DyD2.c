#include "DyD2.h"

#include <math.h>
#include <string.h>


bool training(float trainingSet[][OUTERFEATURENUMBER], int trainingSize, struct map* outerMap, struct map* innerMap)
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
	bool isFull = false;
	int reachSize = 0;
	int reachablesID[MAXUCLUSTERS] = { 0 };
	float tempWindow[WINDOWSIZE] = { 0 };
	float window[WINDOWSIZE][OUTERFEATURENUMBER] = { { 0 } }; //Sliding time window of raw observations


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
				setUClusterDensity(&outerMap->uCl[reachablesID[i]], outerMap->uCl[reachablesID[i]].dataNumber + 1, S.date);
			}
		}
		else
		{
			initUCluster(&uCl, S, sizeOuter);
			isFull = !addMap(outerMap, uCl) || isFull;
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
					setUClusterDensity(&innerMap->uCl[reachablesID[i]], innerMap->uCl[reachablesID[i]].dataNumber + 1, S.date);

				}
			}
			else
			{
				initUCluster(&uCl, S, sizeInner);
				isFull = !addMap(innerMap, uCl) || isFull;
			}

			for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
			{
				tempOuter[feat] = trainingSet[i][feat];
			}
			shift2DOuter(window, WINDOWSIZE, tempOuter);

			
		}
	}
	
	

	return !isFull;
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

	scale(features, dataMinMax[0], dataMinMax[1], INNERFEATURENUMBER);
	initSample(Sw, INNERFEATURENUMBER, date, features);

}


void mapUpdate(struct sample S, struct map* map, float date, float ageThreshold, float agePenalty, float dataNumberMin)
{
	int reachSize;
	int closestuClID;
	int reachablesID[MAXUCLUSTERS];


	//Update only closest uCluster from sample (Note: we still have to update lastUpdate from reachable uCluster to avoid execessive ageing)
	closestuClID = closestUCl(*map, S);
	updateUCluster(&map->uCl[closestuClID], S);
	reachSize = reachableMap(reachablesID, *map, S);
	for (int i = 0; i < reachSize; i++)
	{
		if (reachablesID[i] != closestuClID)
		{
			setUClusterDensity(&map->uCl[reachablesID[i]], map->uCl[reachablesID[i]].dataNumber + 1, S.date);
		}
	}

	//Ageing process
	mapAgeing(map, date, ageThreshold, agePenalty);

	//Replacing obsolete uClusters
	for (int i = 0; i < map->uClNumber; i++)
	{
		if (map->uCl[i].dataNumber <= dataNumberMin)
		{
			initUCluster(&(map->uCl[i]), S, map->uCl[0].size);
			setUClusterDensity(&(map->uCl[i]), REPLACEDUCLDATANUMBER, S.date);
		}
	}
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



		//Maps update

		//Outer map update with current data point and inner map with first point of window
		if (state->codeOuter == 0 && state->codeInner == 0)
		{
			mapUpdate(Sp, &state->outerMap, date, AGELIMIT, AGEPENALTY, OUTERDENSITYTHRESHOLD);
		}


		//Update of inner map at each non fault (ALWAYS UPDATE MODE)
		//!!! Have to add the case when a fault occured during the time window !!!
		if (state->codeInner == 0)
		{
			windowToArray(state, tempWindow);
			featureExtractionScaled(tempWindow, &Sw, delayedDate, state->innerMap.trainMinMax);
			mapUpdate(Sw, &state->innerMap, delayedDate, AGELIMIT, AGEPENALTY, INNERDENSITYTHRESHOLD);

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
			mapUpdate(Sp, &state->outerMap, delayedDate, AGELIMIT, AGEPENALTY, OUTERDENSITYTHRESHOLD);
			windowToArray(state, tempWindow);
			featureExtractionScaled(tempWindow, &Sw, delayedDate, state->innerMap.trainMinMax);
			mapUpdate(Sw, &state->innerMap, delayedDate, AGELIMIT, AGEPENALTY, INNERDENSITYTHRESHOLD);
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


