/*
This file contains all the algorithmic parts of DyD2.
It corresponds to the different algorithms described in the paper
https://hal.laas.fr/hal-03609573v2

It never reads a file nor prints anything, so that it can be embedded as is.
*/



#pragma once
#ifndef DYD2_H
#define DYD2_H


#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif


#include <stdbool.h>
#include "parameters.h"
#include "uCluster.h"



/*
* struct dyd2State
* Everything DyD² needs to remember between two observations during the online phase.
* This is the only memory the detector needs on the target: it never stores the data set.
* Initialise it with dyd2Init(), then give it the observations one by one with dyd2Step().
* Several detectors can run side by side, each with its own dyd2State.
*/
struct dyd2State {
	struct map outerMap; //Outer detection map (scaled observation)
	struct map innerMap; //Inner detection map (statistical features of the time window)
	struct uCluster ruptCluster; //Rupture uCluster used for change point detection
	float window[WINDOWSIZE][OUTERFEATURENUMBER]; //Sliding time window of raw observations
	float dates[WINDOWSIZE + 1]; //Dates of the last WINDOWSIZE+1 observations. dates[0] is the date of the observation WINDOWSIZE steps ago
	int codeOuterMemory[WINDOWSIZE]; //Outer detection codes of the last WINDOWSIZE observations
	int codeOuter; //Current outer detection code (see struct dyd2Result)
	int codeInner; //Current inner detection code (see struct dyd2Result)
	bool interrupt; //True while DyD² is in standby after an anomaly, until a reset condition is met
	int warmUpCount; //Number of observations received so far, up to WINDOWSIZE. Detection starts once the window is full
};

/*
* struct dyd2Result
* Outcome of dyd2Step() for one observation.
*/
struct dyd2Result {
	int codeOuter; //0: no change point, 1: change point without outer anomaly, -1: outer anomaly (stays -1 while DyD² is in standby)
	int codeInner; //0: no inner detection, 2: inner detection without anomaly, -2: inner anomaly (stays -2 while DyD² is in standby)
	bool reset; //True if DyD² left standby at this observation
	int newAnomaly; //-1 or -2 if an anomaly was detected at this observation, 0 otherwise
	bool isValid; //False if the observation was ignored because it is NaN or infinite. The codes are then those of the previous observation
};



/*
* training 
* Performs the offline training part of DyD². The outer and inner maps are created in the process.
* This allow for a mapping of the training set using as less ressources as possible
* As a one-class classification method, DyD² only needs normal observations for this phase. Thus, the nominal behaviour oof the system is learned from historical normal data streams.
* Observations are taking out a sliding window and transformed into the feature space (now only statistical calculations are done) that are then stored in a sample.
* After that, for each new sample, we see if a uCluster is reachable in the detection maps.
* If it is, then we update the closest uCluster.
* If not, we create a new uCluster from this sample.
* Input:
*	trainingSet: type = float[INDEX][FEATURES], 2D array containing the training set. The feature space size must be specified
*	trainingSize: type = int, size of the trainingSet	
*	outerMap: type = pointer to map, outer map of DyD² to initialised
*	innerMap: type = pointer to map, inner map of DyD² to initialised
* Output: type = bool, false if a map is full. In that case, some of the training set is ignored
*/
bool training(float trainingSet[][OUTERFEATURENUMBER], int trainingSize, struct map* outerMap, struct map* innerMap);

/*
* changePointDetection
* Performs the change point detection part of the algorithm.
* A change point is defined as a "transition between different states in the process that generates the time series data"
* In DyD², the focus is on detecting anomalies represented by change point. Hence, a this funtions is used to quickly exlude non-anomalous observations.
* Change point deteciton is performed using a single uCluster called rupture uCluster and a sample point. 
* A change point is detected when the rupture uCluster is not reachable by the current sample point. 
* In that case, the rupture uCluster is destroyed and created using the next normal sample point.
* Otherwise, the rupture uCluster is updated using the sample point.
* Input:
*   Sp: type = sample, initialised sample point
*	uCl: type = pointer to uCluster, initialized rupture uCluster
* Output: type = bool, True if change point detected, false otherwise
*/
bool changePointDetection(struct sample Sp, struct uCluster* uClRupt);

/*
* anomalyDetection
* Performs the map detection part of the algorithm. 
* DyD² includes two detection phases in order to distinguish critical from non-critical anomalies.
* For the first phase, point sample and outer map are used, while window sample and inner map are used.
* Anomaly detection is peformed by checking the reachability of the sample and the detection map.
* Input:
*	S: type = sample, intialized sample (you can use featureExtraction for that). It is either a point sample Sp or a window sample Sw
*	map: type = pointer to map, initialized & pre-trained map (you can use training function to do that). It can be either the outer or inner map
* Output: type = bool, True if sample is faulty, false otherwise
*/
bool anomalyDetection(struct sample S, struct map map);

/*
* featureExtraction
* Performs a feature extraction from the time window W to create a window sample Sw
* Note that this function might heavily vary depending on the studied system
* For now, onlys statistical features are calculated using math_HCE package
* Input:
*	window: type = float[], sliding time window storing latest observations
*	Sw: type = pointer to sample, window sample updated during the feature extraction
*	date: type = int, time date/indice of the current observation
* Output: None
*/
void featureExtraction(float window[], struct sample* Sw, float date);

/*
* featureExtractionScaled
* Performs a feature extraction from the time window W to create a window sample Sw. 
* In addition, the features are scaled accordingly to min max of the detection map
* Note that this function might heavily vary depending on the studied system
* For now, onlys statistical features are calculated using math_HCE package
* Input:
*	window: type = float[], sliding time window storing latest observations
*	Sw: type = pointer to sample, window sample updated during the feature extraction
*	date: type = int, time date/indice of the current observation
*	minMax: type = float[2], array containing the min and the max value of the inner map during training
* Output: None
*/
void featureExtractionScaled(float window[], struct sample* Sw, float date, float minMax[2]);

/*
* mapUpdate
* Performs the update of a single detection map.
* It reflects the dynamic aspect of DyD², by integreting new knowledge about the normal behaviour of the system.
* This phase is divide into to steps:
* First, the center of mass of the reachable uCluster is updated
* Then, all uCluster are updated using the mapUpdate() function
* Input:
*	S: type = sample, sample to be predicted as normal or anomaly
*	map: type = pointer to map, detection map used to check the normality of a sample
*	date: type = float, current date of observation
*	ageThreshold: type = float, age limit at which a uCluster start to degrade
*   penalty: type = float, penalty to be applied when degrading a uCluster. It is currently implemented as a linear degradation function <newDensity = penalty * oldDensity>
*	dataNumberMin: type = float, minimum density allowed before a uCluster is replaced in a map
* Output: None
*/
void mapUpdate(struct sample S, struct map* map, float date, float ageThreshold, float agePenalty, float dataNumberMin);

/*
* dyd2Init
* Prepares a detector for the online phase, starting from trained outer and inner maps.
* The maps are copied into the state, so the trained maps are left untouched.
* All the other memory (window, rupture uCluster, detection codes, standby) is cleared.
* Input:
*	state: type = pointer to dyd2State, detector to initialise
*	outerMap: type = pointer to map, trained outer map (from training() or loadMap())
*	innerMap: type = pointer to map, trained inner map (from training() or loadMap())
* Output: None
*/
void dyd2Init(struct dyd2State* state, const struct map* outerMap, const struct map* innerMap);

/*
* dyd2Step
* Processes one new observation: this is the online phase of DyD² for a single sample.
* The first WINDOWSIZE observations only fill the time window, and detection starts after that.
* For each following observation:
* First the change point detection is performed
* Second the outer anomaly detection is performed
* Third the observation is added to the time window
* Fourth, feature extraction is performed on the time window
* Fifth, the inner anomaly detection is performed
* Lastly, the detection maps are updated, and the reset condition is checked if DyD² is in standby
* Input:
*	state: type = pointer to dyd2State, detector initialised with dyd2Init()
*	date: type = float, date of the observation
*	observation: type = float[OUTERFEATURENUMBER], raw (unscaled) observation
*	label: type = float, true label of the observation. Only used by the label-based reset policies (versions 2 and 3), which are for experiments only
* Output: type = dyd2Result, detection codes for this observation
*/
struct dyd2Result dyd2Step(struct dyd2State* state, float date, float observation[], float label);

/*
* resetDyD2Version0
* Reset strategy of DyD² when an anomaly is detected
* In this version, the reset is systematically performed when an anomaly is detected.
* It can be used to test the false positive performance of DyD² with a data set that contains no faulty observations
* Input:
*	state: type = pointer to dyd2State, detector to reset
* Output: Return True if DyD² has to be reset, false otherwise
*/
bool resetDyD2Version0(struct dyd2State* state);


/*
* resetDyD2Version1
* Reset strategy of DyD² when an anomaly is detected
* DyD² is reset when the next observation is reachable by the outer map
* It is used to reset automatically DyD² with the next normal point.
* Input:
*	state: type = pointer to dyd2State, detector to reset. Its outer map is used for the reachability check
*	lastPoint, type = array[OUTERFEATURE], most recent monitored observation, scaled.
* Output: Return True if DyD² has to be reset, false otherwise
*/
bool resetDyD2Version1(struct dyd2State* state, float lastPoint[]);

/*
* resetDyD2Version2
* Reset strategy of DyD² when an anomaly is detected
* DyD² is reset based on the true label of the observation. It is reset when the observation is normal
* It is the most accurate way ot reset, but the labels are needed to use it.
* Input:
*	state: type = pointer to dyd2State, detector to reset
*	label: type = float, label of the last monitored observation
*	faultValue: type = float, label used for the anomaly class
* Output: Return True if DyD² has to be reset, false otherwise
*/
bool resetDyD2Version2(struct dyd2State* state, float label, float faultValue);

/*
* resetDyD2Version3
* Reset strategy of DyD² when an anomaly is detected
* Combination of version 1 and 2: DyD² is reset when the observation is normal and reachable by the outer map
* Input:
*	state: type = pointer to dyd2State, detector to reset. Its outer map is used for the reachability check
*	lastPoint, type = array[OUTERFEATURE], most recent monitored observation.
*	label: type = float, label of the last monitored observation
*	faultValue: type = float, label used for the anomaly class
* Output: Return True if DyD² has to be reset, false otherwise
*/
bool resetDyD2Version3(struct dyd2State* state, float lastPoint[], float label, float faultValue);

#endif
