#include "utility.h"


bool isEven(int number)
{
	return number % 2 == 0;
}


void minMax(float result[2], const float data[], int size)
{
	result[0] = result[1] = data[0];
	for (int i = 1; i < size; i++)
	{
		if (result[0] > data[i])
		{
			result[0] = data[i];
		}
		if (result[1] < data[i])
		{
			result[1] = data[i];
		}
	}
}


void minMax2D(float returnedMinMax[2], float data[][OUTERFEATURENUMBER], int indexSize)
{
	returnedMinMax[0] = returnedMinMax[1] = data[0][0];
	for (int i = 0; i < indexSize; i++)
	{
		for (int j = 0; j < OUTERFEATURENUMBER; j++)
		{
			if (returnedMinMax[0] > data[i][j])
			{
				returnedMinMax[0] = data[i][j];
			}
			if (returnedMinMax[1] < data[i][j])
			{
				returnedMinMax[1] = data[i][j];
			}
		}
	}
}


void scale(float data[], float min, float max, int size)
{
	for (int i = 0; i < size; i++)
	{
		data[i] = (data[i] - min) / (max - min);
	}
}


void shiftArray(float array[], int size, float newValue)
{
	for (int i = 0; i < size - 1; i++)
	{
		array[i] = array[i + 1];
	}
	array[size - 1] = newValue;
}


void shiftIntArray(int array[], int size, int newValue)
{
	for (int i = 0; i < size - 1; i++)
	{
		array[i] = array[i + 1];
	}
	array[size - 1] = newValue;
}


void shift2DOuter(float array[][OUTERFEATURENUMBER], int size, const float newValues[])
{
	for (int i = 0; i < size - 1; i++)
	{
		for (int j = 0; j < OUTERFEATURENUMBER; j++)
		{
			array[i][j] = array[i + 1][j];
		}
	}
	for (int j = 0; j < OUTERFEATURENUMBER; j++)
	{
		array[size - 1][j] = newValues[j];
	}
}


void sortArray(float data[], int size)
{
	int min;
	float temp;

	for (int i = 0; i < size - 1; ++i)
	{
		min = i;
		for (int j = i + 1; j < size; ++j)
		{
			if (data[j] < data[min])
			{
				min = j;
			}
		}
		temp = data[min];
		data[min] = data[i];
		data[i] = temp;
	}
}
