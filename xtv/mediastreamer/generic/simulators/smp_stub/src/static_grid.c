#include <stdio.h>
#include <assert.h>
#include "videodecoder.h"
#include "audiodecoder.h"
#include "grid.h"

#define MAX_CHANNEL_NAME 100

typedef struct _TEST_CHANNEL_DESCRIPTOR
{
    char             channel_name[MAX_CHANNEL_NAME];
    TEST_PMT_DATA    pmt;
} TEST_CHANNEL_DESCRIPTOR;

static TEST_CHANNEL_DESCRIPTOR Grid[] =
{
    {
	"24 hours",     /* don't use entry 0 of array */
	{2312, VIDEO_DECODER_ENCODED_FORMAT_MPEG2, 2313, AUDIO_DECODER_ENCODED_MPEG, 0}           /* don't use entry 0 of array */	
    }
};

void print_grid(void)
{
    int num_services = sizeof(Grid)/sizeof(Grid[0]);
    int i;
    
    printf("\nPlease choose service from GRID:\n"
	   "---------------------------------\n");
    if (num_services==0)
    {
	printf("(empty)\n");
    }
    else
    {
	for (i=0; i<num_services; ++i)
	{
	    printf("[%d] - name: \"%s\"\n", i, Grid[i].channel_name);
	}
	if (num_services == 1)
	{
	    printf("There is one service available, please choose it...\n");
	}
	else
	{
	    printf("Please enter choice [0 - %d]:\n", num_services-1);
	}
    }
}

int grid_get_pmt(int i, TEST_PMT_DATA *p_pmt)
{
    int num_services = sizeof(Grid)/sizeof(Grid[0]);

    if (i < 0 || i >= num_services)
    {
	printf("Error: %d is a bad choice, ", i);
	if (num_services == 1)
	{
	    printf("only service 0 is available\n");
	}
	else
	{
	    printf("it's not in the range [0 - %d]\n", num_services-1);
	}
	return -1;
    }
    else
    {
	(*p_pmt) = Grid[i].pmt;       
    }
    return 0;
}
