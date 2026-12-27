/*
Contains the objects related to DyD2.
It regroups samples, uClusters and detection maps, as well as all functions governing these objects.

For further details on these objects, see the original paper:
https://hal.laas.fr/hal-03609573v2
*/


#pragma once
#ifndef DETECTION_HCE_H
#define DETECTION_HCE_H


#include <stdbool.h>
#include "parameters.h"
#include "math_HCE.h"


/*
* struct sample
* Smallest object in the algorithm. A data point takes is composed of the coordinates of a point in the feature space.
*/
struct sample {
	int featureNumber;
	int date;
	float features[MAXFEATURES];
};

/*
* struct uCluster
* A uCluster is a group of similar data points.
*/
struct uCluster {
	int featureNumber;
	int dataNumber; //Number of samples, reduced when the uCluster gets old
	float density; //dataNumber divided by the volume of the uCluster
	float size[MAXFEATURES];
	float center[MAXFEATURES];
	float score; //Reserved for the Christoffel update, not implemented. Always 0
	int creationDate;
	int lastUpdate;
};


/*
* struct map
* A map contains multiple uCluster. It is easier to save informations of all created uCLuster if they are grouped in a list.
*/
struct map {
	struct uCluster uCl[MAXUCLUSTERS];
	int uClNumber;
	float trainMinMax[2]; //Min and max of the training set, used to scale the samples before using the map
};

//!!!! NOTE: make sure that the featNumber parameter is equivalent to the length of features[] for both sample and uCluster !!!!
/*
* initSample
* Initialisation of a sample structure. You have to give a feature vector in parameters.
* Input:
*	S: type = pointer to sample, sample to initialize 
*	featNumber: type = int, number of features in sample
*	date: type = int, date/indice of the data point
*	features: type = float, values of the point for each dimension in the feature space
* Output: None
*/
void initSample(struct sample* S, int featNumber, float date, const float features[]);

/*
* initUCluster
* Initialisation of a uCluster structure. You have to give a sample in parameters.
* Input:
*	uCl: type = pointer to uCluster, uCluster to initialize
*	S: type = pointer to sample, sample to use for uCluster initalization
*	size: type = float[], size of the uCluster for each dimension of the feature space
* Output: None
*/
void initUCluster(struct uCluster* uCl, const struct sample* S, const float size[]);

/*
* setUClusterDensity
* Change the number of samples of a uCluster, and its density accordingly.
* It also moves lastUpdate forward.
* Input:
*	uCl: type = pointer to uCluster, uCluster to modify
*	newDataNumber: type = int, new number of observations conitained in uCl
*	lastUpdatedate: type = float, date of the last observation added in uCl
* Output: None
*/
void setUClusterDensity(struct uCluster* uCl, int newDataNumber, float lastUpdateDate);


/*
* updateUCluster
* Update an existing uCluster with a new sample. The uCluster is going to move accordingly to the new point position & the numberOfPoints (or density) of the uCluster
* Input:
*	uCl: type = pointer to uCluster, uCluster to update
*	S: type = pointer to sample, sample to add to the uCluster
* Output: None
*/
void updateUCluster(struct uCluster* uCl, const struct sample* S);

/*
* distance
* Calculate the distance between the center of a uCluster and a sample. The currently used distance is manhattan (to verify accordingly to current version)
* Input:
*	uCl: type = pointer to uCluster, initialized uCluster
*	S: type = pointer to sample, intialized sample
* Output: type = float, distance between uCl and S. It is a sum of all distance for each dimension.
*/
float distance(const struct uCluster* uCl, const struct sample* S);

/*
* reachable
* Compute if a data point is in reach of a uCluster. If so, it returns the distance
* Input:
*	uCl: type = pointer to uCluster, initialized uCluster
*	S: type = pointer to sample, intialized sample
* Output: type float, the distance between the data point and the uCluster. If not in reach, return -1
*/
float reachable(const struct uCluster* uCl, const struct sample* S);

/*
* sameFeatureNumber
* Verify that a uCluster and a sample have the same feature space. 
* Input:
*	uCl: type = pointer to uCluster, initialized uCluster
*	S: type = pointer to sample, intialized sample
* Output: type bool, True if feature space is equal, false otherwise
*/
bool sameFeatureNumber(const struct uCluster* uCl, const struct sample* S);


/*
* initMap
* Initialisation of an empty map, used to store multiple uClusters
* Input:
*	M: type = pointer to map, map to initialize
* Output: None
*/
void initMap(struct map* M);

/*
* addMap
* Add a uCluster in the map
* Input:
*	M: type = pointer to map, initialized map
*	uCl: type = pointer to uCluster, initialized uCluster
* Output: type = bool, false if the map is full. In that case the map is not modified
*/
bool addMap(struct map* M, const struct uCluster* uCl);


/*
* isReachable
* Compute if a data point is in reach of any uCluster inside a map. 
* Note that we do not check for closest uCluster, the function stops when finding a reachable uCluster in order to compute faster. Use closestReachableUCl() to find the closest uCluster in the list.
* Input:
*	M: type = pointer to map, initialized map
*	S: type = pointer to sample, intialized sample
* Output: type = bool, If a uCluster is in reach, return true, else return false
*/
bool isReachable(const struct map* M, const struct sample* S);


/*
* closestReachableUCl
* Find the closest reachable uCluster in the list to the sample. It returns the uCluster ID or -1 if no uCluster in reach.
* Input:
*	M: type = pointer to map, initialized map
*	S: type = pointer to sample, intialized sample
* Output: type = int, return uCluster ID in the uCluster list, or -1 if no uCluster in reach
*/
int closestReachableUCl(const struct map* M, const struct sample* S);

/*
* closestUCl
* Find the closest Ucluster in the list to the sample even if it is not reachable.
* Input:
*	M: type = pointer to map, initialized map
*	S: type = pointer to sample, intialized sample
* Output: type = int, return closest uCluster ID in the uCluster list
*/
int closestUCl(const struct map* M, const struct sample* S);

/*
* countInReachable
* Count a new sample in all the uClusters it can reach, without moving them.
* Input:
*	M: type = pointer to map, initialized map that will be modified
*	S: type = pointer to sample, intialized sample
*	exceptID: type = int, ID of a uCluster to leave untouched, or -1 to consider them all
* Output: type = bool, true if at least one uCluster was updated
*/
bool countInReachable(struct map* M, const struct sample* S, int exceptID);

/*
* setLastUpdate
* Set the time properties of uClusters in a given map M to a given date.
* It is mostly used when initialising a map after training.
* Input:
*	M: type = pointer to map, initialized map that will be modified
*   firstIteration: type = float, date at which all uClusters of M are initialised
* Output: None
*/
void setLastUpdate(struct map* M, float firstIteration);

/*
* mapAgeing
* Reduce the number of samples of all the uClusters that were not updated for a long time.
* Input:
*	M: type = pointer to map, initialized map that will be modified
*   currentDate: type = float, date of the current monitored observation
*   ageThreshold: type = float, age limit at which a uCluster start to degrade
*   penalty: type = float, penalty to be applied when degrading a uCluster. It is currently implemented as a linear degradation function <newDensity = penalty * oldDensity>
* Output: None
*/
void mapAgeing(struct map* M, float currentDate, float ageThreshold, float penalty);

#endif
