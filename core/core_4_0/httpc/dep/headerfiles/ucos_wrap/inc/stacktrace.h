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
#ifndef _STACKTRACE_H_
#define _STACKTRACE_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <sys/types.h>

#include "linklist.h"

#define MAX_BUFFERS 500
#define MAX_LEVEL   30
#define NAME_LEN    92

typedef enum {
    TF_NONE  = 0x00000000,
    TF_DEBUG = 0x00000001
} TraceFlags;

typedef struct
{
	void       *addr;
	TraceFlags  flags;
}
Trace;

typedef struct __D_TraceBuffer
{
	pid_t tid;
	char *name;
	int   level;
	bool in_trace;
	Trace trace[MAX_LEVEL];
}
TraceBuffer;

void trace_print_stack ( TraceBuffer *buffer );
void trace_print_stacks ( void );

int  trace_debug_indent ( void );

TraceBuffer *trace_copy_buffer ( TraceBuffer *buffer );
void        trace_free_buffer ( TraceBuffer *buffer );

#endif  /* _STACKTRACE_H_ */
