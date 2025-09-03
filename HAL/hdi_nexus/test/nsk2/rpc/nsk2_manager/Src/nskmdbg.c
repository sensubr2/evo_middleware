/*============================================================================
=  Copyright (c) 1995 - 2010 : NDS Limited
=
=  P R O P R I E T A R Y & C O N F I D E N T I A L
=
=  The copyright of this code and related documentation is vested in NDS
=  Limited and may not be used except in accordance with the terms of the
=  license that you have entered into with NDS Limited.
=  Use of this material without an express license from NDS Limited shall be
=  an infringement of copyright and any other intellectual property rights
=  that may be incorporated with this material.
=  This software is intended for internal use only and is supplied "AS-IS"
=  with no other warranty expressed or implied.
==============================================================================
=
=  Project Name :       NSK2
=  File Name:           nskmdbg.c
=  Author:              Michael Burns
=  Creation Date:       1 Nov 2009
=
=  Description:         This file implements the routines for formatted output of debug 
=                       information with the option of a time stamp.           
=
============================================================================*/

/*lint -esym(750, C_NSKMDBG) suppress lint information message that macro was not used */
#define C_NSKMDBG

/***********************/
/*   Include Files     */
/***********************/

#include <stdio.h>  /*lint !e829 */
#include <stdarg.h>
#include <string.h>
#include <limits.h>

#include "porting.h"
#include "nskmport.h"
#include "nskmtyps.h"
#include "nskmdbg.h"

/**********************/
/* Static Definitions */
/**********************/

#ifndef NSKM_ARRAY_BYTES_PER_LINE_MAX
#define NSKM_ARRAY_BYTES_PER_LINE_MAX 32UL
#endif

#ifndef NSKM_DEBUG_ARRAY_LEN_MAX
#define NSKM_DEBUG_ARRAY_LEN_MAX 256UL
#endif

#ifndef NSKM_DEBUG_STRING_LEN_MAX
#define NSKM_DEBUG_STRING_LEN_MAX 256U
#endif

enum { MULTIPLIER = 10000UL };

/* The maximum simultaneous log entries determined by the number of nested access hand-overs 
   during execution of command sequence */
enum { NSKM_ACCESS_LOG_ENTRIES_MAX = 3 }; 

typedef struct NSKM_ACCESS_LOG_ENTRY_RECORD_T 
{
   NSKM_ACCESS_LOG_ENTRY_T entry;
   NSKM_BOOLEAN            is_in_use;
} NSKM_ACCESS_LOG_ENTRY_RECORD_T;

static NSKM_ACCESS_LOG_ENTRY_RECORD_T access_log_entries[NSKM_ACCESS_LOG_ENTRIES_MAX];

/********************************/
/* Prototypes of local routines */
/********************************/

static unsigned long NSKM_TicksToMilliseconds (unsigned long ticks);

void NSKMPORT_PrintDebug (char *print_buffer)
{
#ifdef DEBUG_OUTPUT_ON

   printf ("%s", print_buffer);

#endif
}

/* ---------------------------------------------------------------------------------------------- */

void NSKM_DebugPrintf (const char *__format, ...)
{
   char print_buffer[NSKM_DEBUG_STRING_LEN_MAX];
   va_list ArgPtr;
   size_t length = 0;

   #ifdef DEBUG_TIME_STAMP_ENABLED
   {
      unsigned long timestamp;
      unsigned long ticks_per_second;
      unsigned long msec_per_tick;
      unsigned long mins, secs, millisecs;

      timestamp = NDS_OS_Get_Time_In_Ticks();
      ticks_per_second = NDS_OS_Time_Tick_Per_Sec();
      msec_per_tick = (1000 * MULTIPLIER) / ticks_per_second;

      /* Determine time stamp.. */
      millisecs = ((timestamp % ticks_per_second) * msec_per_tick) / MULTIPLIER;
      secs = (timestamp / ticks_per_second ) % 60;
      mins = (timestamp / (ticks_per_second * 60)) % 60;

      sprintf (print_buffer, "%02ld:%02ld.%03ld ", mins, secs, millisecs);
      length = strlen (print_buffer);
   }
   #endif

   /* Create text string from variable argument list.. */
   va_start(ArgPtr, __format);  /*lint !e928 !e961 */
   length += (size_t)vsprintf(print_buffer + length, __format, ArgPtr);
   va_end(ArgPtr);

   print_buffer[length] = '\n';
   print_buffer[length+1] = '\0';
   
   NSKMPORT_PrintDebug (print_buffer);
}

/* ---------------------------------------------------------------------------------------------- */

void NSKM_DebugPrintArray (const char *message, const unsigned char *array, unsigned long array_length)
{
   char     print_buffer[(NSKM_ARRAY_BYTES_PER_LINE_MAX*2)+1+7]; /* Allows 4 digits for index */
   char     tmp_buf[4];
   unsigned long i;
   unsigned long k;
   unsigned long num_of_bytes;
   
   if (array_length > 0)
   {
      num_of_bytes = (array_length > NSKM_DEBUG_ARRAY_LEN_MAX) ? NSKM_DEBUG_ARRAY_LEN_MAX
                                                               : array_length;
      
      for (k = 0 ; k < num_of_bytes; k += NSKM_ARRAY_BYTES_PER_LINE_MAX)
      {
         print_buffer[0] = '\0';
         sprintf (print_buffer, "[%02lX]=", k);
         for (i = k; (i < (k+NSKM_ARRAY_BYTES_PER_LINE_MAX)) && (i < num_of_bytes); ++i)
         {
            sprintf (tmp_buf, "%02X", *(array+i));
            strcat (print_buffer, tmp_buf);
         }
         NSKM_DebugPrintf ("%s%s", message, print_buffer);  
      }

      /* Print the last line when the array length is greater than can be printed */
      if (num_of_bytes < array_length)
      {
         NSKM_DebugPrintf ("%s...", message);  
         if ((array_length - num_of_bytes) > NSKM_ARRAY_BYTES_PER_LINE_MAX)
         {
            unsigned long adjustment = (array_length % NSKM_ARRAY_BYTES_PER_LINE_MAX) ? 0 : 1;
            k = ((array_length / NSKM_ARRAY_BYTES_PER_LINE_MAX) - adjustment) * NSKM_ARRAY_BYTES_PER_LINE_MAX;
         }
         else
         {
            k = num_of_bytes;
         }
         print_buffer[0] = '\0';
         sprintf (print_buffer, "[%lX]=", k);
         for (i = k; (i < (k+NSKM_ARRAY_BYTES_PER_LINE_MAX)) && (i < array_length); ++i)
         {
            sprintf (tmp_buf, "%02X", *(array+i));
            strcat (print_buffer, tmp_buf);
         }
         NSKM_DebugPrintf ("%s%s", message, print_buffer);  
      }
   }
}

/* ---------------------------------------------------------------------------------------------- */

void NSKM_InitExecLog (NSKM_EXEC_LOG_T *exec_log, char const name[])
{
   exec_log->current.ticks = 0;
   exec_log->min.ticks = ULONG_MAX;
   exec_log->max.ticks = 0;
   exec_log->name = name;
}

/* ---------------------------------------------------------------------------------------------- */

void NSKM_RecordExecStart (NSKM_EXEC_LOG_ENTRY_T *entry, unsigned int cmd)
{
   entry->cmd = cmd;
   entry->ticks = X_NDS_OS_Get_Time_In_Ticks ();
}

/* ---------------------------------------------------------------------------------------------- */

void NSKM_UpdateExecLog (NSKM_EXEC_LOG_T *exec_log, NSKM_EXEC_LOG_ENTRY_T *new_entry, unsigned int status)
{
   unsigned long current_ticks = X_NDS_OS_Get_Time_In_Ticks ();
   if (current_ticks > new_entry->ticks)  /* Will only be false after scores of days running !! */
   {
      new_entry->ticks = current_ticks - new_entry->ticks;
   }
   else
   {
      new_entry->ticks = new_entry->ticks - current_ticks;
   }
   new_entry->status = status;
   
   exec_log->current = *new_entry;
   if (new_entry->ticks < exec_log->min.ticks)
   {
      exec_log->min = *new_entry;
   }
   if (new_entry->ticks > exec_log->max.ticks)
   {
      exec_log->max = *new_entry;
   }
}

/* ---------------------------------------------------------------------------------------------- */

void NSKM_PrintExecLog (NSKM_EXEC_LOG_T const *exec_log)
{
   NSKM_DebugPrintf ("%-8s EXEC LAST[time=%04lu, cmd=%02X, stat=%04X], MIN[time=%04lu, cmd=%02X, stat=%04X], MAX[time=%04lu, cmd=%02X, stat=%04X]",
                     exec_log->name,
                     NSKM_TicksToMilliseconds (exec_log->current.ticks),
                     exec_log->current.cmd, exec_log->current.status,
                     NSKM_TicksToMilliseconds (exec_log->min.ticks),
                     exec_log->min.cmd, exec_log->min.status,
                     NSKM_TicksToMilliseconds (exec_log->max.ticks),
                     exec_log->max.cmd, exec_log->max.status);   
}

/* ---------------------------------------------------------------------------------------------- */

void NSKM_InitAccessLog (NSKM_ACCESS_LOG_T *access_log, char const name[])
{
   int i;
   for (i = 0; i < NSKM_ACCESS_LOG_ENTRIES_MAX; ++i)
   {
      access_log_entries[i].is_in_use = NSKM_FALSE;
   }
   access_log->current.ticks = 0;
   access_log->min.ticks = ULONG_MAX;
   access_log->max.ticks = 0;
   access_log->name = name;
}

/* ---------------------------------------------------------------------------------------------- */

void NSKM_RecordAccessStart (unsigned long handle, 
                             unsigned int priority,
                             unsigned long access_cnt,
                             unsigned long retry_cnt)
{
   int i;
   for (i = 0; i < NSKM_ACCESS_LOG_ENTRIES_MAX; ++i)
   {
      if (!access_log_entries[i].is_in_use)
      {
         access_log_entries[i].entry.priority = priority;
         access_log_entries[i].entry.handle = handle;
         access_log_entries[i].entry.access_cnt = access_cnt;
         access_log_entries[i].entry.retry_cnt = retry_cnt;
         access_log_entries[i].entry.ticks = X_NDS_OS_Get_Time_In_Ticks ();
         access_log_entries[i].is_in_use = NSKM_TRUE;
         break;
      }
   }
}

/* ---------------------------------------------------------------------------------------------- */

void NSKM_UpdateAccessLog (NSKM_ACCESS_LOG_T *access_log, 
                           unsigned long handle,
                           unsigned long access_cnt,
                           unsigned long retry_cnt)
{
   int i;
   for (i = 0; i < NSKM_ACCESS_LOG_ENTRIES_MAX; ++i)
   {
      if ((access_log_entries[i].is_in_use) && (access_log_entries[i].entry.handle == handle))
      {
         NSKM_ACCESS_LOG_ENTRY_T *new_entry = &access_log_entries[i].entry;
         unsigned long current_ticks = X_NDS_OS_Get_Time_In_Ticks ();
         /* Determine duration of access */
         if (current_ticks > new_entry->ticks)  
         {
            new_entry->ticks = current_ticks - new_entry->ticks;
         }
         else /* Will only be true after scores of days running !! */
         {
            new_entry->ticks = new_entry->ticks - current_ticks;
         }
         /* Determine how many times access was pre-empted */
         new_entry->access_cnt = access_cnt - new_entry->access_cnt; /* Forget about wrap around */
         /* Determine how many retries */
         new_entry->retry_cnt = retry_cnt - new_entry->retry_cnt;
         /* Update log */
         access_log->current = *new_entry;
         if (new_entry->ticks < access_log->min.ticks)
         {
            access_log->min = *new_entry;
         }
         if (new_entry->ticks > access_log->max.ticks)
         {
            access_log->max = *new_entry;
         }
         access_log->retry_cnt = retry_cnt;
         access_log_entries[i].is_in_use = NSKM_FALSE;
         break;
      }
   }
}

/* ---------------------------------------------------------------------------------------------- */

void NSKM_PrintAccessLog (NSKM_ACCESS_LOG_T const *access_log)
{
   NSKM_DebugPrintf ("%s:%03lu LAST[t=%04lu, p=%08X, h=%08lX, a=%lX, r=%lX], "
                               "MIN[t=%04lu, p=%08X, h=%08lX, a=%lX, r=%lX], "
                               "MAX[t=%04lu, p=%08X, h=%08lX, a=%lX, r=%lX]",
                     access_log->name,
                     access_log->retry_cnt,
                     NSKM_TicksToMilliseconds (access_log->current.ticks),
                     access_log->current.priority, access_log->current.handle, 
                     access_log->current.access_cnt, access_log->current.retry_cnt,
                     NSKM_TicksToMilliseconds (access_log->min.ticks),
                     access_log->min.priority, access_log->min.handle,
                     access_log->min.access_cnt, access_log->min.retry_cnt,
                     NSKM_TicksToMilliseconds (access_log->max.ticks),
                     access_log->max.priority, access_log->max.handle,  
                     access_log->max.access_cnt, access_log->max.retry_cnt);
}

/* ---------------------------------------------------------------------------------------------- */

static unsigned long NSKM_TicksToMilliseconds (unsigned long ticks)
{
   enum { MILLISECS_PER_SEC = 1000UL };
   static NSKM_BOOLEAN first_time = NSKM_TRUE;
   static NSKM_BOOLEAN is_needed;
   static unsigned long ticks_per_second;
   
   if (first_time)
   {
      ticks_per_second = X_NDS_OS_Time_Tick_Per_Sec ();
      is_needed = (ticks_per_second == MILLISECS_PER_SEC) ? NSKM_FALSE : NSKM_TRUE;
      first_time = NSKM_FALSE;
   }
   
   if (is_needed)
   {
      return (((ticks * MILLISECS_PER_SEC * MULTIPLIER) / X_NDS_OS_Time_Tick_Per_Sec()) / MULTIPLIER);
   }
   
   return ticks;
}

/* ---------------------------------------------------------------------------------------------- */


