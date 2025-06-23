/*
   (c) Copyright 1999-2000  Hewlett-Packard Company. All rights reserved.

   The contents of this software are proprietary and confidential to
   the Hewlett-Packard Company. Use of this information is to be in
   accordance with the terms of the license agreement you entered
   into with Hewlett-Packard. Individuals having access to this
   software are responsible for maintaining the confidentiality of
   the content and for keeping the software secure when not in use.
   Transfer to any party is strictly forbidden other than as expressly
   permitted in writing by Hewlett-Packard Company.  Unauthorized
   transfer to or possession by any unauthorized party may be a
   criminal offense.

   HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED,
   INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
   SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT
   OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.

                HEWLETT-PACKARD COMPANY
                3000 Hanover St.
                Palo Alto, CA  94304
*/


#ifndef __vm_config_h__
#define __vm_config_h__

/* The name string the end-user see's where you would of got "Microchai" before */

#define VM_PUBLIC_NAME      "VmEngine"

#define MCP_HEAP_SIZE_MAX 0x4000000L /* 64MB */
#define MCP_OBJTABLE_SIZE_MAX 0xFFFEL
#define MCP_MAX_FRAMES_MAX 0x7FFFL
#define MCP_JAVASTACK_SIZE_MAX 0xFFFFL
#define MCP_NUM_THREADS_MAX 254L
#define MCP_NUM_MONITORS_MAX 0xFFFFL
#define MCP_MARK_STACK_DEPTH_MAX 0xFFFFL
#define MCP_CCACHE_SIZE_MAX 0xFFFF
#define MCP_EVENT_TIMER_MAX 0x7FFFFFFF
#define MCP_EVT_THREADS_MAX 255L

/* This file contains all of the knobs to configure the VM */

/* MCP_OBJTABLE_SIZE:
 * The number of entries in the object table.  This controls the maximum
 * number of Java objects that can be allocated at any one time
 * MCP_HEAP_SIZE:
 * The size, in bytes, of the Java heap. This heap is not expanded at runtime.
 */
/* CQ84689: Java heap memory needs to be increased to fullfill CR-25.
 * SushovanS: Instead of making HEAP_KBYTES constant, we made it configurable
 * in compilation time by giving required java heap size value as compiler option
 * if default java heap size (128k) is not enough for some project.
 */
/* CQ854988 - If Java heap is read from variable then at preprocessing time,
 * value for HEAP_KBYTES will be zero. So, instead of defining values for
 * MCP_HEAP_SIZE, OBJTABLE_SIZE, MCP_OBJTABLE_SIZE at preprocessing time,
 * calculate values at run time*/
#if defined(_WIN32) || defined(MHDK_STBS)
#ifdef CUSTOM_JAVA_HEAP_SIZE_KBYTES
        extern unsigned long g_javaheapsize;
        #define HEAP_KBYTES (g_javaheapsize)
#else
		#define HEAP_KBYTES (128)
#endif /* CUSTOM_JAVA_HEAP_SIZE_KBYTES */

#define MCP_HEAP_SIZE       get_MCP_HEAP_SIZE()

#define OBJTABLE_SIZE       get_OBJTABLE_SIZE()

#define MCP_OBJTABLE_SIZE   get_MCP_OBJTABLE_SIZE()

#else

#ifdef CUSTOM_JAVA_HEAP_SIZE_KBYTES
	#define HEAP_KBYTES (CUSTOM_JAVA_HEAP_SIZE_KBYTES)
#else
#define HEAP_KBYTES (128)
#endif /* CUSTOM_JAVA_HEAP_SIZE_KBYTES */

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
#define MCP_HEAP_SIZE       (4096*1024L) /* For INTERACTIVES ON FUSION the Java Heap is increased to 4 MB */
#else
#define MCP_HEAP_SIZE       (HEAP_KBYTES*1024L)
#endif

/* CQ84689 (continues ..): Object table size is directly proportional to Java heap size.
 * The object table size may cross the limit MCP_OBJTABLE_SIZE_MAX because of
 * custom Java heap size ,
 * in that case we will use MCP_OBJTABLE_SIZE=MCP_OBJTABLE_SIZE_MAX.
 */
#define OBJTABLE_SIZE       (MCP_HEAP_SIZE/16)

#if (OBJTABLE_SIZE > MCP_OBJTABLE_SIZE_MAX)
#define MCP_OBJTABLE_SIZE   (MCP_OBJTABLE_SIZE_MAX)
#else
#define MCP_OBJTABLE_SIZE   (OBJTABLE_SIZE)
#endif

#endif /*defined(_WIN32) || defined(MHDK_STBS)*/

/* The maximum number of stack frames for each Java thread */
/* This indicates the maximum stack call depth for a given thread */
#define MCP_MAX_FRAMES      (128)/*ULive00886218 - Please refer to CQ#882986 for more details - Increasing from 64 to 128 will need approximately 5KB of extra RAM space*/

/* The maximum number of words in a thread's data stack.  It is never */
/* expanded at runtime. */
#define MCP_JAVASTACK_SIZE  (800L)

/* The number of threads supported by the VM.  Any number <= 1 indicates */
/* no support for threads. */
/* Value is not allowed to exceed 254 */
#define MCP_NUM_THREADS     (10)

/* The maximum number of Java monitors that can be in use at any one time */
/* Only used if MC_NUM_THREADS is > 1 */
#define MCP_NUM_MONITORS     (64)

/* Size of GC mark stack */
/* Increased the mark stack depth since JEPG is holding more reference.
   This will mandatorily increase the memory usage by 12 * 100 i.e. 1200 bytes.  
   Changes done as part of ULive02392807 */
#define MCP_MARK_STACK_DEPTH (150)

#define MARK_FRAMES_STACK_DEPTH (2)
/*Macros for JavaXMlDump */
#ifndef JAVA_HEAP_DUMP_VER
    #define JAVA_HEAP_DUMP_VER 2
#endif

#if JAVA_HEAP_DUMP_VER == 2
	#define OBJECT_MARKUP_TEMP		""
    #define OBJECT_MARKUP_START     "<O C=\"%s\" S=\"%u\" H=\"%lu\" L= \"%u\">"     /* L= \"0\" is default value L="1" is for leaves*/
    #define OBJECT_MARKUP_CLOSE     "</O>"

    #define OBJECT_COLLECTION_MARKUP_START     "<Oo>"
    #define OBJECT_COLLECTION_MARKUP_CLOSE     "</Oo>"
#else
    #define OBJECT_MARKUP_START     "<obj clsName=\"%s\" size=\"%u\" hashCode=\"%lu\">"
    #define OBJECT_MARKUP_CLOSE     "</obj>"

    #define OBJECT_COLLECTION_MARKUP_START     "<objects>"
    #define OBJECT_COLLECTION_MARKUP_CLOSE     "</objects>"
#endif



/* Maximum no of java.lang.Class instances at any time */
#define MCP_CCACHE_SIZE      (32)

/* The number of Java instructions to execute before switching threads */
/* or checking for system events */
#ifdef INSTRUCTIONS_PER_CONTEXT_SWITCH
#define MCP_EVENT_TIMER INSTRUCTIONS_PER_CONTEXT_SWITCH
#else
#define MCP_EVENT_TIMER     (1000)
#endif

/* Maximum number of system event threads */
#define MCP_EVT_THREADS     (4)

#define MCP_HEAP_SIZE_DEFAULT MCP_HEAP_SIZE
#define MCP_OBJTABLE_SIZE_DEFAULT MCP_OBJTABLE_SIZE
#define MCP_MAX_FRAMES_DEFAULT MCP_MAX_FRAMES
#define MCP_JAVASTACK_SIZE_DEFAULT MCP_JAVASTACK_SIZE
#define MCP_NUM_THREADS_DEFAULT MCP_NUM_THREADS
#define MCP_NUM_MONITORS_DEFAULT MCP_NUM_MONITORS
#define MCP_MARK_STACK_DEPTH_DEFAULT MCP_MARK_STACK_DEPTH
#define MCP_CCACHE_SIZE_DEFAULT MCP_CCACHE_SIZE
#define MCP_EVENT_TIMER_DEFAULT MCP_EVENT_TIMER
#define MCP_EVT_THREADS_DEFAULT MCP_EVT_THREADS

#endif

