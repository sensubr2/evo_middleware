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


#ifndef __mchai_defs_h__
#define __mchai_defs_h__

#include "vm_conf.h"
#include "vm_platf.h"
#ifdef JAVA_CALL_STACK_ON_DEMAND
#include <stdio.h>
#endif

/*
Enable HEAP_DEBUG to reallocate heap on each call to ensure_memory. This
allows detection of pointers to heap objects, which may be invalidated by GC
*/
#define HEAP_DEBUG 0

/* JCW(NDS) Changed angle brackets to quotes for include and got rid of fdload from path */
#include "errs.h"
#include "load.h"

#ifdef FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
    /* Let us keep this compile switch in here instead of moving to makefile
     * to make others to understand the usage of this macro.
     */
    #define OFFSET_BASED_FREEZE

    /*
     *  Object table index starts with 2 in case of offset based
     *  implementation because
     *     index 0 is used for Zero length objects
     *     index 1 is used for Marked objects
     *  To differentiate above specific offsets from heap offset, we are
     *  avoiding 0 and 1 slots and starting with 2.
     */
    #define MCP_OBJTABLE_START_OFFSET (2)
#endif

/*
    Declare a simpler, shorter names for various configuration variables,
    based on users choices.
*/
#ifdef MC_THREADING
#undef MC_THREADING
#endif

#ifdef MULTI_THREADING_SUPPORTED
#define MC_THREADING
#ifndef CUSTOM_ALARM_CALL_RELOAD
#define CUSTOM_ALARM_CALL_RELOAD 2
#endif
#ifndef INSTRUCTIONS_PER_CONTEXT_SWITCH
#define INSTRUCTIONS_PER_CONTEXT_SWITCH 1000
#endif

/*Mala(NDS): Enable specifying the position to add  threads into the ready_queue
*/
typedef enum {
    FRONT = 0, /*Front of the Queue*/
    NORMAL /*Identify the position based on the priority*/
} QueuePosition;
#endif

#define GC_STRESS   (0)

/* Maximum size of the Java heap in bytes */
#define MAX_JAVA_HEAP_SIZE  0xFFFFFFFFL

/*
    A Java object reference is a 32-bit quantity.  It actually has
    three fields:

        1 bit - GC marking bit
        1 bit - GC gray bit
        1 bit - finalizer bit   <---JamesW(NDS) added comment
        1 bit - persistent bit  <---JamesW(NDS) added for persitent objects
        12 bits - ClassID representing the type of the object
        16 bits - the index of this object in the global object table.

    We may want to add a bit which indicates if the object needs to
    be scanned for references.  This could speed GC up considerably.
    2^14 classes loaded should be sufficient.

    - With the additional bits, this is only 2^12 classes
    - Vaidy 3/1/2001
    - JamesW(NDS) 5th Apr 2002
 */
#ifdef MCHAI_64K_CLASSES_SUPPORTED
#define CLS_MASK    0xFFFF
#else
#define CLS_MASK    0x1FFF
#endif
typedef u32 ObjRef;

#if defined(_WIN32) || defined(MHDK_STBS)
#define HEAP_STATS 1
#else
#define HEAP_STATS 0
#endif


/* Note that the size of the _heap structure must ALWAYS be a multiple */
/* of 4 bytes */
struct _heap {
    u32 size;
    u32 next_free;
    u32 *data;
#if HEAP_STATS
    u32 num_alloc;
    u32 bytes_alloc;
    u32 max_alloc;
#endif
#if HEAP_DEBUG
    u32 * buffers[16];
    u32 current_buffer;
#endif
};
typedef struct _heap Heap;

/*
  Each entry in the Java frame stack in comprised of stack_frame entries

    meth_id - the ID of the method executing in this frame
    jpc - the offset from the start of the method's bytecodes currently
          executing.  When we return to this frame, this jpc represents
          the next instruction to be executed.
    locals - the offset from the start of the associate Java data stack.
             The locals from this method are located at "locals" words from
             the top of the Java data stack.
    opstack - the offset, in words, from the start of the locals of this
              method  which represents the current top of the operand stack.
              This really could be 8 bits instead of 16, if we need the extra
              8 bits for some other info.

*/

typedef struct StackFrame {
    FDMethod *methp;
    u8* jpc;
    u16 locals;
    u16 opstack;
        /* Determine if we want to make this conditionally compiled later */
    FDHeader *fd_buffer;

    /* For a synchronized method invocation, the associated monitor */
    struct _VM_Monitor *monitor;
#if defined JAVA_PROFILE
    i32 enter_time_sec;
    i32 enter_time_usec;
#endif
#ifdef FEATURE_VM_JAVA_PROFILING
	u32 prev_time_java;
	u32 redundant_time;
	u32 native_time;
#ifdef JAVA_PROFILER_XML
	u32 frame_depth;
	u32 java_method_stack_index;
#ifdef FEATURE_VM_OBJECT_PROFILING
	u8 object_created;
#endif
#endif
#endif
} StackFrame;

/*
  The Java data stack has the following layout:

low mem




                          ...
                          opstack 2
                          opstack 1
                          opstack 0
                          local 3
    opstack max           local 2
    ...                   local 1
    opstack 1             local 0
    opstack 0
    local max_locals
    ...
    local 2
    local 1
    local 0
high mem


A fixed amount of memory is allocated for the data stack.  We start
at the high memory end of that buffer, and grow the stack towards low
memory.  The opstack entries pushed for one frame become the first
n local variables of the next frame, where n is the number of words of
arguments the method takes.

Each data frame is variable sized, but the total number of locals+opstack
entries cannot exceed 32.

*/

/*
  Each entry on the Java data stack is 32 bits.  This is used to store
  either a numeric value (all sub-int types are promoted to 32 bit values)
  or refernece values.  Object references are stored using 2 16-bit
  quantities - the 16-bit ClassID which represents its type, and
  a 16-bit index into the object table, which identifies the object itself.

  By storing the class type inside the reference itself, this means that
  the body of the object has no overhead.  The object contains just the
  data of the object, and no extra information.

  For array objects, the first 16 bits of the object represent the
  length of the array.  After the first 16 bits, the data begins.
  If the array is an array of ints or longs, the 2nd 16 bits of the
  object are skipped as padding.

*/

#define LOOKUP_TABLE_BASE   (0)
#define LOOKUP_TABLE_INC    (1)

/* fd_buffer_id value of Base fdr */
#define BASE_FDR_BUFFER_INDEX (0)

/* map of class ID's from inc to base */
extern u32 *gClassLookupTable[];

extern u16 g_fd_buffer_id;

/*
    Macro to dereference a Java object reference and get a pointer
 */

/*
    Absoulte Address based link between object_table and Heap Objects has been
    removed and offsed based link is introduced under the compile switch
    OFFSET_BASED_FREEZE. This will be enabled by default for the feature
    FEATURE_EPG_FREEZE_ON_ITV_TRANSITION for the memory optimization of caching
    the used heap only.
*/
#ifdef OFFSET_BASED_FREEZE

#define GET_OBJPTR_FROM_OFFSET(g, oref) \
    ((u8 *)((((Globals *)(g))->java_heap->data) + (((Globals *)(g))->object_table[(oref) & 0xFFFF])))

#define GET_OBJPTR(g, oref) \
    ((u8 *)(((((Globals *)(g))->object_table[(oref) & 0xFFFF]) != 0)? (GET_OBJPTR_FROM_OFFSET(g, oref)) : 0))

#define SET_OBJPTR(g, obj, ptr) \
    (((Globals *)g)->object_table[(obj) & 0xFFFF] = (ptr - (((Globals *)(g))->java_heap->data)))

#else  /* OFFSET_BASED_FREEZE */

#define GET_OBJPTR(g, oref) \
    ((u8 *)(((Globals *)(g))->object_table[(oref) & 0xFFFF]))
#define SET_OBJPTR(g, obj, ptr) \
    (((Globals *)g)->object_table[(obj) & 0xFFFF] = (ptr))

#endif /* OFFSET_BASED_FREEZE */

#define GET_OBJTYPE(oref) (i16)(((oref) >> 16) & CLS_MASK)
#define GET_OBJID(oref) (u16)((oref) & 0xFFFF)

/* jcw added for incremental FDR support (FDR format >= 2.4) */

/* get classid for a given class, manually specifying whether to use
   the base or incremental lookup table: 0 when looking up a reference
   relative to the base FDR, and 1 when looking up relative to the
   incremental FDR */
#define GET_CLASSID_FROM_BUF(gp,i, bufid) ((u16)(gFdrMinorVersion>=4?gClassLookupTable[bufid][i]:i))
/* Use the global g_fd_buffer_id flag to determine which lookup table
   to use.  This is set to indicate whether the currently-executing
   method is from the base or incremental FDR, and thus represents the
   meaning of any classids taken directly from the bytecode itself. */
#define GET_CLASSID(gp,i) GET_CLASSID_FROM_BUF(gp,i, g_fd_buffer_id)

#define GET_CLASS(gp, i) ((gp)->fdg.classes[i])

#define GET_ARRAY(gp, i) ((FDArray *)((gp)->fdg.classes[i]))

#define GET_CLSP_FDBUF(gp, clsp) ((gp)->fdg.fd_buffers[(clsp)->fd_buffer_id])

#define GET_CLS_FDBUF(gp, cls) ((gp)->fdg.fd_buffers[(gp)->fdg.classes[cls]->fd_buffer_id])


#ifdef MC_THREADING

#define THR_NULL    ((u8) -1)
#define MON_NULL    ((u16) -1)

#define MON2IDX(gp, mon) ((u16)((mon) - (gp)->monitor_info))
#define IDX2MON(gp, idx) (&(gp)->monitor_info[idx])

#endif /* MC_THREADING */

#define THR2IDX(gp, thr) ((u8)((thr) - (gp)->thread_info))
#define IDX2THR(gp, idx) (&(gp)->thread_info[idx])


struct Mark_Entry {
    i32 *obj_data;
    void *clsp;
    u16 position;
    u16 length;
};
typedef struct Mark_Entry Mark_Entry;

#ifdef MCHAI_64K_CLASSES_SUPPORTED
#define GC_MARK_BIT 0x80
#define GC_GRAY_BIT 0x40
#define GC_PERSISTENT_BIT 0x20
#define SET_GC_BYTE_SLOT(g, slot, value) \
                (((Globals *)(g))->gcTable[slot] = (value))
#define GET_GC_BYTE(g, oref) \
                        (((Globals *)(g))->gcTable[(oref) & 0xFFFF])
#define CLEAR_GC_BYTE(g, slot) \
                (((Globals *)(g))->gcTable[slot] = 0)


#define IS_MARKED(g, oref) \
                ((GET_GC_BYTE(g, oref) & GC_MARK_BIT) == GC_MARK_BIT)

#define IS_GRAYED(g, oref) \
                ((GET_GC_BYTE(g,oref) & GC_GRAY_BIT) == GC_GRAY_BIT)

#define IS_PERSISTENT(g, oref) \
                ((GET_GC_BYTE(g,oref) & GC_PERSISTENT_BIT) == GC_PERSISTENT_BIT)


#define MARK(g, oref) \
                (GET_GC_BYTE(g,oref) |= GC_MARK_BIT)

#define GRAY(g, oref) \
                (GET_GC_BYTE(g,oref) |= GC_GRAY_BIT)

#define SET_PERSISTENT(g, oref) \
                (GET_GC_BYTE(g,oref) |= GC_PERSISTENT_BIT)


#define UN_MARK(g,oref) \
                (GET_GC_BYTE(g,oref) &= ~GC_MARK_BIT)

#define UNGRAY(g, oref) \
                (GET_GC_BYTE(g,oref) &= ~GC_GRAY_BIT)

#define CLEAR_PERSISTENT(g, oref) \
                (GET_GC_BYTE(g,oref) &= ~GC_PERSISTENT_BIT)

#define FINALIZE(g, o)
#define CLEAR_FINALIZE(g, o)

#else
#define GC_MARK_BIT         0x80000000
#define GC_GRAY_BIT         0x40000000
/*#define GC_FINALIZE_BIT     0x20000000*/ /*NO MORE IN USE*/
/* JamesW(NDS) added support for persistent objects */
#define GC_PERSISTENT_BIT   0x20000000

#define GC_BITS_MASK 0x1FFFFFFF

#define IS_MARKED(g, o) \
    ((((ObjRef *)GET_OBJPTR(g, o))[-1] & GC_MARK_BIT) == GC_MARK_BIT)

#define IS_MARKED_OBJ(ptr) \
    ((((ObjRef *) (ptr))[-1] & GC_MARK_BIT) == GC_MARK_BIT)

#define MARK(g, o) \
    (((ObjRef *)GET_OBJPTR(g, o))[-1] |= GC_MARK_BIT)

/* UnMarks a marked Object - Sabir*/

#define UN_MARK(g , o)\
	(((ObjRef *)GET_OBJPTR(g, o))[-1] &= ~(ObjRef)GC_MARK_BIT)
	
#define UN_MARK_OBJ(ptr)\
	(((ObjRef *)(ptr))[-1] &= ~(ObjRef)GC_MARK_BIT)

#define MARK_OBJ(ptr) \
    (((ObjRef *)(ptr))[-1] |= GC_MARK_BIT)

#define IS_GRAYED_OBJ(ptr) \
    ((((ObjRef *) (ptr))[-1] & GC_GRAY_BIT) == GC_GRAY_BIT)
#define GRAY_OBJ(ptr) \
    (((ObjRef *)(ptr))[-1] |= GC_GRAY_BIT)
#define UNGRAY_OBJ(ptr) \
    (((ObjRef *)(ptr))[-1] &= ~(ObjRef) GC_GRAY_BIT)

#define IS_GRAYED(g, o)     IS_GRAYED_OBJ(GET_OBJPTR (g, o))
#define GRAY(g, o)          GRAY_OBJ(GET_OBJPTR (g, o))
#define UNGRAY(g, o)        UNGRAY_OBJ(GET_OBJPTR (g, o))

#define FINALIZE(g, o)  /*\
    (((ObjRef *)GET_OBJPTR(g, o))[-1] |= GC_FINALIZE_BIT)*/

#define CLEAR_FINALIZE(g, o) /*\
    (((ObjRef *)GET_OBJPTR(g, o))[-1] &= ~GC_FINALIZE_BIT)*/

/* JamesW(NDS) added support for persistent objects */
#define SET_PERSISTENT(g, o) \
    (((ObjRef *)GET_OBJPTR(g, o))[-1] |= GC_PERSISTENT_BIT)

#define CLEAR_PERSISTENT(g, o) \
    (((ObjRef *)GET_OBJPTR(g, o))[-1] &= ~GC_PERSISTENT_BIT)
#endif
#define THR_STATUS_WIDE     ((u8) 1)

#define CLEAR_WIDE_STATUS(s) ((s) &= (u8)~THR_STATUS_WIDE)

/* thread just executed wide opcode */

struct _VM_Thread;

struct _VM_Thread {
    StackFrame *frame_stack;
    i32 *data_stack;
    i32 *refs_stack;
    i16 top_frame;
    i16 clinit_frame;
    u8 status;      /* currently, only wide bit used */

#ifdef MC_THREADING
    ObjRef java_obj;
    struct _VM_Thread *next;

    /* time to wakeup, if thread is on timer queue */
    u32 wakeup_time_sec;
    u32 wakeup_time_usec;

    i16 counter;
    i16 priority;

    /* special fields to support synchronized methods */
    FDMethod *sync_methp;           /* synchronized method to call */
    u16 dummy;
    u16 sync_monitor;               /* synchronized method monitor */

    /* synchronization support */
    u16 monitor;                    /* monitor we are waiting on  */
    u8  mnext;                      /* next in monitor wait set */
    u8 locks_needed;                /* no of locks on monitor required */

    struct _VM_Thread *clinit_waiters;
#endif
#ifdef FEATURE_MCHAI_DEBUGGER
	u8 single_step;
	u8 frame_pop;
	u8 method_entry;
	u8 method_exit;
	u8 field_access;
	u8 exception;
	u8 exception_catch;
	u8 user_defined_event;
	u8 thread_end;
	u8 class_load;
	u8 class_prepare;
#endif
};

typedef struct _VM_Thread VM_Thread;

struct _VM_Monitor {
    u16 object_id;      /* object associated with this monitor */
    u8 lock_count;      /* number of times monitor was locked */
    u8 owner;           /* thread that owns this monitor */
    u8 wait_queue;      /* list of threads waiting to be notified */
    u8 lock_queue;      /* list of threads waiting to lock the monitor */
};

typedef struct _VM_Monitor VM_Monitor;

typedef struct ClinitEntry {
    u8 init_status;
    u8 thread_id;
} ClinitEntry;

#define CLINIT_DONE        0x0
#define CLINIT_NEEDED      0x1
#define CLINIT_IN_PROGRESS 0x2
#define CLINIT_ERROR       0x4

#define MC_EVENT_RESCHEDULE     0x1
#define MC_EVENT_EXIT           0x2
#define MC_EVENT_EXCEPTION      0x4
#define MC_EVENT_GC_STK_OVFLOW  0x8

#define GET_GC_STK_OVFLOW(gp)   ((gp)->event_mask & MC_EVENT_GC_STK_OVFLOW)
#define SET_GC_STK_OVFLOW(gp)   ((gp)->event_mask |= MC_EVENT_GC_STK_OVFLOW)
#define CLR_GC_STK_OVFLOW(gp)   ((gp)->event_mask &= \
                                                ~(u16) MC_EVENT_GC_STK_OVFLOW)

/*
 * Error codes used by the VM (and sometimes AMS)
 */
enum MCError {

    /* 0 is always no error */
    MCErr_no_error = 0,

    /* First, we define classifications for errors */
    /* these should be used in conjunction with a unique ID to form */
    /* the complete error code */
    /* Groups are flags, so an error code can belong to more than one */
    /* group.  Error identifiers are just values, and should not be */
    /* treated as flags */

    MCErrGrp_init =       0x00010000, /* failure in mchai_init */
    MCErrGrp_cload =      0x00020000, /* failure related to class loading */
    MCErrGrp_execute =    0x00040000, /* failure related to execution */
    MCErrGrp_vmerr =      0x00080000,
    MCErrGrp_nomem =      0x00100000, /* PDalloc failed */
    MCErrGrp_vm_nomem =   0x00200000, /* alloc from VM heap failed */
    MCErrGrp_java_nomem = 0x00400000, /* Java heap full */
    MCErrGrp_config =     0x00800000,
    MCErrGrp_fderr =      0x01000000, /* Error was returned from FD routine */
    MCErrGrp_nds =        0x02000000,   /* SJC(NDS) Flag indicating the least significant 16 bits is an NDS specific STATUS code */

    /* Now define individual errors within each group */

    MCErr_main_thread_init = MCErrGrp_init | 1,
    MCErr_main_thread_fail_init = MCErrGrp_init | 1,
    MCErr_platform_init = MCErrGrp_init | 2,
    MCErr_base_FD_file_wrong_byte_order = MCErrGrp_init | 3,
    MCErr_thread_init_not_found = MCErrGrp_init | 5,
    MCErr_mainmeth_not_found = MCErrGrp_init | 6,

    MCErr_exec_method = MCErrGrp_execute | 1,   /* JamesW (NDS) added for error return of CallVoidMethod */

    MCErr_frame_overflow = MCErrGrp_vmerr | 1,
    MCErr_opstack_overflow = MCErrGrp_vmerr | 2,
    MCErr_fail_clinit = MCErrGrp_vmerr | 3,
    MCErr_bad_opcode = MCErrGrp_vmerr | 6,
    MCErr_exit_called = MCErrGrp_vmerr | 7,
    MCErr_unhandled_exception = MCErrGrp_vmerr | 8,
    MCErr_intf_stack = MCErrGrp_vmerr | 9,
    MCErr_missing_code = MCErrGrp_vmerr | 10,
    MCErr_missing_class = MCErrGrp_vmerr | 11,
    MCErr_missing_array = MCErrGrp_vmerr | 12,
    MCErr_missing_field = MCErrGrp_vmerr | 13,
    MCErr_missing_method = MCErrGrp_vmerr | 14,
    MCErr_method_not_found = MCErrGrp_vmerr | 15,
    MCErr_unknown = MCErrGrp_vmerr | 16,

    MCErr_no_base_FD_file = MCErrGrp_init | MCErrGrp_cload | 9,

    MCErr_nomem_alloc_globals = MCErrGrp_init | MCErrGrp_nomem | 3,
    MCErr_nomem_alloc_objtable = MCErrGrp_init | MCErrGrp_vm_nomem | 5,
    MCErr_nomem_alloc_java_heap = MCErrGrp_nomem | 6,
    MCErr_nomem_static_buffer = MCErrGrp_vm_nomem | 7,
    MCErr_nomem_static_bitmap = MCErrGrp_vm_nomem | 8,
    MCErr_nomem_alloc_thread_heap = MCErrGrp_nomem | 9,
    MCErr_nomem_alloc_java_thread = MCErrGrp_java_nomem | 10,
    MCErr_nomem_alloc_nomem_obj = MCErrGrp_init | MCErrGrp_java_nomem | 11,
    MCErr_nomem_first_ram_header = MCErrGrp_init | MCErrGrp_vm_nomem | 12,
    MCErr_nomem_fd_buffers = MCErrGrp_init | MCErrGrp_nomem | 13,
    MCErr_nomem_class_list = MCErrGrp_init | MCErrGrp_nomem | 14,
    MCErr_nomem_clinit_list = MCErrGrp_nomem | 15,
    MCErr_nomem_thread_info = MCErrGrp_init | MCErrGrp_vm_nomem | 16,
    MCErr_nomem_monitor_info = MCErrGrp_init | MCErrGrp_vm_nomem | 17,
    MCErr_nomem_ccache = MCErrGrp_init | MCErrGrp_vm_nomem | 18,
    MCErr_nomem_ldc_cache = MCErrGrp_vm_nomem | 20,
    MCErr_nomem_alloc_mark_stack = MCErrGrp_init | MCErrGrp_vm_nomem | 21,
    MCErr_nomem_natv_idx_map = MCErrGrp_nomem | 22,
    MCErr_nomem_incr_ram_header = MCErrGrp_init | MCErrGrp_vm_nomem | 23,
    MCErr_nomem_java_out_of_mem = MCErrGrp_java_nomem | 25,
    MCErr_nomem_out_of_objects = MCErrGrp_java_nomem | 26,
    MCErr_nomem_out_of_threads = MCErrGrp_java_nomem | 27,
#ifdef MCHAI_64K_CLASSES_SUPPORTED    
    MCErr_nomem_alloc_gctable = MCErrGrp_init | MCErrGrp_vm_nomem | 28,
#endif    
    MCErr_varparam_heap_size = MCErrGrp_init | MCErrGrp_config | 2,
    MCErr_varparam_objtable_size = MCErrGrp_init | MCErrGrp_config | 3,
    MCErr_varparam_max_frames = MCErrGrp_init | MCErrGrp_config | 4,
    MCErr_varparam_javastack_size = MCErrGrp_init | MCErrGrp_config | 5,
    MCErr_varparam_num_threads = MCErrGrp_init | MCErrGrp_config | 6,
    MCErr_varparam_num_monitors = MCErrGrp_init | MCErrGrp_config | 7,
    MCErr_varparam_mark_stack_depth = MCErrGrp_init | MCErrGrp_config | 8,
    MCErr_varparam_ccache_size = MCErrGrp_init | MCErrGrp_config | 9,
    MCErr_varparam_event_timer = MCErrGrp_init | MCErrGrp_config | 10,
    MCErr_varparam_evt_threads = MCErrGrp_init | MCErrGrp_config | 11,
    MCErr_exceed_max_threads = MCErrGrp_config | 12,

    /* Dynamic Class loading related errors */
    MCErr_exceed_max_dyn_fdr_limit = MCErrGrp_config | 13,
    MCErr_exceed_max_class_limit = MCErrGrp_config | 14,
    MCErr_not_incremental_fdr = MCErrGrp_config | 15,

    /* Dummy value so we don't have to worry about adding a , */
    MCErr_last_err
};
typedef enum MCError MCError;

/* NATIVE_FINALIZERS:
   Format of a callback function for use as a native code finalizer.
   A callback receives the JVM global context and the java-object reference for
   the object instance being garbage-collected. */

typedef u32 jobject;        /* Moved from below */

typedef void(*NATIVEFINALIZERFUNC)(void *globals,jobject obj);


struct _globals {
    Heap *java_heap;
#ifdef OFFSET_BASED_FREEZE
    u32 *object_table;
    u32 free_list;
#else
    u32 **object_table;
    u32 **free_list;
#endif
#ifdef MCHAI_64K_CLASSES_SUPPORTED
	u8 *gcTable;
#endif
    u32 free_slots;
    Mark_Entry *mark_stack;
    int event_counter;
    u16 threads_used;
    u16 event_mask;
        /* Fields to help implement exceptions */
    ObjRef nomem_exception;
    ObjRef thrown_exception;
    MCError vmerr_info;
    FDerr fderr_info;
    i32 exit_status;
    VM_Thread *ready_queue;
#ifdef MC_THREADING
    VM_Thread *timer_queue;
    VM_Thread *thread_info;
    VM_Monitor *monitor_info;
    u16 threads_running;
#else
    VM_Thread thread_info[1];
#endif

    u32 ccache_used;
    u16 *ccache;

    u16 clinit_used;
    u16 clinit_max;
    ClinitEntry *clinits;

    /* current dynamic state of the interpreter */
    /* corresponding info in topmost stack frame won't be up-to-date */
    StackFrame *curr_frame;
    i32 *Locals;
    i32 *Op_stack;
    FDMethod *methp;
    u8 *Jpc;
    u8 *first_jpc;

    /* native method index map (FD to VM) */
    u16 *natv_idx_map;

    /* platform specific stuff */
    u8  *archp;

    /* debugging support */
#ifdef VM_DEBUG
    u32 gc_counter;
#endif
#ifdef FEATURE_MCHAI_DEBUGGER
	u8 frame_pop;
	u8 method_entry;
	u8 method_exit;
	u8 field_access;
	u8 exception;
	u8 exception_catch;
	u8 user_defined_event;
	u8 thread_end;
	u8 thread_start;
	u8 class_load;
	u8 class_unload;
	u8 class_prepare;
	u8 vm_death;
	u8 vm_init;
#ifdef JDWP_USERMSG
	u8 usr_msglock;
	int usr_msglen;			/* SPA: lock & buffer for JDWP UserMsg support */
	u8 *usr_msg;
#endif
#endif

    FDGlobals fdg;
#if HEAP_STATS
    u32 gc_called;
    u32 gc_called_bytes;
    u32 gc_called_objtable;
    u32 bytes_collected;
    u32 objects_collected;
    u32 objects_allocated;
    u32 max_objtable;
#endif

    /* NATIVE_FINALIZERS:
       A native code finalizer callback, one entry per class type */
    NATIVEFINALIZERFUNC finalizeCallback[ CLS_MASK+1 ];

};
typedef struct _globals Globals;

/*
    Type declarations for use by native code
*/

#define MC_TRUE  1
#define MC_FALSE 0

typedef u8 jbyte;   /* JCW, NDS added */
typedef u8 jboolean;
typedef i16 jshort;
typedef u16 jchar;
typedef i32 jint;

typedef i64 jlong;

typedef u32 jclass;
typedef u32 jthrowable;
typedef u32 jstring;

typedef u32 jlongArray;
typedef FDMethod jmethod;
typedef u32 jbooleanArray;
typedef u32 jbyteArray;
typedef u32 jcharArray;
typedef u32 jshortArray;
typedef u32 jintArray;
typedef u32 jobjectArray;

typedef void (*NatvFunc)();
typedef i32 *(*StubFunc)(i32 *opstack, void *env, NatvFunc nmeth);
typedef struct _NatvCall {
    StubFunc stub_meth;
    NatvFunc native_meth;
} NatvCall;

/* FOR ERROR/EXCEPTION HANDLING */

typedef struct _JNI_THROWABLE
{
  jstring message;
  jshortArray trace;

}JNI_THROWABLE;

extern jobject signalExceptionEx(Globals * env, i16 excep_id);

/****************************************************************************************************************/

#ifdef FEATURE_DYNAMIC_CLASS_LOADING
/* this structure holds the information about the each new fdr loaded at run time */
typedef struct
    _FDR_METADATA
    {
        u16     fdr_handle;            /* Unique fdr handler for identification */
        u16     buffer_id;              /* index of fdr stored in gp->fdg list */
    } FDR_METADATA;

/* this structure holds the information about all new fdr's loaded at run time */
typedef struct
    _FDR_LOADED_CACHE_INFO
    {
        u8                  mem_allocated;                          /* is memory allocated for loading dynamic fdr's */
        i32                 no_of_fdrs;                             /* No of new fdr's loaded */
        FDR_METADATA        fdr_list[MAX_NUM_ALLOWED_DYN_FDRS];  /* Information about the new fdr's loaded */
    } FDR_LOADED_CACHE_INFO;

/* Illegal fdr handle value */
#define INVALID_FDR_HANDLE      (0)

#endif /* FEATURE_DYNAMIC_CLASS_LOADING */

/*
    Java Strings

    The normal implementation of Java strings uses a java.lang.String object
    which contains either an array of characters, or a length and an array of
    characters.  This means that any time you create a Java string object, you
    actually create 2 objects - a String object and an array object.  This
    is unnecessary, since Strings cannot change in length once created.
    So, we should somehow combine the length and character data all into one
    Java object.  Java as a language doesn't really give us a way to do this,
    but if we implement all String methods in native code, we can manipulate
    an all-in-one String object easily.  This will also make String handling
    code faster.

    Java string constants are stored in the FD file as a 2-byte length
    followed by UTF8 data.  The length will be used to expand the uft8 data
    into a Java character-like array.  Someday we may use a bit of the length
    to indicate that the string is in utf8 format.  But for now, expand to
    2-byte characters.  Unfortunately, for OS's that support only ascii,
    we need to collapse back down to 1-byte characters before printing a Java
    string, or just print it character by character (very slow).
    Maybe make it a build option whether or not we use 1-byte or 2-byte
    characters in strings.

 */

/*
    Macros to get string data in Native Code
*/

/*
IS_JSTRING_EMPTY is TRUE if the string has 0 length. "s" must not be NULL.
IS_JSTRING_NULL_OR_EMPTY is TRUE if the string is null or has 0 length
*/
#define IS_JSTRING_EMPTY(g, s) (GET_OBJPTR(g, s) == 0)
#define IS_JSTRING_NULL_OR_EMPTY(g, s) ((s) == 0 || GET_OBJPTR(g, s) == 0)
/*
JSTRING_LEN returns string length
JSTRING_CHARS returns pointer to string content
Both these functions accept string object handle and check for null and empty strings
*/
#define JSTRING_LEN(g, s)  (IS_JSTRING_NULL_OR_EMPTY(g,s)? 0 : *(u16 *)GET_OBJPTR(g, s))
#define JSTRING_CHARS(g, s) (IS_JSTRING_NULL_OR_EMPTY(g,s)? (jchar *)0 : (jchar *)((GET_OBJPTR(g, s)) + 2))

/*
JSTRINGP_LEN and JSTRINGP_CHARS are for internal use.
The caller must provide a valid string object pointer.
*/
#define JSTRINGP_LEN(string_objptr) (*(u16 *)(string_objptr))
#define JSTRINGP_CHARS(string_objptr) (jchar *)((string_objptr) + 2)

#define JARRAY_LEN(g, a) (*(u16 *)GET_OBJPTR(g, a))
#define JARRAY_BYTE_DATA(g, a) ((i8 *)(GET_OBJPTR(g, a) + 2))
#define JARRAY_BOOL_DATA(g, a) ((u8 *)(GET_OBJPTR(g, a) + 2))
#define JARRAY_CHAR_DATA(g, a) ((u16 *)(GET_OBJPTR(g, a) + 2))
#define JARRAY_SHORT_DATA(g, a) ((i16 *)(GET_OBJPTR(g, a) + 2))
#define JARRAY_INT_DATA(g, a) ((i32 *)(GET_OBJPTR(g, a) + 4))
#define JARRAY_OBJREF_DATA(g, a) ((ObjRef *)(GET_OBJPTR(g, a) + 4))

/*
 * Macros used to allow native or "simulated" implementations of 64-bit
 * math routines.  These routines should always be used by mchai source
 * files
 */

#ifdef USE_SIMULATED_LONG

/* Define the above constant in arch/platform.h, if your compiler does */
/* not support 64-bit long math. Also implement the I64_XXX routines */
/* given below, as macros or functions */

#else

#define I64_MAKE(lo, hi) ((i64)((u32)(lo) + ((u64)(hi) << 32)))
// TODO: discard the logical ands below ??
#define I64_HI(l) ((i32)(((u64)(l) >> 32) & 0x00000000FFFFFFFF))
#define I64_LO(l) ((i32)(((u64)(l)) & 0x00000000FFFFFFFF))
#define I64_ADD(a, b) ((a) + (b))
#define I64_SUB(a, b) ((a) - (b))
#define I64_MUL(a, b) ((a) * (b))
#define I64_DIV(a, b) ((a) / (b))
#define I64_REM(a, b) ((a) % (b))
#define I64_NEG(a) (-(a))

#define I64_SHL(a, b) ((a) << (b))
#define I64_USHR(a, b) ((i64)(((u64) (a)) >> (b)))
#define I64_AND(a, b) ((a) & (b))
#define I64_OR(a, b) ((a) | (b))
#define I64_XOR(a, b) ((a) ^ (b))
#define I64_SHR(a, b) ((a) >> (b))
#define I64_CMP(a, b) ((a) == (b) ? 0 : ((a) < (b)) ? -1 : 1)
#define I64_CMPZ(a) ((a) == (0) ? 0 : ((a) < (0)) ? -1 : 1)

#endif

MCError
initialize_memory(Globals **gpp);
MCError
initialize_params(Globals *gp);

MCError
initialize_classes(Globals *gp, void *class_data, char *main_class);
void
initialize_object_table(Globals *gp);
MCError
initialize_threads(Globals *gp);
MCError
initialize_class_cache(Globals *gp);
MCError
run_static_initializers(Globals *gp);
FDMethod *
find_meth_by_name(Globals *gp, ClassID clsid, u16 mname_id, u16 msig_id);
/* get_method_by_index created by Claus Behn */
FDMethod *
get_method_by_index(Globals *env, jobject obj, u16 method_index);
MCError
run_main_thread_init(Globals *gp);

#ifdef MC_THREADING

VM_Thread *
get_ready_thread(Globals *gp, VM_Thread *thr);
void
add_ready_thread(Globals *gp, VM_Thread *thr, int position);
void
add_timer_thread(Globals *gp, VM_Thread *thr);
int
check_timer_queue(Globals *gp, u32 sec, u32 usec);
void
thread_sleep(Globals *gp, u32 sec, u32 usec);
#endif
void
reset_thread(VM_Thread *thr);
int
thread_event_time(Globals *gp);
int
ensure_memory(Globals *gp, u16 words, u16 objects);

ObjRef
allocate_object(Globals *gp, ClassID cls, u32 size);
ObjRef
allocate_multidimarray(Globals *gp, ClassID cls, u8 num_dims, i32 *dim_sizes, i32 *neg_dim);
ObjRef
allocate_primarray(Globals *gp, i16 array_type, i32 length);
VM_Thread *
allocate_vm_thread(Globals *gp, ObjRef java_thr, MCError *err);
u8 *
push_frame(Globals *gp, FDMethod *methp, VM_Thread *thr, i32 *locals);
int
pop_frame(Globals *gp, VM_Thread *thr);
FDMethod *
find_meth_in_cls(Globals *gp, FDMethod *methp, u16 obj_cls);
int
is_instanceof(Globals *gp, ClassID src_cls, ClassID target_cls);
ObjRef
handle_exception(Globals *gp, VM_Thread *thr);
ObjRef
create_string_constant(Globals *gp, i32 length, u8 *utf8_data);
MCError
execute_bytes(Globals *gp, VM_Thread *thr);
void
dump_java_heap(Globals *gp);
u16
get_obj_size(Globals *gp, ObjRef obj);
u16
contains_references(Globals *gp, ClassID clsid, ObjRef obj,
                        int *is_array, Class **clspp);

void
run_finalizers(Globals *gp);
void
finalize(Globals *gp, ObjRef obj);
void
mark_object(Globals *gp, ObjRef obj);

void
mark_object_prefix(Globals *gp, ObjRef obj);
void
mark_gray_objects (Globals *gp);
void
mark_java_stack(Globals *gp, VM_Thread *thr);
void
mark(Globals *gp);
void
compact(Globals *gp);
void
collect_garbage(Globals *gp);

void release_memory(Globals *gp);
void
release_vm_thread(Globals *gp, VM_Thread *thr);
VM_Thread *
remove_thread(VM_Thread *thr, VM_Thread **phead);

Heap *
Heap_create(u32 size);
void *
Heap_allocate(Heap *h, u32 size);
void
Heap_destroy(Heap *hp);

/* signals an exception event */
void
signal_exception(Globals *, i16 exception_id, MCError info);

MCError
allocate_fd_runtime_structures(Globals *gp, u16 fd_buffer_id);

/* Routines to add & remove threads to a the various queues */
void append_to_monitor_q(Globals *, VM_Thread *, u8 *);
VM_Thread *remove_from_monitor_q(Globals *gp, u8 *plink);
VM_Thread *remove_notify_waiter_known(Globals*, VM_Monitor*, VM_Thread*);
VM_Thread *remove_queue(Globals*, VM_Thread*, VM_Thread**);

void monitor_notify(Globals *gp, jobject this_obj, u8 one_only);

#ifdef MC_THREADING
VM_Monitor *get_object_monitor(Globals *gp, u16 objid);
int acquire_monitor_lock(Globals *gp, VM_Monitor *mon, u8 count);
void release_monitor_lock(Globals *gp, VM_Monitor *mon, VM_Thread *thr);
void mark_monitor_objects(Globals *gp);
void
do_monitor_wait(Globals *gp, ObjRef obj, u32 sec, u32 usec);

#endif

ObjRef get_object_class(Globals *gp, ClassID clsid);

ObjRef createStringConstantFromANSI(Globals *gp, u16 len, u8 *data);

void call_method(Globals *gp, FDMethod *methp);

u16 *
allocate_string(Globals *gp, ObjRef obj, jint length);

MCError
resolve_natv_meths(Globals *gp, u16 fd_buffer_id);

ClassID
find_class(Globals *gp, u8 *name, u16 len);

int
is_superinterface(Globals *gp, Class *target_intfc, Class *cls);

i32
fetch_array_TOS(Globals *gp, i32 *opstack, void **parr_data, int offset);

i32 *
push_long(i32 *opstack, i64 l);
i32 *
pop_longs(i32 *opstack, i64 *pl1, i64 *pl2);

#ifdef NAME_TREES
void print_stack_trace(Globals *gp, ObjRef thrown);
#endif

MCError
add_fdbuf_to_clinit_list(Globals *gp, FDHeader *fdbuf, u16 extra);

int
handle_clinit(Globals *gp, VM_Thread *thr, u8 *orig_jpc, ClassID clsid);

#endif

/* NDS added functions */
void uChaiSetFinalizeCallback( void *glob, jobject instance, NATIVEFINALIZERFUNC func );
void uChaiRunFinalizersOnExit( Globals *gp );
i32 CallVoidMethod(FDMethod *methp, jobject o, unsigned long ref_flags, int num_params, ...);
ObjRef set_persistent_flag(Globals *gp, ObjRef o);
void clear_persistent_flag(Globals *gp, ObjRef o);
jstring Mchai_New_String(void *env, u8* Cstring, u32 length);
jstring Mchai_Allocate_String(void *env, jint stringLength);

/* CQ159309
   Method for printing objects in Java Heap for memory analysis - NishanthCV@nds.com */
void 
dump_live_java_objects_prefix(struct _globals *gp,char *strPrefixName,jobject obj);


#ifdef FEATURE_DYNAMIC_CLASS_LOADING

/* Process the new incremental fdr to load the classes */
MCError Mchai_LoadFDR(u8* fdr_file_data,u32 length,u16 *fdr_handle);

/* Unload the classes from the given incremental fdr */
MCError Mchai_UnloadFDR(i32 fdr_handle);

/* Adds the current class initialization state in mchai globals for the given fdr */
MCError add_dynamic_fdbuf_to_clinit_list(Globals *gp, FDHeader *fdbuf, u16 fdr_index);

/* Resets the all class initialization state with default values for the given fdr */
MCError remove_dynamic_fdbuf_clinit_list(Globals *gp, FDHeader* fd_buffer,u16 fdr_index);

/* Free the memory allocated for run time structure fileds from the given FDR */
MCError free_fd_runtime_structures(FDHeader *fdbuf);

/* Clears the dynamic fdr cache info: called during the Mchai exit */
void classLoader_cleanup(void);

#if defined(_WIN32) || defined(MHDK_STBS)

i32 get_MCP_HEAP_SIZE(void);

i32 get_OBJTABLE_SIZE(void);

i32 get_MCP_OBJTABLE_SIZE(void);
#endif /*defined(_WIN32) || defined(MHDK_STBS)*/

#endif /* FEATURE_DYNAMIC_CLASS_LOADING */
