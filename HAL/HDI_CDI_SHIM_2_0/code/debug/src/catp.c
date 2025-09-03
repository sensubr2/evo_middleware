/*****************************************************************************
*  Copyright (c) 2007  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  SHIM proc debug
*  File Name           :  catp.c
*  Author              :  Babu Shanmugam
*
*  Description         :  Utility to browse the debug entries
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include <stdio.h>
#include <sys/stat.h>
#include <poll.h>
#include <pthread.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>

#include "shim_proc_hndlr.h"

#define MAX_POLL_TIME 10000 /* 10 Seconds */

int proc_in_w_fd, proc_out_r_fd;
pthread_t tid;

void* proc_read_output(void *data){
	struct pollfd fds[1] = {{.fd = proc_out_r_fd, 
						 .events = POLLIN | POLLPRI, 
				   		 .revents = 0}};
	int rv = 0;
	char b[MAX_PROC_DATA];

	rv = poll(fds, 1, MAX_POLL_TIME);
       if (rv < 0){
              printf("poll returned error.... (%s) \n",strerror(errno));
              return;
       }

       if (rv == 0){
              printf("poll timed out. Check if the mor_epg is running \n");
              return;
       }
            
	if (rv > 0){
		read(proc_out_r_fd, b, MAX_PROC_DATA);
		printf(b);
		printf("\n");
	}
	return;
}

int main(int argc, char *argv[]){
	struct stat s;
	
	if(argc != 2){
		printf("Invalid number of parameters\n usage %s <comp_name | %s>\n", argv[0], CMD_LIST_ALL);
		exit(-1);
	}

	/*Check whether the fifo files are present*/
	if(stat(FIFO_IN_PATH, &s) != 0){
		printf("Stat failed for %s (%s)\n", FIFO_IN_PATH, strerror(errno));
              printf("Check if mor_epg is started and running. You have to start mor_epg first before you can use the proc interface.\n");
		exit(-1);
	}

	if(stat(FIFO_OUT_PATH, &s) != 0){
		printf("Stat failed for %s (%s)\n", FIFO_OUT_PATH, strerror(errno));
              printf("Check if mor_epg is started and running. You have to start mor_epg first before you can use the proc interface.\n");
		exit(-1);
	}

	proc_in_w_fd = open(FIFO_IN_PATH, O_WRONLY| O_NONBLOCK);
	if(proc_in_w_fd <= 0){
		printf("Error opening the file %s (%s)\n", FIFO_IN_PATH, strerror(errno));
              printf("Check if mor_epg is running. \n");
		exit(-1);
	}
	
	proc_out_r_fd = open(FIFO_OUT_PATH, O_RDONLY | O_NONBLOCK);
	if(proc_out_r_fd <= 0){
		printf("Error opening the file %s (%s)\n", FIFO_OUT_PATH, strerror(errno));
		exit(-1);
	}

	if(pthread_create(&tid, NULL, proc_read_output, NULL) != 0){
		printf("pthread_create failed, %s\n", strerror(errno));
		exit(-1);
	}
	usleep(5);

	if(argv[1][strlen(argv[1])] == '\n'){
		argv[1][strlen(argv[1])] = '\0';
	}
	
	write(proc_in_w_fd, argv[1], strlen(argv[1]));

	pthread_join(tid, NULL);

       close(proc_in_w_fd);
       close(proc_out_r_fd);       
}
