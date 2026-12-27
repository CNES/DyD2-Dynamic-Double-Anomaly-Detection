/*
Build-time parameters of DyD²: array sizes and file layout.
The settings of the algorithm are not here: they are read at runtime, see config.h and the config folder.
*/

#pragma once
#ifndef PARAMETERS_DYD2
#define PARAMETERS_DYD2


//Memory used by the detector
#define MAXWINDOWSIZE 200 //Maximum length of the sliding time window
#define MAXUCLUSTERS 750 //Maximum number of uClusters in a map
#define MAXFEATURES 15 //Maximum number of features of a uCluster
#define MAXINNERFEATURES 6 //Number of inner features available, see computeFeatures() in DyD2.c
#define OUTERFEATURENUMBER 1 //Number of outer features. The inner features are only extracted from the first one


//File layout
#define FILESIZEMAX 100000 //Maximum number of observations in a data set
#define MAXPATHLENGTH 500 //Maximum length of a path name
#define MAXCHARPERLINE 500 //Maximum number of characters per line in the files
#define SKIPPINGLINE 2 //Number of header lines in the data files and in the label files
#define ROWNUMBER 2 //Number of columns read in a data file
#define INDEX 0 //Column of the dates in a data file
#define FEATUREROW 1 //Column of the observations in a data file
#define LABELNUMBERDYD2 11 //Number of columns in a label file
#define LABELROW 0 //Column of the true class in a label file
#define FAULTVALUE 5 //Class considered as a fault in a label file


#if OUTERFEATURENUMBER > MAXFEATURES || MAXINNERFEATURES > MAXFEATURES
#error "MAXFEATURES is too small"
#endif
#if ROWNUMBER < OUTERFEATURENUMBER + FEATUREROW
#error "ROWNUMBER is too small to read all the outer features"
#endif

#endif
