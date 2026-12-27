#include "uCluster.h"



//sample functions

void initSample(struct sample* S, int featNumber, float date, float features[])
{
	S->featureNumber = featNumber;
	S->date = date;
	for (int i = 0; i < featNumber; i++)
	{
		S->features[i] = features[i];
	}
}



//uCluster functions

void initUCluster(struct uCluster* uCl, struct sample S, float size[])
{
	uCl->featureNumber = S.featureNumber;
	uCl->dataNumber = 1;
	for (int i = 0; i < S.featureNumber; i++)
	{
		uCl->size[i] = size[i];
	}
	uCl->density = density(uCl->dataNumber, S.featureNumber,size);
	for (int feat = 0; feat < S.featureNumber; feat++)
	{
		uCl->center[feat] = S.features[feat];
	}
	uCl->score = 0;
	uCl->creationDate = S.date;
	uCl->lastUpdate = S.date;
}

void setUClusterDensity(struct uCluster* uCl, int newDataNumber, float lastUpdateDate)
{
	uCl->dataNumber = newDataNumber;
	uCl->density = density(uCl->dataNumber, uCl->featureNumber, uCl->size);
	if (lastUpdateDate > uCl->lastUpdate)
	{
		uCl->lastUpdate = lastUpdateDate;
	}

}


void updateUCluster(struct uCluster* uCl, struct sample S)
{

	if (!sameFeatureNumber(*uCl, S))
	{
		printf("\nWARNING IN UPDATEUCLUSTERS: uCl features numbers (%i) different from data point feature numbers (%i)", uCl->featureNumber, S.featureNumber);
		exit(1);
	}
	
	for (int i = 0; i < uCl->featureNumber; i++)
	{
		uCl->center[i] = (S.features[i] + (uCl->dataNumber * uCl->center[i])) / (1 + uCl->dataNumber);
	}
	setUClusterDensity(uCl, uCl->dataNumber + 1, S.date);
}


float distance(struct uCluster uCl, struct sample S)
{
	float distance = 0;

	if (!sameFeatureNumber(uCl, S))
	{
		return -1.0;
	}
	for (int feat = 0; feat < uCl.featureNumber; feat++)
	{
		distance += manhattan(uCl.center[feat], S.features[feat]);
	}
	return distance;
}

float reachable(struct uCluster uCl, struct sample S)
{
	float distance = 0.0;
	float featureDistance;

	if (!sameFeatureNumber(uCl, S))
	{
		return -1.0;
	}
	for (int i = 0; i < uCl.featureNumber; i++)
	{
		featureDistance = manhattan(uCl.center[i], S.features[i]);

		//If only one feature of data point is not inside the hyperbox of uCluster, then S is outside uCl
		if (featureDistance >= uCl.size[i]/2.0)
		{
			return -1.0;
		}
		distance += featureDistance;
	}
	return distance;
}

bool sameFeatureNumber(struct uCluster uCl, struct sample S)
{
	if (uCl.featureNumber == S.featureNumber)
	{
		return true;
	}
	else
	{
		printf("\n!!! WARNING: uCluster and sample don't have same number of features !!!");
		printf("\nuCluster has %i features; sample has %i features\n", uCl.featureNumber, S.featureNumber);
		return false;
	}
}

//map functions
void initMap(struct map* M)
{
	M->uClNumber = 0;
	M->trainMinMax[0] = 0;
	M->trainMinMax[1] = 1;
}

void addMap(struct map* M, struct uCluster uCl)
{
	
	if (M->uClNumber >= MAXUCLUSTERS)
	{
		printf("\nWARNING in addMap: the map is full (%i uClusters), the new uCluster is ignored\n", MAXUCLUSTERS);
		return;
	}
	M->uCl[M->uClNumber] = uCl;
	M->uClNumber += 1;
}

bool isReachable(struct map M, struct sample S)
{

	for (int i = 0; i < M.uClNumber; i++)
	{
		if (reachable(M.uCl[i], S) >= 0) //reachable() return -1 when S not in reach
		{
			return true;
		}
	}
	return false;
}


int closestReachableUCl(struct map M, struct sample S)
{
	float minDistance = -1.0;
	float distance;
	int closestUCluster = -1;

	minDistance = -1.0;
	for (int i = 0; i < M.uClNumber; i++)
	{
		distance = reachable(M.uCl[i], S);

		if (distance >= 0) //If uCluster is reachable for S
		{
			if (minDistance < 0 || minDistance > distance) //minDistance<0 means that we are in the first reachable uCLuster, so we initialize minDist
			{
				closestUCluster = i;
				minDistance = distance;
			}
		}
	}

	return closestUCluster;
}


int closestUCl(struct map M, struct sample S)
{
	float minDistance = -1.0;
	float distance;
	int closestUCluster = -1;

	for (int i = 0; i < M.uClNumber; i++)
	{
		distance = 0.0;
		for (int j = 0; j < M.uCl[i].featureNumber; j++)
		{
			distance += manhattan(M.uCl[i].center[j], S.features[j]);
		}

		if (minDistance < 0 || minDistance > distance) //minDistance<0 means that we are in the first reachable uCLuster, so we initialize minDist
		{
			closestUCluster = i;
			minDistance = distance;
		}
		
	}

	return closestUCluster;
}

int reachableMap(int reachableID[], struct map M, struct sample S)
{
	int iteration = 0;
	for (int i = 0; i < M.uClNumber; i++)
	{
		if (reachable(M.uCl[i], S) >= 0) //reachable() return -1 when S not in reach
		{			
			reachableID[iteration] = i;
			iteration++;
		}
	}
	return iteration;
}

void setLastUpdate(struct map* M, float firstIteration)
{
	for (int i = 0; i < M->uClNumber; i++)
	{
		M->uCl[i].lastUpdate = firstIteration;
		M->uCl[i].creationDate = firstIteration;
	}
}

void mapAgeing(struct map* M, float currentDate, float ageThreshold, float penalty)
{
	for (int i = 0; i < M->uClNumber; i++)
	{
		if ((M->uCl[i].lastUpdate < currentDate - ageThreshold) && (M->uCl[i].dataNumber > 1))
		{
			M->uCl[i].dataNumber = (int)(M->uCl[i].dataNumber * penalty);
			if (M->uCl[i].dataNumber <= 1)
			{
				M->uCl[i].dataNumber = 1;
			}
			M->uCl[i].density = density(M->uCl[i].dataNumber, M->uCl[i].featureNumber, M->uCl[i].size);
		}
	}
}
