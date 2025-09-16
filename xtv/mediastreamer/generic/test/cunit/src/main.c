/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

   Module: Media Streamer
   
   File:       main.c
 
  Description:  mediastreamer unit testing main file   

\*****************************************************************************/




/*****************************************************************************\
  \Include files
\*****************************************************************************/


#include "mscunit.h"
#include "ms_test.h"

#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <assert.h>

#define INTERACTIVE_GUI_FLAG "-i"
#define MAX_NUM_OF_ARGUMENTS 3
#define ARG_FUNCTION_NAME 0
#define ARG_REQUESTED_GROUP 1 
#define ARG_REQUESTED_NUM_LOOPS 2


int main(int argc, char *argv[])
{
    int num_loops = 1;
    char *group_name = 0;

    assert(argc == 2 ||  argc == 3);
    if ((argc != 2) && (argc != 3))
    {
	printf(MS_TEST_PRINT_HEADER "Usage: %s <group_name> [num_loops]\n", argv[ARG_FUNCTION_NAME]);
	return -3;
    }

    if (argc == 3)
    {
	if (sscanf(argv[ARG_REQUESTED_NUM_LOOPS], "%d", &num_loops) != 1)
	{
	    printf(MS_TEST_PRINT_HEADER "Usage: %s <group_name> [num_loops]\n", argv[ARG_FUNCTION_NAME]);
	    return -3;
	}
    }

    group_name = argv[ARG_REQUESTED_GROUP];
    
    MSCUNIT_Init(group_name,
		 num_loops);

    return 0;
}

