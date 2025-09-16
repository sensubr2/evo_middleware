
/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup developer_test developer_test
 * @{
 */
/**
 * 
 * @file   developer_test.c
 * @author Yigal Reiss
 * @date   Sun Oct 17 12:16:36 IST 2010
 * 
 * @brief  CUnit playback tests for MS regression.
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include "ms.h"
#include "ms_test.h"
#include "helpers.h"
#include "CUnit.h"
//#include "systemlocator.h"


/* project include files */						    
#include <unistd.h> /* sleep() */
#include <stdio.h> /* printf() */
#include <sys/time.h> /* gettimeofday() */
#include "string.h"
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <pthread.h>


/*****************************************************************************\
\Definitions		      					    
\*****************************************************************************/

/*****************************************************************************\
\Prototypes
\*****************************************************************************/

void developer_test(void);


/*****************************************************************************\
\Tests
\*****************************************************************************/

//const char *params_check = "user_content_source=\"Edward.mp4\"";

void* record(void* arg);


void developer_test(void)
{
    int rc = 0;
    pthread_t thread_a;
    /* pthread_t thread_b; */
    void *status;
    pthread_create(&thread_a, NULL, record,(void*)2);
    /* pthread_create(&thread_b, NULL, record,(void*)3); */
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, "mp2c_2_h1\\str.str", 60*2, XFALSE);
    rc = pthread_join(thread_a, &status);
    if (rc) {
	printf("ERROR; return code from pthread_join()is %d\n", rc);
	return;
    }
    /* rc = pthread_join(thread_b, &status); */
/*     if (rc) { */
/* 	printf("ERROR; return code from pthread_join()is %d\n", rc); */
/* 	return; */
/*     } */
    printf("Main: completed join with thread" );
}
    
void* record(void* arg)
{
    char filename[100];
    sprintf(filename,"mp2c_2_%d\\str.str",(int)arg);
    printf("haggai filename is %s",filename);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, "mp2c_2_h2\\str.str", 60*2, XFALSE);
    sleep(10);
    return NULL;
}


