
#include <stdbool.h>
#include <stdio.h>
#include "parameters.h"
#include "experiment.h"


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

