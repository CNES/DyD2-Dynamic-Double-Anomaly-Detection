
#include <stdbool.h>
#include "parameters.h"
#include "DyD2.h"
#include "inout.h"


void validationMain()
{
	char trainFolder[] = "H:\\DIAG_RAD\\DataSets\\endThesisValidationData\\simulations\\trainSet\\destructiveLatch\\datas";
	int trainIteration = 1;
	char testFolder[] = "H:\\DIAG_RAD\\DataSets\\endThesisValidationData\\simulations\\testSet\\smallLinearDeviationMicroLatch\\datas";
	int testIteration = 1;
	bool doAnomalyRemoval = false;

	validation(trainFolder, trainIteration, testFolder, testIteration, doAnomalyRemoval);
}


void runDyD2()
{
	singleRun(TRAINFILE, TESTFILE, LABELTESTFILE);
}


int main(void)
{
	if (DOCROSSVALIDATION)
	{
		switch (WHICHDATASET)
		{
			case 0:
				validation("datas/trainSet/heavyIon/datas", 2, "datas/testSet/heavyIon/datas", 3, false);
				break;
		
			case 1:
				validation("datas/trainSet/simulation/datas", 2, "datas/testSet/destructiveAnomalies/datas", 4, false);
				break;
		
			case 2:
				validation("datas/trainSet/simulation/datas", 2, "datas/testSet/smallAnomalies/datas", 4, true);
				break;
		
			case 3:
				validation("datas/trainSet/simulation/datas", 2, "datas/testSet/dynamicDestructiveAnomalies/datas", 2, false);
				break;
		
			case 4:
				validation("datas/trainSet/simulation/datas", 2, "datas/testSet/dynamicSmallAnomalies/datas", 2, true);
				break;

			default:
				printf("\nWARNING: wrong value entered for [WhichDataSet] parameter\n");
		}
	}
	else
	{
		runDyD2();
	}
	return 0;
}

