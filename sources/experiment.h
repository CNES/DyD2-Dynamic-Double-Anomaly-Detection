/*
Experiments with DyD² on recorded data sets: training and detection from files, logs and confusion matrix.
None of this is needed to embed the detector, which is in DyD2.h.
*/

#pragma once
#ifndef EXPERIMENT_H
#define EXPERIMENT_H

#include <stdbool.h>
#include "config.h"
#include "uCluster.h"

#define LOGROWDYD2 5 //Number of columns in the log: iteration, date, outer code, inner code, reset
#define SCENARIONUMBER 5


/*
* struct scenario
* A set of N train sets and M test sets. Each detector trained on a train set is evaluated on all the test sets.
*/
struct scenario {
	const char* description;
	const char* trainFolder; //Path of the train folders, without their number
	int trainNumber;
	const char* testFolder; //Path of the test folders, without their number
	int testNumber;
	bool doAnomalyRemoval; //See confusionMatrix()
};

//The scenarios provided with the data sets. The paths are relative to the root of the repository
extern const struct scenario scenarios[SCENARIONUMBER];

/*
* struct summary
* Results of one or several detection runs, added up.
*/
struct summary {
	bool hasLabels; //False if the confusion matrix is not available
	int confusion[4]; //TP / FP / FN / TN
	int observationNumber;
	int anomalyNumber;
	int invalidNumber; //Observations ignored by the detector, see dyd2Step()
	double detectionTime; //In seconds, without the time spent on files
};

/*
* trainOnFile
* Train DyD² on a train set.
* Input:
*	config: type = pointer to dyd2Config, settings of the detector
*	trainFile: type = string, path of the train set
*	outerMap, innerMap: type = pointer to map, maps to train
* Output: type = bool, false if it failed. A message is then printed on stderr
*/
bool trainOnFile(const struct dyd2Config* config, const char trainFile[], struct map* outerMap, struct map* innerMap);

/*
* detectOnFile
* Run DyD² on a test set. The observations are given one by one to dyd2Step().
* If an output folder is given, four files are written in it: logDyD2.txt (all the observations), faultLogDyD2.txt (the anomalies), outerMapPost.txt and innerMapPost.txt (the maps after detection).
* Input:
*	config: type = pointer to dyd2Config, settings of the detector
*	outerMap, innerMap: type = pointer to map, trained maps. They are not modified
*	trainFile: type = string, path of the train set, written in the log
*	testFile: type = string, path of the test set
*	labelFile: type = string, path of the labels of the test set, or NULL if not available
*	outputFolder: type = string, path of an existing folder, or NULL to write no file
*	doAnomalyRemoval: type = bool, see confusionMatrix()
*	result: type = pointer to summary, the results are added to it
* Output: type = bool, false if it failed. A message is then printed on stderr
*/
bool detectOnFile(const struct dyd2Config* config, const struct map* outerMap, const struct map* innerMap, const char trainFile[], const char testFile[], const char labelFile[], const char outputFolder[], bool doAnomalyRemoval, struct summary* result);

/*
* detectionLog
* Output: type = float[INDEX][LOGROWDYD2], log of the last call to detectOnFile()
*/
float (*detectionLog(void))[LOGROWDYD2];

/*
* confusionMatrix
* Compare detection codes to the true labels.
* Input:
*	results: type = int[4], TP / FP / FN / TN. The new counts are added to it
*	isFaultPredicted: type = bool[], predictions
*	isFaultLabelled: type = bool[], true classes
*	size: type = int, number of observations
*	doAnomalyRemoval: type = bool, True to activate: when a TP is detected, count all the following consecutive faults as TP
* Output: None
*/
void confusionMatrix(int results[4], const bool isFaultPredicted[], const bool isFaultLabelled[], int size, bool doAnomalyRemoval);

/*
* runScenario
* Train and evaluate DyD² on all the pairs of train and test sets of a scenario. The files written are those of the last pair.
* The trained maps are also saved, in outerMap.txt and innerMap.txt.
* Input:
*	config: type = pointer to dyd2Config, settings of the detector
*	scenario: type = pointer to scenario, scenario to run
*	outputFolder: type = string, path of an existing folder
*	result: type = pointer to summary, receives the results of all the pairs
* Output: type = bool, false if it failed. A message is then printed on stderr
*/
bool runScenario(const struct dyd2Config* config, const struct scenario* scenario, const char outputFolder[], struct summary* result);

/*
* runSingle
* Same as runScenario for a single train and test set.
* Input:
*	labelFile: type = string, path of the labels of the test set, or NULL if not available
*/
bool runSingle(const struct dyd2Config* config, const char trainFile[], const char testFile[], const char labelFile[], const char outputFolder[], struct summary* result);

/*
* printSummary
* Print the settings and the results in the terminal.
*/
void printSummary(const struct dyd2Config* config, const struct summary* result);

#endif
