/********************************************************************
filename: 	thc.h
file path:	X:\xArchiver\Client\xarchiver\TestHarness\include
author:		Meir Gerenstadt
created:	May 24, 2006
purpose:	Test Harness Client Header file
*********************************************************************/

#ifndef _THC_H_
#define	_THC_H_

XSTATUS THC_Upload(XCATHANDLE pCat_handle, XPROGHANDLE pProg_handle, XBOOL include_str_file);

void THC_TASK_main( void* data);
void THC_start();

#endif /* _THARNESS_H_ */
