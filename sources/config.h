/*
Runtime settings of DyD². They can be changed without rebuilding, see loadConfig() in inout.h.
The array sizes, which must be known at build time, are in parameters.h.
*/

#pragma once
#ifndef CONFIG_DYD2_H
#define CONFIG_DYD2_H

#include <stdbool.h>


/*
* enum resetPolicy
* What makes DyD² leave standby after an anomaly.
* The two label-based policies are for experiments only: the true labels are unknown on a real system.
*/
enum resetPolicy {
	RESET_ALWAYS = 0, //At the next observation. Used to count false alarms on a data set without faults
	RESET_OUTER_MAP = 1, //When the observation is reachable by the outer map
	RESET_LABEL = 2, //When the observation is labelled as normal
	RESET_LABEL_AND_OUTER_MAP = 3 //When both conditions are met
};

/*
* struct dyd2Config
* All the settings of a detector.
*/
struct dyd2Config {
	int windowSize; //Sliding time window length. Used to extract inner features from an observation
	float uClSizeRupture; //Size of the rupture uCluster
	float uClSizeOuter; //Size of all uClusters in the outer map
	float uClSizeInner; //Size of all uClusters in the inner map
	int innerFeatureNumber; //Number of inner features, taken in this order: mean, variance, standard deviation, MAD, min, max
	int outerDensityThreshold; //An outer uCluster with this number of samples or less is replaced
	int innerDensityThreshold; //An inner uCluster with this number of samples or less is replaced
	float ageLimit; //Time before ageing begins, in the unit of the dates of the data set (not a number of observations)
	float agePenalty; //Penalty given to an old uCluster: newDataNumber = agePenalty * oldDataNumber
	int replacedDataNumber; //Data number given to a uCluster created in place of a removed one
	bool protectSparseClusters; //False: trained uClusters at the density threshold are replaced at the first update. True: they are kept until they age
	enum resetPolicy resetPolicy;
};

/*
* dyd2DefaultConfig
* Output: type = dyd2Config, the default settings (those of config/simulation.conf)
*/
struct dyd2Config dyd2DefaultConfig(void);

/*
* dyd2CheckConfig
* Verify that all settings are usable.
* Input:
*	config: type = pointer to dyd2Config, settings to verify
* Output: type = string, NULL if the settings are valid, otherwise a message naming the first invalid setting
*/
const char* dyd2CheckConfig(const struct dyd2Config* config);

#endif
