#include <stdio.h>
#include <assert.h>
#include "grid.h"
#include "mpeg_dvb.h"

void print_pmt(TEST_PMT_DATA *p_pmt);


void print_grid(void)
{
    int num_services = DVB_getNumServices();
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
	    printf("[%d] - name: \"%s\"\n", i, DVB_getServiceName(i));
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

int grid_get_pmt(int service_idx, TEST_PMT_DATA *p_pmt)
{
    int num_services = DVB_getNumServices();
    int retval = 0;

    if (service_idx < 0 || service_idx >= num_services)
    {
	printf("Error: %d is a bad choice, ");
	if (num_services == 1)
	{
	    printf("only service 0 is available\n");
	}
	else
	{
	    printf("it's not in the range [0 - %d]\n",
		   service_idx, num_services-1);
	}
	retval = -1;
    }
    else
    {
	retval = DVB_getServicePIDs(service_idx,
				    &p_pmt->v_tpid, &p_pmt->video_type,
				    &p_pmt->a_tpid, &p_pmt->audio_type,
				    &p_pmt->p_tpid);
	/* scrambled is not supported yet, set ecm pid to 0 */
	p_pmt->c_tpid = 0;
    }
    return retval;
}

void print_pmt(TEST_PMT_DATA *p_pmt)
{
    printf("PMT: video_pid = %d, video_type = %#x, audio_pid = %d,"
	   " audio_type = %#x, pcr_pid = %d", p_pmt->v_tpid,
	   p_pmt->video_type, p_pmt->a_tpid, p_pmt->audio_type,
	   p_pmt->p_tpid);
}
