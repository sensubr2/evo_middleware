/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:	PDL
*  Task/Module Name		:	Common Utils
*  File Name			:	memhelper.h
*  Author				:	R.Vijay
*  Originated			:	15/06/2007
*
*  Description			:	Memory management helper for MSP & Common Utils
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  June 15, 2007		1.00		vijayr			Initial version
*
******************************************************************************/

#ifndef MEMHELPER_H
#define MEMHELPER_H

#ifdef WIN32
#ifdef __cplusplus
extern "C" {
#endif
//#include <malloc.h>
#define malloc	myalloc
#define free myfree

void* myalloc (unsigned int bytes);

void myfree (void *ptr);
#ifdef __cplusplus
}
#endif
#else

#ifdef __cplusplus
extern "C" {
#endif

#define malloc		virtualmalloc
#define calloc		virtualcalloc
#define realloc		virtualrealloc
#define free		virtualfree
#define cfree		virtualcfree

void* virtualmalloc (unsigned int bytes);
void* virtualcalloc (unsigned int nelements, unsigned int bytes);
void* virtualrealloc (void *ptr, unsigned int bytes);
void virtualfree (void *ptr);
void virtualcfree (void *ptr);

#ifdef __cplusplus
}
#endif

#endif

#endif
