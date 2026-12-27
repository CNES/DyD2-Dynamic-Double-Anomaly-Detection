/*
Minimal test helpers, to keep the tests free of any dependency.
*/

#pragma once
#ifndef TEST_H
#define TEST_H

#include <stdio.h>

static int checkNumber = 0;
static int failureNumber = 0;

//Counts a check, and prints its location if it fails
#define CHECK(condition) \
	do \
	{ \
		checkNumber++; \
		if (!(condition)) \
		{ \
			failureNumber++; \
			printf("FAILED %s:%i: %s\n", __FILE__, __LINE__, #condition); \
		} \
	} while (0)

//Prints the outcome. Returns the exit code of the test program
static int testOutcome(const char name[])
{
	printf("%s: %i checks, %i failures\n", name, checkNumber, failureNumber);
	return failureNumber == 0 ? 0 : 1;
}

#endif
