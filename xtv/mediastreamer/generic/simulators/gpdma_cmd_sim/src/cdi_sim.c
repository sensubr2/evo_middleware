/* system include files */
/* #include <memory.h> */
#include <sys/types.h>  /* for open() */
#include <sys/stat.h>   /* for open() */
#include <fcntl.h>      /* for open() */
#include <unistd.h>     /* for close() and page size */
#include <errno.h>      /* for errno */
#include <sys/mman.h>   /* for mmap */
#include <stdio.h>      /* for procfs debug: fopen, fclose, etc. */
#include <string.h>
#include <stdlib.h>


#include "cdi_sim.h"
#include "ms_port_mem.h"
#include <poll.h>

//#########################################################################################################################
//################################################--DEFINITIONS--##########################################################
//#########################################################################################################################
#define READ_FD  		0
#define WRITE_FD 		1
#define INVALID_FD 		-1
#define NOT_FOUND		-1

#define SCRAMBLING_TRUE	 1
#define SCRAMBLING_FALSE 0


#define CONTIGOUS_MEMORY_SET_BUFFER_SIZE		0x1000
#define CONTIGOUS_MEMORY_GET_CAPS_EX_VERSIONS	0x1001
#define CONTIGOUS_MEMORY_GET_CAPS_EX			0x1002

#define GPDMA_CHANNELS 	2
#define GPDMA_DEVICES	1
#define CMD_DEVICES		5
#define CMD_DESCRIPTORS (CMD_DEVICES*2)

#error EREZ_CDI_SIM_ERROR

//#########################################################################################################################
//################################################--STRUSTS DECLARATIONS--#################################################
//#########################################################################################################################
struct GPDMA_CHANNEL_BLOCK_DATA
{
    GPDMAChannelBlock    block[2];
};
struct _GPDMA_DESCRIPTOR{
	int fd[2];
	GPDMAChannelBlock    blocks[2];
	GPDMAChannelConfiguration 	gpdma_configuration;
	void * sourceAddress;
	int sourceFd;
	void * destAddress;
	int destFd;
	int numOfBlocks;
};
struct _CMD_DESCRIPTOR{
	int fd[2];
	char path[32];
	size_t buffer_length;
	void * address;
};


//#########################################################################################################################
//################################################--FUNCTIONS PROTOTYPES--#################################################
//#########################################################################################################################
void init(void);
char * CDI_SIM_CODE_TO_STRING(int code);

int CDI_SIM_GPDMA_OPEN(const char * path, int flags);
int	CDI_SIM_GPDMA_CLOSE(int fd);
int CDI_SIM_GPDMA_CHANNEL_CONFIGURE(int, GPDMAChannelConfiguration*);
int CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX(int, GPDMAChannelCapsEx*);
int CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS(int, uint32_t*);
int CDI_SIM_GPDMA_CHANNEL_SUBSCRIBE_EVENTS(int, int);
int CDI_SIM_GPDMA_CHANNEL_LIST_RESET(int, int*);
int CDI_SIM_GPDMA_CHANNEL_LIST_ADD_BLOCK(int, GPDMAChannelListAddBlock*);
int CDI_SIM_GPDMA_CHANNEL_LIST_START_EX(int, GPDMAChannelListStartEx*);
int CDI_SIM_GPDMA_CHANNEL_GET_EVENTS(int, int*);
int 	CDI_SIM_GPDMA_COPY(const void * source, void * destination, int length, int scramble);
int initGPDMADescriptors(struct _GPDMA_DESCRIPTOR* pipes, int length);
int findGPDMADescriptor(struct _GPDMA_DESCRIPTOR* pipes, int length, int readFd);
void CDI_SIM_GPDMA_getNums(const char * str, const char * pref1, const char * pref2, int *nums);


int CDI_SIM_CMD_OPEN(const char * path, int flags);
int CDI_SIM_CONTIGUOUS_MEMORY_SET_BUFFER_SIZE(int fd, size_t buffer_length);
int CDI_SIM_CONTIGUOUS_MEMORY_GET_CAPS_EX(int fd, ContiguousMemoryCapsEx* caps_ex);
int CDI_SIM_CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS(int fd, uint32_t* version);
int	CDI_SIM_CMD_CLOSE(int fd);
void *CDI_SIM_CMD_MMAP(void *start, size_t length, int prot, int flags, int fd, off_t offset);
int CDI_SIM_CMD_MUNMAP(void *start, size_t length);
int CDI_SIM_CMD_MSYNC(void *start, size_t length, int flags);
int initCMDDescriptors(struct _CMD_DESCRIPTOR* descriptors, int length);
int findCMDDescriptor(struct _CMD_DESCRIPTOR* descriptors, int length, int readFd);
int findCMDDescriptorByPath(struct _CMD_DESCRIPTOR* descriptors, int length, const char * path);
void CDI_SIM_CMD_getNums(const char * str, const char * pref, int * num);

//#########################################################################################################################
//################################################--GLOBAL VARIABLES--#####################################################
//#########################################################################################################################
struct _GPDMA_DESCRIPTOR m_gpdma_descs[GPDMA_CHANNELS];
struct _CMD_DESCRIPTOR m_cmd_descs[CMD_DESCRIPTORS];
const char *gpdma_path_prefix = "/dev/nds/gpdma";
const char *gpdma_second_path_prefix = "/channel";
const char *cmd_path_prefix = "/dev/nds/contiguousmemory";
const char *demux_output_path = "/dev/nds/demux0/output0";
void * demux_output_buffer_p = NULL;
int demux_output_buffer_size = 0;
int demux_output_fd = -1;

const char *demux_input_path = "/dev/nds/demux0/chunkinput0";
void * demux_input_buffer_p = NULL;
int demux_input_buffer_size = 0;
int demux_input_fd = -1;


//#########################################################################################################################
//################################################--GLOBAL--###############################################################
//#########################################################################################################################
void init(void){
	static int initialized = 0;
	if (initialized){
		return;
	}
	initGPDMADescriptors(m_gpdma_descs, GPDMA_CHANNELS);
	initCMDDescriptors(m_cmd_descs, CMD_DESCRIPTORS);
	initialized = 1;
}
char* 	CDI_SIM_CODE_TO_STRING(int code){
	switch(code){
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
			return "UNKNOWN_CODE";
			}
}
int		CDI_SIM_registerRemux(const char * remuxDevName, int fd){
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_registerRemux");
	XDEBUG_TRACE1_0("in\n");
	if (strcmp(demux_output_path, remuxDevName) != 0)
		return MS_STATUS_OK;
	demux_output_fd = fd;
	return MS_STATUS_OK;
}
int 	CDI_SIM_setRemuxBufferPointer(void * p, int size, int fd){
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_setRemuxBufferPointer");
	XDEBUG_TRACE1_0("in\n");
	if (fd == demux_output_fd){
		demux_output_buffer_p = p;
		demux_output_buffer_size = size;
	}
	return MS_STATUS_OK;
}
int		CDI_SIM_registerChunkInput(const char * chunkInputDevName, int fd){
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_registerChunkInput");
	XDEBUG_TRACE1_0("in\n");
	if (strcmp(demux_input_path, chunkInputDevName) != 0)
		return MS_STATUS_OK;
	demux_input_fd = fd;
	return MS_STATUS_OK;
}
int 	CDI_SIM_setChunkInputBufferPointer(void * p, int size, int fd){
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_setChunkInputBufferPointer");
	if (fd == demux_input_fd){
		XDEBUG_TRACE1_0("in\n");
		demux_input_buffer_p = p;
		demux_input_buffer_size = size;
	}
	return MS_STATUS_OK;
}

//#########################################################################################################################
//################################################--API--##################################################################
//#########################################################################################################################
int CDI_SIM_open(const char * path, int flags){
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_open");
	XDEBUG_TRACE1_2("trying to open device %s, flags %d", path, flags);

	if (strncmp(path, gpdma_path_prefix, strlen(gpdma_path_prefix)) == 0)
		return CDI_SIM_GPDMA_OPEN(path, flags);
	else if(strncmp(path, cmd_path_prefix, strlen(cmd_path_prefix)) == 0)
			return CDI_SIM_CMD_OPEN(path, flags);
	XDEBUG_TRACE1_1("device path is not known to cdi_sim_open. path: %s", path);
	return NOT_FOUND;
}
int CDI_SIM_ioctl(int fd, int code, ...){
	va_list ap;
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_open");
	init();
   	va_start(ap, code);
	switch(code){
		case GPDMA_CHANNEL_SUBSCRIBE_EVENTS:
			return CDI_SIM_GPDMA_CHANNEL_SUBSCRIBE_EVENTS(fd, va_arg(ap, int));
		case GPDMA_CHANNEL_GET_EVENTS:
			return CDI_SIM_GPDMA_CHANNEL_GET_EVENTS(fd, va_arg(ap, int*));
		case GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS:
			return CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS(fd, va_arg(ap, uint32_t*));
		case GPDMA_CHANNEL_GET_CAPS_EX:
			return CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX(fd, va_arg(ap, GPDMAChannelCapsEx*));
		case GPDMA_CHANNEL_CONFIGURE:
			return CDI_SIM_GPDMA_CHANNEL_CONFIGURE(fd, va_arg(ap, GPDMAChannelConfiguration*));
		case GPDMA_CHANNEL_LIST_ADD_BLOCK:
			return CDI_SIM_GPDMA_CHANNEL_LIST_ADD_BLOCK(fd, va_arg(ap, GPDMAChannelListAddBlock*));
		case GPDMA_CHANNEL_LIST_START_EX:
			return CDI_SIM_GPDMA_CHANNEL_LIST_START_EX(fd, va_arg(ap, GPDMAChannelListStartEx*));
		case GPDMA_CHANNEL_LIST_RESET:
			return CDI_SIM_GPDMA_CHANNEL_LIST_RESET(fd, va_arg(ap, int*));
		case GPDMA_CHANNEL_GET_SOURCE_CONNECTION_NAME:	//TODO: handle this request
		case GPDMA_CHANNEL_GET_SINK_CONNECTION_NAME:	//TODO: handle this request
			break;
		case CONTIGUOUS_MEMORY_SET_BUFFER_SIZE:
			return CDI_SIM_CONTIGUOUS_MEMORY_SET_BUFFER_SIZE(fd, va_arg(ap, size_t));	//
		case CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS:
			return CDI_SIM_CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS(fd, va_arg(ap, uint32_t*));
		case CONTIGUOUS_MEMORY_GET_CAPS_EX:
			return CDI_SIM_CONTIGUOUS_MEMORY_GET_CAPS_EX(fd, va_arg(ap, ContiguousMemoryCapsEx*));
		default:
			XDEBUG_TRACE1_1("Unknown ioctl code: %s\n", CDI_SIM_CODE_TO_STRING(code));
			return MS_STATUS_ERROR;
	}
   	va_end(ap);
	return -1;
}
int CDI_SIM_close(int fd){
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_close");
	XDEBUG_TRACE1_0("in\n");
	int i;
	init();
	if ((i = findGPDMADescriptor(m_gpdma_descs, GPDMA_CHANNELS, fd)) != NOT_FOUND){
		CDI_SIM_GPDMA_CLOSE(fd);
	}
	else if ((i = findCMDDescriptor(m_cmd_descs, CMD_DESCRIPTORS, fd)) != NOT_FOUND){
		CDI_SIM_CMD_CLOSE(fd);
	}
    return MS_STATUS_OK;
}
void *CDI_SIM_mmap(void *start, size_t length, int prot, int flags, int fd, off_t offset){
	return CDI_SIM_CMD_MMAP(start, length, prot, flags, fd, offset);
}
int CDI_SIM_munmap(void *start, size_t length){
	return CDI_SIM_CMD_MUNMAP(start, length);
}
int CDI_SIM_msync(void *start, size_t length, int flags){
	return  CDI_SIM_CMD_MSYNC(start, length, flags);
}

//#########################################################################################################################
//################################################--GPDMA--################################################################
//#########################################################################################################################
int 	CDI_SIM_GPDMA_OPEN(const char * path, int flags){
	int fd[2];
	int i;
	int nums[2];
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_OPEN");
	init();
	CDI_SIM_GPDMA_getNums(path, gpdma_path_prefix, gpdma_second_path_prefix, nums);
	if ((nums[0] >= GPDMA_DEVICES || nums[0] < 0) || (nums[1] >= GPDMA_CHANNELS	|| nums[1] < 0)){
		XDEBUG_TRACE1_1("attempt to open device %s failed\n", path);
		return NOT_FOUND;
	}
	if ((i = findGPDMADescriptor(m_gpdma_descs, GPDMA_CHANNELS, INVALID_FD)) == NOT_FOUND){
		XDEBUG_ERR1_1("No more available fd's, failed to open %s", path);
		return NOT_FOUND;
	}
	MS_PORT_PipeCreate(&fd[0], &fd[1]);
	m_gpdma_descs[i].fd[READ_FD] 	= fd[READ_FD];
	m_gpdma_descs[i].fd[WRITE_FD] = fd[WRITE_FD];
	XDEBUG_TRACE1_3("managed to open device %s, fd %d, slot %d\n", path, fd[READ_FD], i);
    return fd[READ_FD];	//the client should read messages throug this fd
}
int		CDI_SIM_GPDMA_CLOSE(int fd){
	int i;
	if ((i = findGPDMADescriptor(m_gpdma_descs, GPDMA_CHANNELS, fd)) == NOT_FOUND)
		return NOT_FOUND;
	m_gpdma_descs[i].fd[READ_FD] = INVALID_FD;
	m_gpdma_descs[i].fd[WRITE_FD] = INVALID_FD;
	return MS_STATUS_OK;
}
int 	CDI_SIM_GPDMA_CHANNEL_CONFIGURE(int fd, GPDMAChannelConfiguration* channel_config){
	int i, j;
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_CONFIGURE");
	XDEBUG_TRACE1_0("in\n");
	if ((i = findGPDMADescriptor(m_gpdma_descs, GPDMA_CHANNELS, fd)) == NOT_FOUND){
		XDEBUG_ERR1_1("gpdma fd #%d not found", fd);
		return MS_STATUS_ERROR;
	}
	m_gpdma_descs[i].gpdma_configuration = *channel_config;
	XDEBUG_TRACE1_2("given source: %s, given path: %s", channel_config->source.name, channel_config->destination.name);
	if (strncmp(channel_config->source.name, cmd_path_prefix, strlen(cmd_path_prefix)) == 0){
		if ((j = findCMDDescriptorByPath(m_cmd_descs, CMD_DESCRIPTORS, channel_config->source.name)) == NOT_FOUND){
			XDEBUG_ERR1_1("source findCMDDescriptorByPath failed: %s", channel_config->source.name);
			return MS_STATUS_ERROR;
			}
		m_gpdma_descs[i].sourceFd = m_cmd_descs[j].fd[READ_FD];
		m_gpdma_descs[i].sourceAddress = m_cmd_descs[j].address;
	}
	else if(strcmp(channel_config->source.name, demux_output_path) == 0){
		m_gpdma_descs[i].sourceFd = demux_output_fd;
		m_gpdma_descs[i].sourceAddress = demux_output_buffer_p;
		}
	else if(strcmp(channel_config->source.name, demux_input_path) == 0){
		m_gpdma_descs[i].sourceFd = demux_input_fd;
		m_gpdma_descs[i].sourceAddress = demux_input_buffer_p;
	}
	else{
		XDEBUG_ERR1_1("Unable to set gpdma source: %s", channel_config->source.name);
		return MS_STATUS_ERROR;
	 }

	if (strncmp(channel_config->destination.name, cmd_path_prefix, strlen(cmd_path_prefix)) == 0){
		if ((j = findCMDDescriptorByPath(m_cmd_descs, CMD_DESCRIPTORS, channel_config->destination.name)) == NOT_FOUND){
			XDEBUG_ERR1_1("destination findCMDDescriptorByPath failed: %s", channel_config->destination.name);
			return MS_STATUS_ERROR;
			}
		m_gpdma_descs[i].destFd = m_cmd_descs[j].fd[READ_FD];
		m_gpdma_descs[i].destAddress = m_cmd_descs[j].address;
	}
	else if(strcmp(channel_config->destination.name, demux_output_path) == 0){
		m_gpdma_descs[i].destFd = demux_output_fd;
		m_gpdma_descs[i].destAddress = demux_output_buffer_p;
		}
	else if(strcmp(channel_config->destination.name, demux_input_path) == 0){
		m_gpdma_descs[i].destFd = demux_input_fd;
		m_gpdma_descs[i].destAddress = demux_input_buffer_p;
	}
	else{
		XDEBUG_ERR1_1("Unable to set gpdma destination: %s", channel_config->destination.name);
		return MS_STATUS_ERROR;
	}
	XDEBUG_TRACE1_2("setting source address to 0x%X, destnation address to 0x%X", m_gpdma_descs[i].sourceAddress, m_gpdma_descs[i].destAddress);
	return MS_STATUS_OK;
}
int		CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX(int fd, GPDMAChannelCapsEx* caps_ex){
    XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX");
    XDEBUG_TRACE1_0("In");

	GPDMAChannelCapsV1 * caps = caps_ex->capability;
	caps->numBlockListsMax = 2;
	caps->numBlocksInBlockListMax = 2;
	caps->alignment = 0x1;
	caps->blockLengthMax = 0xFFFFFF;	//unlimited
	caps->numSourceConnections = 3;
	caps->numDestConnections = 3;

    XDEBUG_TRACE1_0("Out");
	return MS_STATUS_OK;
}
int 	CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS(int fd, uint32_t* version){
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS");
	XDEBUG_TRACE1_0("in\n");
	*version = GPDMA_CHANNEL_CAP_V1;
	return MS_STATUS_OK;
}
int 	CDI_SIM_GPDMA_CHANNEL_SUBSCRIBE_EVENTS(int fd, int events){
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_SUBSCRIBE_EVENTS");
	XDEBUG_TRACE1_0("in\n");
	return MS_STATUS_OK;
}
int 	CDI_SIM_GPDMA_CHANNEL_LIST_RESET(int fd, int* id){
	int i;
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_LIST_RESET");
	XDEBUG_TRACE1_0("in\n");
	if ((i = findGPDMADescriptor(m_gpdma_descs, GPDMA_CHANNELS, fd)) == NOT_FOUND)
		return -1;
	m_gpdma_descs[i].numOfBlocks = 0;
	//MS_PORT_PipeWrite(m_gpdma_descs[i].fd[WRITE_FD], &i, sizeof(int));	--- Only transaction complete events will be shifted
	return MS_STATUS_OK;
}
int 	CDI_SIM_GPDMA_CHANNEL_LIST_ADD_BLOCK(int fd, GPDMAChannelListAddBlock* channel_list){
	int i, j;
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_LIST_ADD_BLOCK");
	XDEBUG_TRACE1_0("in\n");
	if ((i = findGPDMADescriptor(m_gpdma_descs, GPDMA_CHANNELS, fd)) == NOT_FOUND)
		return -1;
	m_gpdma_descs[i].numOfBlocks = channel_list->numBlocksToAdd;
	for(j=0; j<channel_list->numBlocksToAdd; j++){
		m_gpdma_descs[i].blocks[j] = channel_list->blocks[j];
	XDEBUG_TRACE1_5("adding block %d: source offset = 0x%x  , destination offset = 0x%X, length %lu, scramble? %s",
			j, m_gpdma_descs[i].blocks[j].sourceOffset, m_gpdma_descs[i].blocks[j].destinationOffset, m_gpdma_descs[i].blocks[j].length,
			(m_gpdma_descs[i].blocks[j].scramblingMode != 0)? "true":"false");
	}
	//MS_PORT_PipeWrite(m_gpdma_descs[i].fd[WRITE_FD], &i, sizeof(int));	--- Only transaction complete events will be shifted
	return MS_STATUS_OK;
}
int 	CDI_SIM_GPDMA_CHANNEL_LIST_START_EX(int fd, GPDMAChannelListStartEx* list_start_arg){
	int i, j, event;
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_LIST_START_EX");
	if ((i = findGPDMADescriptor(m_gpdma_descs, GPDMA_CHANNELS, fd)) == NOT_FOUND){
		XDEBUG_WARN1_0("gpdma fd not found\n");
		return -1;
	}
	XDEBUG_TRACE1_2("given fd: %d at slot %d\n", fd, i);
	//uint8_t*	source = 	m_gpdma_descs[i].gpdma_configuration.
	for(j=0; j<m_gpdma_descs[i].numOfBlocks; j++){
		/*memcpy and actual work - since we assume that we are working in an inplace mode, we need no action*/
		CDI_SIM_GPDMA_COPY((void *)((uint32_t)m_gpdma_descs[i].sourceAddress + m_gpdma_descs[i].blocks[j].sourceOffset),
							(void *)((uint32_t)m_gpdma_descs[i].destAddress + m_gpdma_descs[i].blocks[j].destinationOffset),
							m_gpdma_descs[i].blocks[j].length,
							m_gpdma_descs[i].blocks[j].scramblingMode);
	}
	event = GPDMA_CHANNEL_EVENT_BLOCKLIST_COMPLETE;
	MS_PORT_PipeWrite(m_gpdma_descs[i].fd[WRITE_FD], &event, sizeof(int));
	XDEBUG_TRACE1_0("Done\n");
	return MS_STATUS_OK;
}
int 	CDI_SIM_GPDMA_CHANNEL_GET_EVENTS(int fd, int* events){
	int i;
	struct pollfd pollD;
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_CHANNEL_GET_EVENTS");
	if ((i = findGPDMADescriptor(m_gpdma_descs, GPDMA_CHANNELS, fd)) == NOT_FOUND)
		return -1;
	XDEBUG_TRACE1_2("given fd: %d at slot %d\n", fd, i);
	pollD.fd =  fd;
	pollD.events = POLLIN;
	if (!MS_PORT_Poll(&pollD, 1, 0)){	//non blocking call to poll
		XDEBUG_TRACE1_0("poll failed\n");
		return -1;//No events
	}
	MS_PORT_PipeRead(fd, events, sizeof(int));
	XDEBUG_TRACE1_0("read succeeded\n");
	return MS_STATUS_OK;
}
int 	CDI_SIM_GPDMA_COPY(const void * source, void * destination, int length, int scramble){
	const unsigned char * sourceP;
	unsigned char * destP;
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_GPDMA_COPY");
	XDEBUG_TRACE1_4("Copying from: 0x%X, to: 0x%X, length: %ld scrambled: %s",
		source, destination, length, ((scramble == SCRAMBLING_TRUE)? "true":"false"));
	if (length == 0)
		return MS_STATUS_OK;

	if (SCRAMBLING_TRUE != scramble){
		memcpy(destination, source, length);
		return MS_STATUS_OK;
	}
	sourceP = (const unsigned char *)source;
	destP = (unsigned char *)destination;
	length--;
	do{
		destP[length] = ~(sourceP[length]);
	}while(length--);
	return MS_STATUS_OK;
}
int 	initGPDMADescriptors(struct _GPDMA_DESCRIPTOR* descriptors, int length){
	int i;
	for(i=0; i<length; i++){
		descriptors[i].fd[READ_FD] 	= INVALID_FD;
		descriptors[i].fd[WRITE_FD] 	= INVALID_FD;
		descriptors[i].numOfBlocks 	= 0;
	}
	return 0;
}
int 	findGPDMADescriptor(struct _GPDMA_DESCRIPTOR* descriptors, int length, int readFd){
	int i;
	for(i=0; i<length; i++){
		if ((descriptors[i].fd[READ_FD] == readFd))
			return i;
	}
	return NOT_FOUND;
}
void 	CDI_SIM_GPDMA_getNums(const char * str, const char * pref1, const char * pref2, int *nums){
	char j;
	int i = strlen(pref1), k = strlen(str);
	char * temp = (char *)((int)str + i);
	nums[0] = atoi(temp);
	j = *(temp);
	while(j && (j < 0x40) && (j > 0x2F)){
		j = *(++temp);
		i++;
	}
	if ((i + strlen(pref2)) >= k){
		nums[1] = -1;
	}
	temp = temp + strlen(pref2);
	nums[1] = atoi(temp);
}
//#########################################################################################################################
//################################################--CMD--##################################################################
//#########################################################################################################################
int 	CDI_SIM_CMD_OPEN(const char * path, int flags){
	int fd[2];
	int i, j;
	int num[1];
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_CMD_OPEN");
	XDEBUG_TRACE1_1("In, path: %s", path);
	init();
	CDI_SIM_CMD_getNums(path, cmd_path_prefix, num);
	if ((num[0] >= CMD_DEVICES || num[0] < 0)){
		XDEBUG_TRACE1_1("attempt to open device %s failed\n", path);
		return NOT_FOUND;
	}
	if ((i = findCMDDescriptor(m_cmd_descs, CMD_DESCRIPTORS, INVALID_FD)) == NOT_FOUND)
		return NOT_FOUND;
	MS_PORT_PipeCreate(&fd[0], &fd[1]);
	if ((j = findCMDDescriptorByPath(m_cmd_descs, CMD_DESCRIPTORS, path)) != NOT_FOUND){
		XDEBUG_TRACE1_0("Device is open already");
		m_cmd_descs[i].address = m_cmd_descs[j].address;
		m_cmd_descs[i].buffer_length = m_cmd_descs[j].buffer_length;
	}
	m_cmd_descs[i].fd[READ_FD] 	= fd[READ_FD];
	m_cmd_descs[i].fd[WRITE_FD] = fd[WRITE_FD];
	strcpy(m_cmd_descs[i].path, path);
	XDEBUG_TRACE1_4("managed to open device %s, fd %d, slot %d, address %d\n", m_cmd_descs[i].path, m_cmd_descs[i].fd[READ_FD], i, m_cmd_descs[i].address);
    return fd[READ_FD];	//the client should read messages throug this fd
}
int 	CDI_SIM_CONTIGUOUS_MEMORY_SET_BUFFER_SIZE(int fd, size_t buffer_length){
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_CONTIGUOUS_MEMORY_SET_BUFFER_SIZE");
	XDEBUG_TRACE1_0("In");
	int i;
	char * c;
	void * new_pointer;
	if ((i = findCMDDescriptor(m_cmd_descs, CMD_DESCRIPTORS, fd)) == NOT_FOUND){
		XDEBUG_ERR1_0("failed to find device");
		return -1;
		}
	if (strcmp(m_cmd_descs[i].path, "/dev/nds/contiguousmemory0") == 0){
		buffer_length = demux_output_buffer_size;
		XDEBUG_TRACE1_0("setting buffer size to demux_output_buffer_size");
	}
	else if (strcmp(m_cmd_descs[i].path, "/dev/nds/contiguousmemory1") == 0){
		buffer_length = demux_input_buffer_size;
		XDEBUG_TRACE1_0("setting buffer size to demux_input_buffer_size");
	}
	else{
		XDEBUG_TRACE1_0("leaving buffer size as is");
	}
	if (buffer_length == m_cmd_descs[i].buffer_length){
		XDEBUG_TRACE1_1("the CMD is already allocated for %d", buffer_length);
		return MS_STATUS_OK;
	}
	XDEBUG_TRACE1_1("attempt to malloc of size #%d", buffer_length);
	if ((posix_memalign(&new_pointer, 0x200, buffer_length)) != 0){
		XDEBUG_ERR1_0("failed to allocate memory");
		return -1;
		}
	XDEBUG_TRACE1_1("malloc succeeded to address 0x%X", (uint32_t)new_pointer);
	if (m_cmd_descs[i].address != NULL){
		XDEBUG_TRACE1_0("attempt to free memory");
		MS_PORT_MEM_Free(m_cmd_descs[i].address);
	}
	c = m_cmd_descs[i].path;
	XDEBUG_TRACE1_2("setting buffer size to device %s, from slot %d", c, i);
	for(i=0; i<CMD_DESCRIPTORS; i++){
		if (strcmp(m_cmd_descs[i].path, c) == 0){
			XDEBUG_TRACE1_1("setting address to slot %d", i);
			m_cmd_descs[i].address = new_pointer;
			m_cmd_descs[i].buffer_length = buffer_length;
		}
	}
	return MS_STATUS_OK;
}
int 	CDI_SIM_CONTIGUOUS_MEMORY_GET_CAPS_EX(int fd, ContiguousMemoryCapsEx* caps_ex){
	return MS_STATUS_OK;
}
int 	CDI_SIM_CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS(int fd, uint32_t* version){
	*version = CONTIGUOUS_MEMORY_CAP_V0;
	return MS_STATUS_OK;
}
int		CDI_SIM_CMD_CLOSE(int fd){
	int i, j, k = 0;
	void * old_p = NULL;
	char * path;
	if ((i = findCMDDescriptor(m_cmd_descs, CMD_DESCRIPTORS, fd)) == NOT_FOUND)
		return NOT_FOUND;
	m_cmd_descs[i].fd[READ_FD] = INVALID_FD;
	m_cmd_descs[i].fd[WRITE_FD] = INVALID_FD;
	if (m_cmd_descs[i].address != NULL)
		old_p = m_cmd_descs[i].address;
	m_cmd_descs[i].address = NULL;
	m_cmd_descs[i].buffer_length = 0;
	if (old_p == NULL)
		return MS_STATUS_OK;
	path = m_cmd_descs[i].path;
	for(j=0; j<CMD_DESCRIPTORS; j++){
		if (j == i)
			continue;
		if (strcmp(path, m_cmd_descs[j].path) == 0){
			k = 1;
			break;
		}
	}
	if (!k)
		MS_PORT_MEM_Free(m_cmd_descs[j].address);
	return MS_STATUS_OK;
}
void*	CDI_SIM_CMD_MMAP(void *start, size_t length, int prot, int flags, int fd, off_t offset){
	XDEBUG_DEFINE_FUNC_INFO("CDI_SIM_CMD_MMAP");
	int i = findCMDDescriptor(m_cmd_descs, CMD_DESCRIPTORS, fd);
	XDEBUG_TRACE1_2("given fd: %d, slot found: %d", fd, i);
	if (NOT_FOUND == i)
		return NULL;
	return m_cmd_descs[i].address;
}
int 	CDI_SIM_CMD_MUNMAP(void *start, size_t length){
	return 0;
}
int 	CDI_SIM_CMD_MSYNC(void *start, size_t length, int flags){
	return 0;
}
int 	initCMDDescriptors(struct _CMD_DESCRIPTOR* descriptors, int length){
	int i;
	for(i=0; i<length; i++){
		descriptors[i].fd[READ_FD] 	= INVALID_FD;
		descriptors[i].fd[WRITE_FD] 	= INVALID_FD;
		descriptors[i].buffer_length 	= 0;
		descriptors[i].address = NULL;
	}
	return 0;
}
int 	findCMDDescriptor(struct _CMD_DESCRIPTOR* descriptors, int length, int readFd){
	int i;
	for(i=0; i<length; i++){
		if ((descriptors[i].fd[READ_FD] == readFd))
			return i;
	}
	return NOT_FOUND;
}
int 	findCMDDescriptorByPath(struct _CMD_DESCRIPTOR* descriptors, int length, const char * path){
	int i;
	for(i=0; i<length; i++){
		if ((descriptors[i].fd[READ_FD] != INVALID_FD)){
			if (strcmp(path, descriptors[i].path) == 0){
				return i;
			}
		}
	}
	return NOT_FOUND;
}
void 	CDI_SIM_CMD_getNums(const char * str, const char * pref, int * num){
	int i = strlen(pref);
	char * temp = (char *)((int)str + i);
	num[0] = atoi(temp);
}
