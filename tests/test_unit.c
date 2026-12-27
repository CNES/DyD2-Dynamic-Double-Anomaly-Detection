/*
Tests of each part of DyD² on small examples.
Usage: test_unit OUTPUTFOLDER
*/

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "test.h"
#include "DyD2.h"
#include "experiment.h"
#include "inout.h"

#define TRAININGSIZE 500

static char tempFile[MAXPATHLENGTH]; //File rewritten by each test that needs one
static float trainingSet[TRAININGSIZE][OUTERFEATURENUMBER];
static struct map outerMap, innerMap; //Static because they are too large for the stack
static struct dyd2State detector;


static bool isClose(float value, float expected)
{
	return fabsf(value - expected) < 0.0001f;
}

//Reproducible signal between 9.5 and 10.5
static float normalValue(int i)
{
	return 10.0f + 0.5f * sinf(i * 0.7f) * cosf(i * 0.13f);
}

static void writeTemp(const char content[])
{
	FILE* pFile = fopen(tempFile, "wb");
	CHECK(pFile != NULL);
	if (pFile != NULL)
	{
		fputs(content, pFile);
		fclose(pFile);
	}
}

//Settings suited to normalValue(), and maps trained on it
static struct dyd2Config prepareDetector(void)
{
	struct dyd2Config config = dyd2DefaultConfig();
	config.uClSizeOuter = 0.1f;
	config.uClSizeInner = 0.1f;
	for (int i = 0; i < TRAININGSIZE; i++)
	{
		trainingSet[i][0] = normalValue(i);
	}
	CHECK(training(&config, trainingSet, TRAININGSIZE, &outerMap, &innerMap) == DYD2_OK);
	CHECK(dyd2Init(&detector, &config, &outerMap, &innerMap) == DYD2_OK);
	return config;
}

static struct dyd2Result step(int date, float value, float label)
{
	return dyd2Step(&detector, date, &value, label);
}


static void testMath(void)
{
	const float data[5] = { 1, 2, 3, 4, 10 };
	const float constant[5] = { 7, 7, 7, 7, 7 };
	float stats[7];

	CHECK(sqroot(9) == 3);
	CHECK(sqroot(0) == 0);
	CHECK(isnan(sqroot(NAN))); //The original version never returned
	CHECK(power(2, 3) == 8 && power(2, 0) == 1 && power(2, -1) == 0.5f);
	CHECK(mean(data, 5) == 4);
	CHECK(variance(data, 5) == 12.5f);
	CHECK(median(data, 5) == 3 && median(data, 4) == 2.5f);
	CHECK(MAD(data, 5) == 1);
	CHECK(isClose(skewness(data, 5), 1.697056f)); //Same as SKEW in a spreadsheet
	CHECK(isClose(kurtosis(data, 5), 3.152f)); //Same as KURT in a spreadsheet
	CHECK(skewness(constant, 5) == 0 && kurtosis(constant, 5) == 0);
	CHECK(describeStats(stats, data, 5) == 7);
	CHECK(stats[0] == 1 && stats[1] == 10 && stats[2] == 4);
}


static void testUCluster(void)
{
	const float size[2] = { 1, 1 }, far[2] = { 0.4f, 0 }, near[2] = { 0, 0.1f }, origin[2] = { 0, 0 };
	struct sample S, other;
	struct uCluster uCl;

	initMap(&outerMap);
	initSample(&S, 2, 5, far);
	initUCluster(&uCl, &S, size);
	CHECK(addMap(&outerMap, &uCl));
	initSample(&S, 2, 5, near);
	initUCluster(&uCl, &S, size);
	CHECK(addMap(&outerMap, &uCl));

	//The distance takes all the dimensions into account
	initSample(&S, 2, 8, origin);
	CHECK(isClose(reachable(&outerMap.uCl[0], &S), 0.4f) && isClose(reachable(&outerMap.uCl[1], &S), 0.1f));
	CHECK(closestReachableUCl(&outerMap, &S) == 1 && closestUCl(&outerMap, &S) == 1);
	initSample(&other, 1, 8, origin);
	CHECK(reachable(&uCl, &other) == -1);

	CHECK(countInReachable(&outerMap, &S, 1));
	CHECK(outerMap.uCl[0].dataNumber == 2 && outerMap.uCl[0].density == 2 && outerMap.uCl[0].lastUpdate == 8);
	CHECK(outerMap.uCl[1].dataNumber == 1);

	updateUCluster(&uCl, &S);
	CHECK(isClose(uCl.center[1], 0.05f) && uCl.dataNumber == 2);

	//A full map is left untouched
	while (outerMap.uClNumber < MAXUCLUSTERS)
	{
		CHECK(addMap(&outerMap, &uCl));
	}
	CHECK(!addMap(&outerMap, &uCl));
	CHECK(outerMap.uClNumber == MAXUCLUSTERS);
}


//Only the uClusters that were not updated for a long time get old, then they are replaced
static void testAgeing(void)
{
	const float size[1] = { 0.1f }, oldValue[1] = { 0 }, newValue[1] = { 1 };
	struct dyd2Config config = dyd2DefaultConfig();
	struct sample S;
	struct uCluster uCl;

	initMap(&outerMap);
	initSample(&S, 1, 0, oldValue);
	initUCluster(&uCl, &S, size);
	setUClusterDensity(&uCl, 100, 0);
	addMap(&outerMap, &uCl);
	initSample(&S, 1, 40, newValue);
	initUCluster(&uCl, &S, size);
	setUClusterDensity(&uCl, 100, 40);
	addMap(&outerMap, &uCl);

	mapAgeing(&outerMap, 50, 50, 0.5f);
	CHECK(outerMap.uCl[0].dataNumber == 100);
	mapAgeing(&outerMap, 51, 50, 0.5f);
	CHECK(outerMap.uCl[0].dataNumber == 50 && isClose(outerMap.uCl[0].density, 500));
	CHECK(outerMap.uCl[1].dataNumber == 100);

	config.ageLimit = 50;
	config.agePenalty = 0;
	initSample(&S, 1, 60, newValue);
	mapUpdate(&config, &S, &outerMap, 60, config.outerDensityThreshold);
	CHECK(outerMap.uCl[0].center[0] == 1 && outerMap.uCl[0].dataNumber == config.replacedDataNumber);
	CHECK(outerMap.uCl[1].dataNumber == 101);
}


static void testTrainingErrors(void)
{
	struct dyd2Config config = prepareDetector();

	CHECK(training(&config, trainingSet, config.windowSize, &outerMap, &innerMap) == DYD2_TOO_FEW_DATA);
	CHECK(training(&config, trainingSet, config.windowSize + 1, &outerMap, &innerMap) == DYD2_OK);

	trainingSet[100][0] = NAN;
	CHECK(training(&config, trainingSet, TRAININGSIZE, &outerMap, &innerMap) == DYD2_INVALID_DATA);
	trainingSet[100][0] = INFINITY;
	CHECK(training(&config, trainingSet, TRAININGSIZE, &outerMap, &innerMap) == DYD2_INVALID_DATA);

	for (int i = 0; i < TRAININGSIZE; i++)
	{
		trainingSet[i][0] = 12;
	}
	CHECK(training(&config, trainingSet, TRAININGSIZE, &outerMap, &innerMap) == DYD2_CONSTANT_DATA);

	config.windowSize = MAXWINDOWSIZE + 1;
	CHECK(training(&config, trainingSet, TRAININGSIZE, &outerMap, &innerMap) == DYD2_INVALID_CONFIG);
	CHECK(dyd2Init(&detector, &config, &outerMap, &innerMap) == DYD2_INVALID_CONFIG);
}


static void testFullMap(void)
{
	static float ramp[MAXUCLUSTERS * 2][OUTERFEATURENUMBER];
	struct dyd2Config config = dyd2DefaultConfig();

	config.uClSizeOuter = 0.0001f;
	for (int i = 0; i < MAXUCLUSTERS * 2; i++)
	{
		ramp[i][0] = (float)i;
	}
	CHECK(training(&config, ramp, MAXUCLUSTERS * 2, &outerMap, &innerMap) == DYD2_MAP_FULL);
	CHECK(outerMap.uClNumber == MAXUCLUSTERS);
}


static void testInitErrors(void)
{
	struct dyd2Config config = prepareDetector();

	config.innerFeatureNumber = 3; //The maps were trained with 4 features
	CHECK(dyd2Init(&detector, &config, &outerMap, &innerMap) == DYD2_INVALID_MAP);
	config.innerFeatureNumber = 4;
	initMap(&innerMap);
	CHECK(dyd2Init(&detector, &config, &outerMap, &innerMap) == DYD2_INVALID_MAP);
}


static void testDetection(void)
{
	struct dyd2Config config = prepareDetector();
	struct dyd2Result result;

	for (int i = 0; i < 100; i++)
	{
		result = step(i, normalValue(i), 0);
		CHECK(result.isValid && result.newAnomaly == 0);
	}
	result = step(100, 50, FAULTVALUE);
	CHECK(result.newAnomaly == -1 && result.codeOuter == -1 && !result.reset);
	result = step(101, 50, FAULTVALUE); //Standby: same anomaly
	CHECK(result.newAnomaly == 0 && result.codeOuter == -1 && !result.reset);
	result = step(102, normalValue(102), 0);
	CHECK(result.codeOuter == 0 && result.reset);

	//An anomaly in the first observations is not detected, but must not break anything
	CHECK(dyd2Init(&detector, &config, &outerMap, &innerMap) == DYD2_OK);
	for (int i = 0; i < config.windowSize; i++)
	{
		CHECK(step(i, 50, 0).newAnomaly == 0);
	}
}


//Date of standby exit for a reset policy, for a fault labelled between 100 and 109, and a signal back to normal at 105
static int resetDate(enum resetPolicy policy)
{
	struct dyd2Config config = prepareDetector();

	config.resetPolicy = policy;
	CHECK(dyd2Init(&detector, &config, &outerMap, &innerMap) == DYD2_OK);
	for (int i = 0; i < 100; i++)
	{
		step(i, normalValue(i), 0);
	}
	for (int i = 100; i < 120; i++)
	{
		if (step(i, i < 105 ? 50 : normalValue(i), i < 110 ? FAULTVALUE : 0).reset)
		{
			return i;
		}
	}
	return -1;
}

static void testResetPolicies(void)
{
	CHECK(resetDate(RESET_ALWAYS) == 101);
	CHECK(resetDate(RESET_OUTER_MAP) == 105);
	CHECK(resetDate(RESET_LABEL) == 110);
	CHECK(resetDate(RESET_LABEL_AND_OUTER_MAP) == 110);
}


//Invalid observations must give the same detections on the rest of the signal as if they had not existed
static void testInvalidObservations(void)
{
	static struct dyd2State expectedDetector;
	const float invalidValues[3] = { NAN, INFINITY, -INFINITY };
	struct dyd2Result result, expected;
	float value;

	prepareDetector();
	expectedDetector = detector;
	for (int i = 0; i < 300; i++)
	{
		if (i % 7 == 0) //Including during the first observations
		{
			CHECK(!step(i, invalidValues[i % 3], 0).isValid);
		}
		value = i % 50 == 49 ? 50 : normalValue(i);
		expected = dyd2Step(&expectedDetector, i, &value, 0);
		result = step(i, value, 0);
		CHECK(result.isValid && result.codeOuter == expected.codeOuter && result.codeInner == expected.codeInner);
		CHECK(result.newAnomaly == expected.newAnomaly && result.reset == expected.reset);
	}
	value = 10;
	CHECK(!dyd2Step(&detector, NAN, &value, 0).isValid);
	CHECK(!dyd2Step(&detector, 3e9f, &value, 0).isValid); //Does not fit in an int
	CHECK(dyd2Step(&detector, 2e9f, &value, 0).isValid);
}


static void testExtremeSettings(void)
{
	const int windowSizes[3] = { 2, 3, MAXWINDOWSIZE };
	struct dyd2Config config = prepareDetector();

	for (int w = 0; w < 3; w++)
	{
		for (int features = 1; features <= MAXINNERFEATURES; features++)
		{
			config.windowSize = windowSizes[w];
			config.innerFeatureNumber = features;
			CHECK(training(&config, trainingSet, TRAININGSIZE, &outerMap, &innerMap) == DYD2_OK);
			CHECK(dyd2Init(&detector, &config, &outerMap, &innerMap) == DYD2_OK);
			for (int i = 0; i < TRAININGSIZE; i++)
			{
				CHECK(step(i, trainingSet[i][0], 0).codeOuter != -1); //The outer map contains all the training set
			}
			CHECK(step(TRAININGSIZE, 50, 0).codeOuter == -1);
		}
	}
}


//A value seen once during training is forgotten at the first update by default, and kept with protectSparseClusters
static void testSparseClusters(void)
{
	const float rareValue = 14;

	for (int protect = 0; protect <= 1; protect++)
	{
		struct dyd2Config config = prepareDetector();
		config.protectSparseClusters = protect;
		trainingSet[250][0] = rareValue;
		CHECK(training(&config, trainingSet, TRAININGSIZE, &outerMap, &innerMap) == DYD2_OK);
		CHECK(dyd2Init(&detector, &config, &outerMap, &innerMap) == DYD2_OK);
		for (int i = 0; i < 50; i++)
		{
			step(i, normalValue(i), 0);
		}
		CHECK(step(50, rareValue, 0).codeOuter == (protect ? 1 : -1));
	}
}


static int readTemp(const char content[], float table[][2], int maxRows)
{
	writeTemp(content);
	return readTable(tempFile, &table[0][0], maxRows, 2, 1);
}

static void testReadTable(void)
{
	float table[3][2];
	char longLine[MAXCHARPERLINE * 3];

	CHECK(readTemp("header\n1,2\n3,4.5\n", table, 3) == 2);
	CHECK(table[0][0] == 1 && table[0][1] == 2 && table[1][0] == 3 && table[1][1] == 4.5f);
	CHECK(readTemp("header\r\n 1 , 2 ,9\r\n3,-4e1", table, 3) == 2); //Windows file, third column, no end of line at the end
	CHECK(table[0][1] == 2 && table[1][1] == -40);
	CHECK(readTemp("header\n1,\n2,nan\n", table, 3) == 2 && isnan(table[0][1]) && isnan(table[1][1]));
	CHECK(readTemp("header\n1,2\n\n\n", table, 3) == 1);
	CHECK(readTemp("header\n", table, 3) == 0);
	CHECK(readTemp("", table, 3) == 0);
	CHECK(readTemp("header\n1,2\n3,4\n5,6\n", table, 3) == 3);

	printf("(the errors below are expected)\n");
	CHECK(readTable("missing/file.txt", &table[0][0], 3, 2, 1) == IO_OPEN);
	CHECK(readTable("tests", &table[0][0], 3, 2, 1) == IO_READ); //A folder can be opened but not read, as a damaged file
	CHECK(readTemp("header\n1,2\n3,4\n5,6\n7,8\n", table, 3) == IO_TOO_LONG);
	CHECK(readTemp("header\n1,2\n\n3,4\n", table, 3) == IO_FORMAT);
	CHECK(readTemp("header\n1\n", table, 3) == IO_FORMAT);
	CHECK(readTemp("header\n1,2x\n", table, 3) == IO_FORMAT);
	CHECK(readTemp("header\n1;2\n", table, 3) == IO_FORMAT);
	memset(longLine, '1', sizeof(longLine) - 1);
	longLine[sizeof(longLine) - 1] = '\0';
	memcpy(longLine, "header\n", 7);
	CHECK(readTemp(longLine, table, 3) == IO_FORMAT);
	longLine[6] = '-'; //The header itself can be long
	longLine[sizeof(longLine) - 5] = '\n';
	longLine[sizeof(longLine) - 3] = ',';
	CHECK(readTemp(longLine, table, 3) == 1 && table[0][0] == 1 && table[0][1] == 1);
}


static bool isSameConfig(const struct dyd2Config* a, const struct dyd2Config* b)
{
	return a->windowSize == b->windowSize && a->uClSizeRupture == b->uClSizeRupture && a->uClSizeOuter == b->uClSizeOuter
		&& a->uClSizeInner == b->uClSizeInner && a->innerFeatureNumber == b->innerFeatureNumber
		&& a->outerDensityThreshold == b->outerDensityThreshold && a->innerDensityThreshold == b->innerDensityThreshold
		&& a->ageLimit == b->ageLimit && a->agePenalty == b->agePenalty && a->replacedDataNumber == b->replacedDataNumber
		&& a->protectSparseClusters == b->protectSparseClusters && a->resetPolicy == b->resetPolicy;
}

static int loadTemp(struct dyd2Config* config, const char content[])
{
	writeTemp(content);
	return loadConfig(config, tempFile);
}

static void testConfig(void)
{
	const char* const invalidContents[] = {
		"windowsize = 20\n", "window_size 20\n", "window_size = \n", "window_size = 20.5\n", "window_size = 1\n", "window_size = 201\n",
		"window_size = 99999999999999999999\n", "outer_cluster_size = 0\n", "outer_cluster_size = 0,05\n", "inner_cluster_size = nan\n",
		"rupture_cluster_size = -1\n", "inner_feature_number = 7\n", "outer_density_threshold = -1\n", "inner_density_threshold = 99\n",
		"age_limit = -5\n", "age_penalty = 1.1\n", "protect_sparse_clusters = yes\n", "reset_policy = 4\n", "window_size = 20\nwindow_size = 30\n" };
	struct dyd2Config config, expected = dyd2DefaultConfig();

	CHECK(dyd2CheckConfig(&expected) == NULL);
	CHECK(loadConfig(&config, "config/simulation.conf") == 0 && isSameConfig(&config, &expected));
	CHECK(loadTemp(&config, "") == 0 && isSameConfig(&config, &expected));

	expected.uClSizeOuter = 0.06f;
	expected.uClSizeInner = 0.03f;
	expected.ageLimit = 500;
	CHECK(loadConfig(&config, "config/heavy_ion.conf") == 0 && isSameConfig(&config, &expected));

	CHECK(loadTemp(&config, "# comment\r\n\r\n window_size=30 # comment\r\nprotect_sparse_clusters = true\r\nreset_policy = 0") == 0);
	CHECK(config.windowSize == 30 && config.protectSparseClusters && config.resetPolicy == RESET_ALWAYS);

	printf("(the errors below are expected)\n");
	CHECK(loadConfig(&config, "missing.conf") == IO_OPEN);
	CHECK(loadConfig(&config, "config") == IO_READ); //Folder
	for (size_t i = 0; i < sizeof(invalidContents) / sizeof(invalidContents[0]); i++)
	{
		CHECK(loadTemp(&config, invalidContents[i]) == IO_FORMAT);
	}
}


static void testMapFile(void)
{
	static struct map loaded;
	static char content[200000];
	struct uCluster uCl;
	struct sample S;
	float values[MAXFEATURES], size[MAXFEATURES];
	size_t length;
	bool isSame = true;
	FILE* pFile;

	//The largest uCluster allowed: its lines are longer than the buffer of the original version
	for (int i = 0; i < MAXFEATURES; i++)
	{
		values[i] = -1.0f / (3 + i) * 1e-10f;
		size[i] = 1.0f / 3;
	}
	initMap(&outerMap);
	outerMap.trainMinMax[0] = 1.0f / 3;
	outerMap.trainMinMax[1] = 1e7f / 3;
	initSample(&S, MAXFEATURES, 12, values);
	initUCluster(&uCl, &S, size);
	addMap(&outerMap, &uCl);
	uCl.dataNumber = 1234567;
	addMap(&outerMap, &uCl);

	CHECK(saveMap(&outerMap, tempFile) == 0);
	CHECK(loadMap(&loaded, tempFile) == 0);
	CHECK(loaded.uClNumber == 2 && memcmp(loaded.trainMinMax, outerMap.trainMinMax, sizeof(loaded.trainMinMax)) == 0);
	for (int i = 0; i < loaded.uClNumber; i++)
	{
		isSame = isSame && memcmp(&loaded.uCl[i], &outerMap.uCl[i], sizeof(struct uCluster)) == 0;
	}
	CHECK(isSame);

	//A file cut anywhere must never be accepted with a wrong uCluster, nor crash
	pFile = fopen(tempFile, "rb");
	length = pFile != NULL ? fread(content, 1, sizeof(content) - 1, pFile) : 0;
	CHECK(length > 0);
	if (pFile != NULL)
	{
		fclose(pFile);
	}
	content[length / 2] = '\0';
	printf("(the errors below are expected)\n");
	writeTemp(content);
	CHECK(loadMap(&loaded, tempFile) == IO_FORMAT);
	writeTemp("[Global_parameters]\nMin_value: 0\n");
	CHECK(loadMap(&loaded, tempFile) == IO_FORMAT);
	writeTemp("not a map\n");
	CHECK(loadMap(&loaded, tempFile) == IO_FORMAT);
	CHECK(loadMap(&loaded, "missing.txt") == IO_OPEN);
	CHECK(loadMap(&loaded, "config") == IO_READ); //Folder
	CHECK(saveMap(&outerMap, "missing/map.txt") == IO_OPEN);
}


static void testConfusionMatrix(void)
{
	const bool predicted[8] = { 0, 1, 0, 1, 0, 0, 0, 1 };
	const bool labelled[8] = { 0, 0, 1, 1, 1, 1, 0, 1 };
	int results[4] = { 0 }, removal[4] = { 0 };

	confusionMatrix(results, predicted, labelled, 8, false);
	CHECK(results[0] == 2 && results[1] == 1 && results[2] == 3 && results[3] == 2);
	confusionMatrix(removal, predicted, labelled, 8, true);
	CHECK(removal[0] == 4 && removal[1] == 1 && removal[2] == 1 && removal[3] == 2);
}


//Files that do not match must be refused, instead of giving wrong scores
static void testDetectOnFile(void)
{
	const char trainFile[] = "datas/trainSet/simulation/datas1/normalCurrent.txt";
	const char testFile[] = "datas/testSet/destructiveAnomalies/datas1/dataSet.txt";
	struct dyd2Config config = dyd2DefaultConfig();
	struct summary result = { 0 };

	CHECK(trainOnFile(&config, trainFile, &outerMap, &innerMap));
	CHECK(detectOnFile(&config, &outerMap, &innerMap, trainFile, testFile, NULL, NULL, false, &result));
	CHECK(result.observationNumber == 1000 && !result.hasLabels && result.anomalyNumber > 0);

	printf("(the errors below are expected)\n");
	CHECK(!detectOnFile(&config, &outerMap, &innerMap, trainFile, testFile, "datas/testSet/heavyIon/datas1/statusData.txt", NULL, false, &result));
	CHECK(!detectOnFile(&config, &outerMap, &innerMap, trainFile, testFile, NULL, "missing", false, &result));
	config.resetPolicy = RESET_LABEL;
	CHECK(!detectOnFile(&config, &outerMap, &innerMap, trainFile, testFile, NULL, NULL, false, &result));
	CHECK(!trainOnFile(&config, "missing.txt", &outerMap, &innerMap));
}


int main(int argc, char* argv[])
{
	if (argc != 2)
	{
		printf("Usage: test_unit OUTPUTFOLDER\n");
		return EXIT_FAILURE;
	}
	snprintf(tempFile, sizeof(tempFile), "%s/unit.txt", argv[1]);

	testMath();
	testUCluster();
	testAgeing();
	testTrainingErrors();
	testFullMap();
	testInitErrors();
	testDetection();
	testResetPolicies();
	testInvalidObservations();
	testExtremeSettings();
	testSparseClusters();
	testReadTable();
	testConfig();
	testMapFile();
	testConfusionMatrix();
	testDetectOnFile();
	return testOutcome("unit tests");
}
