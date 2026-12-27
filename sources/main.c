
#include <stdbool.h>
#include <stdio.h>
#include "parameters.h"
#include "experiment.h"


bool runDyD2(void)
{
	return singleRun(TRAINFILE, TESTFILE, LABELTESTFILE);
}


int main(void)
{
	bool isDone = false;

	if (DOCROSSVALIDATION)
	{
		switch (WHICHDATASET)
		{
			case 0:
				isDone = validation("datas/trainSet/heavyIon/datas", 2, "datas/testSet/heavyIon/datas", 3, false);
				break;
		
			case 1:
				isDone = validation("datas/trainSet/simulation/datas", 2, "datas/testSet/destructiveAnomalies/datas", 4, false);
				break;
		
			case 2:
				isDone = validation("datas/trainSet/simulation/datas", 2, "datas/testSet/smallAnomalies/datas", 4, true);
				break;
		
			case 3:
				isDone = validation("datas/trainSet/simulation/datas", 2, "datas/testSet/dynamicDestructiveAnomalies/datas", 2, false);
				break;
		
			case 4:
				isDone = validation("datas/trainSet/simulation/datas", 2, "datas/testSet/dynamicSmallAnomalies/datas", 2, true);
				break;

			default:
				printf("\nWARNING: wrong value entered for [WhichDataSet] parameter\n");
		}
	}
	else
	{
		isDone = runDyD2();
	}
	return isDone ? 0 : 1;
}

