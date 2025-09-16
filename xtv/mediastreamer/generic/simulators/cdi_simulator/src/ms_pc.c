#include <sys/types.h>  /* for open() */
#include <sys/stat.h>   /* for open() */
#include <fcntl.h>      /* for open() */
#include <unistd.h>     /* for close() and page size */
#include <errno.h>      /* for errno */
#include <sys/mman.h>   /* for mmap */
#include <stdio.h>      /* for procfs debug: fopen, fclose, etc. */
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <poll.h>

#include "../inc/ms_pc.h"
#include "demuxcommon.h"
#include "demuxoutput.h"

#define S_BUFF_SIZE 188*512

static unsigned int s_demux_buffer_size = -1 ; 
static int  s_remux_transferred = -1 ; 
static int  s_remux_output      = -1 ; 
static char s_buff[S_BUFF_SIZE];
static int  i     = 0 ;
static int  start = 0 ;
static int  end   = S_BUFF_SIZE ;
static int  s_old_buff_size = 0 ;
static uint32_t *s_high_threshold;


static void initBuffer(void)
{
    memset(s_buff,0,S_BUFF_SIZE);
}

static void updateBuffer(void)
{
    sprintf(s_buff, "\nwrite number -  %d   ", i);
    i++;
}

static int checkOverflow(void)
{
    if (start < end)
    {
	if ((end - S_BUFF_SIZE) < start ) 
	{
	    return -1;
	}
    } else if (( ((end - S_BUFF_SIZE) % s_demux_buffer_size ) < start ) && (start - ((end - S_BUFF_SIZE) % s_demux_buffer_size ) < S_BUFF_SIZE ) )
    {
	return -1;
    }
    return 0;
} 


int MS_PC_open(const char * path, int flags)
{
    s_remux_transferred = open("/users/hfrenkel/file_remux_transferred_bytes", O_RDWR | O_CREAT); 
    s_remux_output = open("/users/hfrenkel/file_remux_src", flags);
    MockMetaCreateRecordFile();
    initBuffer();
    return s_remux_output;
}


int MS_PC_ioctl(int fd, int code, ...)
{
    int                    ret_val = 0 ;
    int                    aux;
    uint32_t              *cap ;  
    va_list                ap ; 
    int                   *p_events ;
    DemuxOutputCapsEx     *demux_output_caps ;
    DemuxBufferChunk      *p_chunk_info ; 
    DeviceInstance        *p_device_instance ;  
    uint32_t               bytes_to_release ; 
    
    va_start(ap, code);
    switch (code)
    {
	case DEMUX_OUTPUT_GET_CAPS_EX_VERSIONS:
	    cap = va_arg(ap, uint32_t*); 
	    *cap = DEMUX_OUTPUT_CAP_V1 ; 
	    break ; 
	case DEMUX_OUTPUT_GET_CAPS_EX:
	    demux_output_caps = va_arg(ap, DemuxOutputCapsEx*);
	    ((DemuxOutputCapsV1*)demux_output_caps->capability)->features = DEMUX_OUTPUT_FEATURE_GET_DEVICE_INSTANCE; 
	    break ; 
	case DEMUX_OUTPUT_GET_DEVICE_INSTANCE:
	    p_device_instance = va_arg(ap, DeviceInstance*);
	    *p_device_instance = 123 ; 
	    break ; 
	case DEMUX_SET_BUFFER_SIZE:
	    s_demux_buffer_size = *(va_arg(ap, unsigned int*)) ;
	    /* here we need to write to the remux file buffer size of data*/
	    break ; 
	case DEMUX_SET_HIGH_THRESHOLD:
	    s_high_threshold = va_arg(ap, uint32_t*);
	    break ; 
	case DEMUX_SUBSCRIBE_EVENTS:
	    break ; 
	case DEMUX_GET_EVENTS:
	    p_events = va_arg(ap, int*);
	    if (checkOverflow() < 0 )
	    {
		*p_events = DEMUX_EVENT_DATA_DISCARDED;
	    } else *p_events = DEMUX_EVENT_CHUNK_COMPLETED;
	    break;
	case DEMUX_OUTPUT_NEXT_CHUNK:
	    aux = S_BUFF_SIZE - (s_demux_buffer_size - end);
	    if (aux < 0 )
	    {
		aux = 0;
	    }
	    p_chunk_info = va_arg(ap, DemuxBufferChunk*);
	    p_chunk_info->offset = start;
	    p_chunk_info->length = s_old_buff_size + S_BUFF_SIZE;
	    p_chunk_info->lengthAux = aux;
	    end = (end + S_BUFF_SIZE) % s_demux_buffer_size ;
	    updateBuffer();
	    s_old_buff_size = s_old_buff_size + S_BUFF_SIZE;
	    write(s_remux_transferred, s_buff, S_BUFF_SIZE);
	    write(s_remux_output, s_buff, S_BUFF_SIZE);
	    lseek(s_remux_output, end, SEEK_SET);
	    break;
	case DEMUX_OUTPUT_RELEASE_CHUNK:
	    bytes_to_release = *(va_arg(ap, uint32_t*));
	    start = (start + bytes_to_release) % s_demux_buffer_size ;
	    s_old_buff_size = s_old_buff_size - bytes_to_release ; 
	    if (s_old_buff_size  < 0 )
	    {
		s_old_buff_size = 0 ;
	    }
            MockMetaUpdateRecordFile(bytes_to_release);
	    break;
    	default:
	    ret_val = -1 ; 
	    break ; 
    }
    va_end(ap); 
    return ret_val; 

}
