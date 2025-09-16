/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details:

===========================================================================
VSS file:    $Workfile: $    $Revision: $
VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <sys/types.h>  /* for open() */
#include <sys/stat.h>   /* for open() */
#include <fcntl.h>      /* for open() */
#include <unistd.h>     /* for close() and page size */
#include <errno.h>      /* for errno */
#include <sys/mman.h>   /* for mmap */
#include <stdio.h>      /* for procfs debug: fopen, fclose, etc. */
#include <string.h>
#include <stdlib.h>
#include <poll.h>

/* project include files */
#include "cdi_sim.h"
#include "ms_port_mem.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_GENERAL_SPUSH_DPUSH_FILE_ID, "CDI_SIM");

#define READ_FD  		0
#define WRITE_FD 		1
#define INVALID_FD 		-1
#define NOT_FOUND		-1
#define NULL_FD         -1

#define SCRAMBLING_TRUE	 1
#define SCRAMBLING_FALSE 0


#define CONTIGOUS_MEMORY_SET_BUFFER_SIZE		0x1000
#define CONTIGOUS_MEMORY_GET_CAPS_EX_VERSIONS	0x1001
#define CONTIGOUS_MEMORY_GET_CAPS_EX			0x1002


#define GPDMA_CHANNELS 	7
#define GPDMA_DEVICES	1
#define CMD_DEVICES		1
#define CMD_DESCRIPTORS (CMD_DEVICES*2)

#define DEMUX_OUTPUT_DESCRIPTORS 7

#define CONTIGOUS_MEMORY_MAX_BUFFER_SIZE        0x2000000

struct GPDMA_CHANNEL_BLOCK_DATA
{
    GPDMAChannelBlock    block[2];
};

struct _GPDMA_DESCRIPTOR
{
    int fd[2];
    GPDMAChannelBlock    blocks[2];
    GPDMAChannelConfiguration 	gpdma_configuration;
    void * sourceAddress;
    int sourceFd;
    void * destAddress;
    int destFd;
    int numOfBlocks;
};

struct _CMD_DESCRIPTOR
{
    int fd[2];
    char path[32];
    size_t buffer_length;
    void * address;
};

struct _DEMUX_OUTPUT_DESCRIPTOR
{
    int fd;
    char path[32];
    size_t buffer_length;
    void * address;
};


/*****************************************************************************\
  \Internal private functions prototypes
\*****************************************************************************/
PRVFUNC void init(void);
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*===========================================================================*/
PRVFUNC char * CDI_SIM_CODE_TO_STRING(int code);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


PRVFUNC int CDI_SIM_GPDMA_OPEN(const char * path, int flags);
PRVFUNC int	CDI_SIM_GPDMA_CLOSE(int fd);
PRVFUNC int CDI_SIM_GPDMA_CHANNEL_CONFIGURE(int, GPDMAChannelConfiguration*);
PRVFUNC int CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX(int, GPDMAChannelCapsEx*);
PRVFUNC int CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS(int, uint32_t*);
PRVFUNC int CDI_SIM_GPDMA_CHANNEL_SUBSCRIBE_EVENTS(int, int);
PRVFUNC int CDI_SIM_GPDMA_CHANNEL_LIST_RESET(int, int*);
PRVFUNC int CDI_SIM_GPDMA_CHANNEL_LIST_ADD_BLOCK(int, GPDMAChannelListAddBlock*);
PRVFUNC int CDI_SIM_GPDMA_CHANNEL_LIST_START_EX(int, GPDMAChannelListStartEx*);
PRVFUNC int CDI_SIM_GPDMA_CHANNEL_GET_EVENTS(int, int*);
PRVFUNC int CDI_SIM_GPDMA_COPY(const void * source, void * destination, int length, int scramble);
PRVFUNC int CDI_SIM_GPDMA_InitDescriptors(struct _GPDMA_DESCRIPTOR* pipes, int length);
PRVFUNC int CDI_SIM_GPMDA_FindDescriptor(struct _GPDMA_DESCRIPTOR* pipes, int length, int readFd);
PRVFUNC void CDI_SIM_GPDMA_GetNums(const char * str, const char * pref1, const char * pref2, int *nums);


PRVFUNC int CDI_SIM_CMD_OPEN(const char * path, int flags);
PRVFUNC int CDI_SIM_CMD_SET_BUFFER_SIZE(int fd, size_t *buffer_length);
PRVFUNC int CDI_SIM_CMD_GET_CAPS_EX(int fd, ContiguousMemoryCapsEx* caps_ex);
PRVFUNC int CDI_SIM_CMD_GET_CAPS_EX_VERSIONS(int fd, uint32_t* version);
PRVFUNC int CDI_SIM_CMD_GET_DEVICE_INSTANCE(int fd, DeviceInstance *p_device_instance);
PRVFUNC int CDI_SIM_CMD_CLOSE(int fd);
PRVFUNC void *CDI_SIM_CMD_MMAP(void *start, size_t length, int prot, int flags, int fd, off_t offset);
PRVFUNC int CDI_SIM_CMD_MUNMAP(void *start, size_t length);
PRVFUNC int CDI_SIM_CMD_MSYNC(void *start, size_t length, int flags);
PRVFUNC int CDI_SIM_CMD_InitDescriptors(struct _CMD_DESCRIPTOR* descriptors, int length);
PRVFUNC int CDI_SIM_CMD_FindDescriptor(struct _CMD_DESCRIPTOR* descriptors, int length, int readFd);
PRVFUNC int CDI_SIM_CMD_FindDescriptorByPointer(struct _CMD_DESCRIPTOR* descriptors, int length, void *start);
PRVFUNC int CDI_SIM_CMD_FindDescriptorByPath(struct _CMD_DESCRIPTOR* descriptors, int length, const char * path);
PRVFUNC void CDI_SIM_CMD_GetNums(const char * str, const char * pref, int * num);

PRVFUNC int CDI_SIM_DEMUX_OUTPUT_InitDescriptors(struct _DEMUX_OUTPUT_DESCRIPTOR* descriptors, int length);
PRVFUNC void CDI_SIM_DEMUX_OUTPUT_getNums(const char * str, const char * pref, int * num);

/*****************************************************************************\
  \Variables
\*****************************************************************************/
struct _GPDMA_DESCRIPTOR m_gpdma_descs[GPDMA_CHANNELS];
const char *gpdma_path_prefix = "/dev/nds/gpdma";
const char *gpdma_second_path_prefix = "/channel";

struct _CMD_DESCRIPTOR m_cmd_descs[CMD_DESCRIPTORS];
const char *cmd_path_prefix = "/dev/nds/contiguousmemory";

struct _DEMUX_OUTPUT_DESCRIPTOR m_demux_output_descs[DEMUX_OUTPUT_DESCRIPTORS];
const char *demux_output_path_prefix = "/dev/nds/demux0/output";

const char *demux_input_path = "/dev/nds/demux0/chunkinput0";
void * demux_input_buffer_p = NULL;
int demux_input_buffer_size = 0;
int demux_input_fd = INVALID_FD;


/*****************************************************************************\
  \Public Methods
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC int		CDI_SIM_registerRemux(const char * remuxDevName, int fd)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_registerRemux");
    XDEBUG_TRACE1_0("In");
    int id;
    if (strncmp(demux_output_path_prefix, remuxDevName, strlen(demux_output_path_prefix)) == 0)
    {
        CDI_SIM_DEMUX_OUTPUT_getNums(remuxDevName, demux_output_path_prefix, &id);
        if (id<0 || id >= DEMUX_OUTPUT_DESCRIPTORS)
        {
            XDEBUG_ERR1_1("CDI_SIM does not support %s (id is not supported), therefore the device will not be registered", remuxDevName);
            return MS_STATUS_OK;
        }
        m_demux_output_descs[id].fd = fd;
    }
    else
    {
        XDEBUG_ERR1_2("CDI_SIM does not support %s, therefore the device will not be registered (the device name was compared to %s)", remuxDevName, demux_output_path_prefix);

    }
    return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC int     CDI_SIM_unregisterRemux(int fd)
{
    int i;
    for (i=0; i<DEMUX_OUTPUT_DESCRIPTORS; i++)
    {
        if (m_demux_output_descs[i].fd == fd)
        {
            m_demux_output_descs[i].fd = INVALID_FD;
            break;
        }
    }
    return 0;
}

/*===========================================================================*/
PUBFUNC int 	CDI_SIM_setRemuxBufferPointer(void * p, int size, int fd)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_setRemuxBufferPointer");
    XDEBUG_TRACE1_0("In");
    int i;
    for (i=0; i<DEMUX_OUTPUT_DESCRIPTORS; i++)
    {
        if (m_demux_output_descs[i].fd == fd)
        {
            m_demux_output_descs[i].buffer_length = size;
            m_demux_output_descs[i].address = p;
            break;
        }
    }
    if (i == DEMUX_OUTPUT_DESCRIPTORS)
    {
        XDEBUG_ERR1_1("CDI_SIM failed to find fd %d", fd);
    }
    return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC int		CDI_SIM_registerChunkInput(const char * chunkInputDevName, int fd)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_registerChunkInput");
    XDEBUG_TRACE1_0("In");
    if (strcmp(demux_input_path, chunkInputDevName) != 0)
    {
        return MS_STATUS_OK;
    }
    demux_input_fd = fd;
    return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC int     CDI_SIM_unregisterChunkInput(int fd)
{
    if (demux_input_fd == fd)
    {
        demux_input_fd = INVALID_FD;
    }
    return 0;
}

/*===========================================================================*/
PUBFUNC int 	CDI_SIM_setChunkInputBufferPointer(void * p, int size, int fd)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_setChunkInputBufferPointer");
    XDEBUG_TRACE1_0("In");
    if (fd == demux_input_fd)
    {
        demux_input_buffer_p = p;
        demux_input_buffer_size = size;
    }
    return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC int CDI_SIM_open(const char * path, int flags)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_open");
    XDEBUG_TRACE1_2("trying to open device %s, flags %d", path, flags);
    if (strncmp(path, gpdma_path_prefix, strlen(gpdma_path_prefix)) == 0)
    {
        return CDI_SIM_GPDMA_OPEN(path, flags);
    }
    else if(strncmp(path, cmd_path_prefix, strlen(cmd_path_prefix)) == 0)
    {
        return CDI_SIM_CMD_OPEN(path, flags);
    }
    else
    {
        return open(path, flags);
    }
}

/*===========================================================================*/
PUBFUNC int CDI_SIM_ioctl(int fd, int code, ...)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_ioctl");
    XDEBUG_TRACE1_1("ioctl code: %s",CDI_SIM_CODE_TO_STRING(code));
    va_list ap;
    init();
    va_start(ap, code);
    switch(code)
    {
        case GPDMA_CHANNEL_SUBSCRIBE_EVENTS:
            return CDI_SIM_GPDMA_CHANNEL_SUBSCRIBE_EVENTS(fd, (int)va_arg(ap, int));
            break;
        case GPDMA_CHANNEL_GET_EVENTS:
            return CDI_SIM_GPDMA_CHANNEL_GET_EVENTS(fd, va_arg(ap, int*));
            break;
        case GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS:
            return CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS(fd, va_arg(ap, uint32_t*));
            break;
        case GPDMA_CHANNEL_GET_CAPS_EX:
            return CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX(fd, va_arg(ap, GPDMAChannelCapsEx*));
            break;
        case GPDMA_CHANNEL_CONFIGURE:
            return CDI_SIM_GPDMA_CHANNEL_CONFIGURE(fd, va_arg(ap, GPDMAChannelConfiguration*));
            break;
        case GPDMA_CHANNEL_LIST_ADD_BLOCK:
            return CDI_SIM_GPDMA_CHANNEL_LIST_ADD_BLOCK(fd, va_arg(ap, GPDMAChannelListAddBlock*));
            break;
        case GPDMA_CHANNEL_LIST_START_EX:
            return CDI_SIM_GPDMA_CHANNEL_LIST_START_EX(fd, va_arg(ap, GPDMAChannelListStartEx*));
            break;
        case GPDMA_CHANNEL_LIST_RESET:
            return CDI_SIM_GPDMA_CHANNEL_LIST_RESET(fd, va_arg(ap, int*));
            break;
        case GPDMA_CHANNEL_GET_SOURCE_CONNECTION_NAME:	/* TODO: handle this request */
        case GPDMA_CHANNEL_GET_SINK_CONNECTION_NAME:	/* TODO: handle this request */
            break;
        case CONTIGUOUS_MEMORY_SET_BUFFER_SIZE:
            return CDI_SIM_CMD_SET_BUFFER_SIZE(fd, va_arg(ap, size_t*));
            break;
        case CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS:
            return CDI_SIM_CMD_GET_CAPS_EX_VERSIONS(fd, va_arg(ap, uint32_t*));
            break;
        case CONTIGUOUS_MEMORY_GET_CAPS_EX:
            return CDI_SIM_CMD_GET_CAPS_EX(fd, va_arg(ap, ContiguousMemoryCapsEx*));
            break;
	case CONTIGUOUS_MEMORY_GET_DEVICE_INSTANCE:
	    return CDI_SIM_CMD_GET_DEVICE_INSTANCE(fd, va_arg(ap, DeviceInstance*));
        default:
            return ioctl(fd, code, va_arg(ap, void*));
    }
    va_end(ap); /* this line cannot be called, I should check whether it is necessary */
    return NOT_FOUND;
}

/*===========================================================================*/
PUBFUNC int CDI_SIM_close(int fd)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_close");
    XDEBUG_TRACE1_0("in");
    int i;
    init();

    XDEBUG_TRACE1_1("Close device fd = %d" , fd); 

    if ((i = CDI_SIM_GPMDA_FindDescriptor(m_gpdma_descs, GPDMA_CHANNELS, fd)) != NOT_FOUND)
    {
        XDEBUG_TRACE1_1("Close GPDMA device , fd = %d" , fd);
        return CDI_SIM_GPDMA_CLOSE(fd);
    }
    else if ((i = CDI_SIM_CMD_FindDescriptor(m_cmd_descs, CMD_DESCRIPTORS, fd)) != NOT_FOUND)
    {
        XDEBUG_TRACE1_1("Close CMD device , fd = %d" , fd);
        return CDI_SIM_CMD_CLOSE(fd);
    }
    else
    {
        XDEBUG_TRACE1_1("close (unknown ? ) fd = %d" , fd);

        return close(fd);
    }
}

/*===========================================================================*/
PUBFUNC void *CDI_SIM_mmap(void *start, size_t length, int port, int flags, int fd, off_t offset)
{
    if (CDI_SIM_CMD_FindDescriptor(m_cmd_descs, CMD_DESCRIPTORS, fd) != NOT_FOUND)
    {
        return CDI_SIM_CMD_MMAP(start, length, port, flags, fd, offset);
    }
    return mmap(start, length, port, flags, fd, offset);
}

/*===========================================================================*/
PUBFUNC int CDI_SIM_munmap(void *start, size_t length)
{
    if (CDI_SIM_CMD_FindDescriptorByPointer(m_cmd_descs, CMD_DESCRIPTORS, start) != NOT_FOUND)
    {
        return CDI_SIM_CMD_MUNMAP(start, length);
    }
    return munmap(start, length);
}

/*===========================================================================*/
PUBFUNC int CDI_SIM_msync(void *start, size_t length, int flags)
{
    if (CDI_SIM_CMD_FindDescriptorByPointer(m_cmd_descs, CMD_DESCRIPTORS, start) != NOT_FOUND)
    {
        return CDI_SIM_CMD_MSYNC(start, length, flags);
    }
    return  msync(start, length, flags);
}


/*****************************************************************************\
  \Private Methods
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC void init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("init");
    XDEBUG_TRACE1_0("In");
    static int initialized = 0;
    if (initialized)
    {
        return;
    }
    CDI_SIM_GPDMA_InitDescriptors(m_gpdma_descs, GPDMA_CHANNELS);
    CDI_SIM_CMD_InitDescriptors(m_cmd_descs, CMD_DESCRIPTORS);
    CDI_SIM_DEMUX_OUTPUT_InitDescriptors(m_demux_output_descs, DEMUX_OUTPUT_DESCRIPTORS);
    initialized = 1;
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*===========================================================================*/
PRVFUNC char*   CDI_SIM_CODE_TO_STRING(int code)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_CODE_TO_STRING");
    XDEBUG_TRACE1_0("In");
    switch(code)
    {
        case GPDMA_CHANNEL_SUBSCRIBE_EVENTS:
            return "GPDMA_CHANNEL_SUBSCRIBE_EVENTS";
            break;
        case GPDMA_CHANNEL_GET_EVENTS:
            return "GPDMA_CHANNEL_GET_EVENTS";
            break;
        case GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS:
            return "GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS";
            break;
        case GPDMA_CHANNEL_GET_CAPS_EX:
            return "GPDMA_CHANNEL_GET_CAPS_EX";
            break;
        case GPDMA_CHANNEL_CONFIGURE:
            return "GPDMA_CHANNEL_CONFIGURE";
            break;
        case GPDMA_CHANNEL_LIST_ADD_BLOCK:
            return "GPDMA_CHANNEL_LIST_ADD_BLOCK";
            break;
        case GPDMA_CHANNEL_LIST_START_EX:
            return "GPDMA_CHANNEL_LIST_START_EX";
            break;
        case GPDMA_CHANNEL_LIST_RESET:
            return "GPDMA_CHANNEL_LIST_RESET";
            break;
        case GPDMA_CHANNEL_GET_SOURCE_CONNECTION_NAME:
            return "GPDMA_CHANNEL_GET_SOURCE_CONNECTION_NAME";
            break;
        case GPDMA_CHANNEL_GET_SINK_CONNECTION_NAME:
            return "GPDMA_CHANNEL_GET_SINK_CONNECTION_NAME";
            break;
        case CONTIGOUS_MEMORY_SET_BUFFER_SIZE:
            return "CONTIGOUS_MEMORY_SET_BUFFER_SIZE";
            break;
        case CONTIGOUS_MEMORY_GET_CAPS_EX_VERSIONS:
            return "CONTIGOUS_MEMORY_GET_CAPS_EX_VERSIONS";
            break;
        case CONTIGOUS_MEMORY_GET_CAPS_EX:
            return "CONTIGOUS_MEMORY_GET_CAPS_EX";
            break;
        default:
            return "NOT_CDI_SIM_CODE";
    }
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<< GPDMA sim functions >>>>>>>>>>>>>>>>>>>>>>>>>*/
/**
  @brief	open a file descriptor for a GPDMA device. The function will open a file descriptor for
  the given GPDMA device if the device exists (the given path is valid) and the requested device is NOT
  open.
  @param	path the path of the requested GPDMA device
  @param    flags
  @return  	int a file descriptor for the requested device if managed to open, -1 otherwise.
  @temporal
 */
/*===========================================================================*/
PRVFUNC int 	CDI_SIM_GPDMA_OPEN(_in_ const char * path, _in_  int flags)
{
    int fd[2];
    int i;
    int nums[2];
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_OPEN");
    init();
    CDI_SIM_GPDMA_GetNums(path, gpdma_path_prefix, gpdma_second_path_prefix, nums); /* Extract the GPDMA device and channels ids */
    if ((nums[0] >= GPDMA_DEVICES || nums[0] < 0) || (nums[1] >= GPDMA_CHANNELS	|| nums[1] < 0))
    { /* Make sure that the given path is valid */
        XDEBUG_TRACE1_1("attempt to open device %s failed", path);
        return NULL_FD;
    }
    if ((i = CDI_SIM_GPMDA_FindDescriptor(m_gpdma_descs, GPDMA_CHANNELS, INVALID_FD)) == NOT_FOUND)
    { /* Find an available fd */
        XDEBUG_ERR1_1("No more available fd's, failed to open %s", path);
        return NULL_FD;
    }
    MS_PORT_PipeCreate(&fd[0], &fd[1]);
    m_gpdma_descs[i].fd[READ_FD] 	= fd[READ_FD];
    m_gpdma_descs[i].fd[WRITE_FD] = fd[WRITE_FD];
    XDEBUG_TRACE1_3("managed to open device %s, fd %d, slot %d", path, fd[READ_FD], i);
    return fd[READ_FD];	/* the client should read messages throug this fd */
}

/*===========================================================================*/
PRVFUNC int		CDI_SIM_GPDMA_CLOSE(int fd)
{
    int i;
    if ((i = CDI_SIM_GPMDA_FindDescriptor(m_gpdma_descs, GPDMA_CHANNELS, fd)) == NOT_FOUND)
    {
        return NOT_FOUND;
    }
    MS_PORT_PipeClose(m_gpdma_descs[i].fd[READ_FD]);
    MS_PORT_PipeClose(m_gpdma_descs[i].fd[WRITE_FD]);
    m_gpdma_descs[i].fd[READ_FD] = INVALID_FD;
    m_gpdma_descs[i].fd[WRITE_FD] = INVALID_FD;
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_GPDMA_CHANNEL_CONFIGURE(int fd, GPDMAChannelConfiguration* channel_config)
{
    int i, j;
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_CONFIGURE");
    XDEBUG_TRACE1_0("in");
    if ((i = CDI_SIM_GPMDA_FindDescriptor(m_gpdma_descs, GPDMA_CHANNELS, fd)) == NOT_FOUND)
    {
        XDEBUG_ERR1_1("gpdma fd #%d not found", fd);
        return MS_STATUS_ERROR;
    }
    m_gpdma_descs[i].gpdma_configuration = *channel_config;
    XDEBUG_TRACE1_2("given source: %s, given path: %s", channel_config->source.name, channel_config->destination.name);
    if (strncmp(channel_config->source.name, cmd_path_prefix, strlen(cmd_path_prefix)) == 0)
    {
        if ((j = CDI_SIM_CMD_FindDescriptorByPath(m_cmd_descs, CMD_DESCRIPTORS, channel_config->source.name)) == NOT_FOUND)
        {
            XDEBUG_ERR1_1("source CDI_SIM_CMD_FindDescriptorByPath failed: %s", channel_config->source.name);
            return MS_STATUS_ERROR;
        }
        m_gpdma_descs[i].sourceFd = m_cmd_descs[j].fd[READ_FD];
        m_gpdma_descs[i].sourceAddress = m_cmd_descs[j].address;
    }
    else if(strncmp(channel_config->source.name, demux_output_path_prefix, strlen(demux_output_path_prefix)) == 0)
    {
        CDI_SIM_DEMUX_OUTPUT_getNums(channel_config->source.name, demux_output_path_prefix, &j);
        if (i<0 || i >= DEMUX_OUTPUT_DESCRIPTORS)
        {
            XDEBUG_ERR1_1("Unable to set gpdma source: %s", channel_config->source.name);
            return MS_STATUS_ERROR;
        }
        if (m_demux_output_descs[j].fd == INVALID_FD) /* sanity check*/
        {
            XDEBUG_WARN1_1("demux output #%d is not open", j);
        }
        m_gpdma_descs[i].sourceFd = m_demux_output_descs[j].fd;
        m_gpdma_descs[i].sourceAddress = m_demux_output_descs[j].address;
    }
    else{
        XDEBUG_ERR1_1("Unable to set gpdma source: %s", channel_config->source.name);
        return MS_STATUS_ERROR;
    }

    if (strncmp(channel_config->destination.name, cmd_path_prefix, strlen(cmd_path_prefix)) == 0)
    {
        if ((j = CDI_SIM_CMD_FindDescriptorByPath(m_cmd_descs, CMD_DESCRIPTORS, channel_config->destination.name)) == NOT_FOUND)
        {
            XDEBUG_ERR1_1("destination CDI_SIM_CMD_FindDescriptorByPath failed: %s", channel_config->destination.name);
            return MS_STATUS_ERROR;
        }
        m_gpdma_descs[i].destFd = m_cmd_descs[j].fd[READ_FD];
        m_gpdma_descs[i].destAddress = m_cmd_descs[j].address;
    }
    else if(strcmp(channel_config->destination.name, demux_input_path) == 0)
    {
        if (demux_input_fd == INVALID_FD) /* sanity check*/
        {
            XDEBUG_WARN1_0("chunk input 0 is not open");
        }
        m_gpdma_descs[i].destFd = demux_input_fd;
        m_gpdma_descs[i].destAddress = demux_input_buffer_p;
    }
    else
    {
        XDEBUG_ERR1_1("Unable to set gpdma destination: %s", channel_config->destination.name);
        return MS_STATUS_ERROR;
    }
    XDEBUG_TRACE1_2("setting source address to 0x%X, destnation address to 0x%X", m_gpdma_descs[i].sourceAddress, m_gpdma_descs[i].destAddress);
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC int		CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX(int fd, GPDMAChannelCapsEx* caps_ex)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX");
    XDEBUG_TRACE1_0("In");

    GPDMAChannelCapsV1 * caps = caps_ex->capability;
    caps->numBlockListsMax = 2;
    caps->numBlocksInBlockListMax = 2;
    caps->alignment = 0x1;
    caps->blockLengthMax = 0xFFFFFF;	/* unlimited */
    caps->numSourceConnections = 3;
    caps->numDestConnections = 3;

    XDEBUG_TRACE1_0("Out");
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS(int fd, uint32_t* version)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS");
    XDEBUG_TRACE1_0("in");
    *version = GPDMA_CHANNEL_CAP_V2;
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_GPDMA_CHANNEL_SUBSCRIBE_EVENTS(int fd, int events)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_SUBSCRIBE_EVENTS");
    XDEBUG_TRACE1_0("in");
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_GPDMA_CHANNEL_LIST_RESET(int fd, int* id)
{
    int i;
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_LIST_RESET");
    XDEBUG_TRACE1_0("in");
    if ((i = CDI_SIM_GPMDA_FindDescriptor(m_gpdma_descs, GPDMA_CHANNELS, fd)) == NOT_FOUND)
    {
        return -1;
    }
    m_gpdma_descs[i].numOfBlocks = 0;
    /* Note: Only transaction complete events will be shifted. Therefore we will not notify for this event */
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_GPDMA_CHANNEL_LIST_ADD_BLOCK(int fd, GPDMAChannelListAddBlock* channel_list)
{
    int i, j;
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_LIST_ADD_BLOCK");
    XDEBUG_TRACE1_0("in");
    if ((i = CDI_SIM_GPMDA_FindDescriptor(m_gpdma_descs, GPDMA_CHANNELS, fd)) == NOT_FOUND)
    {
        XDEBUG_TRACE1_1("failed to find gpdma descrptor %d" , fd);
        return -1;
    }
    m_gpdma_descs[i].numOfBlocks = channel_list->numBlocksToAdd;
    for(j=0; j<channel_list->numBlocksToAdd; j++)
    {
        m_gpdma_descs[i].blocks[j] = channel_list->blocks[j];
        XDEBUG_TRACE1_5("adding block %d: source offset = 0x%x  , destination offset = 0x%X, length %lu, scramble? %s",
                j, m_gpdma_descs[i].blocks[j].sourceOffset, m_gpdma_descs[i].blocks[j].destinationOffset, m_gpdma_descs[i].blocks[j].length,
                (m_gpdma_descs[i].blocks[j].scramblingMode != 0)? "true":"false");
    }
    /* Note: Only transaction complete events will be shifted. Therefore we will not notify for this event */
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_GPDMA_CHANNEL_LIST_START_EX(int fd, GPDMAChannelListStartEx* list_start_arg)
{
    int i, j, event;
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_LIST_START_EX");
    if ((i = CDI_SIM_GPMDA_FindDescriptor(m_gpdma_descs, GPDMA_CHANNELS, fd)) == NOT_FOUND)
    {
        XDEBUG_WARN1_0("gpdma fd not found");
        return -1;
    }
    XDEBUG_TRACE1_2("given fd: %d at slot %d", fd, i);
    for(j=0; j<m_gpdma_descs[i].numOfBlocks; j++)
    {
        /* memcpy and actual work - since we assume that we are working in an in-place mode, we need no action*/
        CDI_SIM_GPDMA_COPY((void *)((uint32_t)m_gpdma_descs[i].sourceAddress + m_gpdma_descs[i].blocks[j].sourceOffset),
                (void *)((uint32_t)m_gpdma_descs[i].destAddress + m_gpdma_descs[i].blocks[j].destinationOffset),
                m_gpdma_descs[i].blocks[j].length,
                m_gpdma_descs[i].blocks[j].scramblingMode);
    }
    event = GPDMA_CHANNEL_EVENT_BLOCKLIST_COMPLETE;
    XDEBUG_TRACE1_0("copy ended, writing GPDMA_CHANNEL_EVENT_BLOCKLIST_COMPLETE event");
    MS_PORT_PipeWrite(m_gpdma_descs[i].fd[WRITE_FD], &event, sizeof(int));
    XDEBUG_TRACE1_0("Done");
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_GPDMA_CHANNEL_GET_EVENTS(int fd, int* events)
{
    int i;
    struct pollfd pollD;
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_GET_EVENTS");
    if ((i = CDI_SIM_GPMDA_FindDescriptor(m_gpdma_descs, GPDMA_CHANNELS, fd)) == NOT_FOUND)
    {
        return -1;
    }
    XDEBUG_TRACE1_2("given fd: %d at slot %d", fd, i);
    pollD.fd =  fd;
    pollD.events = POLLIN;
    if (!MS_PORT_Poll(&pollD, 1, 0))
    {	/* non blocking call to poll */
        XDEBUG_TRACE1_0("poll failed");
        return -1; /* No events */
    }
    MS_PORT_PipeRead(fd, events, sizeof(int));
    XDEBUG_TRACE1_0("read succeeded");
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_GPDMA_COPY(const void * source, void * destination, int length, int scramble)
{
    const unsigned char * sourceP;
    unsigned char * destP;
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_COPY");
    XDEBUG_TRACE1_4("Copying from: 0x%X, to: 0x%X, length: %ld scrambled: %s",
            source, destination, length, ((scramble == SCRAMBLING_TRUE)? "true":"false"));
    if (length == 0)
    {
        return MS_STATUS_OK;
    }

    if (SCRAMBLING_TRUE != scramble)
    {
        memcpy(destination, source, length);
        return MS_STATUS_OK;
    }
    sourceP = (const unsigned char *)source;
    destP = (unsigned char *)destination;
    length--;
    do
    {
        destP[length] = ~(sourceP[length]);
    }
    while(length--);
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_GPDMA_InitDescriptors(struct _GPDMA_DESCRIPTOR* descriptors, int length)
{
    int i;
    for(i=0; i<length; i++)
    {
        descriptors[i].fd[READ_FD] 	= INVALID_FD;
        descriptors[i].fd[WRITE_FD] 	= INVALID_FD;
        descriptors[i].numOfBlocks 	= 0;
    }
    return 0;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_GPMDA_FindDescriptor(struct _GPDMA_DESCRIPTOR* descriptors, int length, int readFd){
    int i;
    for(i=0; i<length; i++)
    {
        if ((descriptors[i].fd[READ_FD] == readFd))
        {
            return i;
        }
    }
    return NOT_FOUND;
}

/*===========================================================================*/
PRVFUNC void 	CDI_SIM_GPDMA_GetNums(const char * str, const char * pref1, const char * pref2, int *nums)
{
    char j;
    int i = strlen(pref1), k = strlen(str);
    char * temp = (char *)((int)str + i);
    nums[0] = atoi(temp);
    j = *(temp);
    while(j && (j < 0x40) && (j > 0x2F))
    {
        j = *(++temp);
        i++;
    }
    if ((i + strlen(pref2)) >= k)
    {
        nums[1] = -1;
    }
    temp = temp + strlen(pref2);
    nums[1] = atoi(temp);
}	

/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< CMD sim functions >>>>>>>>>>>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
PRVFUNC int 	CDI_SIM_CMD_OPEN(const char * path, int flags)
{
    int fd[2];
    int i, j;
    int num[1];
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_CMD_OPEN");
    XDEBUG_TRACE1_1("In, path: %s", path);
    init();
    CDI_SIM_CMD_GetNums(path, cmd_path_prefix, num);

    if ((num[0] >= CMD_DEVICES || num[0] < 0))
    {
        XDEBUG_TRACE1_1("attempt to open device %s failed", path);
        return NULL_FD;
    }
    if ((i = CDI_SIM_CMD_FindDescriptor(m_cmd_descs, CMD_DESCRIPTORS, INVALID_FD)) == NOT_FOUND)
    {
        return NULL_FD;
    }
    MS_PORT_PipeCreate(&fd[0], &fd[1]);
    if ((j = CDI_SIM_CMD_FindDescriptorByPath(m_cmd_descs, CMD_DESCRIPTORS, path)) != NOT_FOUND)
    {
        XDEBUG_TRACE1_0("Device is open already");
        m_cmd_descs[i].address = m_cmd_descs[j].address;
        m_cmd_descs[i].buffer_length = m_cmd_descs[j].buffer_length;
    }
    m_cmd_descs[i].fd[READ_FD] 	= fd[READ_FD];
    m_cmd_descs[i].fd[WRITE_FD] = fd[WRITE_FD];
    strcpy(m_cmd_descs[i].path, path);
    XDEBUG_TRACE1_4("managed to open device %s, fd %d, slot %d, address %d", m_cmd_descs[i].path, m_cmd_descs[i].fd[READ_FD], i, m_cmd_descs[i].address);
    return fd[READ_FD];	/* the client should read messages throug this fd */
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_CMD_SET_BUFFER_SIZE(int fd, size_t *buffer_length)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_CMD_SET_BUFFER_SIZE");
    XDEBUG_TRACE1_0("in");
    int i;
    char * c;
    void * new_pointer;
    if ((i = CDI_SIM_CMD_FindDescriptor(m_cmd_descs, CMD_DESCRIPTORS, fd)) == NOT_FOUND)
    {
        XDEBUG_ERR1_0("failed to find device");
        return -1;
    }
    if (*buffer_length == m_cmd_descs[i].buffer_length)
    {
        XDEBUG_TRACE1_1("the CMD is already allocated for %d", *buffer_length);
        return MS_STATUS_OK;
    }
    XDEBUG_TRACE1_1("attempt to malloc of size #%d", *buffer_length);
    if ((posix_memalign(&new_pointer, 0x200, *buffer_length)) != 0)
    {
        XDEBUG_ERR1_0("failed to allocate memory");
        return -1;
    }
    XDEBUG_TRACE1_1("malloc succeeded to address 0x%X", (uint32_t)new_pointer);
    if (m_cmd_descs[i].address != NULL)
    {
        XDEBUG_TRACE1_0("attempt to free memory");
        MS_PORT_MEM_Free(m_cmd_descs[i].address);
    }
    c = m_cmd_descs[i].path;
    XDEBUG_TRACE1_2("setting buffer size to device %s, from slot %d", c, i);
    for(i=0; i<CMD_DESCRIPTORS; i++)
    {
        if (strcmp(m_cmd_descs[i].path, c) == 0)
        {
            XDEBUG_TRACE1_1("setting address to slot %d", i);
            m_cmd_descs[i].address = new_pointer;
            m_cmd_descs[i].buffer_length = *buffer_length;
        }
    }
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_CMD_GET_CAPS_EX(int fd, ContiguousMemoryCapsEx* caps_ex)
{
    ((ContiguousMemoryCapsV0*)(caps_ex->capability))->bufferSizeMax = CONTIGOUS_MEMORY_MAX_BUFFER_SIZE;
    ((ContiguousMemoryCapsV0*)(caps_ex->capability))->bufferAlignment = 0x200;
    ((ContiguousMemoryCapsV0*)(caps_ex->capability))->features = CONTIGUOUS_MEMORY_FEATURE_GET_DEVICE_INSTANCE;
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_CMD_GET_CAPS_EX_VERSIONS(int fd, uint32_t* version)
{
    *version = CONTIGUOUS_MEMORY_CAP_V0;
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC int CDI_SIM_CMD_GET_DEVICE_INSTANCE(int fd, DeviceInstance *p_device_instance)
{
    *p_device_instance = DEVICE_INSTANCE_CONTIGUOUS_MEMORY + 0x1;
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC int CDI_SIM_CMD_CLOSE(int fd)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_CMD_CLOSE");
    int i, j, k = 0;
    void * old_p = NULL;
    char * path;
    if ((i = CDI_SIM_CMD_FindDescriptor(m_cmd_descs, CMD_DESCRIPTORS, fd)) == NOT_FOUND)
    {
        XDEBUG_TRACE1_1("cmd fd %d not found while closing", fd);
        return NOT_FOUND;
    }
    m_cmd_descs[i].fd[READ_FD] = INVALID_FD;
    m_cmd_descs[i].fd[WRITE_FD] = INVALID_FD;
    if (m_cmd_descs[i].address != NULL)
    {
        old_p = m_cmd_descs[i].address;
    }
    m_cmd_descs[i].address = NULL;
    m_cmd_descs[i].buffer_length = 0;
    if (old_p == NULL)
    {
        return MS_STATUS_OK;
    }
    path = m_cmd_descs[i].path;
    for(j=0; j<CMD_DESCRIPTORS; j++)
    {
        if (j == i)
        {
            continue;
        }
        if (strcmp(path, m_cmd_descs[j].path) == 0)
        {
            k = 1;
            break;
        }
    }
    if (k)
    {
        XDEBUG_TRACE1_0("call MS PORT MEM for free");

        MS_PORT_MEM_Free(old_p);
        XDEBUG_TRACE1_0("AFTER call MS PORT MEM for free");
    }
    return MS_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC void*	CDI_SIM_CMD_MMAP(void *start, size_t length, int prot, int flags, int fd, off_t offset)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_CMD_MMAP");
    int i = CDI_SIM_CMD_FindDescriptor(m_cmd_descs, CMD_DESCRIPTORS, fd);
    XDEBUG_TRACE1_2("given fd: %d, slot found: %d", fd, i);
    if (NOT_FOUND == i)
    {
        return NULL;
    }
    return m_cmd_descs[i].address;
}

/*===========================================================================*/
PRVFUNC int CDI_SIM_CMD_MUNMAP(void *start, size_t length)
{
    return 0;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_CMD_MSYNC(void *start, size_t length, int flags)
{
    return 0;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_CMD_InitDescriptors(struct _CMD_DESCRIPTOR* descriptors, int length)
{
    int i;
    for(i=0; i<length; i++)
    {
        descriptors[i].fd[READ_FD] 	= INVALID_FD;
        descriptors[i].fd[WRITE_FD] 	= INVALID_FD;
        descriptors[i].buffer_length 	= 0;
        descriptors[i].address = NULL;
    }
    return 0;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_CMD_FindDescriptor(struct _CMD_DESCRIPTOR* descriptors, int length, int readFd)
{
    int i;
    for(i=0; i<length; i++)
    {
        if ((descriptors[i].fd[READ_FD] == readFd))
        {
            return i;
        }
    }
    return NOT_FOUND;
}

/*===========================================================================*/
PRVFUNC int 	CDI_SIM_CMD_FindDescriptorByPath(struct _CMD_DESCRIPTOR* descriptors, int length, const char * path)
{
    int i;
    for(i=0; i<length; i++)
    {
        if ((descriptors[i].fd[READ_FD] != INVALID_FD))
        {
            if (strcmp(path, descriptors[i].path) == 0)
            {
                return i;
            }
        }
    }
    return NOT_FOUND;
}

/*===========================================================================*/
PRVFUNC int CDI_SIM_CMD_FindDescriptorByPointer(struct _CMD_DESCRIPTOR* descriptors, int length, void *start)
{
    int i;
    for(i=0; i<length; i++)
    {
        if ((descriptors[i].fd[READ_FD] != INVALID_FD))
        {
            if (descriptors[i].address == start)
            {
                return i;
            }
        }
    }
    return NOT_FOUND;
}

/*===========================================================================*/
PRVFUNC void 	CDI_SIM_CMD_GetNums(const char * str, const char * pref, int * num)
{
    int i = strlen(pref);
    char * temp = (char *)((int)str + i);
    num[0] = atoi(temp);
}

/*<<<<<<<<<<<<<<<<<<<<<<<<<< DEMUX_OUTPUT sim functions >>>>>>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
PRVFUNC void CDI_SIM_DEMUX_OUTPUT_getNums(const char * str, const char * pref, int * num)
{
    int i = strlen(pref);
    char * temp = (char *)((int)str + i);
    num[0] = atoi(temp);
}

/*===========================================================================*/
PRVFUNC int CDI_SIM_DEMUX_OUTPUT_InitDescriptors(struct _DEMUX_OUTPUT_DESCRIPTOR* descriptors, int length)
{
    int i;
    for(i=0; i<length; i++)
    {
        descriptors[i].fd  = INVALID_FD;
    }
    return 0;
}

