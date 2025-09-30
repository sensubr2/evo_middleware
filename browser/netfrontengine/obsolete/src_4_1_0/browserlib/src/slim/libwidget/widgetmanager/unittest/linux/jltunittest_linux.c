/*
 * jltunittest_linux.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <stdio.h>
#include <stdlib.h>

#include "jltunittest_linux.h"

/**
 * @brief The global variable is returned. 
 *
 * @return Address of global variable
 */
TJltUnitTest*
JltUnitTest_GetInstance()
{
	return &gJltUnitTestIns;
}

void*
JltUnitTestUtil_SlimHeapInitialize(int *out_size)
{
	*out_size = JLTUNIT_SLIM_HEAP_SIZE;
	
	return malloc(*out_size);
}

void
JltUnitTestUtil_SlimHeapFinalize(void *in_heap)
{
	free(in_heap);
}

#ifdef DAILYTEST
void
JltUnitTestUtil_RecordTestHeader()
{
	FILE *fp;
	fp = fopen("dailytestlog.txt", "w");
	fprintf(fp, "[TEST START]\n");
	fclose(fp);
}

void
JltUnitTestUtil_RecordTestResult(TJltUnitTest *self)
{
	FILE *fp;
	fp = fopen("dailytestlog.txt", "a");
	fprintf(fp, "Total Tests : %d\n", self->fContext->fTotalCount);
	fprintf(fp, "     Passed : %d\n", self->fContext->fTotalCount-self->fContext->fFailCount);
	fprintf(fp, "     Failed : %d\n", self->fContext->fFailCount);
	fclose(fp);
}

void
JltUnitTestUtil_RecordMessage(slim_char *in_message)
{
	FILE *fp;
	fp = fopen("dailytestlog.txt", "a");
	fprintf(fp, "%s\n", in_message);
	fclose(fp);
}
#endif /* DAILYTEST */
