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
  File Name: XtvfsProc.h
  Author: Semion Zak
  Date:	09/07/2014
  Module: xtvfs
  Description: Functions for setting/stringifying xtvfs parameters. Is used by xtvfs clients.
  In Fusion via /proc/xtvfs. 
  
\*****************************************************************************/
#ifndef XTVFS_PROC_H
#define XTVFS_PROC_H

#define PROC_BUFFER_SIZE 80
typedef int (*Generate)(char	 buffer[PROC_BUFFER_SIZE]);/* call back function for xtvfs_proc_read, generating output string*/
typedef struct file VFS_FILE;
 
#if defined(XTVFS_PROC_FEATURE)  
 int GetSyncBdevRate(void);
 int VersionGenerate(char	buffer[PROC_BUFFER_SIZE]);
 int InodeFindFileGenerate(char	buffer[PROC_BUFFER_SIZE]);
 int IO_logGenerate(char	buffer[PROC_BUFFER_SIZE]);
 int DiskFlushTimeGenerate(char	buffer[PROC_BUFFER_SIZE]);
 int AccelDelTaskGenerate(char	buffer[PROC_BUFFER_SIZE]);
 int DisableBhCacheGenerate(char	buffer[PROC_BUFFER_SIZE]);
 int MaxFlushPeriodGenerate(char buffer[PROC_BUFFER_SIZE]);
 int FlushIntervalGenerate(char buffer[PROC_BUFFER_SIZE]);
 
 void SetSyncBdevRate(int val);
 /*---------------------------------------------------------------------------*/
 /*!< **** for tests only ****
	 \Description: set bh cache state - disabled or not. by default, linux bh cache is enabled.
	 \Parameters: 
		 \- disable_bh : in : if 0 - bh cache will be enabled, else disabled.
 */  
 /*---------------------------------------------------------------------------*/
void ProcSetDisableBhCache(int disable_bh);
void SetMaxFlushPeriod(unsigned long period); 
int getInodeFindFileHandle(void);
int getInodeFindFileRate(void);
int xtvfs_proc_average_xtvfs_flush_period_write(VFS_FILE * pfile, 
				const char * buf,  size_t count,long long* offset);
#endif /* ifdef XTVFS_PROC_FEATURE*/

#endif /* XTVFS_PROC_H */


