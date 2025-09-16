/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
  File: FusionTestAuxilaries.c
  Module: XTVFS testing
  Author: S Zak
  Description: Common functions used by various tests for Fusion environment only.
\*******************************************************************************/

/*****************************************************************************\
		\Include files
\*****************************************************************************/
	  /* system include files */
#include <sys/types.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <sys/mount.h>
#include <string.h>
/* project include files */
#include "test_auxiliaries.h"

static char s_MountDevice[16] = {0};

#define BUF_SIZE 30
int DetermineMountDevice(char* mountDirectory, char* mountDevice)
{
	char buf[BUF_SIZE];
	int  fd, len;
	printf("DetermineMountDevice started: :\n");
	fd = open("/proc/mounts", O_RDONLY);
	if(fd < 0){
		return 0;
	}
	while(4 == read(fd, buf, 4)){
		buf[4] = 0;
		printf("DetermineMountDevice: %s:\n",buf);
		if(!strncmp(buf, "/dev", 4)){
			if(6 != read(fd, &buf[4], 6)){
				return 0;
			}
			if((buf[6] == 'd') && (buf[9] == ' ')){
				len = strlen(mountDirectory);
				if(len > BUF_SIZE - 10){
					return 0;
				}
				if(len != read(fd, &buf[10], len)){
					return 0;
				}
				if(!strncmp(&buf[10], mountDirectory, len)){
					if(6 != read(fd, &buf[10], 6)){
						return 0;
					}
					if(!strncmp(&buf[10], " xtvfs", 6)){
						strncpy(mountDevice, buf, 9);
						mountDevice[9] = 0;
						return 1;
					}
				}
			}
		}
		while('\n' != buf[0]){	/* skip till \n */
			if(1 != read(fd, buf, 1)){
				return 0;
			}
		}
	}
	return 0;
}

/*---------------------------------------------------------------------------*/
void MountUmount(char* mountDirectory)
/*!<
  \Description: Unmount and remount XTVFS. 
  \Parameters: 
      \- mountDirectory :in: Directory, to mount XTVFS
\*---------------------------------------------------------------------------*/
{
	int ret;

	if(!s_MountDevice[0]){
		ret = DetermineMountDevice(mountDirectory, s_MountDevice);
		if( !ret) {
			printf("%s: MountUmount: DetermineMountDevice failed\n", mountDirectory);
			return;
		}
	}
	ret = umount(mountDirectory);
	if( ret) {
		printf("%s: umount failed, errno=%d\n",mountDirectory, errno);
		return;
	}
	ret = mount(s_MountDevice, mountDirectory, "xtvfs", 0UL, NULL);
	if( ret) {
		printf("%s: mount failed, errno=%d\n",mountDirectory, errno);
		return;
	}
   printf("\n mount/u \n");
}

