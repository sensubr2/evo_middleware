/*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MHC-Graphics
*  Task/Module Name    : blitter
*  File Name           : blitter.h
This file would be used to maintain prototypes 
for blitter interface APIs.
*  Author              : 
*  Originated          : 
******************************************************************************/

#ifndef __MOCKS_H__
#define __MOCKS_H__





//typedef unsigned long int pthread_t;

//extern OS_STATUS OSTaskCreate( void (*task)(void *pd), pthread_t *ThreadId, unsigned char priority, void *arg, unsigned long *stack_start, unsigned long stack_size);
//extern OS_STATUS OSTaskCreate( void *workerThreadMain, pthread_t *ThreadId, unsigned char priority, void *arg, unsigned long *stack_start, unsigned long stack_size);
extern OS_EVENT * OSSemCreate(USHORT cnt);

//extern int open(char *pathname, int flags);
//extern int ioctl(int fd, int request, void * versions);
#endif /*__MOCKS_H__*/