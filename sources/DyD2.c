#include "DyD2.h"

#include <limits.h>
#include <math.h>
#include <string.h>


const char* dyd2StatusText(enum dyd2Status status)
{
	switch (status)
	{
	case DYD2_OK:
		return "success";
	case DYD2_INVALID_CONFIG:
		return "a setting is out of range";
	case DYD2_TOO_FEW_DATA:
		return "the training set must be longer than the time window";
	case DYD2_INVALID_DATA:
		return "the training set contains a value that is not a finite number";
	case DYD2_CONSTANT_DATA:
		return "all the values of the training set are equal, so they cannot be scaled";
	case DYD2_MAP_FULL:
		return "too many uClusters are needed: increase the size of the uClusters, or MAXUCLUSTERS in parameters.h";
	case DYD2_INVALID_MAP:
		return "a map is empty, has no range for scaling, or does not match the settings";
	}
	return "unknown status";
}


//Creates a sample from a raw observation, scaled for the outer map
static void initPointSample(struct sample* Sp, const float observation[], float date, const float outerMinMax[2])
{
	float scaled[OUTERFEATURENUMBER];

	for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
	{
		scaled[feat] = observation[feat];
	}
	scale(scaled, outerMinMax[0], outerMinMax[1], OUTERFEATURENUMBER);
	initSample(Sp, OUTERFEATURENUMBER, date, scaled);
}


//Creates a window sample from consecutive raw observations, scaled for the inner map if innerMinMax is not NULL
//For now, the feature extraction is only done for the first outer feature
static void initWindowSample(const struct dyd2Config* config, struct sample* Sw, float observations[][OUTERFEATURENUMBER], float date, const float innerMinMax[2])
{
	float window[MAXWINDOWSIZE];

	for (int p = 0; p < config->windowSize; p++)
	{
		window[p] = observations[p][0];
	}
	featureExtraction(config, window, Sw, date, innerMinMax);
}


//Adds a training sample to a map: in the uClusters it can reach, or in a new one. Returns false if the map is full
static bool trainMap(struct map* map, const struct sample* S, float uClusterSize)
{
	struct uCluster uCl;
	float size[MAXFEATURES];

	if (countInReachable(map, S, -1))
	{
		return true;
	}
	for (int feat = 0; feat < S->featureNumber; feat++)
	{
		size[feat] = uClusterSize;
	}
	initUCluster(&uCl, S, size);
	return addMap(map, &uCl);
}


//Gives a minimum number of samples to all the uClusters of a map
static void raiseDataNumber(struct map* map, int dataNumberMin)
{
	for (int i = 0; i < map->uClNumber; i++)
	{
		if (map->uCl[i].dataNumber < dataNumberMin)
		{
			setUClusterDensity(&map->uCl[i], dataNumberMin, map->uCl[i].lastUpdate);
		}
	}
}


enum dyd2Status training(const struct dyd2Config* config, float trainingSet[][OUTERFEATURENUMBER], int trainingSize, struct map* outerMap, struct map* innerMap)
{
	float featureMinMax[2];
	struct sample S;
	int windowSize = config->windowSize;
	int margin = config->protectSparseClusters ? 1 : 0;

	initMap(outerMap);
	initMap(innerMap);

	if (dyd2CheckConfig(config) != NULL)
	{
		return DYD2_INVALID_CONFIG;
	}
	if (trainingSize <= windowSize)
	{
		return DYD2_TOO_FEW_DATA;
	}
	for (int i = 0; i < trainingSize; i++)
	{
		for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
		{
			if (!isfinite(trainingSet[i][feat]))
			{
				return DYD2_INVALID_DATA;
			}
		}
	}

	//Min and max of the training set, used to scale each observation for the outer map
	minMax2D(outerMap->trainMinMax, trainingSet, trainingSize);
	if (outerMap->trainMinMax[0] == outerMap->trainMinMax[1])
	{
		return DYD2_CONSTANT_DATA;
	}

	//Training of the outer map
	for (int i = 0; i < trainingSize; i++)
	{
		initPointSample(&S, trainingSet[i], i, outerMap->trainMinMax);
		if (!trainMap(outerMap, &S, config->uClSizeOuter))
		{
			return DYD2_MAP_FULL;
		}
	}

	//Min and max of the inner features, all features together. The time window contains the observations before i
	for (int i = windowSize; i < trainingSize; i++)
	{
		initWindowSample(config, &S, &trainingSet[i - windowSize], i, NULL);
		minMax(featureMinMax, S.features, config->innerFeatureNumber);
		if (i == windowSize || featureMinMax[0] < innerMap->trainMinMax[0])
		{
			innerMap->trainMinMax[0] = featureMinMax[0];
		}
		if (i == windowSize || featureMinMax[1] > innerMap->trainMinMax[1])
		{
			innerMap->trainMinMax[1] = featureMinMax[1];
		}
	}
	if (!isfinite(innerMap->trainMinMax[1] - innerMap->trainMinMax[0]))
	{
		return DYD2_INVALID_DATA;
	}
	if (innerMap->trainMinMax[0] == innerMap->trainMinMax[1])
	{
		return DYD2_CONSTANT_DATA;
	}

	//Training of the inner map
	for (int i = windowSize; i < trainingSize; i++)
	{
		initWindowSample(config, &S, &trainingSet[i - windowSize], i, innerMap->trainMinMax);
		if (!trainMap(innerMap, &S, config->uClSizeInner))
		{
			return DYD2_MAP_FULL;
		}
	}

	//mapUpdate() replaces the uClusters at the density threshold or below. Without the margin, the sparse
	//uClusters are therefore replaced at the first update of the online phase: see protectSparseClusters
	raiseDataNumber(outerMap, config->outerDensityThreshold + margin);
	raiseDataNumber(innerMap, config->innerDensityThreshold + margin);
	return DYD2_OK;
}


bool changePointDetection(const struct sample* Sp, struct uCluster* uClRupt)
{
	if (reachable(uClRupt, Sp) < 0) //If data point not in uCluster
	{
		initUCluster(uClRupt, Sp, uClRupt->size);
		return true;
	}
	updateUCluster(uClRupt, Sp);
	return false;
}


bool anomalyDetection(const struct sample* S, const struct map* map)
{
	//Return true if sample not reachable => An anomaly is detected
	return !isReachable(map, S);
}


void featureExtraction(const struct dyd2Config* config, const float window[], struct sample* Sw, float date, const float dataMinMax[2])
{
	float features[MAXINNERFEATURES];
	float minMaxRes[2];

	minMax(minMaxRes, window, config->windowSize);

	features[0] = mean(window, config->windowSize);
	features[1] = variance(window, config->windowSize);
	features[2] = sqroot(features[1]); //Standard deviation
	features[3] = MAD(window, config->windowSize);
	features[4] = minMaxRes[0];
	features[5] = minMaxRes[1];

	if (dataMinMax != NULL)
	{
		scale(features, dataMinMax[0], dataMinMax[1], config->innerFeatureNumber);
	}
	initSample(Sw, config->innerFeatureNumber, date, features);
}


void mapUpdate(const struct dyd2Config* config, const struct sample* S, struct map* map, float date, int dataNumberMin)
{
	int closestuClID;

	//Only the closest uCluster is moved. The other reachable uClusters are still updated, to avoid excessive ageing
	closestuClID = closestUCl(map, S);
	updateUCluster(&map->uCl[closestuClID], S);
	countInReachable(map, S, closestuClID);

	//Ageing process
	mapAgeing(map, date, config->ageLimit, config->agePenalty);

	//Replacing obsolete uClusters
	for (int i = 0; i < map->uClNumber; i++)
	{
		if (map->uCl[i].dataNumber <= dataNumberMin)
		{
			initUCluster(&map->uCl[i], S, map->uCl[i].size);
			setUClusterDensity(&map->uCl[i], config->replacedDataNumber, S->date);
		}
	}
}


//Returns true if a map can be used for detection
static bool isMapUsable(const struct map* map, int featureNumber)
{
	float range = map->trainMinMax[1] - map->trainMinMax[0];

	if (map->uClNumber < 1 || map->uClNumber > MAXUCLUSTERS || !isfinite(range) || range <= 0)
	{
		return false;
	}
	for (int i = 0; i < map->uClNumber; i++)
	{
		if (map->uCl[i].featureNumber != featureNumber)
		{
			return false;
		}
	}
	return true;
}


enum dyd2Status dyd2Init(struct dyd2State* state, const struct dyd2Config* config, const struct map* outerMap, const struct map* innerMap)
{
	memset(state, 0, sizeof(*state));
	if (dyd2CheckConfig(config) != NULL)
	{
		return DYD2_INVALID_CONFIG;
	}
	if (!isMapUsable(outerMap, OUTERFEATURENUMBER) || !isMapUsable(innerMap, config->innerFeatureNumber))
	{
		return DYD2_INVALID_MAP;
	}
	state->config = *config;
	state->outerMap = *outerMap;
	state->innerMap = *innerMap;
	return DYD2_OK;
}


//Returns false if the observation would corrupt the detector
static bool isObservationValid(float date, const float observation[])
{
	//Dates are stored as int in the uClusters. (float)INT_MAX is rounded up to 2^31, hence the strict comparison
	if (!isfinite(date) || date >= (float)INT_MAX || date <= (float)INT_MIN)
	{
		return false;
	}
	for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
	{
		if (!isfinite(observation[feat]))
		{
			return false;
		}
	}
	return true;
}


//The first windowSize observations only fill the time window
static void warmUp(struct dyd2State* state, const struct sample* Sp, float date, const float observation[])
{
	float ruptSize[OUTERFEATURENUMBER];
	int windowSize = state->config.windowSize;

	for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
	{
		state->window[state->warmUpCount][feat] = observation[feat];
	}
	state->warmUpCount++;

	if (state->warmUpCount == windowSize)
	{
		//Rupture map init with the last observation of the window
		for (int feat = 0; feat < OUTERFEATURENUMBER; feat++)
		{
			ruptSize[feat] = state->config.uClSizeRupture;
		}
		initUCluster(&state->ruptCluster, Sp, ruptSize);

		//Init maps parameter lastUpdate: current date for the outer map, date of the first observation of the window for the inner map
		setLastUpdate(&state->outerMap, date);
		setLastUpdate(&state->innerMap, state->dates[1]);
	}
}


//Performs the two detection phases, and sets the detection codes. Returns the code of the anomaly, or 0
static int detect(struct dyd2State* state, const struct sample* Sp, const float observation[], float delayedDate)
{
	struct sample Sw;
	int windowSize = state->config.windowSize;

	state->codeOuter = 0;
	state->codeInner = 0;

	//Change point detection, then outer anomaly detection if there is one
	if (changePointDetection(Sp, &state->ruptCluster))
	{
		state->codeOuter = anomalyDetection(Sp, &state->outerMap) ? -1 : 1;
	}
	shiftIntArray(state->codeOuterMemory, windowSize, state->codeOuter);
	if (state->codeOuter == -1)
	{
		return -1;
	}

	//Inner anomaly detection, once the time window starts with a change point that was not an outer anomaly
	shift2DOuter(state->window, windowSize, observation);
	if (state->codeOuterMemory[0] == 1)
	{
		initWindowSample(&state->config, &Sw, state->window, delayedDate, state->innerMap.trainMinMax);
		state->codeInner = anomalyDetection(&Sw, &state->innerMap) ? -2 : 2;
	}
	return state->codeInner == -2 ? -2 : 0;
}


//Adds the new knowledge about the normal behaviour to the maps, according to the detection codes
static void learn(struct dyd2State* state, const struct sample* Sp, float date, float delayedDate)
{
	const struct dyd2Config* config = &state->config;
	struct sample delayedSp, Sw;

	//Outer map: with the current observation if nothing was detected
	if (state->codeOuter == 0 && state->codeInner == 0)
	{
		mapUpdate(config, Sp, &state->outerMap, date, config->outerDensityThreshold);
	}
	//or with the change point at the start of the time window, now that it is known to be normal
	if (state->codeInner == 2)
	{
		initPointSample(&delayedSp, state->window[0], delayedDate, state->outerMap.trainMinMax);
		mapUpdate(config, &delayedSp, &state->outerMap, delayedDate, config->outerDensityThreshold);
	}

	//Inner map: with the time window, unless it is an inner anomaly. After an outer anomaly, it is the time window before this anomaly
	if (state->codeInner != -2)
	{
		initWindowSample(config, &Sw, state->window, delayedDate, state->innerMap.trainMinMax);
		mapUpdate(config, &Sw, &state->innerMap, delayedDate, config->innerDensityThreshold);
	}
}


//Leaves standby if the condition of the reset policy is met. Returns true in that case
static bool tryReset(struct dyd2State* state, const struct sample* Sp, float label)
{
	enum resetPolicy policy = state->config.resetPolicy;

	if (!state->interrupt)
	{
		return false;
	}
	if ((policy == RESET_LABEL || policy == RESET_LABEL_AND_OUTER_MAP) && label == FAULTVALUE)
	{
		return false;
	}
	if ((policy == RESET_OUTER_MAP || policy == RESET_LABEL_AND_OUTER_MAP) && !isReachable(&state->outerMap, Sp))
	{
		return false;
	}
	state->interrupt = false;
	state->codeOuter = 0;
	state->codeInner = 0;
	memset(state->codeOuterMemory, 0, sizeof(state->codeOuterMemory));
	return true;
}


struct dyd2Result dyd2Step(struct dyd2State* state, float date, const float observation[], float label)
{
	struct dyd2Result result = { state->codeOuter, state->codeInner, false, 0, false };
	struct sample Sp;
	float delayedDate; //Date of the observation windowSize steps ago, which is the first observation of the time window

	if (!isObservationValid(date, observation))
	{
		return result;
	}
	result.isValid = true;

	initPointSample(&Sp, observation, date, state->outerMap.trainMinMax);
	shiftArray(state->dates, state->config.windowSize + 1, date);
	delayedDate = state->dates[0];

	if (state->warmUpCount < state->config.windowSize)
	{
		warmUp(state, &Sp, date, observation);
		return result;
	}

	//Stop DyD² in case of anomaly at the previous observation
	if (state->codeOuter == -1 || state->codeInner == -2)
	{
		state->interrupt = true;
	}

	if (!state->interrupt)
	{
		result.newAnomaly = detect(state, &Sp, observation, delayedDate);
		learn(state, &Sp, date, delayedDate);
	}

	result.reset = tryReset(state, &Sp, label);
	result.codeOuter = state->codeOuter;
	result.codeInner = state->codeInner;
	return result;
}
