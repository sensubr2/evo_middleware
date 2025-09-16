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
  File Name: XtvfsProcInternal.h
  Author: Semion Zak
  Date:	09/07/2014
  Module: xtvfs
  Description: Functions for getting/setting xtvfs parameters. Is used by xtvfs proper. 
  
\*****************************************************************************/
#ifndef XTVFS_PROC_INTERNAL_H
#define XTVFS_PROC_INTERNAL_H
/*---------------------------------------------------------------------------
	 \Description: ProcGetDisableBhCache - disabled or not. by default, linux bh cache is enabled.
	 \Returns: bh cache status. if 0 - bh cache is enabled, else disabled.
 ---------------------------------------------------------------------------*/
int ProcGetDisableBhCache(void);
unsigned long BdevSyncPeriodGet(void);
unsigned long GetMaxFlushPeriod(void);
int DoPrintIO(int doIOLog);
void SetXtvfsFlushInterval(unsigned long interval); 


#endif /* XTVFS_PROC_INTERNAL_H */


