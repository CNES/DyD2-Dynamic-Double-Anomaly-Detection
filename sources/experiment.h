/*
Experiments with DyD² on recorded data sets: training and detection from files, logs and confusion matrix.
None of this is needed to embed the detector, which is in DyD2.h.
*/

#pragma once
#ifndef EXPERIMENT_H
#define EXPERIMENT_H

#include <stdbool.h>
#include "DyD2.h"


/*
* saveMaps
* Saves the outer and inner maps in a txt file.
* By doing so, it is possible to visualise the maps or load them for future use.
* Input:
*	outerMap: type = pointer to map, outer map of DyD² to initialised
*	innerMap: type = pointer to map, inner map of DyD² to initialised
*	savePath: type = string, path to the folder where the maps will be saved
* Output: type = bool, false if a file cannot be used. A message is then printed on stderr
*/
bool saveMaps(struct map outerMap, struct map innerMap, char savePath[]);

/*
* dataAcquisition
* Acquires the next observation to be processed by DyD².
* This function may be modified depending on your experiment.
* In this version, this function perform offline, and read the next value current value of a data set.
* Input:
*	iteration: type = int, index of the observation to be extracted
*	data: type = float[INDEX][OUTERFEATURE+1], 2D array containing the data set to be extracted. We put OuterFeature+1 to take the time column in consideration
*	dataSave: type = float[INDEX][OUTERFEATURE*2], 2D array used to create the logs after a DyD² run. We put OuterFeature*2 because we put scaled values as well
*	lastPoint: type = float[OUTERFEATURE], vector used to store the monitored observation.
* Output: None
*/
void dataAcquisition(int iteration, float data[][OUTERFEATURENUMBER + 1], float dataSave[][OUTERFEATURENUMBER * 2], float lastPoint[]);

/*
* resultSave
* WARNING: it is only working for a single outer feature
* Save the results of a detection phase in two .txt files. 
* Also saves the state of the outer and inner maps after detection
* 
* The first log is stating the result for each observations.
* It gives the parameters used for the detection. It is described as follow:
* Index / Time / Value / Value scaled / Outer feature detection / Inner feature detection / Reset state
* 
* The second log file only states the anomaly's iteration. It is described as follow:
* Index / Time / Value / Anomaly detected (-1 for outer / -2 for inner)
* 
* Input:
*	postMapPath: type = string, path to the folder to save the post map files
*	logFolderPath: type = string, path to the folder to save the log files
*	faultIter: type = int, number of faults recorded during the detection phase of DyD²
*	dataSave: type = float[INDEX][OUTERFEAT+1], observations of the whole detection phase
*	dataSize: type = int, index size of the dataSave parameter
*	logSave: type = float[INDEX][5], data used to create the log file
*	faultLogSave: type = float[numberOfFaults][3], data used to create the fault log file
*	state: type = pointer to dyd2State, detector whose maps are saved after detection
*	execTime: type = float, execution time of the detection phase in seconds
* Output: type = int, 0 on success, 1 if a file cannot be opened
*/
int resultSave(char postMapPath[], char logFolderPath[], int faultIter, float dataSave[][OUTERFEATURENUMBER*2], int dataSize, float logSave[][5], float faultLogSave[][3], const struct dyd2State* state, float execTime);

/*
* offlinePhase
* Perform the offline phase of DyD².
* The whole training set is read from a .txt file
* The training is performed to create both outer and inner maps by using the training() function.
* The maps are saved in a .txt file
* Input:
*	trainingPath: type = string, path of the file containing the training set
*	mapSavePath: type = string, path to the folder to save the two maps
*	outerMap: type = pointer to map, outer map to train
*	innerMap: type = pointer to map, inner map to train
* Output: type = bool, false if a file cannot be used. A message is then printed on stderr
*/
bool offlinePhase(char trainingPath[], char mapSavePath[], struct map* outerMap, struct map* innerMap);

/*
* onlinePhase
* Perform the online phase of DyD² on a whole test file.
* The observations are read from the file and given one by one to dyd2Step().
* The results of each observation are stored in the log buffers, then saved with resultSave().
* Input:
*	state: type = pointer to dyd2State, detector initialised with dyd2Init()
*	testPath: type = string, path of the file containing the test set
*	labels: type = float[INDEX][LABELNUMBERDYD2], labels of the test set, or NULL if not available. Only used by the label-based reset policies
*	postMapSavePath: type = string, path to the folder to save the two maps after the detection phase
*	logPath: type = string, path to the folder to save the log file after the detection phase
*	execTime: type = pointer to float, receives the execution time of the detection phase in seconds
* Output:
	testSize: type = int, return the size of the test set, or -1 if a file cannot be used
*/
int onlinePhase(struct dyd2State* state, char testPath[], float labels[][LABELNUMBERDYD2], char postMapSavePath[], char logPath[], float* execTime);

/*
* confusionMatrix
* Perform the confusion matrix on a data set treated by DyD²
* The log data are compared to the real labels.
*
* Input:
*	result: type = int[4], the confusion matrix result. By putting it as a global variable, it is possible to add up the results of different data sets
*	logData: type = float[INDEX][LOGROW], results of the prediction phased stored as the log file
*	testLabels: type = float[INDEX][LABELNUMBERDYD2], label file of the test set
*	trueLabelRow: type = int, row containing the true label in the testLabel variable
*	faultValue: type = int, class value of the anomaly class
*	size: type = int, Number of observations in the test set
*	doAnomalyRemoval: type = bool, True to activate: when a TP is detected, count all following consecutive positive values as TP
* Output: None
*/
void confusionMatrix(int results[4], float logData[][LOGROWDYD2], float testLabels[][LABELNUMBERDYD2], int trueLabelRow, int faultValue, int size, bool doAnomalyRemoval);

/*
* printResults
* Print the confusion matrix in the terminal
*
* Input:
*	result: type = int[4], the confusion matrix result. 
*	time: type = float[INDEX], contains the processing time for each observations of the test set 
*	trainSet: type = string, path of the file containing the train set
*	testSet: type = string, path of the file containing the test set
*	testIter: type = int, INDEX value representing the number of observations in the test set
* Output: None
*/
void printResults(int results[4], float time[], char trainSet[], char testSet[], char labelSet[], int testIter);

/*
* validation
* Perform DyD² for a set of multiple train and test set
* For N train sets:
*	DyD² is trained on N
*	for M test sets:
*		Perform the detection and confusion matrix using DyD² trained on N
* The results are saved
* 
* Input:
*	result: type = int[4], the confusion matrix result.
*	trainFolder: type = string, path of the folder containing the N train sets
*	trainIteration: type = int, Number N of train files in the folder
*	testFolder: type = string, path of the folder containing the M test set
*	testIteration: type = int, Number M of test files in the folder
*	doAnomalyRemoval: type = bool, True to activate: when a TP is detected, count all following consecutive positive values as TP (for the confusionMatric() function)
* Output: type = bool, false if a file cannot be used. A message is then printed on stderr
*/
bool validation(char trainFolder[], int trainIteration, char testFolder[], int testIteration, bool doAnomalyRemoval);

/*
* singleRun
* Perform DyD² on a single train and test set.
* DyD² is trained on the train set, then the detection is performed on the test set.
* If a label file is given, the confusion matrix is printed.
*
* Input:
*	trainFile: type = string, path of the file containing the train set
*	testFile: type = string, path of the file containing the test set
*	labelFile: type = string, path of the label file of the test set, or "NONE" if not available
* Output: type = bool, false if a file cannot be used. A message is then printed on stderr
*/
bool singleRun(char trainFile[], char testFile[], char labelFile[]);

#endif
