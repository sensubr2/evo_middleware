/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: logger.c $    $Revision: 1 $
  VSS last change:    $Author: eDinur $    $Date: 18/11/08 14:33 $    
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#include <stdio.h>
#else
#include <linux/kernel.h>
#include <linux/string.h>
#endif

/* project include files */
#include "xtvdisk.h"
#include "xporting.h"
#include "xtvfsapi.h"
#include "logger.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef struct _LOGGER_LOG_ENTRY {
	unsigned long writeCount ; 
	unsigned long readCount ; 
} LOGGER_LOG_ENTRY ;

#define LOGGER_WRITE_BUFFER_SIZE (1024U)
#define LOGGER_TEMP_BUFFER (100U) 
#define LOGGER_XERR_GO(exp) if (!(exp)) {XDBG_Printf("Error in : File=%s, at line=%d\n",__FILE__, __LINE__);goto LOGGER_EXIT_POINT;} 


/*****************************************************************************\
  \Variables
\*****************************************************************************/
#ifndef IO_LOGGER_BUFFER_SIZE
static unsigned long logger_log_buffer_size = 1 ; 
static LOGGER_LOG_ENTRY log_table[1] ; 
#else 
static unsigned long logger_log_buffer_size = (unsigned long) (IO_LOGGER_BUFFER_SIZE/sizeof(LOGGER_LOG_ENTRY))  ; 
static LOGGER_LOG_ENTRY log_table[(unsigned long) ( ((unsigned long)IO_LOGGER_BUFFER_SIZE)/ ((unsigned long)sizeof(LOGGER_LOG_ENTRY)) )] ; 
#endif 

static char output_buffer[LOGGER_WRITE_BUFFER_SIZE] ; 
static int logging_in_process = FALSE ;
static int logger_init_state = FALSE ; 
static int flushing_in_progress = FALSE ; 
static XSECTOR logger_start_lba = 0U ; 
static XSECTOR logger_end_lba = 0U ;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void loggerDiskAccessCB(int ppartno, XSECTOR blockno, byte * buf, dword n_to_write, DEVIO_ACCESS_TYPE access_type); 
static void prepare_write_buffer (char * buf ,unsigned long cur_index) ;
static void fill_output_buffer(unsigned long * current_index_in_log_table, unsigned long start_in_buffer,  char * temp_buffer, unsigned long * offset_in_temp_buffer)  ;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

XTVFSSTATUS logger_init(XSECTOR start_lba, XSECTOR end_lba) 
{
	unsigned long log_table_size =  logger_log_buffer_size ;
	XTVFSSTATUS stat = XTVFS_ERROR ;
	
	XDBG_Printf ("logger_init started\n") ;
	LOGGER_XERR_GO(end_lba > start_lba) ; 
	LOGGER_XERR_GO((end_lba - start_lba) < log_table_size ) ; 
	LOGGER_XERR_GO(FALSE == flushing_in_progress) ; 
	LOGGER_XERR_GO(FALSE == logging_in_process) ; 

	memset(log_table , 0U , (size_t) (sizeof(LOGGER_LOG_ENTRY)*logger_log_buffer_size) ) ; 

	logger_start_lba = start_lba ; 
	logger_end_lba = end_lba ; 
	logger_init_state = TRUE ; 
	stat = XTVFS_SUCCEED ; 

LOGGER_EXIT_POINT :
	XDBG_Printf ("logger_init ended stat = %d\n",stat) ;
	return stat; 
}

XTVFSSTATUS logger_start_logging(void) 
{
	XTVFSSTATUS stat = XTVFS_ERROR ;

	XDBG_Printf ("logger_start_logging started\n") ;

	LOGGER_XERR_GO(FALSE == flushing_in_progress ) ; 
	LOGGER_XERR_GO( TRUE == logger_init_state ) ; 
	logging_in_process = TRUE ;
	/* Register the callback */
	devio_RegisterDiskAccessCB(loggerDiskAccessCB) ; 
	stat = XTVFS_SUCCEED ; 
LOGGER_EXIT_POINT :
	XDBG_Printf ("logger_start_logging ended stat = %d\n",stat) ;
	return stat; 
}

XTVFSSTATUS logger_stop_logging(void) 
{
	XTVFSSTATUS stat = XTVFS_ERROR ;

	XDBG_Printf ("logger_stop_logging started\n") ;
	LOGGER_XERR_GO( TRUE == logging_in_process ) ; 

	/* unregister the callback*/
	devio_UnRegisterDiskAccessCB() ; 
	logging_in_process = FALSE ; 
	stat = XTVFS_SUCCEED ; 
LOGGER_EXIT_POINT :
	XDBG_Printf ("logger_stop_logging ended stat = %d\n",stat) ;
	return stat; 
}

XTVFSSTATUS logger_flush_log_to_disk(char * filename)
{
	xtvfsFile handle ; 
	unsigned long current_index_in_log_table = 0 ; /* the current index in the profile table */

	int bytesWritten ; 
	char temp_buffer[LOGGER_TEMP_BUFFER];
	/* flushing the profile to the disk while profiling is in process is not allowed */
	XTVFSSTATUS stat = XTVFS_ERROR ; 
	unsigned long index_in_output_buffer; 
	unsigned long i =0U; 
	unsigned long offset_in_temp_buffer; 
	unsigned long logger_time = X_NDS_OS_Get_Time_In_Ticks();

	
	XDBG_Printf ("logger_flush_log_to_disk started\n") ;

	LOGGER_XERR_GO(TRUE == logger_init_state) ; 
	LOGGER_XERR_GO(FALSE == logging_in_process) ;

	stat = XTVFS_Open(filename, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, NULL ,&handle) ; 
	LOGGER_XERR_GO (XTVFS_SUCCEED == stat) ; 

	sprintf(output_buffer,"LBA,Write Count,Read Count\n") ; 
	stat = XTVFS_WriteEx(handle, output_buffer, strlen(output_buffer), &bytesWritten) ; 
	LOGGER_XERR_GO(XTVFS_SUCCEED == stat) ;
	
	index_in_output_buffer = 0U ;

	/* while not all of the table was written to the disk */
	while (current_index_in_log_table < logger_log_buffer_size) {
		fill_output_buffer(&current_index_in_log_table, index_in_output_buffer, temp_buffer, &offset_in_temp_buffer) ;
		stat = XTVFS_WriteEx(handle, output_buffer, LOGGER_WRITE_BUFFER_SIZE, &bytesWritten) ; 
		LOGGER_XERR_GO(XTVFS_SUCCEED == stat) ;
		index_in_output_buffer = 0U ;
		for (i = offset_in_temp_buffer ; i <= strlen(temp_buffer); ++i) {
			output_buffer[index_in_output_buffer] = temp_buffer[i] ; 
			++index_in_output_buffer; 
		}
	}

	stat = XTVFS_Close(handle) ; 
	LOGGER_XERR_GO (XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_SUCCEED; 
LOGGER_EXIT_POINT:
	XDBG_Printf ("logger_flush_log_to_disk ended stat = %d, time = %u msec\n",stat, (unsigned int)((X_NDS_OS_Get_Time_In_Ticks() - logger_time)/X_NDS_OS_Time_Tick_Per_Sec())) ;
	return stat; 
}


static void fill_output_buffer(unsigned long * current_index_in_log_table, unsigned long start_in_buffer,  char * temp_buffer, unsigned long * offset_in_temp_buffer)  
{
	unsigned long index_in_output_buffer = start_in_buffer ; 
	unsigned long i = 0U ; 
	unsigned long temp_buffer_length ; 

	do {
		if ((log_table[*current_index_in_log_table].writeCount > 0)  || (log_table[*current_index_in_log_table].readCount > 0) ) {
			prepare_write_buffer(temp_buffer, *current_index_in_log_table) ; 
			temp_buffer_length = strlen(temp_buffer) ;
			for (i=0; (i <= temp_buffer_length) && (index_in_output_buffer < LOGGER_WRITE_BUFFER_SIZE); ++i ){
				output_buffer[index_in_output_buffer] = temp_buffer[i] ; 
					++index_in_output_buffer; 
			}
		}
		*current_index_in_log_table = *current_index_in_log_table+1;
	} while ((index_in_output_buffer < LOGGER_WRITE_BUFFER_SIZE) && (*current_index_in_log_table < logger_log_buffer_size)) ;

	*offset_in_temp_buffer = i ; 

	for (i = index_in_output_buffer ; i  < LOGGER_WRITE_BUFFER_SIZE; ++i) {
		output_buffer[i] = 0 ; 
	}

}
static void loggerDiskAccessCB(int ppartno, XSECTOR blockno, byte * buf, dword n_to_write, DEVIO_ACCESS_TYPE access_type)
{
	XSECTOR i ; 
	XSECTOR entry ;

	ARGSUSED_PVOID((PFVOID)buf); 
	ARGSUSED_INT(ppartno); 

	for ( i = blockno ; i < blockno + n_to_write  ; ++i) {
		if ((i >= logger_start_lba) && (i <= logger_end_lba) ){
			entry = i - logger_start_lba ; 
			if ((DEVIO_ACCESS_TYPE_WRITE == access_type) || (DEVIO_ACCESS_TYPE_WRITE_NO_VERIFY == access_type)) {
				++log_table[entry].writeCount ; 
			} else {
				++log_table[entry].readCount ; 
			}
		}
	}
}


static void prepare_write_buffer (char * buf ,unsigned long cur_index) 
{
	sprintf(buf, XSECTOR_FORMAT_STRING "%lu,%lu\n", cur_index + logger_start_lba, log_table[cur_index].writeCount,log_table[cur_index].readCount) ;             			
	//sprintf(buf,"%lu,%lu,%lu\n", cur_index + logger_start_lba, log_table[cur_index].writeCount,log_table[cur_index].readCount) ;             			
}



