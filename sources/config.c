#include "config.h"

#include <math.h>
#include <stddef.h>
#include "parameters.h"

//Turns a build-time constant into text, to use it in a message
#define TEXT_(x) #x
#define TEXT(x) TEXT_(x)


struct dyd2Config dyd2DefaultConfig(void)
{
	struct dyd2Config config;

	config.windowSize = 20;
	config.uClSizeRupture = 0.20f;
	config.uClSizeOuter = 0.01f;
	config.uClSizeInner = 0.05f;
	config.innerFeatureNumber = 4;
	config.outerDensityThreshold = 2;
	config.innerDensityThreshold = 2;
	config.ageLimit = 10000.0f;
	config.agePenalty = 0.975f;
	config.replacedDataNumber = 99;
	config.protectSparseClusters = false;
	config.resetPolicy = RESET_OUTER_MAP;
	return config;
}


static bool isPositive(float value)
{
	return isfinite(value) && value > 0;
}


const char* dyd2CheckConfig(const struct dyd2Config* config)
{
	if (config->windowSize < 2 || config->windowSize > MAXWINDOWSIZE)
	{
		return "window_size must be between 2 and " TEXT(MAXWINDOWSIZE);
	}
	if (!isPositive(config->uClSizeRupture))
	{
		return "rupture_cluster_size must be greater than 0";
	}
	if (!isPositive(config->uClSizeOuter))
	{
		return "outer_cluster_size must be greater than 0";
	}
	if (!isPositive(config->uClSizeInner))
	{
		return "inner_cluster_size must be greater than 0";
	}
	if (config->innerFeatureNumber < 1 || config->innerFeatureNumber > MAXINNERFEATURES)
	{
		return "inner_feature_number must be between 1 and " TEXT(MAXINNERFEATURES);
	}
	if (config->outerDensityThreshold < 0)
	{
		return "outer_density_threshold must be 0 or more";
	}
	if (config->innerDensityThreshold < 0)
	{
		return "inner_density_threshold must be 0 or more";
	}
	if (!isfinite(config->ageLimit) || config->ageLimit < 0)
	{
		return "age_limit must be 0 or more";
	}
	if (!isfinite(config->agePenalty) || config->agePenalty < 0 || config->agePenalty > 1)
	{
		return "age_penalty must be between 0 and 1";
	}
	if (config->replacedDataNumber <= config->outerDensityThreshold || config->replacedDataNumber <= config->innerDensityThreshold)
	{
		return "replaced_data_number must be greater than both density thresholds";
	}
	if (config->resetPolicy < RESET_ALWAYS || config->resetPolicy > RESET_LABEL_AND_OUTER_MAP)
	{
		return "reset_policy must be between 0 and 3";
	}
	return NULL;
}
