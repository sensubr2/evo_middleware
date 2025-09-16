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

   Description: this file simulates the following problem:
   
   There is a source (ffmpeg) which is providing data in small chunks, and is managing the memory buffers itself (we cannot pass it memory). 
   Furthermore, when supplying a chunk, the previous chunk supplied is no longer available to us. Therefore it is not possible to 
   pass upstream list of pointers to chunks because only one chunk is available at a time.

   Therefore the dilemma here is rather straightforward. We have two options:
   1.Pass the chunks from the source to the sink one by one, which cost us 4 context switches every time 
   (assuming one thread to read from the source which is reading from the network or a disk, and one thread for writing to the decoder). 
   2.Aggregate the chunks into buffers using memcpy.

   This file does the following simulation:
   1. Create there threads:
   - event manager thread
   - ffmpeg thread
   - cdi thread.

   2. Accepts from the user the following:
   - file name to read
   - Size of packet
   - Number of packets to copy every time. This number may be zero.

   3. Allocates to 10MB buffers. One for reading from the file and one for performing memory copies. 

   4. Executes the following in a loop
   - Event manager thread sends message to ffmpeg requesting read.
   - ffmpeg thread does the following in a loop:
     - determine how many packets should be processed. (The number of packets to copy or 1 if no copy should be made).
     - For every packet that should be processed, if data was already read from the file, just copy it and advance pointer.
     - If no more packets are available and more packets should be processed, read another CHUNK.

     Notes:
     - CHUNKs read are of fixed size (20K). 
     - Reads are done into the 10MB read buffer as a circular buffer in order to cause CPU cache to become ineffective.
     - Copies are done into the 10MB accumulation buffer as a circular buffer (for simplicity - to the same relative offset) 
     for the same reason (CPU cache)

   5. Once process is done by the ffmpeg thread, notifies the event manager that it has completed (READ_DONE).
   
   6. Event manager thread calls the cdi thread to process.
   
   7. Cdi thread does notifies and notifies back that process was done.

   This is done in a loop and completes upon EOF.

   When everything is completed, this bench mark reports:
   - elapsed time
   - number of context switches
   - number of reads done (file accesses)
   - number of bytes read from the file
   - number of bytes that were memory copied
   
   Note that the number of reads done and number of bytes read from the disk are not affected by the packet size 
   and number of packets to copy choices.

   This program also supports an option of memory copy only. If the last argument is mem_copy_*GB, then no file is opened but rather
   everything works with 

*/


/*****************************************************************************\
 \Include files
 \*****************************************************************************/

/* system include files */

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <assert.h>
#include <time.h>
#include <sys/stat.h> 
#include <fcntl.h>
#include <unistd.h> /* pipe() */
#include <poll.h>


/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define READ_ACCUMULATE_BUFFER_SIZE (10*1024*1024)
#define READ_CHUNK (40*1024)
#define MAX_FILE_NAME (100)

#define STOP_THREAD   (1)
#define DO_READ       (2)
#define READ_DONE     (3)
#define READ_EOF      (4)
#define PROCESS_DATA  (5)
#define PROCESS_DONE  (6)

/* to avoid warnings */
static void *vp;
#define USE_VP(p) vp=p;


/*****************************************************************************\
\Globals
\*****************************************************************************/

char *read_buffer = NULL;
char *accumulation_buffer = NULL;

static int pktsize = 0;
static int num_pkt_to_copy = 0;
static char input_file_name [MAX_FILE_NAME];

static int total_context_switches = 0;
static int total_reads = 0;
static int total_bytes_read = 0;
static unsigned long long total_memory_copied = 0;

static unsigned long long simulated_file_size = 0;
static unsigned long long simulated_read_bytes = 0;

static void *ffmpeg_thread_func(void *ptr);
static void *event_mgr_thread_func(void *ptr);
static void *cdi_thread_func(void *ptr);

static void PostToPipe(int fd, int msg);

static int ffmpeg_fd[2];
static int emgr_fd[2];
static int cdi_fd[2];


void usage(char *progname)
{
    printf("Usage: %s pkt_size  pkt_to_copy  <input_file_name | mem_copy_2GB | mem_copy_4GB | mem_copy_8GB | mem_copy_16GB > \n", progname);
}


/**
 *
 * @param argc      Number of command line parameters
 * @param argv      Pointer to the command line parameters
 * 
 * See usage
 *
 * @return int      Error Codes as defined above.
 */
int main(int argc, char **argv)
{
    pthread_t ffmpeg_thread, event_manager_thread, cdi_thread;
    time_t start_time, end_time;


    if ( (argc != 4))
    {
	usage(argv[0]);
	exit (1);
    }

    pktsize = atoi(argv[1]);
    num_pkt_to_copy = atoi(argv[2]);
    assert(strlen(argv[3]) < MAX_FILE_NAME);

    if (strcmp(argv[3], "mem_copy_2GB") == 0)
    {
	simulated_file_size = ((unsigned long long)1024*1024*1024*2);
    }
    else if (strcmp(argv[3], "mem_copy_4GB") == 0)
    {
	simulated_file_size = ((unsigned long long)1024*1024*1024*4);
    }
    else if (strcmp(argv[3], "mem_copy_8GB") == 0)
    {
	simulated_file_size = ((unsigned long long)1024*1024*1024*8);
    }
    else if (strcmp(argv[3], "mem_copy_16GB") == 0)
    {
	simulated_file_size = ((unsigned long long)1024*1024*1024*16);
    }
    else
    {
	strcpy(input_file_name, argv[3]);
    }

    if (READ_CHUNK%pktsize != 0)
    {
	printf("packet size must be a divisor of %d.\n", READ_CHUNK);
	exit (1);
    }

    read_buffer = (char*)malloc(READ_ACCUMULATE_BUFFER_SIZE);
    assert(read_buffer != NULL);
    accumulation_buffer = (char*)malloc(READ_ACCUMULATE_BUFFER_SIZE);
    assert(accumulation_buffer != NULL);

    printf("%s: Starting %s %s. Packet size %d. Copying %d packets at a time.\n",
	   argv[0],
	   (simulated_file_size == 0) ? "transfer of" : "memory copy of",
	   (simulated_file_size == 0) ? argv[3] : argv[3]+9, 
	   pktsize,
	   num_pkt_to_copy);

    start_time = time(&start_time);

    if ((pipe(ffmpeg_fd) != 0) ||
	(pipe(emgr_fd) != 0) ||
	(pipe(cdi_fd) != 0))
    {
	printf("%s: failed to create pipe\n", argv[0]);
	exit (1);
    }
    

    if ((pthread_create( &ffmpeg_thread, NULL, ffmpeg_thread_func, NULL) != 0) ||
	(pthread_create( &event_manager_thread, NULL, event_mgr_thread_func, NULL) != 0) ||
	(pthread_create( &cdi_thread, NULL, cdi_thread_func, NULL) != 0)
	)
    {
	printf("%s: failed to create thread\n", argv[0]);
	exit (1);
    }
        
  
    pthread_join( ffmpeg_thread, NULL);
    pthread_join( event_manager_thread, NULL); 
    pthread_join( cdi_thread, NULL); 


    end_time = time(&end_time);
    printf("report:\n  elapsed time: %d\n  context switches: %d\n  reads: %d\n  bytes read: %d\n bytes copied: %llu\n", 
	   end_time - start_time,
	   total_context_switches,
	   total_reads,
	   total_bytes_read,
	   total_memory_copied);

    exit(0);
    
}

static void PostToPipe(int fd, int msg)
{
    int written;

    written = write(fd, &msg, sizeof(int));
    assert(written == sizeof(int));
    
    return;
}


static void *event_mgr_thread_func(void *ptr)
{
    struct pollfd poll_fds[1];
    int res;
    int msg;

    USE_VP(ptr);

    poll_fds[0].fd = emgr_fd[0];
    poll_fds[0].events = POLLIN;
    poll_fds[0].revents = 0;


    while (1)
    {
	total_context_switches++;
	PostToPipe(ffmpeg_fd[1], DO_READ);
        res = poll(poll_fds, 1, -1);
	assert (res >= 0);
	read(emgr_fd[0], &msg, sizeof(int));
	if (msg == READ_EOF)
	{
	    printf("event manager got EOF. Stopping\n");
	    break;
	}

	assert(msg == READ_DONE);
	
	PostToPipe(cdi_fd[1], PROCESS_DATA);
        res = poll(poll_fds, 1, -1);
	assert (res >= 0);
	read(emgr_fd[0], &msg, sizeof(int));
	assert(msg == PROCESS_DONE);
    }

    PostToPipe(ffmpeg_fd[1], STOP_THREAD);
    PostToPipe(cdi_fd[1], STOP_THREAD);

}


static void *ffmpeg_thread_func(void *ptr)
{
    struct pollfd poll_fds[2];
    int res;
    int msg;
    int packets_in_buffer = 0; /*packets already in buffer */
    static char * next_to_read = NULL;
    int remaining_packets_to_process = 0;
    int fd;
    ssize_t read_bytes;
    int eof = 0;
    int copy_offset = 0;

    USE_VP(ptr);

    if(next_to_read == NULL)
    {
	next_to_read = read_buffer;
    }

    poll_fds[0].fd = ffmpeg_fd[0];
    poll_fds[0].events = POLLIN;
    poll_fds[0].revents = 0;

    if (simulated_file_size == 0)
    {
	fd = open(input_file_name, O_RDONLY);
	assert(fd >= 0);
    }

    while (1)
    {
	total_context_switches++;
        res = poll(poll_fds, 1, -1);
	assert (res >= 0);
	
	read(ffmpeg_fd[0], &msg, sizeof(int));
	if (msg == STOP_THREAD)
	{
	    printf("ffmpeg thread is stopped\n");
	    break;
	}
	assert(msg == DO_READ);

	eof = 1; /* assume EOF. We'll change that later if we succeed to read. */

	/* we have a request to read. We need to read enough in order to return num_pkt_to_copy.
	 if num_pkt_to_copy is 0, only read one packet and report back. */

	remaining_packets_to_process = (num_pkt_to_copy == 0) ? 1 : num_pkt_to_copy ;
	while (remaining_packets_to_process > 0)
	{
	    if (packets_in_buffer == 0)
	    {
		if(simulated_file_size == 0)
		{
		    read_bytes = read(fd, next_to_read, READ_CHUNK);
		}
		else
		{

		    read_bytes = 0;
		    if(simulated_read_bytes < simulated_file_size)
		    {
			read_bytes = READ_CHUNK;
			simulated_read_bytes += READ_CHUNK;
		    }
		}

		total_reads++;
		total_bytes_read += read_bytes;
		packets_in_buffer += (read_bytes / pktsize);

		next_to_read += READ_CHUNK;
		if (next_to_read > read_buffer + sizeof(read_buffer))
		{
		    next_to_read = read_buffer;
		}
	    }
	    if (packets_in_buffer > 0)
	    {
		eof = 0;
		if (num_pkt_to_copy) /* copy needed*/
		{
		    memcpy(accumulation_buffer+copy_offset, read_buffer+copy_offset, pktsize);
		    total_memory_copied += pktsize;

		    copy_offset += pktsize;
		    if (copy_offset == READ_ACCUMULATE_BUFFER_SIZE)
		    {
			copy_offset = 0;
		    }
		}
		packets_in_buffer--;
		remaining_packets_to_process--;
	    }
	    else
	    {
		break;
	    }
	}

	PostToPipe(emgr_fd[1], (eof == 1) ? READ_EOF : READ_DONE);	
    }

	printf("simulated copied %llu\n", simulated_read_bytes);

}


static void *cdi_thread_func(void *ptr)
{
    struct pollfd poll_fds[2];
    int res;
    int msg;

    USE_VP(ptr);

    poll_fds[0].fd = cdi_fd[0];
    poll_fds[0].events = POLLIN;
    poll_fds[0].revents = 0;

    while (1)
    {
	total_context_switches++;

        res = poll(poll_fds, 1, -1);
	assert (res >= 0);
	
	read(cdi_fd[0], &msg, sizeof(int));
	if (msg == STOP_THREAD)
	{
	    printf("cdi thread is stopped\n");
	    break;
	}
	assert(msg == PROCESS_DATA);
	
	

	PostToPipe(emgr_fd[1], PROCESS_DONE);
    }


}
