/******************************************************************************
*           Copyright (c) 2014      : CISCO - News Digital Systems            *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Cisco       					  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface for EPG for file operations        *
*  File Name           :  droid_fileopr.h                                     *
*  Author              :  Sunil h                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Header file							              *
*                      :                                                      *
******************************************************************************/
#ifndef _FILE_OPR_H_
#define _FILE_OPR_H_

/* ANSI includes */
#include<stdio.h>

/*! \brief Various references for seeking within a file */
typedef enum _DROID_SEEK_TYPE_
{
    DROID_SEEK_FROM_FILE_BEGIN = 0,		/*!< Seek from beginning of file.  */
    DROID_SEEK_FROM_CURR_OFFSET = 1,	/*!< Seek from current position.  */
    DROID_SEEK_FROM_FILE_END = 2		/*!< Seek from end of file.  */
} DROID_SEEK_TYPE;


/* function decleration */
FILE* ENGAPIfopen(const char *path, const char *mode);
size_t ENGAPIfwrite(const void *ptr, size_t size, size_t nmemb, FILE* fhandler);
size_t ENGAPIfread(void *ptr, size_t size, size_t nmemb, FILE* fhandler);
int ENGAPIfseek(FILE* fhandler, long offset, int whence);
int ENGAPIfclose(FILE* fhandler);
int ENGAPIremove(const char *path);


#endif /* _FILE_OPR_H_ */

