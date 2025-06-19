/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*           Test line pls. ignore this                                        *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                            
*  Project Name        	:  iEngine              				*
*  Task/Module Name   :  droidlogmessenger          			*
*  File Name           	:  droidlogmessenger.h      			*
*  Author              	:  basavantak                   			*
*                                                                             
*  Description         	:  Interface to collect and print EpgEngine logs  	*
*                      :                                                      	*
*                                                                             	*
*******************************************************************************/


#ifndef _DROIDLOGMESSENGER_H_
#define _DROIDLOGMESSENGER_H_



typedef enum
_STREAM_TYPE
{
    STREAM_NONE = 0,
    STREAM_COM,
    STREAM_IP,
    STREAM_FILE,
    STREAM_MAX
} STREAM_TYPE;

void DroidLogMessenger_CacheLogs(UBYTE comp_id, char *file_name, char *func_name, ULONG line, ULONG flags, const char *format, ...);

void APIDroidLogMessenger_Write(int stream);

void APIDroidLogMessenger_Clear(int stream);

STATUS APIDroidLogMessenger_Init(int stream, int CacheSize, char* file_name, BOOLEAN isReboot);

STATUS APIDroidLogMessenger_UnInit(int stream);

void APIDroidLogMessenger_Log(int stream, UBYTE* msg);



#endif /* _DROIDLOGMESSENGER_H_*/

