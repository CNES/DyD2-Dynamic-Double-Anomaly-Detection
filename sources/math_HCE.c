#include "math_HCE.h"

#include <math.h>


float absolute(float value)
{
	return value < 0 ? -value : value;
}

float power(float data, int exponent)
{
	float result = 1.0;

	if (exponent < 0)
	{
		return 1.0f / power(data, -exponent);
	}
	for (int i = 0; i < exponent; i++)
	{
		result *= data;
	}
	return result;
}

float sqroot(float data)
{
	return sqrtf(data);
}


float manhattan(float x1, float x2)
{
	return absolute(x2 - x1);
}

float density(int dataNumber, int featureNumber, const float size[])
{
	float volume = 1;
	float density;
	for (int i = 0; i < featureNumber; i++)
	{
		volume *= size[i];
	}

	density = dataNumber / volume;
	if (density < 0.0000001f)
	{
		density = 0.0000001f;
	}
	return density;
}


float mean(const float data[], int size)
{
	float result = 0;
	for (int i = 0; i < size; i++)
	{
		result += data[i];
	}
	return result / size;
}

float variance(const float data[], int size)
{
	float result = 0;
	float dataMean;

	dataMean = mean(data, size);
	for (int i = 0; i < size; i++)
	{
		result += power((data[i] - dataMean), 2);
	}
	return result / (size - 1);
}

float strdDev(const float data[], int size)
{
	return sqroot(variance(data, size));
}

//Sum of the standardised values raised to a power. Shared by skewness and kurtosis. deviation must not be 0
static float standardisedSum(const float data[], int size, float deviation, int exponent)
{
	float result = 0;
	float dataMean = mean(data, size);

	for (int i = 0; i < size; i++)
	{
		result += power((data[i] - dataMean) / deviation, exponent);
	}
	return result;
}

float skewness(const float data[], int size)
{
	float deviation, factor;

	if (size < 3)
	{
		return 0;
	}
	deviation = strdDev(data, size);
	if (deviation == 0)
	{
		return 0;
	}
	factor = size / ((size - 1.0f) * (size - 2.0f));
	return factor * standardisedSum(data, size, deviation, 3);
}

float kurtosis(const float data[], int size)
{
	float deviation, firstHalf, secondHalf;

	if (size < 4)
	{
		return 0;
	}
	deviation = strdDev(data, size);
	if (deviation == 0)
	{
		return 0;
	}
	firstHalf = (size * (size + 1.0f)) / ((size - 1.0f) * (size - 2.0f) * (size - 3.0f));
	firstHalf *= standardisedSum(data, size, deviation, 4);
	secondHalf = (3 * power(size - 1.0f, 2)) / ((size - 2.0f) * (size - 3.0f));
	return firstHalf - secondHalf;
}


float median(const float data[], int size)
{
	float temp[MAXSIZEMEDIAN];

	for (int i = 0; i < size; i++)
	{
		temp[i] = data[i];
	}
	sortArray(temp, size);
	if (isEven(size))
	{
		return (temp[size / 2 - 1] + temp[size / 2]) / 2.0f;
	}
	return temp[size / 2];
}


float MAD(const float data[], int size)
{
	float med;
	float tempData[MAXSIZEMEDIAN];

	med = median(data, size);
	for (int i = 0; i < size; i++)
	{
		tempData[i] = absolute(data[i] - med);
	}
	return median(tempData, size);
}

int describeStats(float statsResult[7], const float data[], int size)
{
	minMax(statsResult, data, size);
	statsResult[2] = mean(data, size);
	statsResult[3] = variance(data, size);
	statsResult[4] = strdDev(data, size);
	statsResult[5] = skewness(data, size);
	statsResult[6] = kurtosis(data, size);
	return 7;
}
