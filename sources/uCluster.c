#include "uCluster.h"

#include <stddef.h>


//sample functions

void initSample(struct sample* S, int featNumber, float date, const float features[])
{
	S->featureNumber = featNumber;
	S->date = (int)date;
	for (int i = 0; i < featNumber; i++)
	{
		S->features[i] = features[i];
	}
}


//uCluster functions

void initUCluster(struct uCluster* uCl, const struct sample* S, const float size[])
{
	uCl->featureNumber = S->featureNumber;
	uCl->dataNumber = 1;
	for (int i = 0; i < S->featureNumber; i++)
	{
		uCl->size[i] = size[i];
		uCl->center[i] = S->features[i];
	}
	uCl->density = density(uCl->dataNumber, uCl->featureNumber, uCl->size);
	uCl->score = 0;
	uCl->creationDate = S->date;
	uCl->lastUpdate = S->date;
}

void setUClusterDensity(struct uCluster* uCl, int newDataNumber, float lastUpdateDate)
{
	uCl->dataNumber = newDataNumber;
	uCl->density = density(uCl->dataNumber, uCl->featureNumber, uCl->size);
	if (lastUpdateDate > uCl->lastUpdate)
	{
		uCl->lastUpdate = (int)lastUpdateDate;
	}
}

void updateUCluster(struct uCluster* uCl, const struct sample* S)
{
	if (!sameFeatureNumber(uCl, S))
	{
		return;
	}
	for (int i = 0; i < uCl->featureNumber; i++)
	{
		uCl->center[i] = (S->features[i] + (uCl->dataNumber * uCl->center[i])) / (1 + uCl->dataNumber);
	}
	setUClusterDensity(uCl, uCl->dataNumber + 1, S->date);
}

float distance(const struct uCluster* uCl, const struct sample* S)
{
	float distance = 0;

	if (!sameFeatureNumber(uCl, S))
	{
		return -1.0;
	}
	for (int feat = 0; feat < uCl->featureNumber; feat++)
	{
		distance += manhattan(uCl->center[feat], S->features[feat]);
	}
	return distance;
}

float reachable(const struct uCluster* uCl, const struct sample* S)
{
	float distance = 0;
	float featureDistance;

	if (!sameFeatureNumber(uCl, S))
	{
		return -1.0;
	}
	for (int i = 0; i < uCl->featureNumber; i++)
	{
		featureDistance = manhattan(uCl->center[i], S->features[i]);

		//If only one feature of data point is not inside the hyperbox of uCluster, then S is outside uCl
		if (featureDistance >= uCl->size[i] / 2.0f)
		{
			return -1.0;
		}
		distance += featureDistance;
	}
	return distance;
}

bool sameFeatureNumber(const struct uCluster* uCl, const struct sample* S)
{
	return uCl->featureNumber == S->featureNumber;
}


//map functions

void initMap(struct map* M)
{
	M->uClNumber = 0;
	M->trainMinMax[0] = 0;
	M->trainMinMax[1] = 1;
}

bool addMap(struct map* M, const struct uCluster* uCl)
{
	if (M->uClNumber >= MAXUCLUSTERS)
	{
		return false;
	}
	M->uCl[M->uClNumber] = *uCl;
	M->uClNumber++;
	return true;
}

bool isReachable(const struct map* M, const struct sample* S)
{
	for (int i = 0; i < M->uClNumber; i++)
	{
		if (reachable(&M->uCl[i], S) >= 0) //reachable() return -1 when S not in reach
		{
			return true;
		}
	}
	return false;
}

int closestReachableUCl(const struct map* M, const struct sample* S)
{
	float minDistance = -1.0;
	float distance;
	int closestUCluster = -1;

	for (int i = 0; i < M->uClNumber; i++)
	{
		distance = reachable(&M->uCl[i], S);
		if (distance >= 0 && (minDistance < 0 || minDistance > distance)) //minDistance<0 means that this is the first reachable uCluster
		{
			closestUCluster = i;
			minDistance = distance;
		}
	}
	return closestUCluster;
}

int closestUCl(const struct map* M, const struct sample* S)
{
	float minDistance = -1.0;
	float currentDistance;
	int closestUCluster = -1;

	for (int i = 0; i < M->uClNumber; i++)
	{
		currentDistance = distance(&M->uCl[i], S);
		if (minDistance < 0 || minDistance > currentDistance) //minDistance<0 means that this is the first uCluster
		{
			closestUCluster = i;
			minDistance = currentDistance;
		}
	}
	return closestUCluster;
}

bool countInReachable(struct map* M, const struct sample* S, int exceptID)
{
	bool isReached = false;

	for (int i = 0; i < M->uClNumber; i++)
	{
		if (i != exceptID && reachable(&M->uCl[i], S) >= 0)
		{
			setUClusterDensity(&M->uCl[i], M->uCl[i].dataNumber + 1, S->date);
			isReached = true;
		}
	}
	return isReached;
}

void setLastUpdate(struct map* M, float firstIteration)
{
	for (int i = 0; i < M->uClNumber; i++)
	{
		M->uCl[i].lastUpdate = (int)firstIteration;
		M->uCl[i].creationDate = (int)firstIteration;
	}
}

void mapAgeing(struct map* M, float currentDate, float ageThreshold, float penalty)
{
	struct uCluster* uCl;

	for (int i = 0; i < M->uClNumber; i++)
	{
		uCl = &M->uCl[i];
		if ((uCl->lastUpdate < currentDate - ageThreshold) && (uCl->dataNumber > 1))
		{
			uCl->dataNumber = (int)(uCl->dataNumber * penalty);
			if (uCl->dataNumber < 1)
			{
				uCl->dataNumber = 1;
			}
			uCl->density = density(uCl->dataNumber, uCl->featureNumber, uCl->size);
		}
	}
}
