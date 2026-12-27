#include "inout.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


static FILE* openFile(const char fileName[], const char mode[])
{
	FILE* pFile = fopen(fileName, mode);
	if (pFile == NULL)
	{
		fprintf(stderr, "ERROR: cannot open file %s: %s\n", fileName, strerror(errno));
	}
	return pFile;
}


static int formatError(const char fileName[], int lineNumber, const char message[])
{
	fprintf(stderr, "ERROR: file %s, line %i: %s\n", fileName, lineNumber, message);
	return IO_FORMAT;
}


//Closes a file that was read. Returns the given result, or IO_READ if the reading was interrupted by an error.
//Without this check, a damaged file would be mistaken for a shorter one
static int closeReadFile(FILE* pFile, const char fileName[], int result)
{
	if (ferror(pFile))
	{
		fprintf(stderr, "ERROR: cannot fully read file %s\n", fileName);
		result = IO_READ;
	}
	fclose(pFile);
	return result;
}


//Reads a whole line. Returns 1 on success, 0 if there is nothing left to read, or -1 if the line was too long and has been cut
static int readLine(FILE* pFile, char line[MAXCHARPERLINE])
{
	int c;

	if (feof(pFile) || ferror(pFile) || fgets(line, MAXCHARPERLINE, pFile) == NULL)
	{
		return 0;
	}
	if (strchr(line, '\n') != NULL || feof(pFile) || ferror(pFile))
	{
		return 1;
	}
	c = fgetc(pFile);
	if (c == EOF || c == '\n')
	{
		return 1;
	}
	while (c != EOF && c != '\n')
	{
		c = fgetc(pFile);
	}
	return -1;
}


//Removes the spaces and end of line characters at both ends of a string
static char* trim(char text[])
{
	size_t length;

	while (isspace((unsigned char)*text))
	{
		text++;
	}
	length = strlen(text);
	while (length > 0 && isspace((unsigned char)text[length - 1]))
	{
		length--;
	}
	text[length] = '\0';
	return text;
}


//Reads floats separated by commas. A missing value is read as NaN.
//Returns the number of values read, up to maxValues, or -1 if one of them is not a number
static int parseFloats(char text[], float values[], int maxValues)
{
	char* field = text;
	char* separator;
	char* end;
	int number = 0;

	while (field != NULL && number < maxValues)
	{
		separator = strchr(field, ',');
		if (separator != NULL)
		{
			*separator = '\0';
		}
		field = trim(field);
		if (*field == '\0')
		{
			values[number] = NAN;
		}
		else
		{
			values[number] = strtof(field, &end);
			if (*end != '\0')
			{
				return -1;
			}
		}
		number++;
		field = separator != NULL ? separator + 1 : NULL;
	}
	return number;
}


static bool parseInt(const char text[], int* value)
{
	char* end;
	long result;

	errno = 0;
	result = strtol(text, &end, 10);
	if (end == text || *end != '\0' || errno != 0 || result < INT_MIN || result > INT_MAX)
	{
		return false;
	}
	*value = (int)result;
	return true;
}


static bool parseFloat(const char text[], float* value)
{
	char* end;

	*value = strtof(text, &end);
	return end != text && *end == '\0' && isfinite(*value);
}


static int readTableLines(FILE* pFile, const char fileName[], float table[], int maxRows, int columns, int skippedLines)
{
	char line[MAXCHARPERLINE];
	int lineNumber = 0, blankLine = 0, rows = 0;
	int status, number;

	while ((status = readLine(pFile, line)) != 0)
	{
		lineNumber++;
		if (lineNumber <= skippedLines)
		{
			continue;
		}
		if (status < 0)
		{
			return formatError(fileName, lineNumber, "the line is too long");
		}
		if (*trim(line) == '\0')
		{
			blankLine = lineNumber;
			continue;
		}
		if (blankLine != 0) //Only allowed at the end of the file, otherwise the data and label files could be misaligned
		{
			return formatError(fileName, blankLine, "blank line between two lines of data");
		}
		if (rows >= maxRows)
		{
			fprintf(stderr, "ERROR: file %s has more than %i lines of data (see FILESIZEMAX in parameters.h)\n", fileName, maxRows);
			return IO_TOO_LONG;
		}

		number = parseFloats(line, &table[(size_t)rows * columns], columns);
		if (number < 0)
		{
			return formatError(fileName, lineNumber, "a value is not a number");
		}
		if (number < columns)
		{
			return formatError(fileName, lineNumber, "some columns are missing");
		}
		rows++;
	}
	return rows;
}


int readTable(const char fileName[], float table[], int maxRows, int columns, int skippedLines)
{
	int rows;
	FILE* pFile = openFile(fileName, "r");

	if (pFile == NULL)
	{
		return IO_OPEN;
	}
	rows = readTableLines(pFile, fileName, table, maxRows, columns, skippedLines);
	return closeReadFile(pFile, fileName, rows);
}


//9 significant digits are enough to read back exactly the same float
static void writeFloats(FILE* pFile, const char name[], const float values[], int number)
{
	fprintf(pFile, "%s: ", name);
	for (int i = 0; i < number; i++)
	{
		fprintf(pFile, i == 0 ? "%.9g" : ",%.9g", values[i]);
	}
	fprintf(pFile, "\n");
}


int saveMap(const struct map* M, const char fileName[])
{
	const struct uCluster* uCl;
	bool isWritten;
	FILE* pFile = openFile(fileName, "w");

	if (pFile == NULL)
	{
		return IO_OPEN;
	}

	fprintf(pFile, "[Global_parameters]\n");
	writeFloats(pFile, "Min_value", &M->trainMinMax[0], 1);
	writeFloats(pFile, "Max_value", &M->trainMinMax[1], 1);
	for (int i = 0; i < M->uClNumber; i++)
	{
		uCl = &M->uCl[i];
		fprintf(pFile, "\n[uCluster]\n");
		fprintf(pFile, "uCluster_number: %i\n", i);
		fprintf(pFile, "feature_number: %i\n", uCl->featureNumber);
		fprintf(pFile, "data_number: %i\n", uCl->dataNumber);
		writeFloats(pFile, "density", &uCl->density, 1);
		writeFloats(pFile, "size", uCl->size, uCl->featureNumber);
		writeFloats(pFile, "center", uCl->center, uCl->featureNumber);
		writeFloats(pFile, "score", &uCl->score, 1);
		fprintf(pFile, "creation_date: %i\n", uCl->creationDate);
		fprintf(pFile, "last_update: %i\n", uCl->lastUpdate);
	}

	isWritten = !ferror(pFile);
	if (fclose(pFile) != 0 || !isWritten)
	{
		fprintf(stderr, "ERROR: cannot write file %s\n", fileName);
		return IO_WRITE;
	}
	return 0;
}


//Reads exactly the expected number of finite values
static bool parseExactFloats(char text[], float values[], int expected)
{
	float read[MAXFEATURES + 1]; //One more, to detect values in excess

	if (parseFloats(text, read, MAXFEATURES + 1) != expected)
	{
		return false;
	}
	for (int i = 0; i < expected; i++)
	{
		if (!isfinite(read[i]))
		{
			return false;
		}
		values[i] = read[i];
	}
	return true;
}


//Reads the lines of a [uCluster] section, in the order written by saveMap(). Returns NULL, or a message in case of error
static const char* loadUCluster(FILE* pFile, struct uCluster* uCl, int expectedID, int* lineNumber)
{
	static const char* const names[] = { "uCluster_number", "feature_number", "data_number", "density", "size", "center", "score", "creation_date", "last_update" };
	char line[MAXCHARPERLINE];
	char* value;
	int ID = -1;
	bool isValid = false;

	for (int i = 0; i < (int)(sizeof(names) / sizeof(names[0])); i++)
	{
		if (readLine(pFile, line) != 1)
		{
			return "the uCluster is not complete";
		}
		(*lineNumber)++;
		value = strchr(line, ':');
		if (value == NULL)
		{
			return "a \"name: value\" line is expected";
		}
		*value = '\0';
		value = trim(value + 1);
		if (strcmp(trim(line), names[i]) != 0)
		{
			return "unexpected name in a uCluster";
		}

		switch (i)
		{
		case 0:
			isValid = parseInt(value, &ID) && ID == expectedID;
			break;
		case 1:
			isValid = parseInt(value, &uCl->featureNumber) && uCl->featureNumber >= 1 && uCl->featureNumber <= MAXFEATURES;
			break;
		case 2:
			isValid = parseInt(value, &uCl->dataNumber) && uCl->dataNumber >= 1;
			break;
		case 3:
			isValid = parseFloat(value, &uCl->density);
			break;
		case 4:
			isValid = parseExactFloats(value, uCl->size, uCl->featureNumber);
			break;
		case 5:
			isValid = parseExactFloats(value, uCl->center, uCl->featureNumber);
			break;
		case 6:
			isValid = parseFloat(value, &uCl->score);
			break;
		case 7:
			isValid = parseInt(value, &uCl->creationDate);
			break;
		case 8:
			isValid = parseInt(value, &uCl->lastUpdate);
			break;
		}
		if (!isValid)
		{
			return "invalid value in a uCluster";
		}
	}
	return NULL;
}


static int loadMapLines(FILE* pFile, struct map* M, const char fileName[])
{
	char line[MAXCHARPERLINE];
	struct uCluster uCl;
	const char* error;
	char* text;
	int lineNumber = 0;
	bool hasMin = false, hasMax = false;

	while (readLine(pFile, line) != 0)
	{
		lineNumber++;
		text = trim(line);
		if (strcmp(text, "[uCluster]") == 0)
		{
			error = loadUCluster(pFile, &uCl, M->uClNumber, &lineNumber);
			if (error != NULL)
			{
				return formatError(fileName, lineNumber, error);
			}
			if (!addMap(M, &uCl))
			{
				return formatError(fileName, lineNumber, "too many uClusters (see MAXUCLUSTERS in parameters.h)");
			}
		}
		else if (strncmp(text, "Min_value:", 10) == 0)
		{
			hasMin = parseFloat(trim(text + 10), &M->trainMinMax[0]);
		}
		else if (strncmp(text, "Max_value:", 10) == 0)
		{
			hasMax = parseFloat(trim(text + 10), &M->trainMinMax[1]);
		}
		else if (*text != '\0' && strcmp(text, "[Global_parameters]") != 0)
		{
			return formatError(fileName, lineNumber, "unexpected content in a map file");
		}
	}
	if (!hasMin || !hasMax)
	{
		return formatError(fileName, lineNumber, "Min_value or Max_value is missing or invalid");
	}
	return 0;
}


int loadMap(struct map* M, const char fileName[])
{
	int error;
	FILE* pFile;

	initMap(M);
	pFile = openFile(fileName, "r");
	if (pFile == NULL)
	{
		return IO_OPEN;
	}
	error = loadMapLines(pFile, M, fileName);
	return closeReadFile(pFile, fileName, error);
}
