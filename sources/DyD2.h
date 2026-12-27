/*
This file contains all the algorithmic parts of DyD².
It corresponds to the different algorithms described in the paper
https://hal.laas.fr/hal-03609573v2

It never reads a file nor prints anything, so that it can be embedded as is.
To use it: train the two maps with training(), prepare a detector with dyd2Init(), then give it the observations one by one with dyd2Step().
*/

#pragma once
#ifndef DYD2_H
#define DYD2_H

#include <stdbool.h>
#include "parameters.h"
#include "config.h"
#include "uCluster.h"


/*
* enum dyd2Status
* Outcome of training() and dyd2Init(). Use dyd2StatusText() to get a message.
*/
enum dyd2Status {
	DYD2_OK = 0,
	DYD2_INVALID_CONFIG, //A setting is out of range, see dyd2CheckConfig()
	DYD2_TOO_FEW_DATA, //The training set is not longer than the time window
	DYD2_INVALID_DATA, //The training set contains a value that is not a finite number
	DYD2_CONSTANT_DATA, //All the values of the training set are equal, so they cannot be scaled
	DYD2_MAP_FULL, //More than MAXUCLUSTERS uClusters are needed
	DYD2_INVALID_MAP //A map is empty, has no range for scaling, or does not match the settings
};

/*
* struct dyd2State
* Everything DyD² needs to remember between two observations during the online phase.
* This is the only memory the detector needs on the target: it never stores the data set.
* Initialise it with dyd2Init(), then give it the observations one by one with dyd2Step().
* Several detectors can run side by side, each with its own dyd2State.
*/
struct dyd2State {
	struct dyd2Config config; //Settings of the detector
	struct map outerMap; //Outer detection map (scaled observation)
	struct map innerMap; //Inner detection map (statistical features of the time window)
	struct uCluster ruptCluster; //Rupture uCluster used for change point detection
	float window[MAXWINDOWSIZE][OUTERFEATURENUMBER]; //Sliding time window of raw observations
	float dates[MAXWINDOWSIZE + 1]; //Dates of the last windowSize+1 observations. dates[0] is the date of the observation windowSize steps ago
	int codeOuterMemory[MAXWINDOWSIZE]; //Outer detection codes of the last windowSize observations
	int codeOuter; //Current outer detection code (see struct dyd2Result)
	int codeInner; //Current inner detection code (see struct dyd2Result)
	bool interrupt; //True while DyD² is in standby after an anomaly, until a reset condition is met
	int warmUpCount; //Number of observations received so far, up to windowSize. Detection starts once the window is full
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
	bool isValid; //False if the observation was ignored because it is not usable (see dyd2Step). The codes are then those of the previous observation
};


/*
* dyd2StatusText
* Input:
*	status: type = dyd2Status, status to describe
* Output: type = string, message describing the status
*/
const char* dyd2StatusText(enum dyd2Status status);

/*
* training
* Performs the offline training part of DyD². The outer and inner maps are created in the process.
* This allow for a mapping of the training set using as less ressources as possible
* As a one-class classification method, DyD² only needs normal observations for this phase. Thus, the nominal behaviour of the system is learned from historical normal data streams.
* Observations are taken out of a sliding window and transformed into the feature space (now only statistical calculations are done) that are then stored in a sample.
* After that, for each new sample, we see if a uCluster is reachable in the detection maps.
* If it is, then the sample is counted in all the reachable uClusters.
* If not, we create a new uCluster from this sample.
* Input:
*	config: type = pointer to dyd2Config, settings of the detector
*	trainingSet: type = float[INDEX][FEATURES], 2D array containing the training set. The feature space size must be specified
*	trainingSize: type = int, size of the trainingSet
*	outerMap: type = pointer to map, outer map of DyD² to initialised
*	innerMap: type = pointer to map, inner map of DyD² to initialised
* Output: type = dyd2Status, DYD2_OK on success. Otherwise the maps must not be used
*/
enum dyd2Status training(const struct dyd2Config* config, float trainingSet[][OUTERFEATURENUMBER], int trainingSize, struct map* outerMap, struct map* innerMap);

/*
* changePointDetection
* Performs the change point detection part of the algorithm.
* A change point is defined as a "transition between different states in the process that generates the time series data"
* In DyD², the focus is on detecting anomalies represented by change point. Hence, this function is used to quickly exlude non-anomalous observations.
* Change point detection is performed using a single uCluster called rupture uCluster and a sample point.
* A change point is detected when the rupture uCluster is not reachable by the current sample point.
* In that case, the rupture uCluster is destroyed and created again from the current sample point.
* Otherwise, the rupture uCluster is updated using the sample point.
* Input:
*   Sp: type = pointer to sample, initialised sample point
*	uClRupt: type = pointer to uCluster, initialized rupture uCluster
* Output: type = bool, True if change point detected, false otherwise
*/
bool changePointDetection(const struct sample* Sp, struct uCluster* uClRupt);

/*
* anomalyDetection
* Performs the map detection part of the algorithm.
* DyD² includes two detection phases in order to distinguish critical from non-critical anomalies.
* For the first phase, point sample and outer map are used, while window sample and inner map are used for the second one.
* Anomaly detection is peformed by checking the reachability of the sample and the detection map.
* Input:
*	S: type = pointer to sample, intialized sample (you can use featureExtraction for that). It is either a point sample Sp or a window sample Sw
*	map: type = pointer to map, initialized & pre-trained map (you can use training function to do that). It can be either the outer or inner map
* Output: type = bool, True if sample is faulty, false otherwise
*/
bool anomalyDetection(const struct sample* S, const struct map* map);

/*
* featureExtraction
* Performs a feature extraction from the time window W to create a window sample Sw
* Note that this function might heavily vary depending on the studied system
* For now, only statistical features are calculated using math_HCE package
* Input:
*	config: type = pointer to dyd2Config, settings of the detector (window length and number of features)
*	window: type = float[], sliding time window storing latest observations
*	Sw: type = pointer to sample, window sample updated during the feature extraction
*	date: type = float, time date/indice of the current observation
*	dataMinMax: type = float[2], min and max of the inner map during training, used to scale the features. NULL to keep them raw
* Output: None
*/
void featureExtraction(const struct dyd2Config* config, const float window[], struct sample* Sw, float date, const float dataMinMax[2]);

/*
* mapUpdate
* Performs the update of a single detection map.
* It reflects the dynamic aspect of DyD², by integreting new knowledge about the normal behaviour of the system.
* This phase is divided into three steps:
* First, the closest uCluster is moved towards the sample, and the sample is counted in the other reachable uClusters
* Then, the uClusters that were not updated for a long time are aged with mapAgeing()
* Lastly, the uClusters that are not dense enough are replaced by a new one centered on the sample
* Input:
*	config: type = pointer to dyd2Config, settings of the detector
*	S: type = pointer to sample, normal sample to add to the map
*	map: type = pointer to map, detection map to update. It must not be empty
*	date: type = float, current date of observation
*	dataNumberMin: type = int, uClusters with this number of samples or less are replaced
* Output: None
*/
void mapUpdate(const struct dyd2Config* config, const struct sample* S, struct map* map, float date, int dataNumberMin);

/*
* dyd2Init
* Prepares a detector for the online phase, starting from trained outer and inner maps.
* The maps and the settings are copied into the state, so the originals are left untouched.
* All the other memory (window, rupture uCluster, detection codes, standby) is cleared.
* Input:
*	state: type = pointer to dyd2State, detector to initialise
*	config: type = pointer to dyd2Config, settings of the detector. Use the ones the maps were trained with
*	outerMap: type = pointer to map, trained outer map (from training() or loadMap())
*	innerMap: type = pointer to map, trained inner map (from training() or loadMap())
* Output: type = dyd2Status, DYD2_OK on success. Otherwise the detector must not be used
*/
enum dyd2Status dyd2Init(struct dyd2State* state, const struct dyd2Config* config, const struct map* outerMap, const struct map* innerMap);

/*
* dyd2Step
* Processes one new observation: this is the online phase of DyD² for a single sample.
* An observation that is not usable (NaN, infinite, or with a date that does not fit in an int) is ignored: the detector is left untouched and isValid is false in the result.
* The first windowSize observations only fill the time window, and detection starts after that.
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
*	label: type = float, true label of the observation. Only used by the label-based reset policies, which are for experiments only
* Output: type = dyd2Result, detection codes for this observation
*/
struct dyd2Result dyd2Step(struct dyd2State* state, float date, const float observation[], float label);

#endif
