/*
Small helpers on arrays.
*/

#pragma once
#ifndef UTILITY_H
#define UTILITY_H

#include <stdbool.h>
#include "parameters.h"

/*
* isEven
* Check if a number is odd or even
* Input:
*	number: type = int, number to check
* Output: type = bool, true if even, false if odd
*/
bool isEven(int number);

/*
* minMax
* Find the min and max from a data set with a single feature
* Input:
*	result: type = float[2], min and max of data set (result[0] = min, result[1] = max)
*	data: type = float[INDEX], data set to analyse
*	size: type = int, length of data
* Output: None
*/
void minMax(float result[2], const float data[], int size);

/*
* minMax2D
* Find the min and max from a data sets with multiple features
* Input:
*	returnedMinMax: type = float[2], min and max of data set (returnedMinMax[0] = min, returnedMinMax[1] = max)
*	data: type = float[INDEX][FEATURE], data set to analyse
*	indexSize: type = int, length of data
* Output: None
*/
void minMax2D(float returnedMinMax[2], float data[][OUTERFEATURENUMBER], int indexSize);

/*
* shiftArray
* Shift all values of an array from one indice lower (i-1 = i) and replaces the last value by the given value in newValue
* It is done for float arrays
* Input:
*	array: type = float[INDEX], array to shift
*	size: type = int, size of the array (or last value)
*	newValue: type = float, new value to put at the end of the array
* Output: None
*/
void shiftArray(float array[], int size, float newValue);

/*
* shiftIntArray
* Same as shiftArray, for int arrays
*/
void shiftIntArray(int array[], int size, int newValue);

/*
* shift2DOuter
* Same as shiftArray, for an array of observations
* Input:
*	array: type = float[INDEX][FEATURE], array to shift
*	size: type = int, size of the array (or last value)
*	newValues: type = float[], new values to put at the end of the array
* Output: None
*/
void shift2DOuter(float array[][OUTERFEATURENUMBER], int size, const float newValues[]);

/*
* scale
* Do a min-max normalization on data set. Calculation is done as follow: data[i] = (data[i] - min) / (max - min)
* //https://en.wikipedia.org/wiki/Feature_scaling#Rescaling_(min-max_normalization)
* Input:
*	data: type = float[], data set to normalize
*	min: type = float, value scaled to 0
*	max: type = float, value scaled to 1. It must be different from min
*	size: type = int, size of the array
* Output: None
*/
void scale(float data[], float min, float max, int size);

/*
* sortArray
* Sort an array from smallest to highest value
* Input:
*	data: type = float[], data set to sort
*	size: type = int, length of data
* Output: None
*/
void sortArray(float data[], int size);

#endif
