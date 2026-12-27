#include "utility.h"


bool isEven(int number)
{
	if (number % 2 == 0)
	{
		return true;
	}
	else
	{
		return false;
	}
}

void minMax(float result[2], float data[], int size)
{
	float min, max;
	min = max = data[0];
	for (int i = 1; i < size; i++)
	{
		if (min > data[i])
		{
			min = data[i];
		}
		if (max < data[i])
		{
			max = data[i];
		}
	}
	result[0] = min;
	result[1] = max;
}

void minMax2D(float returnedMinMax[], float data[][OUTERFEATURENUMBER], int indexSize, int featureNumber)
{
	returnedMinMax[0] = returnedMinMax[1] = data[0][0];
	for (int i = 0; i < indexSize; i++)
	{
		for (int j = 0; j < featureNumber; j++)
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

void shift2DOuter(float array[][OUTERFEATURENUMBER], int size, float newValues[])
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
