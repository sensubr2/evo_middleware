/***************************************************************************
 *   Copyright (C) 2007 by Abhijeet Dev                                    *
 *   abhijeetd@nds.com                                                     *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU Library General Public License as       *
 *   published by the Free Software Foundation; either version 2 of the    *
 *   License, or (at your option) any later version.                       *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU Library General Public     *
 *   License along with this program; if not, write to the                 *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/
/*CQ=>ULive00641537 Changes to support -finstrument-functions - 1.41 */
/*CQ=>ULive00795611 - changes in ucos for priority mapping to address ST top 16 priorities v1.46 */
/*
CQ=>ULive01296506 - Stack profiling and bootup profiling support in ucos v1.56_CI_008
CQ=>ULive01500725 - Multiple tasks created with same priority, whose priority is used as index in stack profiling and bootup profiling. CI_016
CQ=>ULive01750996 - Changes to fix issues in Stack and Bootup profiling  - CI_0030
*/

#include <stdio.h>
#include <sys/syscall.h>
#include <unistd.h>
#ifdef COLLECT_STACK_TRACE
#include "stacktrace.h"
#include <dlfcn.h>
#ifdef ENABLE_STACK_PROFILING
#include "ucos.h"
#include "assert.h"
#include "ucos_cfg.h"
#endif
#ifdef UCOS_WRAP_DBG_PTHREAD_INFO
#include "ucos.h"
#endif

/**
 *
 * @param arg
 */

typedef struct
{
	long offset;
	char name[NAME_LEN];
}
Symbol;

typedef struct
{
	TraceLink  link;
	char       *filename;
	Symbol     *symbols;
	int         capacity;
	int         num_symbols;
}
SymbolTable;
static TraceLink      *tables      = NULL;
static pthread_mutex_t  tables_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t buffers_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_key_t   trace_key    = -1;
static TraceBuffer     *buffers[MAX_BUFFERS];
static int             buffers_num = 0;
extern int signalReceived;

#ifdef ENABLE_STACK_PROFILING
unsigned long *CurStackPointer[MAX_THREAD_ID]={0};
extern task_pend_status task_status[MAX_THREAD_ID];
extern BOOLEAN stack_overflow_status;
#endif/*ENABLE_STACK_PROFILING*/

#ifndef UCOS_WRAP_DBG_PTHREAD_INFO
FILE *FiletoLog = NULL;
char fd [] = "CrashLogs.txt";
#endif

#ifdef UCOS_WRAP_DBG_PTHREAD_INFO	
unsigned long int fnCallEntries = 0;
#endif

/******************************************************************************
 * Function:      buffer_destroy()
 * Inputs:         arguments
 * Ouputs:        None
 * Returns:       None
 * Description:  To destroy the buffer which is used for the function level tracing
 ******************************************************************************/ 	
__attribute__ ( ( no_instrument_function ) )
static void buffer_destroy ( void *arg )
{
	int         i;
	TraceBuffer *buffer = arg;

	pthread_mutex_lock ( &buffers_lock );

	/* Remove from list. */
	for ( i=0; i<buffers_num; i++ )
	{
		if ( buffers[i] == buffer )
			break;
	}

	for ( ; i<buffers_num-1; i++ )
		buffers[i] = buffers[i+1];

	buffers_num--;

	/* Deallocate the buffer. */
	free ( buffer );

	pthread_mutex_unlock ( &buffers_lock );
}


/******************************************************************************
 * Function:      get_trace_buffer()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       A pointer to the TraceBuffer struct
 * Description:  To get the buffer which is used for the function level tracing
 ******************************************************************************/ 	
__attribute__ ( ( no_instrument_function ) )
static inline TraceBuffer *get_trace_buffer()
{
	TraceBuffer *buffer;

	buffer = pthread_getspecific ( trace_key );
	if ( !buffer )
	{
		const char *name = "Thread" ;

		pthread_mutex_lock ( &buffers_lock );

		if ( !buffers_num )
		{
			pthread_key_create ( &trace_key, buffer_destroy );
		}	
		else if ( buffers_num == MAX_BUFFERS )
		{
			printf ( "Direct/Trace: Maximum number of threads (%d) reached!\n", MAX_BUFFERS );
			pthread_mutex_unlock ( &buffers_lock );
			return NULL;
		}

		pthread_setspecific ( trace_key,
		                      buffer = calloc ( 1, sizeof ( TraceBuffer ) ) );

		buffer->name = name ? ( strdup ( name ) ) : NULL;
		buffer->pid  = getpid();
		buffer->tid = GETTID();
		buffer->uprio = OSGetTaskID();

		buffers[buffers_num++] = buffer;

		pthread_mutex_unlock ( &buffers_lock );
		
	}

	return buffer;
}


/******************************************************************************
 * Function:      add_symbol()
 * Inputs:         A pointer to the SymbolTable struct, symbol offset value and name of the symbol
 * Ouputs:        None
 * Returns:       None
 * Description:  To add the symbol to the Symbol Table
 ******************************************************************************/ 	
__attribute__ ( ( no_instrument_function ) ) static void add_symbol ( SymbolTable *table, long offset, const char *name )
{
	Symbol *symbol;
	if ( table->num_symbols == table->capacity )
	{
		Symbol *symbols;
		int     capacity = table->capacity * 2;

		if ( !capacity )
			capacity = 256;

		symbols = malloc ( capacity * sizeof ( Symbol ) );
		if ( !symbols )
		{
			printf ( "out of memory\n" );
			return;
		}

		memcpy ( symbols, table->symbols, table->num_symbols * sizeof ( Symbol ) );

		free ( table->symbols );

		table->symbols  = symbols;
		table->capacity = capacity;
	}

	symbol = &table->symbols[ table->num_symbols++ ];

	symbol->offset = offset;
	snprintf ( symbol->name, NAME_LEN, name );
}

/******************************************************************************
 * Function:      load_symbols()
 * Inputs:         filename
 * Ouputs:        None
 * Returns:       a pointer to the SymbolTable struct
 * Description:  Load the symbols from given file
 ******************************************************************************/ 	
__attribute__ ( ( no_instrument_function ) )
static SymbolTable *
load_symbols ( const char *filename )
{
	SymbolTable *table;
	FILE        *fp = NULL;
	bool         is_pipe = false;
	char         file[1024];
	char         line[1024];
	int          command_len;
	char        *command;
	const char  *full_path = filename;

	if ( filename )
	{
		if ( access ( filename, R_OK ) < 0 && errno == ENOENT )
		{
			int   len;
			char *tmp;

			if ( ( len = readlink ( "/proc/self/exe", file, sizeof ( file ) - 1 ) ) < 0 )
			{
				printf ( "Direct/Trace: readlink( \"/proc/self/exe\" ) failed!\n" );
				return NULL;
			}

			file[len] = 0;


			tmp = strrchr ( file, '/' ) + 1;
			if ( !tmp )
				return NULL;

			if ( strcmp ( filename, tmp ) )
				return NULL;

			full_path = file;
		}
	}
	else
	{
		int   len;

		if ( ( len = readlink ( "/proc/self/exe", file, sizeof ( file ) - 1 ) ) < 0 )
		{
			printf ( "Direct/Trace: readlink( \"/proc/self/exe\" ) failed!\n" );
			return NULL;
		}

		file[len] = 0;

		full_path = file;
	}

	command_len = strlen ( full_path ) + 32;
	command     = alloca ( command_len );

	/* First check if there's an ".nm" file. */
	snprintf ( command, command_len, "%s.nm", full_path );
    
#ifdef STACK_TRACE_WITH_NM
	if ( access ( command, R_OK ) == 0 )
	{
		fp = fopen ( command, "r" );
		if ( !fp )
			printf ( "Direct/Trace: fopen( \"%s\", \"r\" ) failed!\n", command );
	}

	/* Fallback to live mode. */
	if ( !fp )
	{
		snprintf ( command, command_len, "nm -n %s", full_path );
		fp = popen ( command, "r" );
		if ( !fp )
		{
			printf ( "Direct/Trace: popen( \"%s\", \"r\" ) failed!\n", command );
			return NULL;
		}

		is_pipe = true;
	}
#else
	fp = fopen ( SYMBOLS_FILENAME, "r" );
	if ( !fp )
	{
	    printf ( "Direct/Trace: fopen(%s,r ) failed!\n", SYMBOLS_FILENAME, command );
	    return NULL;
	}
#endif

	table = calloc ( 1, sizeof ( SymbolTable ) );
	if ( !table )
	{
#ifdef STACK_TRACE_WITH_NM
        	if ( is_pipe )
        	{
        		pclose ( fp );
        	} 
        	else
#endif
            {
        	 fclose ( fp );
            }

        	return table;
	}

	if ( filename )
	{
		table->filename = strdup ( filename );
	}
    
	while ( fgets ( line, sizeof ( line ), fp ) )
	{
		int  n;
		long offset = 0;
		int  length = strlen ( line );

		if ( length < 13 || line[length-1] != '\n' )
			continue;

		if ( line[9] != 't' && line[9] != 'T' && line[9] != 'W' )
			continue;

		if ( line[8] != ' ' || line[10] != ' ' || line[11] == '.' )
			continue;

		for ( n=0; n<8; n++ )
		{
			char c = line[n];

			offset <<= 4;

			if ( c >= '0' && c <= '9' )
				offset |= c - '0';
			else
				offset |= c - 'a' + 10;
		}

		line[length-1] = 0;

		add_symbol ( table, offset, line + 11 );
	}

#ifdef STACK_TRACE_WITH_NM
	if ( is_pipe )
	{
		pclose ( fp );
	} 
	else
#endif
        {
    	    fclose ( fp );
        }

	return table;
}

/******************************************************************************
 * Function:      compare_symbols()
 * Inputs:         symbols x and y
 * Ouputs:        None
 * Returns:       None
 * Description:  To compare the symbols for the binary search
 ******************************************************************************/ 	
__attribute__ ( ( no_instrument_function ) )
static int
compare_symbols ( const void *x, const void *y )
{
	return  * ( ( long* ) x )  -  * ( ( long* ) y );
}

/******************************************************************************
 * Function:      find_table()
 * Inputs:         filename
 * Ouputs:        None
 * Returns:       A pointer to the symbol table
 * Description:  To find the table w.r.t given file 
 ******************************************************************************/ 	
__attribute__ ( ( no_instrument_function ) )
static SymbolTable *
find_table ( const char *filename )
{
	SymbolTable *table;
	if ( filename )
	{
		trace_list_foreach ( table, tables )
		{
			if ( table->filename && !strcmp ( filename, table->filename ) )
				return table;
		}
	}
	else
	{
		trace_list_foreach ( table, tables )
		{
			if ( !table->filename )
				return table;
		}
	}

	return NULL;
}

/******************************************************************************
 * Function:      lookup_symbol()
 * Inputs:         filename and offset of the symbol
 * Ouputs:        None
 * Returns:       A const character pointer for the symbol
 * Description:  To find the table w.r.t given file and symbol offset
 ******************************************************************************/ 
__attribute__ ( ( no_instrument_function ) )
static const char *
lookup_symbol ( const char *filename, long offset )
{
	Symbol      *symbol;
	SymbolTable *table = NULL;
	pthread_mutex_lock ( &tables_lock );

      table = find_table ( filename ); 
    
	if ( !table )
	{
		table = load_symbols ( filename );
		if ( !table )
		{
			pthread_mutex_unlock ( &tables_lock );
			return NULL;
		}

		trace_list_prepend ( &tables, &table->link );
	}

	pthread_mutex_unlock ( &tables_lock );

	symbol = bsearch ( &offset, table->symbols, table->num_symbols,
	                   sizeof ( Symbol ), compare_symbols );

	return symbol ? symbol->name : NULL;
}

/******************************************************************************
 * Function:      trace_print_stack()
 * Inputs:         A pointer to the TraceBuffer
 * Ouputs:        None
 * Returns:       None
 * Description:  To print the stack trace 
 ******************************************************************************/ 
__attribute__ ( ( no_instrument_function ) )
void trace_print_stack ( TraceBuffer *buffer )
{
#ifdef DYNAMIC_LINKING
	Dl_info info;
#endif
	int     i;
	int     level;
#ifdef UCOS_WRAP_DBG_PTHREAD_INFO	
	UBYTE	link[NAME_LEN];
	UBYTE	*ptr;
	FILE    *fp = NULL;
#endif	
	
	if ( !buffer )
		buffer = get_trace_buffer();

	if ( buffer->in_trace )
		return;

#ifdef UCOS_WRAP_DBG_PTHREAD_INFO	
#ifndef STACK_TRACE_WITH_NM	
	fp = fopen ( SYMBOLS_FILENAME, "r" );	
	if ( !fp )	
	{		
		return;	
	}	
	else	
	{   	 	
		fclose ( fp );	
	}
#endif
#endif	

	buffer->in_trace = true;
	level = buffer->level;

	printf("\n### STACK TRACE START ###\n");
	
	if ( level > MAX_LEVEL )
	{
#ifndef UCOS_WRAP_DBG_PTHREAD_INFO	
		fprintf ( FiletoLog, "****** Original Buffer level :%d *******\n", level );
		fprintf ( FiletoLog, "only showing %d of %d items\n", MAX_LEVEL, level );
#endif		
		printf("****** Original Buffer level :%d *******\n",level);	
		printf("only showing %d of %d items\n",MAX_LEVEL, level);		
		level = MAX_LEVEL;
	}
	else if ( level == 0 )
	{
		printf("\n### STACK TRACE END ###\n");
		buffer->in_trace = false;
		return;
	}

#ifdef UCOS_WRAP_DBG_PTHREAD_INFO		
	memset((void*)link,0,sizeof(link));	
	ptr = OSGetEXEName(link,sizeof(link),buffer->pid);  
	if(buffer->pid != buffer->tid)
	{
		printf ( "\n (-) [%s: -STACK- %s:%d:%d:%d]\n", buffer->name, ptr, buffer->pid, buffer->tid, buffer->uprio);
	}
	else
	{
		printf ( "\n (-) [main(): -STACK- %s:%d]\n", ptr, buffer->pid);
	}
#else	
	if ( buffer->name )
	{		
		fprintf ( FiletoLog,"(-) [%5d: -STACK- '%s']\n", buffer->pid, buffer->name );
		printf ( "\n (-) [%5d: -STACK- '%s']\n", buffer->pid, buffer->name );	
	}	
	else	
	{		
		fprintf ( FiletoLog,"(-) [%5d: -STACK- ]\n", buffer->pid );
		printf ( "\n (-) [%5d: -STACK- ]\n", buffer->pid );	
	}
#endif

	for ( i=level-1; i>=0; i-- )
	{
		void *fn = buffer->trace[i].addr;
#ifdef ENABLE_STACK_PROFILING
#ifndef UCOS_WRAP_DBG_PTHREAD_INFO
		fprintf (FiletoLog ,"  (-) %02d %05d bytes (0x%08lx) in ", level - i - 1,(buffer->trace[i].Taskid==0)?(buffer->trace[i].Taskid):(((UBYTE*)task_status[buffer->trace[i].Taskid].myStackTop + task_status[buffer->trace[i].Taskid].myStackSize)-(UBYTE*)(buffer->trace[i].stack_usage)), ( unsigned long ) fn );
#endif
		printf(" (-) #%-2d %05d bytes (0x%08lx) in ", level - i - 1,(buffer->trace[i].Taskid==0)?(buffer->trace[i].Taskid):(((UBYTE*)task_status[buffer->trace[i].Taskid].myStackTop + task_status[buffer->trace[i].Taskid].myStackSize)-(UBYTE*)(buffer->trace[i].stack_usage)), ( unsigned long ) fn );
#else
#ifndef UCOS_WRAP_DBG_PTHREAD_INFO
		fprintf (FiletoLog ,"  (-) %02d 0x%08lx in ", level - i - 1, ( unsigned long ) fn );
#endif
		printf(" (-) #%-2d - %ld - 0x%X ", level - i - 1, buffer->trace[i].fncall_id, (unsigned long)fn);
#endif

#ifdef DYNAMIC_LINKING
		if ( dladdr ( fn, &info ) )
		{
			if ( info.dli_fname )
			{
				const char *symbol = NULL;//info.dli_sname;

				/* printf ( "*file* %s \n", info.dli_fname); */
				if ( !symbol )
				{
					symbol = lookup_symbol ( info.dli_fname, ( long ) ( ( long )fn - ( long )info.dli_fbase ) );
					if ( !symbol )
					{
            				     /* printf ( "-file- %s \n", info.dli_fname); */
						symbol = lookup_symbol ( info.dli_fname, ( long ) ( fn ) );
						if ( !symbol )
						{
                                            /* printf ( "#file# %s \n", info.dli_fname);   */
							if ( info.dli_sname )
								symbol = info.dli_sname;
							else
								symbol = "??";
						}
					}
				}
#ifndef UCOS_WRAP_DBG_PTHREAD_INFO	                
                fprintf (FiletoLog ,"  %s ()\n ",  symbol );
#endif
				printf ( " %s ()\n", symbol);
//				direct_log_printf ( NULL, "%s () from %s [%p]\n", symbol, info.dli_fname, info.dli_fbase );
			}
			else if ( info.dli_sname )
			{
#ifndef UCOS_WRAP_DBG_PTHREAD_INFO	    			
                fprintf (FiletoLog ," %s ()\n ",  info.dli_sname );
#endif
				printf ( " %s ()\n", info.dli_sname );
//				direct_log_printf ( NULL, "%s ()\n", info.dli_sname );
			}
			else
			{
#ifndef UCOS_WRAP_DBG_PTHREAD_INFO				
                fprintf (FiletoLog ,"  ?? ()\n ");
#endif
                printf ("  ?? ()\n ");
//				direct_log_printf ( NULL, "?? ()\n" );
			}
		}
		else
#endif
		{
                   printf("**** Dynamic linking is not enabled or dladdr failed ********\r\n");
			const char *symbol = lookup_symbol ( NULL, ( long ) ( fn ) );
			printf ( " %s ()\n", symbol ? symbol : "??" );
		}
	}

#ifndef UCOS_WRAP_DBG_PTHREAD_INFO	
	fprintf (FiletoLog, "\n" );
#endif

	buffer->in_trace = false;
	printf("\n### STACK TRACE END ###\n");
    return;
	
}

/******************************************************************************
 * Function:      trace_print_stacks()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:  to print stack trace and write into a file
 ******************************************************************************/ 
__attribute__ ( ( no_instrument_function ) )
void trace_print_stacks()
{
	int                i;

	printf("\n\n%s entry [Total Num of Threads : %d]\n",__FUNCTION__,buffers_num);

#ifndef UCOS_WRAP_DBG_PTHREAD_INFO		
	FiletoLog = fopen(fd, "w");
	fprintf (FiletoLog, "signal received %d \n",signalReceived );

	if (FiletoLog == NULL)
	{
		printf("\n<ERROR> Unable to open file:Crashlogs.txt \n\n ");  
		return;
	}
#endif

	pthread_mutex_lock ( &buffers_lock );

	for ( i=0; i<buffers_num; i++ )
	{
		if ( buffers[i]->level )
			trace_print_stack ( buffers[i] );
	}

	pthread_mutex_unlock ( &buffers_lock );

#ifndef UCOS_WRAP_DBG_PTHREAD_INFO	
	fclose(FiletoLog);
#endif

	printf("\n%s exit [Total Num of Threads : %d]\n\n",__FUNCTION__,buffers_num);	
    return; 
	
}

/******************************************************************************
 * Function:      trace_debug_indent()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       If this function has failed it returns zero, otherwise it returns non-zero 
 * Description:  This function provides the number of trace level  
 ******************************************************************************/ 
__attribute__ ( ( no_instrument_function ) )
int trace_debug_indent()
{
	int                in;
	TraceBuffer *buffer = get_trace_buffer();
	int                level  = buffer->level - 1;
	if ( level < 0 )
		return 0;

	buffer->trace[level--].flags |= TF_DEBUG;

	for ( in=0; level>=0; level-- )
	{
		if ( buffer->trace[level].flags & TF_DEBUG )
			in++;
	}

	return in;
}

/******************************************************************************
 * Function:      trace_copy_buffer()
 * Inputs:         A pointer to the TraceBuffer
 * Ouputs:        None
 * Returns:       A pointer to the TraceBuffer 
 * Description:  To get the copy of trace buffer
 ******************************************************************************/ 
__attribute__ ( ( no_instrument_function ) )
TraceBuffer * trace_copy_buffer ( TraceBuffer *buffer )
{
	int                level;
	TraceBuffer *copy;

	if ( !buffer )
		buffer = get_trace_buffer();

	level = buffer->level;
	if ( level > MAX_LEVEL )
	{
		printf ( "only copying %d of %d items", MAX_LEVEL, level );
		level = MAX_LEVEL;
	}

	copy = calloc ( 1, sizeof ( *buffer ) - sizeof ( buffer->trace ) + sizeof ( buffer->trace[0] ) * level );
	if ( !copy )
		return NULL;

	if ( buffer->name )
		copy->name = strdup ( buffer->name );

	copy->pid   = buffer->pid;
	copy->tid = buffer->tid;
	copy->uprio = buffer->uprio;
	copy->level = buffer->level;

	memcpy ( copy->trace, buffer->trace, level * sizeof ( buffer->trace[0] ) );

	return copy;
}

/******************************************************************************
 * Function:      trace_free_buffer()
 * Inputs:         A pointer to the TraceBuffer
 * Ouputs:        None
 * Returns:       None
 * Description:  to de-allocate the trace buffer
 ******************************************************************************/ 
__attribute__ ( ( no_instrument_function ) )
void trace_free_buffer ( TraceBuffer *buffer )
{
	if ( buffer->name )
		free ( buffer->name );

	free ( buffer );
}

/******************************************************************************
 * Function:      __cyg_profile_func_enter()
 * Inputs:         
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the enter function for the function instrumentation profiling
 ******************************************************************************/ 
__attribute__ ( ( no_instrument_function ) )
void
__cyg_profile_func_enter ( void *this_fn,
                           void *call_site )
{
	TraceBuffer *buffer = get_trace_buffer();
	int                level  = buffer->level++;
	Trace             *trace  = &buffer->trace[level];

	if ( level < MAX_LEVEL )
	{
		trace->addr  = this_fn;
#ifdef UCOS_WRAP_DBG_PTHREAD_INFO			
		++fnCallEntries;
		trace->fncall_id  = fnCallEntries;	
#endif		
		trace->flags = TF_NONE;
	}

#ifdef ENABLE_STACK_PROFILING
    int Taskid;
    ULONG *myStackBase;
    Taskid  = OSGetTaskIDForStackFrame();
	
	if ( level < MAX_LEVEL )
	{
	trace->stack_usage = &Taskid;
	trace->Taskid = Taskid;
	}
	
    if(Taskid>0)
    {
        if ((((CurStackPointer[Taskid]>0) && (CurStackPointer[Taskid] > &Taskid)) || (!CurStackPointer[Taskid])) && task_status[Taskid].myStackTop>0)
        {
            CurStackPointer[Taskid] = &Taskid;
            myStackBase = ((UBYTE*)task_status[Taskid].myStackTop + task_status[Taskid].myStackSize);
            
            if(((UBYTE*)myStackBase-(UBYTE*)CurStackPointer[Taskid])>task_status[Taskid].myStackSize)
            {
                printf("!!!STACK OVERFLOW SUSPECTED!!!\n");
				printf("Addr of func - [0x%x]",trace->addr);
                printf("|Priority::%d|Stack Size(kB)::%d|Stack base::0x%x|Stack Top::0x%x|Current Stack Pointer::0x%x|\n",task_status[Taskid].priority,task_status[Taskid].myStackSize,myStackBase,task_status[Taskid].myStackTop,CurStackPointer[Taskid]);
                stack_overflow_status = TRUE;
				while(TRUE)
				{
					sleep(1);
				}
            }
        }
    }
#endif /*ENABLE_STACK_PROFILING*/
}

/******************************************************************************
 * Function:      __cyg_profile_func_exit()
 * Inputs:         
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the exit function for the function instrumentation profiling
 ******************************************************************************/ 

__attribute__ ( ( no_instrument_function ) )
void
__cyg_profile_func_exit ( void *this_fn,
                          void *call_site )
{
	TraceBuffer *buffer = get_trace_buffer();
     
	if ( buffer->level > 0 )
		buffer->level--;
}

#endif  /*  COLLECT_STACK_TRACE */


