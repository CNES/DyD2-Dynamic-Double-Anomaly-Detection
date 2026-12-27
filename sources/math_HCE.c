#include "math_HCE.h"


#include <math.h>
#include <stdio.h>



float absolute(float value)
{
	float result = value;
	if (value < 0)
	{
		result = -value;
	}
	return result;
}

float power(float data, int exponent)
{
	float result = 1.0;
	if (exponent < 0)
	{
		printf("\n\nWARNING in pow function: negative exponent given\n\n");
		return 0.0;
	}
	else if (exponent == 0)
	{
		printf("\n\nreturn 1 %i\n\n", exponent);
		return 1.0;
	}
	else
	{
		for (int i = 0; i < exponent; i++)
		{
			result *= data;
		}
	}
	return result;

}

float sqroot(float data)
{
	return sqrtf(data);
}



float manhattan(float x1, float x2)
{
	float distance;

	distance = x2 - x1;
	return absolute(distance);
}

float density(int dataNumber, int featureNumber, float size[])
{
	float volume = 1;
	float density;
	for (int i = 0; i < featureNumber; i++)
	{
		volume *= size[i];
	}

	density = dataNumber / volume;
	if (density < 0.0000001)
	{
		density = 0.0000001;
	}
	return density;
}




float mean(float data[], int size)
{
	float result = 0;
	for (int i = 0; i < size; i++)
	{
		result += data[i];
	}

	result = result / size;
	return result;
}

float variance(float data[], int size)
{
	float result = 0;
	float dataMean;

	dataMean = mean(data, size);
	for (int i = 0; i < size; i++)
	{
		result += power((data[i] - dataMean), 2);
	}
	result = result / (size - 1.0);
	return result;
}

float strdDev(float data[], int size)
{
	return sqroot(variance(data, size));
}

//Sum of the standardised values raised to a power. Shared by skewness and kurtosis. deviation must not be 0
static float standardisedSum(float data[], int size, float deviation, int exponent)
{
	float result = 0;
	float dataMean = mean(data, size);

	for (int i = 0; i < size; i++)
	{
		result += power((data[i] - dataMean) / deviation, exponent);
	}
	return result;
}

float skewness(float data[], int size)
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

float kurtosis(float data[], int size)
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


float median(float data[], const int size)
{
	float temp[MAXSIZEMEDIAN] = { 0 };
	float result = 0;
	for (int i = 0; i < size; i++)
	{
		temp[i] = data[i];
	}
	sortArray(temp, size);
	if (isEven(size))
	{
		result = (temp[size / 2 - 1] + temp[size / 2]) / 2.0;
	}
	else
	{
		result = temp[size / 2];
	}
	return result;
}


float MAD(float data[], int size)
{
	float med;
	float tempData[MAXSIZEMEDIAN] = { 0 };
	float result = 0;

	med = median(data, size);
	for (int i = 0; i < size; i++)
	{

		tempData[i] = absolute(data[i] - med);
	}
	result = median(tempData, size);
	return result;
}

int describeStats(float statsResult[7], float data[], int size)
{
	int featureNumber;
	float minMaxRes[2] = { 0 };
	minMax(minMaxRes, data, size);

	statsResult[0] = minMaxRes[0];
	statsResult[1] = minMaxRes[1];
	statsResult[2] = mean(data, size);
	statsResult[3] = variance(data, size);
	statsResult[4] = strdDev(data, size);
	statsResult[5] = skewness(data, size);
	statsResult[6] = kurtosis(data, size);

	return 0;
}
