/*
This file regroups the functions related to communicating with the folder system.
It means reading the data sets and the settings, and saving and loading the detection maps.
All the functions print a message on stderr when they fail.
*/

#pragma once
#ifndef INOUT_H
#define INOUT_H

#include "config.h"
#include "uCluster.h"


/*
* enum ioError
* Errors returned by the functions of this file. They are negative, so they cannot be mistaken for a number of lines.
*/
enum ioError {
	IO_OPEN = -1, //The file cannot be opened
	IO_FORMAT = -2, //The content of the file is not the expected one
	IO_TOO_LONG = -3, //The file has more data than expected
	IO_WRITE = -4, //The file cannot be fully written
	IO_READ = -5 //The file cannot be fully read
};

/*
* readTable
* Read the first columns of a file whose values are separated by commas.
* A missing value ("12,,3") is read as NaN. The other columns of the file are ignored.
* Input:
*	fileName: type = string, path of the file
*	table: type = float[], receives the values line by line. Its size must be at least maxRows * columns
*	maxRows: type = int, maximum number of lines to store
*	columns: type = int, number of columns to read
*	skippedLines: type = int, number of header lines to skip
* Output: type = int, number of lines read, or an ioError
*/
int readTable(const char fileName[], float table[], int maxRows, int columns, int skippedLines);

/*
* saveMap
* Save all the uClusters contained in a map into a file, which is overwritten if it already exists.
* The values are written with enough digits to load exactly the same map. The format is as follow:
* [Global_parameters]
* Min_value: X
* Max_value: X
*
* [uCluster]
* uCluster_number: X
* feature_number: X
* data_number: X
* density: X
* size: X,X,...
* center: X,X,...
* score: X
* creation_date: X
* last_update: X
*
* [uCluster]
* ...
* Input:
*	M: type = pointer to map, map to save
*	fileName: type = string, path of the file
* Output: type = int, 0 or an ioError
*/
int saveMap(const struct map* M, const char fileName[]);

/*
* loadMap
* Load a map saved with saveMap().
* Input:
*	M: type = pointer to map, receives the content of the file. It must not be used if the function fails
*	fileName: type = string, path of the file
* Output: type = int, 0 or an ioError
*/
int loadMap(struct map* M, const char fileName[]);

/*
* loadConfig
* Load the settings of DyD² from a text file, with one "name = value" per line. A # starts a comment.
* The settings that are not in the file keep their default value. An unknown name, a setting given twice or a value out of range is an error.
* See config/simulation.conf for the list of the settings.
* Input:
*	config: type = pointer to dyd2Config, receives the settings
*	fileName: type = string, path of the file
* Output: type = int, 0 or an ioError
*/
int loadConfig(struct dyd2Config* config, const char fileName[]);

#endif
