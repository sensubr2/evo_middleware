/* ***************************************************************************
*  Copyright (c) 2008  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iTv Engine
*  Task/Module Name    :  iEngine util wrappers
*  File Name           :  iengutil.c
*  Author              :  Amit Sharma
*  Originated          :  7th July 2007
*  Description         :  This file contains utilitiy & debug functions
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   amits  $$Date:       $
*
******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#include <time.h>

#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "api_util.h"


#ifdef iTVENGINE_MEMORY_DIAGNOSTIC_ENABLED

    /* Note: Order must be the same as iTV_MEM_COMP_TYPE */
    UBYTE *f_itv_mem_comp_name[] = {
                                    (UBYTE*)"Browser",
                                    (UBYTE*)"AppMgr",
                                    (UBYTE*)"iEngine",
                                    (UBYTE*)"VmEngine",
                                    (UBYTE*)"Unknown"
                                   };

 UBYTE* getComponentName(iTV_MEM_COMP_TYPE compType)
 {
    return f_itv_mem_comp_name[compType];
 }

/**********XXXX******iTVENGINE_MEMORY_DIAGNOSTIC_ENABLED RELEATED DEFINES AND DECLERATIONS STARTS FROM HERE ********XXXX***********/

#ifdef iTVENGINE_HEAP_MEMORY_DIAGNOSTIC_ENABLED
/***************** HEAP DIGNOSTICS RELEATED DEFINES AND DECLERATIONS STARTS FROM HERE ********************/

#ifdef HEAP_ITVENG_DEBUG_COUNTER_INFO

typedef struct itv_mem_debug_counter
{
    size_t dbg_MemCount;       /* Counter for numbers of Memory allocation and free */
    size_t dbg_MemAlloc;       /* Count for Memory currently not freed */
    size_t dbg_MemHigh;        /* Total memory used */
    size_t dbg_MemLargest;     /* Highest size requested */

}iTV_MEM_DEBUG_COUNTER;

/* Global Head for component specific Heap counts */
static iTV_MEM_DEBUG_COUNTER f_memDebug_counter[MAX_COMPONENT] = {0};

#endif /* HEAP_ITVENG_DEBUG_COUNTER_INFO */


#ifdef HEAP_ITVENG_DEBUG_STAT_INFO_LIST

typedef struct itv_mem_debug_list
{
    struct itv_mem_debug_list  *next;
    /* Depending upon available memory,configure the options*/
    TAG                 memTAG;
    size_t              memSize;
    USHORT              lineNo;
    UBYTE               fileName[FILE_NAME_LEN_BYTES];

}iTV_MEM_DEBUG_LIST;

/* Global Head for HEAP component specific linklists */
static iTV_MEM_DEBUG_LIST *f_memDebug_list[MAX_COMPONENT] = {0};

/* These local functions maintains Heap Pointer Linklist */
static STATUS addMemTAG(iTV_MEM_COMP_TYPE compType,TAG memTAG,size_t size,const char * fileName, int lineNo);
static STATUS removeMemTAG(iTV_MEM_COMP_TYPE compType,TAG memTAG,size_t size,const char * fileName, int lineNo );
/* static BOOLEAN isMemTAGExist(iTV_MEM_COMP_TYPE compType,TAG memTAG);*/

static STATUS addMemTAGInfo(iTV_MEM_DEBUG_LIST * mem_Info, TAG memTAG,size_t size,const char * fileName, int lineNo );
static STATUS removeMemTAGInfo(iTV_MEM_DEBUG_LIST * mem_Info, TAG memTAG,size_t size,const char * fileName, int lineNo );

#endif /* HEAP_ITVENG_DEBUG_STAT_INFO_LIST */


#ifdef HEAP_ITVENG_DEBUG_STAT_INFO_LIST
/***********************************************************************************************/

/* memTAG  List maintained for keeping track of number of heap Created so far.                 */

/***********************************************************************************************/
static STATUS addMemTAG(iTV_MEM_COMP_TYPE compType,TAG memTAG,size_t size,const char * fileName, int lineNo )
{
    /* Adds the memTAGs in the linked list. */
    STATUS          status = ERROR;
    iTV_MEM_DEBUG_LIST  *mem_info = NULL;

    if(memTAG != NULL)
    {
        mem_info = (iTV_MEM_DEBUG_LIST *)APIMalloc(sizeof(iTV_MEM_DEBUG_LIST));
		if(mem_info != NULL)
        {
            memset(mem_info,'\0',sizeof(iTV_MEM_DEBUG_LIST));
            status = addMemTAGInfo(mem_info, memTAG, size, fileName, lineNo);
            if(status == OK)
            {
                if(f_memDebug_list[compType] == NULL)
                {
                    /* first node */
                    f_memDebug_list[compType] = mem_info;
                    mem_info->next = NULL;
                }
                else
                {
                    mem_info->next  = f_memDebug_list[compType];
                    f_memDebug_list[compType] = mem_info;
                }
            }
        }
    }

    return status;
}

static STATUS addMemTAGInfo(iTV_MEM_DEBUG_LIST * mem_Info, TAG memTAG,size_t size,const char * fileName, int lineNo )
{
    STATUS status = OK;
    USHORT fCharCounter = 0;
    USHORT fileNamelen = strlen(fileName);
    mem_Info->memTAG  = memTAG;
    mem_Info->memSize = size;
    mem_Info->lineNo  = lineNo;

    /* Only file name up to the FILE_NAME_LEN_BYTES characters (save memory)*/
    for(fCharCounter = fileNamelen ; fCharCounter > 0 ; fCharCounter--)
    {
        if((fileName[fCharCounter] == '/') || (fileName[fCharCounter] == '\\'))
        {
            ++fCharCounter;
            break;
        }
	}
    memcpy((void*)(mem_Info->fileName),&fileName[fCharCounter],FILE_NAME_LEN_BYTES-1 );

    return status;
}

static STATUS removeMemTAG(iTV_MEM_COMP_TYPE compType,TAG memTAG,size_t size,const char * fileName, int lineNo)
{
    STATUS status = ERROR;
    /* removes the mem object from the linked list. */

    iTV_MEM_DEBUG_LIST *temp_mem_info = NULL, *prev_mem_info = NULL;

    if((memTAG != NULL) && (f_memDebug_list[compType] != NULL))
    {
        if (f_memDebug_list[compType]->memTAG == memTAG)
        {
            /* if first mem object to be deleted*/
            temp_mem_info = f_memDebug_list[compType]->next;
            status = removeMemTAGInfo(f_memDebug_list[compType], memTAG, size, fileName, lineNo );
            APIFree((void*)f_memDebug_list[compType]);
            f_memDebug_list[compType] = temp_mem_info;
        }
        else
        {
            temp_mem_info = f_memDebug_list[compType];
            while (temp_mem_info != NULL)
            {
                if(temp_mem_info->memTAG == memTAG)
                {
                    prev_mem_info->next = temp_mem_info->next;
                    status = removeMemTAGInfo(temp_mem_info, memTAG, size, fileName, lineNo );
                    APIFree(temp_mem_info);
                    break;
                }
                prev_mem_info = temp_mem_info;
                temp_mem_info = temp_mem_info->next;
            }
        }
    }

    return status;

}

static STATUS removeMemTAGInfo(iTV_MEM_DEBUG_LIST * mem_Info, TAG memTAG,size_t size,const char * fileName, int lineNo )
{
    STATUS status = ERROR;
    USHORT fCharCounter = 0;
    USHORT fileNamelen = strlen(fileName);
    UBYTE nfileName[FILE_NAME_LEN_BYTES] = {'\0'};

    /* Only file name up to the FILE_NAME_LEN_BYTES characters (save memory)*/
    for(fCharCounter = fileNamelen ; fCharCounter > 0 ; fCharCounter--)
    {
        if((fileName[fCharCounter] == '/') || (fileName[fCharCounter] == '\\'))
        {
            ++fCharCounter;
            break;
        }
	}
    memcpy((void*)(nfileName),&fileName[fCharCounter],FILE_NAME_LEN_BYTES-1 );
    /* memTAG is already matched and Line Numbers need not to compair */
    if((mem_Info->memSize == size) && (!strcmp((const char*)mem_Info->fileName,(const char*)nfileName)))
    {
        status = OK;
    }

    return status;
}

#if 0
/* Is memTAG in the List  */
static BOOLEAN isMemTAGExist(iTV_MEM_COMP_TYPE compType,TAG memTAG )
{
    BOOLEAN ismemTAGValid = FALSE;
    iTV_MEM_DEBUG_LIST *item = f_memDebug_list[compType];

    while(item != NULL)
    {
        if((ULONG)(item->memTAG) == (ULONG)memTAG)
        {
            ismemTAGValid = TRUE;
            break;
        }
        item = item->next;
    }

    return ismemTAGValid;
}
#endif

#endif /* HEAP_ITVENG_DEBUG_STAT_INFO_LIST */

/* ******************************************************************************************

iTvEngine "Heap" Wrapper

****************************************************************************************** */
void * iTvEng_Malloc(iTV_MEM_COMP_TYPE compType,size_t size,const char * fileName, int lineNo)
{
	void *rc = APIMalloc( size );

	if ( rc != NULL )
	{
        size_t asize    = APIMemsize( rc );

#ifdef HEAP_ITVENG_DEBUG_STAT_INFO_LIST
        {
            STATUS status;
            status = addMemTAG(compType,rc,asize,fileName,lineNo );
            if(status != OK)
            {
                iTvEngDebugPrint("HEAP_DEBUG",__FILE__,__LINE__,"[%s] ERROR Memory allocation failed for addMemTAG\n",getComponentName(compType));
            }

        }
#endif /* HEAP_ITVENG_DEBUG_STAT_INFO_LIST */

#ifdef HEAP_ITVENG_DEBUG_COUNTER_INFO
        f_memDebug_counter[compType].dbg_MemAlloc+=asize;
        f_memDebug_counter[compType].dbg_MemCount++;
	    if (f_memDebug_counter[compType].dbg_MemHigh < f_memDebug_counter[compType].dbg_MemAlloc)
		{
			f_memDebug_counter[compType].dbg_MemHigh = f_memDebug_counter[compType].dbg_MemAlloc;
		}
		if (f_memDebug_counter[compType].dbg_MemLargest < asize )
		{
			f_memDebug_counter[compType].dbg_MemLargest=asize;
		}
#endif /* HEAP_ITVENG_DEBUG_COUNTER_INFO */

	}

	if ( rc == NULL )
	{
		iTvEngDebugPrint("HEAP_DEBUG",__FILE__,__LINE__,"[%s] ERROR Memory allocation failed for size(%d)\n",getComponentName(compType),size );
	}

	return rc;
}

/************************************************************************/
/* iTvEng_free "Heap" Wrapper                                           */
/************************************************************************/
void iTvEng_free(iTV_MEM_COMP_TYPE compType,void *memblock, const char * fileName, int lineNo)
{
    size_t rsize    = APIMemsize( memblock );

#ifdef HEAP_ITVENG_DEBUG_STAT_INFO_LIST
    {
        STATUS status ;
        status = removeMemTAG(compType,memblock,rsize,fileName,lineNo);
        if(status != OK)
        {
            iTvEngDebugPrint("HEAP_DEBUG",__FILE__,__LINE__,"[%s] ERROR/WARNING Memory free failed for %p memory Ptr not found\n",getComponentName(compType),memblock);
        }
    }
#endif /* HEAP_ITVENG_DEBUG_STAT_INFO_LIST */

#ifdef HEAP_ITVENG_DEBUG_COUNTER_INFO
    f_memDebug_counter[compType].dbg_MemAlloc-=rsize;
    f_memDebug_counter[compType].dbg_MemCount--;
#endif /* HEAP_ITVENG_DEBUG_COUNTER_INFO */

   	APIFree( memblock );
}

/************************************************************************/
/* iTvEng_Realloc "Heap" Wrapper                                                */
/************************************************************************/
void * iTvEng_Realloc(iTV_MEM_COMP_TYPE compType,void *memblock, size_t new_size, const char * fileName, int lineNo)
{

	size_t old_size = APIMemsize( memblock );

    void *rc = APIRealloc( memblock, new_size );

    size_t asize = APIMemsize( rc );

#ifdef HEAP_ITVENG_DEBUG_STAT_INFO_LIST
    {
        STATUS status ;
        status = removeMemTAG(compType,memblock,old_size,fileName,lineNo);
        if(status != OK)
        {
           iTvEngDebugPrint("HEAP_DEBUG",__FILE__,__LINE__,"[%s] ERROR/WARNING Memory free failed in reallocation for %p memory Ptr not found\n",getComponentName(compType),memblock);
        }
        else
        {
            status = addMemTAG(compType,rc,asize,fileName,lineNo );
            if(status != OK)
            {
                iTvEngDebugPrint("HEAP_DEBUG",__FILE__,__LINE__,"[%s] ERROR Memory reallocation failed for addMemTAG\n",getComponentName(compType));
            }
        }
    }
#endif /* HEAP_ITVENG_DEBUG_STAT_INFO_LIST */

#ifdef HEAP_ITVENG_DEBUG_COUNTER_INFO
	if ( rc!=NULL )
	{
		f_memDebug_counter[compType].dbg_MemAlloc-=old_size;
        f_memDebug_counter[compType].dbg_MemAlloc+=asize;
	    if (f_memDebug_counter[compType].dbg_MemHigh < f_memDebug_counter[compType].dbg_MemAlloc)
		{
			f_memDebug_counter[compType].dbg_MemHigh = f_memDebug_counter[compType].dbg_MemAlloc;
		}
		if (f_memDebug_counter[compType].dbg_MemLargest < asize )
		{
			f_memDebug_counter[compType].dbg_MemLargest=asize;
		}
	}
#endif /* HEAP_ITVENG_DEBUG_COUNTER_INFO */

    if ( rc == NULL )
	{
		iTvEngDebugPrint("HEAP_DEBUG",__FILE__,__LINE__,"[%s]Memory re-allocation failed\n",getComponentName(compType));
	}

	return rc;
}

/************************************************************************/
/* void iTvEng_ReportMemStats(compType) for printing heap statics       */
/************************************************************************/
void iTvEng_ReportHeapMemStats(iTV_MEM_COMP_TYPE compType)
{
#ifdef HEAP_ITVENG_DEBUG_STAT_INFO_LIST
    {
        iTV_MEM_DEBUG_LIST *item = f_memDebug_list[compType];
        if(item != NULL)
        {
            iTvEngDebugInfo("HEAP_DEBUG [%s]:iTvEng_ReportMemStats allocated Heap is not freed, Potential ERROR\n",getComponentName(compType));
            while(item != NULL)
            {
                iTvEngDebugInfo("HEAP_DEBUG [%s] Memory allocated for MemPtr: %p for size: %u file name: %s Line No: %d\n",getComponentName(compType), item->memTAG,item->memSize,item->fileName,item->lineNo);
                item = item->next;
            }
        }
        else
        {
             iTvEngDebugInfo("HEAP_DEBUG [%s] iTvEng_ReportMemStats: No ERROR\n",getComponentName(compType));

        }
    }
#endif /* HEAP_ITVENG_DEBUG_STAT_INFO_LIST */

#ifdef HEAP_ITVENG_DEBUG_COUNTER_INFO
    iTvEngDebugInfo("HEAP_DEBUG [%s] Mem Stats: Blocks=%4d Alloc=%4d High=%4d Largest=%4d\n",\
                                                getComponentName(compType),
                                                f_memDebug_counter[compType].dbg_MemCount,
                                                f_memDebug_counter[compType].dbg_MemAlloc,
                                                f_memDebug_counter[compType].dbg_MemHigh,
                                                f_memDebug_counter[compType].dbg_MemLargest);

#endif /* HEAP_ITVENG_DEBUG_COUNTER_INFO */

}


#endif /* iTVENGINE_HEAP_MEMORY_DIAGNOSTIC_ENABLED */
/***************************************** HEAP DIGNOSTICS ENDS HERE **************************************/

/* CMM DIAGNOSTICS TODO:*/

#endif /* iTVENGINE_MEMORY_DIAGNOSTIC_ENABLED */
/**********XXXX********** iTVENGINE_MEMORY_DIAGNOSTIC_ENABLED RELEATED DEFINES AND DECLERATIONS ENDS HERE ***********XXXX***********/



/***********************************************************************************/


/*  RS232 Debug Prints related Definations and Declerations starts here            */


/***********************************************************************************/
#ifdef INTERACTIVE_DEBUG_PRINTS_ENABLED

static OS_EVENT * giTv_dbg_semaphore = NULL;

/* Counter to allow us to detect problems in the drivers related
           to missing and duplicated telegrams */
static USHORT giTv_dbg_print_counter = 0;

static char giTv_dbg_buffer[iTV_DEBUG_BUFF_MAXLEN];

/* Counter for the number of characters written in to the giTv_dbg_buffer */
static USHORT giTv_dbg_strlen_counter =0;

static void iTVDebugSemPend(void);
static int GetCurrentLocalTimeString(char *d, USHORT counter);
static void iTVDebugSemPost(void);
static int GetCurrentLocalTimeString(char *d, USHORT counter);

/************************************************************************/
/*   Insert debug count and date stamp to the Debug print               */
/************************************************************************/
static int GetCurrentLocalTimeString(char *d, USHORT counter)
{
    NDS_TIME CurrentTime;
    unsigned int hours, mins, secs;
    if (APIGetUtcNdsCurrentTime(&CurrentTime) == OK)
    {
        secs = (unsigned int)(CurrentTime.mutc % 60);
        CurrentTime.mutc /= 60;
        mins = (unsigned int)(CurrentTime.mutc % 60);
        hours = (unsigned int)(CurrentTime.mutc / 60);
    }
    else
    {
        hours = mins = secs = 0;
    }

    return sprintf(d, "[C:%02u:%02u:%02u-%05u]", hours, mins, secs, counter);
}


/*******************************************************************************
 *
 *  Function Name : DebugRs232SemPend
 *  Description   : Creates the Debug Rs232 semaphore (if necessary) and/or
 *                  pends on it
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void iTVDebugSemPend(void)
{
    UBYTE err;

    if (giTv_dbg_semaphore == NULL)
    {
        /* Create semaphore to control access to buffer */
        giTv_dbg_semaphore = OSSemCreate(1);
    }

    /* Lock buffer */
    OSSemPend(giTv_dbg_semaphore, 0, &err);
}

/*******************************************************************************
 *
 *  Function Name : DebugRs232SemPost
 *  Description   : Posts the Debug Rs232 semaphore
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void iTVDebugSemPost(void)
{
    /* Unlock buffer */
    OSSemPost(giTv_dbg_semaphore);
}

/*
 * NOTE:---------
 *
 * Flag can be enabled for the specified purpose.
 *
 * INTERACTIVE_NDS_DEBUG_MSG_ENABLED:
 *              It will append the "NDS:" prefix to debug message(to recognize it is from NDS component).
 *
 * INTERACTIVE_ITVENGINE_TYPE_MSG_ENABLED:
 *              It will append the ["Component Name"=iEng/VmEng etc":"Message type"=Info/Warning/Error]
 *              prefix to debug message(to recognize it is from which component and type of message).
 *
 * INTERACTIVE_ITVENGINE_ASSERT_MSG_ENABLED:
 *              It will append the ["File Name":"Line Number"]
 *              prefix to debug message(to recognize it is from which file and  which line).
 *
 * INTERACTIVE_ITVENGINE_COUNTER_MSG_ENABLED:
 *              It will append the [C:"counter":"date stamp"]
 *              prefix to debug message(Counter to allow us to detect problems in the drivers
 *              related to missing and duplicated telegrams ).
 *
 * INTERACTIVE_ITVENGINE_TIME_STMP_MSG_ENABLED:
 *              It will append the [TStmp:"time stamp"]
 *              prefix to debug message(to check add milliseconds to allow performance evaluation).
 *
 * INTERACTIVE_ITVENGINE_TASKID_MSG_ENABLED:
 *              It will append the [Task:"taskID"]
 *              prefix to debug message(to check the Task).
 *
 */

void iTvEngDebugInfo(char *fmt, ...)
{
    va_list arg = NULL;

    /* Counter to allow us to detect problems in the drivers related
               to missing and duplicated telegrams */
    iTVDebugSemPend();

#ifdef INTERACTIVE_ITVENGINE_COUNTER_MSG_ENABLED
    giTv_dbg_strlen_counter += GetCurrentLocalTimeString(giTv_dbg_buffer + giTv_dbg_strlen_counter, giTv_dbg_print_counter++);
#endif

    iTVDebugSemPost();

    va_start(arg, fmt);

    vsprintf(giTv_dbg_buffer + giTv_dbg_strlen_counter, fmt, arg);

    va_end(arg);

#ifdef INTERACTIVE_ITVENGINE_DEBUG_BUFF_RANGE_CHECK_ENABLED
    {
      size_t str_buff_len;

      /* This flag is taken from low_spd.c file so cross check */
      #define DEBUG_STR_BUF_LEN  64000
      /* size needs to fit in an USHORT with current implem. */
      /* Range check so that we don't overflow our debug buffer */
      /* although core will wrap buffer bytes which did not fit - start from buffer beginning*/

      str_buff_len = strlen(giTv_dbg_buffer);

      if (str_buff_len > DEBUG_STR_BUF_LEN-1)
      {
          giTv_dbg_buffer[DEBUG_STR_BUF_LEN-1] = '\0';  /* Leave room for '\n' */
      }
    }
#endif

#ifdef INTERACTIVE_DEBUG_ENABLED
    InteractiveSendRs232Info(giTv_dbg_buffer);
#endif

#ifdef _WINDOWS
    OutputDebugString(giTv_dbg_buffer);
    PrintErrorLine(giTv_dbg_buffer);
#endif

    memset(giTv_dbg_buffer,'\0',iTV_DEBUG_BUFF_MAXLEN);

    giTv_dbg_strlen_counter = 0;

}

/************************************************************************/
/*  Generic Print */
/*  Specially useful if want prints with __FILE__ & __LINE__
 *  msgType could be component name and message type example: "iEng:Info"
 */
/************************************************************************/
void iTvEngDebugPrint(const char *msgType, const char *file, int line,char *fmt, ...)
{
    static char Buff[1024];

    va_list arg = NULL;

    USHORT slen = 0;

#ifdef INTERACTIVE_NDS_DEBUG_MSG_ENABLED
    slen += sprintf(Buff + slen, "%s:", "NDS:");
#endif

#ifdef INTERACTIVE_ITVENGINE_TYPE_MSG_ENABLED
    slen += sprintf(Buff + slen, "[%s:%s]", "iTvEng",msgType);
#endif

#ifdef INTERACTIVE_ITVENGINE_ASSERT_MSG_ENABLED
    {
        USHORT fCharCounter = 0;
        USHORT fileNamelen = strlen(file);
        UBYTE nfileName[FILE_NAME_LEN_BYTES] = {'\0'};

        /* Only file name up to the FILE_NAME_LEN_BYTES characters */
        for(fCharCounter = fileNamelen ; fCharCounter > 0 ; fCharCounter--)
        {
             if((file[fCharCounter] == '/') || (file[fCharCounter] == '\\'))
            {
                 ++fCharCounter;
                break;
            }
        }
        memcpy((void*)(nfileName),&file[fCharCounter],FILE_NAME_LEN_BYTES-1 );
        slen += sprintf(Buff + slen, "<%s:%d>", nfileName,line);
    }
#endif

    /* Counter to allow us to detect problems in the drivers related
               to missing and duplicated telegrams */
    iTVDebugSemPend();

#ifdef INTERACTIVE_ITVENGINE_COUNTER_MSG_ENABLED
    slen += GetCurrentLocalTimeString(Buff + slen, giTv_dbg_print_counter++);
#endif

#ifdef INTERACTIVE_ITVENGINE_TIME_STMP_MSG_ENABLED
    /* add milliseconds to allow performance evaluation */
    slen += sprintf(Buff + slen,"<TS:%lu>", OSTimeGet() * 10);
#endif

    iTVDebugSemPost();

#ifdef INTERACTIVE_ITVENGINE_TASKID_MSG_ENABLED
    slen += sprintf(Buff + slen,"[Task:%d]", OSGetTaskID());
#endif

    va_start(arg, fmt);

    vsprintf(Buff + slen, fmt, arg);

    va_end(arg);

#ifdef INTERACTIVE_DEBUG_ENABLED
    InteractiveSendRs232Info(Buff);
#endif

#ifdef _WINDOWS
    OutputDebugString(Buff);
    PrintErrorLine(Buff);
#endif

}

#endif /* INTERACTIVE_DEBUG_PRINTS_ENABLED */
/**********XXXX********** INTERACTIVE_DEBUG_PRINTS_ENABLED RELEATED DEFINES AND DECLERATIONS ENDS HERE ***********XXXX***********/





