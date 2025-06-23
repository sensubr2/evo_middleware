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

#include <setjmp.h>
jmp_buf gLongjmpBuf;        /* SteveCoul (NDS) We use a jump pair within the
                            main execute function, to allow us to abort
from inside the Vm and still perform cleanup */

#include "vm_defs.h"
#include "mchai.h"
#include "vm_profiling.h"

#include "nat.h"
#include "type.h"
#include "apitype.h"
#include "apirtc.h"
#include "nds_comm.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifdef FEATURE_MCHAI_DEBUGGER
#include "jni.h"
#include "jvmdi.h"
#include "jvmdebug.h"
#endif

#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "appmgr.h"
#include "com_nds.h"
#include "applog.h"
#include "startup.h"
#include "api_dvci.h"

#ifdef FEATURE_PERSIST_CRITICAL_ERROR
#include "diag_error_logging.h"
#endif

/* PROFILING --- Global variables --- START */
	PROFILING_COMMON_GLOBAL_VAR_DECL;
	PROFILING_OBJECT_GLOBAL_VAR_DECL;
	PROFILING_ON_DEMAND_GLOBAL_VAR_DECL;
	PROFILING_NATIVE_GLOBAL_VAR_DECL;
	PROFILING_JAVA_GLOBAL_VAR_DECL
/* PROFILING --- Global variables --- END */

#ifdef FEATURE_JAVA_REFLECTION
#include "mchai_reflect.h"
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_MCHAI_DBG(params)
#else
    #define EPGE_DBG(params)
#endif
#define MC_MAKEUNICODE( page, character )     (u16)( (((u8)page)<<8) | ((u8)character) )

/* JamesW (NDS) : This is the global context ptr established by mchai_execute. We need
to make it global for the new mchai_abort() routine which has no concept of the
global context. */
Globals *g_mchai_gp = NULL;
u32 markCount=0;

#ifdef MC_THREADING
/* Mala (NDS): This is the global variable is set to indicate whether the VM has exited because of event handling
It is reset when the Intrepreter is executed / when the alarm expires
*/
u8 g_exec_interrupted_for_ev_hndling = 0;
u8 g_event_being_handled = 0;
BOOLEAN g_app_event_queue_empty = FALSE;

#endif
u16 g_fd_buffer_id = 0;

#ifdef FEATURE_DYNAMIC_CLASS_LOADING
FDR_LOADED_CACHE_INFO f_fdr_cache_info;
static u16 fdr_handle_alloc = INVALID_FDR_HANDLE;

#define DYNFDR_CACHE_LIST      f_fdr_cache_info.fdr_list
#endif /* FEATURE_DYNAMIC_CLASS_LOADING */

/* CQ159309
   Changes for printing object list from Java Heap required for memory analysis */
static void logGCMarkingAsXML(const char *msg, ...);
#define WRITE_TO_XML_DUMP logGCMarkingAsXML

#ifdef WIN32
    #define XML_LOG_REDIRECT_TO_FILE 1
    extern char SimStartupDir[1024];
    extern BOOLEAN g_bEnableJavaHeapXmlDump;
    #define NFS_FODLER "\\"
#else
    #define NFS_FODLER "/mnt/LOGS/"
#endif

#if defined (XML_LOG_REDIRECT_TO_FILE)
static FILE *fileHandle = NULL;
static int fopenCount = 0;
#endif

static BOOLEAN doPrintGCMark = FALSE;
static int temp_Stack_Depth=MCP_MARK_STACK_DEPTH;

void print_thread_stack(Globals *gp, VM_Thread *thr);

#ifdef NAME_TREES
void printMethod(Globals *gp, FDMethod* meth);
void printMethods(Globals *gp, u16 obj_cls);
void printObject(Globals *gp, jobject obj);
void printFrame(Globals *gp, VM_Thread *thr, StackFrame *frame);
void printCallStack(Globals *gp, VM_Thread *thr);
#endif


#ifdef FEATURE_DYNAMIC_CLASS_LOADING

static MCError get_index_from_fdrhandle(i32 fdr_handle,u16 *fdr_index);

#endif /* FEATURE_DYNAMIC_CLASS_LOADING */

#define CALL_STACK_WARNING_DEPTH	(54)


#define READ16(var, src) (var = *(i8 *)(src)++, var = (var << 8) + *(src)++)
#define READ32(var, src) (var = *(i8 *)(src)++, var = (var << 8) + *(src)++, \
var = (var << 8) + *(src)++, var = (var << 8) + *(src)++)

#define MC_RESTORE_THREAD_CONTEXT(thr) \
    gp->curr_frame = &(thr->frame_stack[thr->top_frame]); \
    locals = (i32 *)&(thr->data_stack[gp->curr_frame->locals]); \
    opstack = (i32 *)&(thr->data_stack[gp->curr_frame->opstack]); \
    gp->methp = gp->curr_frame->methp; \
    gp->first_jpc = BYTECODES(gp->methp, CODE_HEADER(gp->methp)); \
jpc = gp->curr_frame->jpc


#define MC_SAVE_THREAD_CONTEXT(thr) \
    gp->curr_frame->opstack = (u16)(MCP_JAVASTACK_SIZE - \
    (PTR_DIFF(&(thr->data_stack[MCP_JAVASTACK_SIZE]), opstack))); \
gp->curr_frame->jpc = jpc

#define POP() *opstack++
#define TOS() *opstack
#define TOSN(n) *(opstack+n)
#define TOSN_P(n) (opstack+n)

#define TOS_REF() *(opstack + MCP_JAVASTACK_SIZE)
#define TOSN_REF(n) *(opstack+n+MCP_JAVASTACK_SIZE)

#define IS_REF(gp, a)  (*((a) + MCP_JAVASTACK_SIZE) == 1)

#define I64_PUSH(l) push_long(opstack, l)

/* To allow debugging */
/*
void SET_REF(Globals *gp, i32 *a) {
*((a) + MCP_JAVASTACK_SIZE) = 1;
}

  void CLEAR_REF(Globals *gp, i32 *a) {
  *((a) + MCP_JAVASTACK_SIZE) = 0;
  }
*/

#define THROW(id) gp->Op_stack = opstack; signal_exception (gp, id, (MCError)0); continue
#define THROW_VM(id, info) gp->Op_stack = opstack; \
signal_exception (gp, id, info); continue

#ifdef VM_DEBUG
#define DBG_MSG(params) EPGE_DBG(params)
#else
#define DBG_MSG(params)
#endif

#define MC_ENABLE_TRACE_VMERR       1
#define MC_ENABLE_TRACE_INVOKE      0
#define MC_ENABLE_TRACE_JPC         0
#define MC_ENABLE_TRACE_INST        0
#define MC_ENABLE_TRACE_FIELD       0
#define MC_ENABLE_TRACE_THREADS     0
#define MC_ENABLE_TRACE_MONITORS    0
#define MC_ENABLE_TRACE_GC          0
#define MC_ENABLE_TRACE_EXCEP       0
#define MC_ENABLE_TRACE_DUMP        0
#define MC_ENABLE_TRACE_CLASS_LOAD  0
#define MC_ENABLE_TRACE_EEVENT      0
#define MC_ENABLE_TRACE_CLINIT      0

#if MC_ENABLE_TRACE_VMERR
#define MC_TRACE_VMERR(params) EPGE_DBG(params)
#else
#define MC_TRACE_VMERR(params)
#endif

#if MC_ENABLE_TRACE_INVOKE >= 1
#define MC_TRACE_INVOKE(params) EPGE_DBG(params)
#if MC_ENABLE_TRACE_INVOKE >= 2
#define MC_TRACE_INVOKE_V(params) EPGE_DBG(params)
#else
#define MC_TRACE_INVOKE_V(params)
#endif
#else
#define MC_TRACE_INVOKE(params)
#define MC_TRACE_INVOKE_V(params)
#endif

#if MC_ENABLE_TRACE_INST
#define IN_DUMP
#if MC_ENABLE_TRACE_JPC == 0
#undef MC_ENABLE_TRACE_JPC
#define MC_ENABLE_TRACE_JPC 1
#endif
#endif

#if MC_ENABLE_TRACE_JPC
#define MC_TRACE_JPC(params)
#endif

#if MC_ENABLE_TRACE_FIELD
#define MC_TRACE_FIELD(params) EPGE_DBG(params)
#else
#define MC_TRACE_FIELD(params)
#endif

#if MC_ENABLE_TRACE_THREADS
#define MC_TRACE_THREADS(params) EPGE_DBG(params)
#else
#define MC_TRACE_THREADS(params)
#endif

#if MC_ENABLE_TRACE_MONITORS
#define MC_TRACE_MONITORS(params) EPGE_DBG(params)
#else
#define MC_TRACE_MONITORS(params)
#endif

#if MC_ENABLE_TRACE_GC
#define MC_TRACE_GC(params) EPGE_DBG(params)
#else
#define MC_TRACE_GC(params)
#endif

#if MC_ENABLE_TRACE_EXCEP
#define MC_TRACE_EXCEP(params) EPGE_DBG(params)
#else
#define MC_TRACE_EXCEP(params)
#endif

#if MC_ENABLE_TRACE_CLASS_LOAD
#define MC_TRACE_CLOAD(params) EPGE_DBG(params)
#else
#define MC_TRACE_CLOAD(params)
#endif

#if MC_ENABLE_TRACE_DUMP
#define MC_TRACE_DUMP(params)
#endif

#if MC_ENABLE_TRACE_CLINIT
#define MC_TRACE_CLINIT(params) EPGE_DBG(params)
#else
#define MC_TRACE_CLINIT(params)
#endif

/* JCW(NDS) Changed angle brackets to quotes for include and got rid of fdload from path */
#include "ops.h"

#ifdef MC_THREADING
/* monitor related stuff */

#define add_lock_waiter(gp, mon, thr)   \
append_to_monitor_q(gp, thr, &mon->lock_queue)
#define remove_lock_waiter(gp, mon)     \
remove_from_monitor_q(gp, &mon->lock_queue)
#define add_notify_waiter(gp, mon, thr) \
append_to_monitor_q(gp, thr, &mon->wait_queue)
#define remove_notify_waiter(gp, mon)       \
remove_from_monitor_q(gp, &mon->wait_queue)

#endif


#if MC_ENABLE_TRACE_INVOKE >= 1
/* If a developer has turned on the trace flag, then trace every method call and
ignore calls to Runtime.traceMethodCalls() */
static jboolean gEnableMethodTrace = 1;
#else
static jboolean gEnableMethodTrace = 0;
#endif

static BOOLEAN f_err_code = (BOOLEAN)OUT_OF_MEMORY;
static i16 f_MchaiErrorState = 0;
extern u8 tempStringBuffer[];

u16 getArrayElemType (Globals *gp, u16 clsid);
char *get_cls_name (Globals *gp, u16 clsid);
void mark_persistent_objects(Globals *gp);
void dump_live_java_objects_prefix(Globals* gp, char* prefix_name,jobject obj);
void mark_java_stack_prefix(Globals *gp, VM_Thread *thr);
void mark_prefix(Globals *gp , jobject obj);
void ClearMarking(Globals *gp);
void mark_persistent_objects_prefix(Globals *gp);



int mchai_start_profiling(char *);
int mchai_stop_profiling(void);

#ifdef __JAVA_PROFILE__
#include <sys/types.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

/*Profiler flag definitions*/
#define PROFILER_FLAG_FUNC 0x1
#define PROFILER_FLAG_MEM  0x2

struct func_info_s{
    unsigned int class_hash;
    unsigned int meth_hash;
    unsigned int sig_hash;
    unsigned int entry_time;
    unsigned int exit_time;
    short stack_frame;
};

struct mem_info_s{
    int owner_class_hash;
    int meth_hash;
    int class_hash;
    int instance_size;
    int reserved;
};

struct mchai_lib_meth_info_s{
    int profiler_flag;
    union{
        struct func_info_s func;
        struct mem_info_s  mem;
    }u;
};

static int j_socket_fd;
static struct sockaddr_in j_sa;

int mchai_start_profiling(char *server_ip){
    int rc = 0;
    printf("mchai_start_profiling called, server_ip = %s\n", server_ip);
    memset(&j_sa, 0, sizeof(j_sa));

    j_sa.sin_family = AF_INET;
    j_sa.sin_port = htons(5080);
    inet_aton(server_ip, &(j_sa.sin_addr));

    j_socket_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (j_socket_fd == -1) {
      printf("java_profiler: socket: allocation failed, errno = %d, (%s)\n", errno, strerror(errno));
    }
    rc = connect(j_socket_fd, (struct sockaddr *)&j_sa, sizeof(j_sa));
    if (rc != 0) {
       printf("java profiler: connect failed, errno = %d (%s)\n", errno, strerror(errno));
       close(j_socket_fd);
       j_socket_fd = -1;
       return -1;
    }
    else
    {
       printf("JAVA PROFILING GOT Connected !!\n");
    }
    gbProfilingEnabled = 1;
    printf("mchai_start_profiling: gbProfilingEnabled = %d\n", gbProfilingEnabled);
    return 0;
}

int mchai_stop_profiling(void){
    gbProfilingEnabled = 0;
    close(j_socket_fd);
    return 0;
}
#else /* __JAVA_PROFILE__ */
int mchai_start_profiling(char *str){
    return 0;
}

int mchai_stop_profiling(void){
    return 0;
}
#endif /* __JAVA_PROFILE__ */

#if defined(_WIN32) || defined(MHDK_STBS)

i32 get_MCP_HEAP_SIZE()
{
	return (HEAP_KBYTES*1024L);
}

i32 get_OBJTABLE_SIZE()
{
	return (MCP_HEAP_SIZE/16);
}

i32 get_MCP_OBJTABLE_SIZE()
{
	if(OBJTABLE_SIZE > MCP_OBJTABLE_SIZE_MAX)
	{
		return MCP_OBJTABLE_SIZE_MAX;
	}
	else
	{
		return OBJTABLE_SIZE;
	}
}

#endif /*defined(_WIN32) || defined(MHDK_STBS)*/

/* JCW (NDS) - handle backwards compatability - CQ10938 & CQ11088.
This version of the VM (2.3) can handle version 2.2 and 2.3 FDR files.
JCW (NDS) - added support for incremental FDR as of 2.4 */
static jboolean minorVersionOK (u16 minorVersionNumber)
{
    jboolean ret = 0;
    /* Version 2.4 FDR loader(VM) can handle 2.2, 2.3 & 2.4 FDR file formats */
    if ((minorVersionNumber == 2) || (minorVersionNumber == 3) ||
        (minorVersionNumber == 4) || (minorVersionNumber == 5) ||
        (minorVersionNumber == 6) || (minorVersionNumber == 7) ||
		(minorVersionNumber == 8) || (minorVersionNumber == 9) ||
		(minorVersionNumber == 10) || (minorVersionNumber == 11) ||
		(minorVersionNumber == 12) || (minorVersionNumber == 13) ||
		(minorVersionNumber == 14))
    {
        ret = 1;
    }
    return ret;
}

/* JamesW notes :
1. An array in the BASE may be of type in BASE
2. An array in the INC may be of type in BASE or in INC
*/
/* Return the "type" (class) of the array elements */
u16 getArrayElemType (Globals *gp, u16 clsid)
{
    u16 ret;
    if (clsid > gp->fdg.fd_buffers[0]->num_classes)
    {
        /* array is in inc FDR */
        u16 bufid = ((FDArray *)gp->fdg.classes[clsid])->fd_buffer_id;
        clsid = ((FDArray *)gp->fdg.classes[clsid])->elem_type;
        /* The class ID comes from the FDArray structure, rather than
        from the code, so the array's own fd_buffer_id flag is used
        rather than the g_fd_buffer_id, to determine whether it
        requires modification before using it as an index into the
        classes array.

          At time of writing, no cases have been found where bufid
          differs from g_fd_buffer_id; that would probably only ever
          be able to happen if the base FDR returned an array of
          interfaces or non-final classes.  It's thus possible that
          further work may be needed here if that happens in the
        future. */
        ret = GET_CLASSID_FROM_BUF(gp,clsid,bufid);
    }
    else
    {
    /* array is in base, therefore the class referenced by element
    type must also be in the base. In this case the class ID
        is correct so do not use the GET_CLASSID macro */
        ret = ((FDArray *)gp->fdg.classes[clsid])->elem_type;
    }
    return ret;
}

/* Return the "type" (class) of the array base */
u16 getArrayBaseType (Globals *gp, u16 clsid)
{
    u16 ret;
    if (clsid > gp->fdg.fd_buffers[0]->num_classes)
    {
        /* array is in inc FDR */
        u16 bufid = ((FDArray *)gp->fdg.classes[clsid])->fd_buffer_id;
        clsid = ((FDArray *)gp->fdg.classes[clsid])->base_type;
        /* The class ID comes from the FDArray structure, rather than
        from the code, so the array's own fd_buffer_id flag is used
        rather than the g_fd_buffer_id, to determine whether it
        requires modification before using it as an index into the
        classes array.

          At time of writing, no cases have been found where bufid
          differs from g_fd_buffer_id; that would probably only ever
          be able to happen if the base FDR returned an array of
          interfaces or non-final classes.  It's thus possible that
          further work may be needed here if that happens in the
        future. */
        ret = GET_CLASSID_FROM_BUF(gp,clsid,bufid);
    }
    else
    {
    /* array is in base, therefore the class referenced by base
    type must also be in the base. In this case the class ID
        is correct so do not use the GET_CLASSID macro */
        ret = ((FDArray *)gp->fdg.classes[clsid])->base_type;
    }
    return ret;
}

/* ***************************************************************************

  N A T I V E   M O D E   F I N A L I Z E R   S U P P O R T

    Steve Coul (NDS)

*************************************************************************** */

/**
* Preconfigure all finalizer callbacks for this context as NULL. A NULL reference
* indicates no callback for a given class type.
*
* @param   gp      Java global context pointer.
* @return  Nothing.
*/
static
void uChaiInitializeFinalizers( Globals *gp )
{
    int i;
    for ( i = 0; i <= CLS_MASK; i ++ )
    {
        gp->finalizeCallback[i] = NULL;
    }
}

/**
* Invoke any registered native code finalizer for a given object instance.
* If a finalizer callback has been registered for the class of object supplied
* it will be invoked with the object instance as a parameter.
*
* @param   glob        Java global context
* @param   instance    Instance reference of object being destroyed.
* @return  Nothing.
*/
static
void uChaiInvokeFinalizer( Globals *glob, jobject instance )
{
    NATIVEFINALIZERFUNC func = glob->finalizeCallback[ GET_OBJTYPE(instance) ];
    if ( func != NULL )
    {
        (*func)(glob,instance);
    }
}

/**
* Walk the java heap and attempt to invoke finalizers for every object left on
* the heap.
*
* @param   gp      Java global context.
* @return  Nothing.
*/
void uChaiRunFinalizersOnExit( Globals *gp )
{

    /* The code to perform a walk through the object heap is taken from compact() */
    /* The heap must be garbage collected BEFORE running this routine */

    u32 *data;
    u32 len;
    u32 offset;
    ObjRef obj_header;
    u16 obj_size;

    data = gp->java_heap->data;                     /* The object heap */
    offset = 0;                                     /* Current offset in walk through */
    len = gp->java_heap->next_free;                 /* End of used space (past last object) */

    while (offset < len)                            /* Walk defined heap objects */
    {
        obj_header = (ObjRef)*(data + offset);      /* Get header for current object */
        obj_size = get_obj_size(gp, obj_header);    /* Object size (offset to next object) */
        obj_size++;                                 /* ...plus the header itself */
        uChaiInvokeFinalizer( gp, obj_header );     /* Run any registered finalizer for this object class */
        offset += obj_size;                         /* and skip on to next */
    }
    /* Clear the list of finalizers to ensure that finalizers are only called once */
    uChaiInitializeFinalizers(gp);
}

/**
* Register a class finalizer callback for the class type of the given object instance.
*
* @param   glob        Java global context.
* @param   instance    Instance of an object for which class type to register.
* @param   func        Pointer to a finalizer callback function for this class.
* @return  Nothing.
*/
void uChaiSetFinalizeCallback( void *glob, jobject instance, NATIVEFINALIZERFUNC func )
{
    ((Globals*)glob)->finalizeCallback[ GET_OBJTYPE(instance) ] = func;
}

/* ************************************************************************ */

char *get_cls_name (Globals *gp, u16 clsid) {
#ifdef NAME_TREES
    return (char*) get_tree_node(gp->fdg.cls_tree, (u16)clsid);
#else
    return "";
#endif
}

/*
* Finds class id, given the fully qualified internal class or array name
* Returns -1 if unsuccessful
* If class loading is enabled, attempt to load the class now.
*/
ClassID
find_class(Globals *gp, u8 *name, u16 len)
{
    Class **clstab;
    u32 hash;
    i16 i;

    /* len may be zero if name is null terminated */
    if (!len) {
        while (name[len]) {
            len++;
        }
    } else {
    }

    hash = 0;
    while (len--) {
        hash = 131*hash + *name++;
    }

    clstab = gp->fdg.classes;
    for (i = 0; i < gp->fdg.num_classes; i++) {
        if (clstab[i] != NULL && clstab[i]->hash_id == hash) {
            return i;
        }
    }
    return INVALID_ID_U16;
}

#if HEAP_DEBUG
u32 heap_debug_skip = 0;
#endif

/*
* Create a new heap and return a pointer to it.  The heap will be able
* to hold the specified number of words.
*/
Heap *
Heap_create(u32 size)
{
    Heap *hp;
    u32 heap_size = sizeof(Heap);

#ifdef OFFSET_BASED_FREEZE
    hp = (Heap *)PDalloc(heap_size);

    if (!hp) {
        return 0;
    }
    hp->data = (u32 *)PDalloc(size << 2);
    if (!hp->data) {
        return 0;
    }
#else
    heap_size += (size << 2);
    hp = (Heap *)PDalloc(heap_size);

    if (!hp) {
        return 0;
    }
    hp->data = (u32 *)(hp + 1);

#endif /* OFFSET_BASED_FREEZE */

    hp->size = size;
    hp->next_free = 0;
#if HEAP_STATS
    hp->num_alloc = 0;
    hp->bytes_alloc = 0;
    hp->max_alloc = 0;
#endif

#if HEAP_DEBUG
    PDdebug_heap_init(hp);
#endif

    return hp;
}


/*
* Frees memory associated with heap
*/

void
Heap_destroy(Heap *hp)
{
#if HEAP_STATS
    if (hp) {
        EPGE_DBG(("Heap size                  = %10ld\n",
            (hp->size * sizeof(u32))));
        EPGE_DBG(("Heap total allocations     = %10ld\n", hp->num_alloc));
        EPGE_DBG(("Heap total bytes allocated = %10ld\n", hp->bytes_alloc));
        EPGE_DBG(("Heap max bytes allocated   = %10ld\n",
            (hp->max_alloc * sizeof(u32))));
    }
#endif

#if HEAP_DEBUG
    PDdebug_heap_cleanup(hp);
#endif

    if (hp) {

#ifdef OFFSET_BASED_FREEZE
        if (hp->data)
        {
            PDfree(hp->data);
        }
#endif
        PDfree(hp);
    }
}


/*
* Allocate memory from the specified heap.  The size is the number of
* 32-bit words to allocate.  All allocations are always done on 4-byte
* boundaries.
*/
void *
Heap_allocate(Heap *h, u32 size)
{
    u32 *ret;
    if (size == 0) {
        return 0;
    }
    if ((h->size - h->next_free) >= size) {
        ret = h->data + h->next_free;
        h->next_free += size;
#if HEAP_STATS
        h->num_alloc++;
        h->bytes_alloc += (size * sizeof(u32));
        if (h->next_free > h->max_alloc) {
            h->max_alloc = h->next_free;
        }
#endif
        return ret;
    }
    MC_TRACE_GC(("out of heap space, req =  %d, heap %p now %d/%d\n", size,
        h, h->next_free, h->size));
    return 0;
}

/*
The object table is initialized so that each entry points to the
next entry, making one large free list.  The last element in the free
list should point to null, indicating the end of the list.
The first entry in the table is reserved - no Java object is ever
stored there.
*/
void
initialize_object_table(Globals *gp)
{
    u32 i;
    u32 len = (int)MCP_OBJTABLE_SIZE;

#ifdef OFFSET_BASED_FREEZE
    u32 *table = gp->object_table;
    table[0] = 0;
    table[1] = 0;
    for (i = MCP_OBJTABLE_START_OFFSET; i < len; i++) {
        table[i] = i + 1;
    }
    table[i] = 0;
    gp->free_list = 2;
    gp->free_slots = (u32)len - MCP_OBJTABLE_START_OFFSET;

#else
    u32 **table = gp->object_table;
    table[0] = 0;
    for (i = 1; i < len; i++) {
        table[i] = (u32 *)&(table[i+1]);
    }
    table[i] = 0;
    gp->free_list = &(table[1]);
    gp->free_slots = (u32)len-1;

#endif /* OFFSET_BASED_FREEZE */

}


/*
This routine first allocates the single globals object used by all
other routines in MicroChai.  This globals object is passed around
everywhere, to avoid using any global variables.

  There are a few heaps that are used by MicroChai.  There is one global
  heap which is used for VM-related data structures.  Memory allocated
  from this heap is not released until the VM exits.  Therefore, it is
  very simple to allocate from the heap.

    If there is just one thread (ie. no threads supported), then the
    thread-specific data is also allocated from this global heap.  If threads
    are supported, then each thread gets its own (much smaller heap) to
    allocate thread-specific data.  When a thread is deleted, its entire
    heap is also deleted.  While the thread is running, any memory allocated
    from the thread-specific heap is not freed.

      There is one last heap allocated, which is the garbage-collected Java
      heap.  There is only one GC'ed heap, no matter how many threads are
      running.  Memory in this heap will only be used to allocate Java objects
      and arrays, and can be garbage collected if necessary.  All memory
      allocated in this heap has an entry in the object table which points
      to it.  Java object references always refer to the object table entry
      when using the memory, never directly to the heap.  This allows the
      heap to be compacted when GC runs.

*/
MCError
initialize_memory(Globals **gpp)
{
    Globals *gp;
    u32 java_heap_req;
    MCError status;

    *gpp = PDalloc(sizeof(**gpp));
    if (!*gpp) {
        return MCErr_nomem_alloc_globals;
    }
    gp = *gpp;
    PDmemset(gp, 0, sizeof(*gp));

    status = initialize_params(gp);
    if (status) {
        return status;
    }

    /* The last entry in the object table is never used */
    /* This last entry is always at the end of the list of free slots */
    /* This ensures that an object table entry is zero if and only if */
    /* it corresponds to a zero-length object (live or dead) */
#ifdef OFFSET_BASED_FREEZE
    gp->object_table = (u32 *)PDalloc((MCP_OBJTABLE_SIZE+1) * sizeof(u32));
#else
    gp->object_table = (u32 **)PDalloc((MCP_OBJTABLE_SIZE+1) * sizeof(u32 *));
#endif
    if (!gp->object_table) {
        return MCErr_nomem_alloc_objtable;
    }
#ifdef MCHAI_64K_CLASSES_SUPPORTED
	gp->gcTable = (u8 *)PDalloc(MCP_OBJTABLE_SIZE+1);
	if(!(gp->gcTable))
	{
		return MCErr_nomem_alloc_gctable;
	}
#endif
    gp->mark_stack = (Mark_Entry *)PDalloc(
        MCP_MARK_STACK_DEPTH * sizeof(Mark_Entry));
    if (gp->mark_stack == 0) {
        return MCErr_nomem_alloc_mark_stack;
    }

    initialize_object_table(gp);
    uChaiInitializeFinalizers( gp );        /* NATIVE_FINALIZERS: */

    java_heap_req = (u32)MCP_HEAP_SIZE;
    java_heap_req >>= 2;
    gp->java_heap = Heap_create(java_heap_req);
    if (!gp->java_heap) {
        return MCErr_nomem_alloc_java_heap;
    }
    gp->event_counter = 0;
    gp->event_mask = 0;
    gp->threads_used = 0;
    gp->nomem_exception = 0;
    gp->thrown_exception = 0;
    gp->vmerr_info = (MCError)0;
    gp->natv_idx_map = 0;

#ifdef MC_THREADING
    gp->threads_running = 0;
#endif

#ifdef VM_DEBUG
    gp->gc_counter = 0;
#endif
#ifdef FEATURE_MCHAI_DEBUGGER
	#ifdef JDWP_USERMSG
		gp->usr_msglock = 0;
	#endif
#endif

#if HEAP_STATS
    gp->gc_called = 0;
    gp->bytes_collected = 0;
    gp->objects_collected = 0;
    gp->objects_allocated = 0;
    gp->max_objtable = 0;
#endif

    status = initialize_class_cache(gp);
    if (status) {
        return status;
    }

    return MCErr_no_error;
}

/*
* Do some range checking on the supplied values as well, return errors
* if values exceed ranges.
*/
MCError
initialize_params(Globals *gp)
{
    /* error checking happens even if var params are not enabled, since */
    /* the user could have specified invalid values at build time */
    /* maybe error check default values in configure, instead of here? */

    if ((MCP_HEAP_SIZE < 0) || (MCP_HEAP_SIZE > MCP_HEAP_SIZE_MAX)) {
        return MCErr_varparam_heap_size;
    }
    if ((MCP_OBJTABLE_SIZE < 0) ||
        (MCP_OBJTABLE_SIZE > MCP_OBJTABLE_SIZE_MAX)) {
        return MCErr_varparam_objtable_size;
    }
    if ((MCP_MAX_FRAMES < 0) || (MCP_MAX_FRAMES > MCP_MAX_FRAMES_MAX)) {
        return MCErr_varparam_max_frames;
    }
    if ((MCP_JAVASTACK_SIZE < 0) ||
        (MCP_JAVASTACK_SIZE > MCP_JAVASTACK_SIZE_MAX)) {
        return MCErr_varparam_javastack_size;
    }
    if ((MCP_NUM_THREADS < 0) || (MCP_NUM_THREADS > MCP_NUM_THREADS_MAX)) {
        return MCErr_varparam_num_threads;
    }
    if ((MCP_NUM_MONITORS < 0) || (MCP_NUM_MONITORS > MCP_NUM_MONITORS_MAX)) {
        return MCErr_varparam_num_monitors;
    }
    if ((MCP_MARK_STACK_DEPTH < 0) ||
        (MCP_MARK_STACK_DEPTH > MCP_MARK_STACK_DEPTH_MAX)) {
        return MCErr_varparam_mark_stack_depth;
    }
    if ((MCP_CCACHE_SIZE < 0) || (MCP_CCACHE_SIZE > MCP_CCACHE_SIZE_MAX)) {
        return MCErr_varparam_ccache_size;
    }
    if ((MCP_EVENT_TIMER < 0) || (MCP_EVENT_TIMER > MCP_EVENT_TIMER_MAX)) {
        return MCErr_varparam_event_timer;
    }
    if ((MCP_EVT_THREADS < 0) || (MCP_EVT_THREADS > MCP_EVT_THREADS_MAX)) {
        return MCErr_varparam_evt_threads;
    }
    return MCErr_no_error;
}

/*
Releases all memory allocated by the VM
*/
void
release_memory(Globals *gp)
{
#ifdef MC_THREADING
    int i;
#endif

    loader_cleanup(&gp->fdg);

#ifdef FEATURE_DYNAMIC_CLASS_LOADING
    classLoader_cleanup();
#endif /* FEATURE_DYNAMIC_CLASS_LOADING */

    /* release thread specific memory */
    /* in single threaded case, this memory is allocated from the VM heap */

    /* SJC(NDS) The above comment is not quite right :-) The frame stack for task[0] still
    needs to be released in single threading */

#ifdef MC_THREADING
    if (gp->thread_info != 0) {
        for (i=0; i < gp->threads_used; i++) {
#if HEAP_STATS
            EPGE_DBG(("Thread Heap #%d\n", i));
#endif
            if (gp->thread_info[i].frame_stack) {
                PDfree(gp->thread_info[i].frame_stack);
            }
        }
    }
#else       /* In single threading, kill the stack SJC(NDS) */
    if ( gp->thread_info[0].frame_stack )
    {
        PDfree( gp->thread_info[0].frame_stack );
    }
#endif

    /* release everything else */
#if HEAP_STATS
    EPGE_DBG(("Java Heap\n"));
#endif
    Heap_destroy(gp->java_heap);
#if HEAP_STATS
    EPGE_DBG(("VM Heap\n"));
#endif
    if (gp->natv_idx_map) {
        PDfree(gp->natv_idx_map);
    }
    if (gp->clinits) {
        PDfree (gp->clinits);
    }
    if (gp->object_table) {
        PDfree(gp->object_table);
    }
    if (gp->mark_stack) {
        PDfree(gp->mark_stack);
    }
#ifdef MC_THREADING
    if (gp->thread_info) {
        PDfree(gp->thread_info);
    }
    if (gp->monitor_info) {
        PDfree(gp->monitor_info);
    }
#endif
    if (gp->ccache) {
        PDfree(gp->ccache);
    }

#ifdef MCHAI_64K_CLASSES_SUPPORTED
	if(gp->gcTable)
	{
		PDfree(gp->gcTable);
	}
#endif

#if HEAP_STATS
    EPGE_DBG(("Total times GC called      = %10ld\n", gp->gc_called));
    EPGE_DBG(("GC out of space trigger    = %10ld\n", gp->gc_called_bytes));
    EPGE_DBG(("GC out of objtable trigger = %10ld\n", gp->gc_called_objtable));
    EPGE_DBG(("Total bytes collected      = %10ld\n", gp->bytes_collected));
    EPGE_DBG(("Total objects allocated    = %10ld\n", gp->objects_allocated));
    EPGE_DBG(("Total objects collected    = %10ld\n", gp->objects_collected));
    EPGE_DBG(("Max objtable slots used    = %10ld/%ld\n", gp->max_objtable,
        MCP_OBJTABLE_SIZE));
#endif
    PDfree(gp);
}


/*
* Return 0 if we successfully allocated a thread
*/
VM_Thread *
allocate_vm_thread(Globals *gp, ObjRef java_thr, MCError *err)
{
    int i;
    VM_Thread *new_thr;

#ifdef MC_THREADING
    for (i = 0; i < gp->threads_used; i++) {
        if (gp->thread_info[i].java_obj == 0) {
            break;
        }
    }

    if (i == gp->threads_used) {
        if (i == MCP_NUM_THREADS) {
            *err = MCErr_exceed_max_threads;
            return 0;
        }
        ++gp->threads_used;
    }
    ++gp->threads_running;
#else
    i = 0;
#endif

    new_thr = &(gp->thread_info[i]);

#ifdef FEATURE_MCHAI_DEBUGGER
	new_thr->single_step = 0;
	new_thr->frame_pop = 0;
	new_thr->method_entry = 0;
	new_thr->method_exit = 0;
	new_thr->field_access = 0;
	new_thr->exception = 0;
	new_thr->exception_catch = 0;
	new_thr->user_defined_event = 0;
	new_thr->thread_end = 0;
	new_thr->class_load = 0;
	new_thr->class_prepare = 0;
#endif
    /* One call to PDalloc allocates all 3 thread stacks */
    /* Only one call to PDfree is required later */
    new_thr->frame_stack = PDalloc(
        (MCP_MAX_FRAMES * sizeof(StackFrame)) +
        ((MCP_JAVASTACK_SIZE * sizeof(u32)) * 2));

    if (!new_thr->frame_stack) {
        *err = MCErr_nomem_alloc_thread_heap;
        return 0;
    }

    new_thr->data_stack = (i32 *)(new_thr->frame_stack + MCP_MAX_FRAMES);

    new_thr->refs_stack = new_thr->data_stack + MCP_JAVASTACK_SIZE;

    new_thr->top_frame = -1;
    new_thr->clinit_frame = -1;
    new_thr->status = 0;

#ifdef MC_THREADING
    if (java_thr == 0) {
        new_thr->java_obj = allocate_object(gp, CLSID_THREAD, 0);
        if (!new_thr->java_obj) {
            *err = MCErr_nomem_alloc_java_thread;
            return 0;
        }
    } else {
        new_thr->java_obj = java_thr;
    }
    new_thr->next = 0;
    new_thr->wakeup_time_sec = 0;
    new_thr->wakeup_time_usec = 0;
    new_thr->counter = 0;

    new_thr->sync_methp = 0;
    new_thr->sync_monitor = MON_NULL;

    new_thr->monitor = MON_NULL;
    new_thr->mnext = THR_NULL;
    new_thr->locks_needed = 0;

    new_thr->clinit_waiters = 0;
#else
    (void)java_thr;
#endif

    return new_thr;
}

/*
* Marks thread unused & releases thread heap
*/
void
release_vm_thread(Globals *gp, VM_Thread *thr)
{
#ifdef MC_THREADING

    /* never release main thread */
    if(thr != gp->thread_info) {
        if (thr->frame_stack) {
            PDfree(thr->frame_stack);
        }
        thr->java_obj = 0;
        thr->frame_stack = 0;
        --gp->threads_running;
    }
#else
    (void)gp;
    (void)thr;
#endif
}


#ifdef MC_THREADING

/*
* Search the ready or timer queue for the specified thread.
* If found, remove it from the list and return it.  If not found on
* the ready_queue, return 0.
*/
VM_Thread *
remove_thread(VM_Thread *thr, VM_Thread **phead)
{
    while(*phead && *phead != thr)
        phead = &(*phead)->next;

    if(*phead) {
        *phead = thr->next;
        thr->next = 0;

        return thr;
    }

    return 0;
}


void append_to_monitor_q(Globals *gp, VM_Thread *thr, u8 *plink)
{
    while(*plink != THR_NULL)
        plink = &IDX2THR(gp, *plink)->mnext;

    *plink = THR2IDX(gp, thr);
    thr->mnext = THR_NULL;
}

VM_Thread *remove_from_monitor_q(Globals *gp, u8 *plink)
{
    VM_Thread *thr = 0;
    if(*plink != THR_NULL) {
        thr = IDX2THR(gp, *plink);
        *plink = thr->mnext;
        thr->mnext = THR_NULL;
    }

    return thr;
}


VM_Thread *remove_notify_waiter_known(Globals *gp, VM_Monitor *mon,
                                      VM_Thread *thr)
{
    u8 idx = THR2IDX(gp, thr);
    u8 *plink = &(mon->wait_queue);

    while(*plink != THR_NULL && *plink != idx)
        plink = &IDX2THR(gp, *plink)->mnext;

    if(*plink == THR_NULL) {
        PDabort("Internal error in remove_waiter_known()");
    }

    *plink = thr->mnext;
    thr->mnext = THR_NULL;

    return thr;
}


/*
* Gets the monitor associated with an object, allocating one if needed
* Currently this just does a linear scan
* Triggers exception & returns null, if none can be allocated
* NOTE: possible performance improvements? (eg. hashing)
*/
VM_Monitor *
get_object_monitor(Globals *gp, u16 objid)
{
    int i;
    VM_Monitor *free = 0;

    for(i=0; i < MCP_NUM_MONITORS; i++) {
        VM_Monitor *mon = IDX2MON(gp, i);

        if(mon->owner == THR_NULL &&
            mon->wait_queue == THR_NULL) {
            /* monitor is available */

            if(!free)
                free = mon;
        } else {
            if(mon->object_id == objid)
                return mon;
        }
    }

    if(!free) {
        signal_exception(gp, FD_errNO_MEMORY, 0);
        return 0;
    }

    free->object_id = objid;
    return free;
}


/*
* Try and acquire monitor for the current thread
* If successful, this function returns 0
* Otherwise it adds the thread is to the monitor's
* lock queue, triggers a reschedule event and
* returns -1
*/
int
acquire_monitor_lock(Globals *gp, VM_Monitor *mon, u8 count)
{
    VM_Thread *thr = gp->ready_queue;

    if(mon->owner == THR_NULL ||
        THR2IDX(gp, thr) == mon->owner) {
        mon->lock_count += count;
        mon->owner = THR2IDX(gp, thr);

        MC_TRACE_MONITORS(("Thread %d acquired monitor %d lock (count %d)\n",
            THR2IDX(gp, thr), MON2IDX(gp, mon), mon->lock_count));

        return 0;
    } else {
        gp->ready_queue = gp->ready_queue->next;

        thr->locks_needed = count;
        add_lock_waiter(gp, mon, thr);

        gp->event_mask |= MC_EVENT_RESCHEDULE;
        gp->event_counter = 0;

        MC_TRACE_MONITORS(("Thread %d blocking on monitor %d lock (count %d)\n",
            THR2IDX(gp, thr), MON2IDX(gp, mon), mon->lock_count));

        return -1;
    }
}

/*
* Releases monitor lock acquired by thread
* Thread is not assumed to be at the head of the ready queue
*/
void
release_monitor_lock(Globals *gp, VM_Monitor *mon, VM_Thread *thr)
{
    if(mon->owner != THR2IDX(gp, thr)) {
        signal_exception(gp, FD_errILLEGAL_MONITOR, 0);
        return;
    }

    MC_TRACE_MONITORS(("Thread %d released monitor %d lock (count %d)\n",
        THR2IDX(gp, thr), MON2IDX(gp, mon),
        mon->lock_count-1));

    if(--mon->lock_count == 0) {
        VM_Thread *new_owner = remove_lock_waiter(gp, mon);
        if(new_owner) {
            mon->owner = THR2IDX(gp, new_owner);
            mon->lock_count = new_owner->locks_needed;
            add_ready_thread(gp, new_owner,NORMAL);
            if(gp->ready_queue != thr) {
                gp->event_mask |= MC_EVENT_RESCHEDULE;
                gp->event_counter = 0;
            }

            MC_TRACE_MONITORS(("Thread %d acquired monitor %d lock (count %d)\n",
                THR2IDX(gp, new_owner), MON2IDX(gp, mon),
                mon->lock_count));

        } else
            mon->owner = THR_NULL;
    }
}


/*
* Does (possibly timed) wait on specified monitor
* Sec & usec specificy the time to wait in seconds & microseconds
* respectively. If both are zero, this is an indefinite (not timed)
* wait.
*/
void
do_monitor_wait(Globals *gp, ObjRef obj, u32 sec, u32 usec)
{
    VM_Thread *waiter = gp->ready_queue;
    VM_Monitor *mon = get_object_monitor(gp, GET_OBJID(obj));
    VM_Thread *new_owner;

    if(!mon) return;

    if(mon->owner != THR2IDX(gp, waiter)) {
        /* monitor no held by current thread */
        /* raise IllegalMonitorState exception */
        signal_exception(gp, FD_errILLEGAL_MONITOR, 0);
        return;
    }

    /* release the lock */
    waiter->locks_needed = mon->lock_count;

    /* Check to see if any other thread was waiting on the monitor */
    new_owner = remove_lock_waiter(gp, mon);
    if (new_owner) {
        mon->owner = THR2IDX(gp, new_owner);
        mon->lock_count = new_owner->locks_needed;
        add_ready_thread(gp, new_owner,NORMAL);

        MC_TRACE_MONITORS(("Thread %d acquired monitor %d lock (count %d)\n",
            THR2IDX(gp, new_owner), MON2IDX(gp, mon),
            mon->lock_count));
    } else {
        mon->lock_count = 0;
        mon->owner = THR_NULL;
    }


    /* remove current thread from ready list */
#ifdef VM_DEBUG
    if (remove_thread (waiter, &gp->ready_queue) != waiter) {
        PDabort ("Error removing thread in do_monitor_wait\n");
    }
#else
    remove_thread (waiter, &gp->ready_queue);
#endif

    add_notify_waiter(gp, mon, waiter);
    waiter->monitor = MON2IDX(gp, mon);

    if(sec != 0 || usec != 0) {
        PDget_curr_time(gp, &waiter->wakeup_time_sec, &waiter->wakeup_time_usec);
        waiter->wakeup_time_sec += sec;
        waiter->wakeup_time_usec += usec;
        if(waiter->wakeup_time_usec > 999999) {
            waiter->wakeup_time_usec -= 1000000;
            waiter->wakeup_time_sec++;
        }

        add_timer_thread(gp, waiter);
    }

    /* Need to reschedule */
    gp->event_mask |= MC_EVENT_RESCHEDULE;
    gp->event_counter = 0;
}


/*
* Thread sleep routine
*/
void
thread_sleep(Globals *gp, u32 sec, u32 usec)
{
    VM_Thread *sleeper = gp->ready_queue;

    PDget_curr_time(gp, &sleeper->wakeup_time_sec, &sleeper->wakeup_time_usec);

    sleeper->wakeup_time_sec += sec;
    sleeper->wakeup_time_usec += usec;
    if(sleeper->wakeup_time_usec > 999999) {
        sleeper->wakeup_time_usec -= 1000000;
        sleeper->wakeup_time_sec++;
    }

    MC_TRACE_THREADS(("Thread %d sleeping: for inteval: %ld:%ld, "
        "till : %ld:%ld\n",
        THR2IDX(gp, sleeper), sec, usec,
        sleeper->wakeup_time_sec, sleeper->wakeup_time_usec);
    gp->ready_queue = gp->ready_queue->next;
    add_timer_thread(gp, sleeper));

    /* Need to reschedule */
    gp->event_mask |= MC_EVENT_RESCHEDULE;
    gp->event_counter = 0;
}

#endif      /* MC_THREADING */


ObjRef
get_object_class(Globals *gp, ClassID clsid)
{
    ObjRef class_obj=0;
    u32 i, free;
	i32 *local_pointer = NULL;

    for (i=0, free=gp->ccache_used; i<gp->ccache_used; i++) {
        u16 slot = gp->ccache[i];

        if (slot) {
#ifdef OFFSET_BASED_FREEZE
            if (*((i32 *) (gp->java_heap->data + gp->object_table[slot])) == (i32)clsid) {
#else
            if (*((i32 *) gp->object_table[slot]) == (i32)clsid) {
#endif
                /* cast required, since int may be 16-bit */
                /* Class found in cache */
                return (((u32) CLSID_CLASS) << 16) | slot;
            }
        } else {
            if (free == MCP_CCACHE_SIZE) {
                free = i;
            }
        }
    }

    if (free == gp->ccache_used) {
        if (gp->ccache_used == MCP_CCACHE_SIZE) {
            /* out of cache space - caller should try a GC */
            return 0;
        }
        gp->ccache_used++;
    }

    /* allocate class instance */
    class_obj = allocate_object(gp, CLSID_CLASS, 0);
    if (class_obj) {
        /* insert class into cache */
        gp->ccache[free] = GET_OBJID(class_obj);
		if((local_pointer = (i32 *)GET_OBJPTR(gp, class_obj)) != NULL)
		{
			local_pointer[0] = (i32)clsid;
		}
    }

    return class_obj;
}

static u32 GetMethodSigHashFromNameID (u16 msig_id) {
	u32 sig_hash = msig_id;

    /* Method sig id to sig hash */
    switch (msig_id) {
        case METHSIG_VOID:
            sig_hash = METHSIG_HASH_VOID;
            break;
        case METHSIG_STRING_ARR:
            sig_hash = METHSIG_HASH_STRING_ARR;
            break;
        case METHSIG_STRING:
            sig_hash = METHSIG_HASH_STRING;
            break;
        case NUM_METHSIG:
            sig_hash = NUM_METHSIG_HASH;
            break;
    }

	return sig_hash;
}

static u32 GetMethodNameHashFromNameID (u16 mname_id) {
    u32 name_hash = mname_id;

    /* Method name id to name hash */
    switch (mname_id) {
        case METHNAME_CLINIT:
            name_hash = METHNAME_HASH_CLINIT;
            break;
        case METHNAME_INIT:
            name_hash = METHNAME_HASH_INIT;
            break;
        case METHNAME_MAIN:
            name_hash = METHNAME_HASH_MAIN;
            break;
        case METHNAME_RUN_STUB:
            name_hash = METHNAME_HASH_RUN_STUB;
            break;
        case METHNAME_FINALIZE:
            name_hash = METHNAME_HASH_FINALIZE;
            break;
        case NUM_METHNAME:
            break;
    }

	return name_hash;
}

FDMethod *
find_meth_by_name(Globals *gp, ClassID clsid, u16 mname_id, u16 msig_id)
{
    Class *clsp;
    FDMethod *meths;
    int i;
    u16 len;

    clsp = GET_CLASS(gp, clsid);

    meths = get_method(GET_CLSP_FDBUF(gp, clsp), clsp->first_method_index);
    len = clsp->num_methods;

    if (gFdrMinorVersion <= 3)
    {
        for (i = 0; i < len; i++)
        {
            if ((meths->meth_prop.name_id.name == mname_id) && (meths->meth_prop.name_id.sig == msig_id)) {
                return meths;
            }
            meths = (FDMethod *)((u8 *)meths + SIZEOF_2_3_FDMETHOD);
        }
    }
    else
    {
		u32 name_hash = GetMethodNameHashFromNameID(mname_id);
		u32 sig_hash = GetMethodSigHashFromNameID(msig_id);

        for (i = 0; i < len; i++, meths++)
        {
            if ((meths->name_hash == name_hash) && (meths->sig_hash == sig_hash))
            {
                return meths;
            }
        }
    }
    return NULL;
}
#ifdef FEATURE_MCHAI_DEBUGGER
FDMethod *
get_method_by_index(Globals *env, jobject obj, u16 index)
{
	Class* pObj = GET_CLASS((Globals *)env, GET_OBJTYPE(obj));
    FDMethod *meth;

	meth = get_method(GET_CLSP_FDBUF((Globals *)env, pObj), pObj->first_method_index);

	if (gFdrMinorVersion <= 3)
	/* CQ70017 Pointer Alignment issue
	 * the following cast is safe, as long as the first argument to the macro is a valid pointer
	 * to an mchai structure, such as FDCLASS,FDMethod
	 */
		return (FDMethod *)((u8 *)meth + index * SIZEOF_2_3_FDMETHOD);
	else
		return meth + index;
}
#endif
/*
* For each FD buffer loaded, create a runtime area to hold the class
* static variables for that buffer.   Also allocate a cache to hold
* any string constants loaded by ldc instructions, and resolve any
* references to native references.
*/
MCError
allocate_fd_runtime_structures(Globals *gp, u16 fd_buffer_id)
{
    FDHeader *fdbuf;
    u16 buffer_size;
    u16 bitmap_size;
    u32 i;
    MCError err = MCErr_no_error;

    fdbuf = gp->fdg.fd_buffers[fd_buffer_id];

    /* Need to allocate space for all static variables in the FD buffer */
    buffer_size = fdbuf->static_field_size;
    if (buffer_size > 0) {
        fdbuf->static_buffer = (i32 *)PDalloc((u32)buffer_size * sizeof(i32));
        if (fdbuf->static_buffer == NULL) {
            return MCErr_nomem_static_buffer;
        }
        for (i = 0; i < buffer_size; i++) {
            fdbuf->static_buffer[i] = 0;
        }
        /* Allocate bitmap large enough to hold one bit per word */
        /* in the static buffer.  Assume that each "word" can hold */
        /* 32 bits */
        bitmap_size = ((buffer_size + 31) & ~31) >> 5;
        fdbuf->static_bitmap = (u32 *)PDalloc((u32)bitmap_size * sizeof(u32));
        if (fdbuf->static_bitmap == NULL) {
            return MCErr_nomem_static_bitmap;
        }
        for (i = 0; i < bitmap_size; i++) {
            fdbuf->static_bitmap[i] = 0;
        }

    } else {
        fdbuf->static_buffer = NULL;
        fdbuf->static_bitmap = NULL;
    }
    if (fdbuf->num_constants > 0) {
        fdbuf->ldc_cache = (u32 *)PDalloc(fdbuf->num_constants * sizeof(u32));
        if (!fdbuf->ldc_cache) {
            return MCErr_nomem_ldc_cache;
        }
        for (i = 0; i < fdbuf->num_constants; i++) {
            fdbuf->ldc_cache[i] = 0;
        }
    }

    /* Only create a mapping table for the base FD buffer */
    if (fd_buffer_id == 0)
    {
        err = resolve_natv_meths(gp, fd_buffer_id);
    }

    return err;
}

/*
* For each FD buffer loaded into the VM, we must determine what classes
* in that buffer have a clinit method, and therefore may eventually
* require class initialization.  A global array for all classes with clinits
* is maintined, to keep the current initialization state of each class.
* This routine is called during VM startup, and during VM execution when
* a new FD buffer is loaded.
*/
MCError
add_fdbuf_to_clinit_list(Globals *gp, FDHeader *fdbuf, u16 extra)
{
    ClinitEntry *clinits;
    u16 i;
    u16 len;
    FDClass *clsp;

    if (gp->clinit_max < (gp->clinit_used + fdbuf->num_classes + extra)) {
        clinits = PDalloc(sizeof(ClinitEntry) *
           (u32)((u32)gp->clinit_used +(u32) fdbuf->num_classes + (u32)extra));
        if (!clinits) {
            return MCErr_nomem_clinit_list;
        }
        if (gp->clinit_used > 0) {
            PDmemcpy(clinits, gp->clinits,
                gp->clinit_used * sizeof(ClinitEntry));
        }
        if (gp->clinits) {
            PDfree(gp->clinits);
        }
        gp->clinits = clinits;
        gp->clinit_max += fdbuf->num_classes + extra;
    }

    len = gp->clinit_used + fdbuf->num_classes;
    clsp = CLASSES(fdbuf);
    clinits = gp->clinits;

    for (i = gp->clinit_used; i < len; i++) {
        clinits[i].thread_id = 0xFF;
        if (HAS_CLINIT(clsp) || NEEDS_CLINIT(clsp)) {
            clinits[i].init_status = CLINIT_NEEDED;
        } else if (IS_MISSING(clsp)) {
            clinits[i].init_status = CLINIT_ERROR;
        } else {
            clinits[i].init_status = CLINIT_DONE;
        }
        if (gFdrMinorVersion <= 3)
        {
            clsp = (FDClass *)((u8 *)clsp + SIZEOF_2_3_FDCLASS);
        }
        else
        {
            clsp++;
        }
    }
    gp->clinit_used += fdbuf->num_classes;

    return MCErr_no_error;
}

/*
* Load all class data into the VM.  There are a few different ways class
* data can be loaded into the VM:
*
* 1. A standalone FD file can be supplied
* 2. An incremental FD file can be supplied, which is used along with
*    built-in ROM classes
* 3. A class name can be supplied, which, if class loading is enabled,
*    will cause us to dynamically load in the application.  The class
*    name is looked up in existing FD files before class loading is
*    attempted, so that the main class is allowed to be in the base or
*    incrementatl FD file.
*
* Read or create the FreezeDry file containing the application,
* and save a pointer to it in the globals.
*
* NOTE: This routine expects that the FreezeDry class
* data is already in the appropriate endian format.
*/
MCError
initialize_classes(Globals *gp, void *class_data, char *main_class)
{
    FDHeader_FDR_File_Data *base_fd;
    FDHeader *ram_header;
    FDerr fderr = ERR_none;
    MCError vmerr = MCErr_no_error;
    FDHeader_FDR_File_Data *first_fdbuf;
    u16 extra_classes = 0;

    base_fd = (FDHeader_FDR_File_Data *)PDget_base_FD_file();

    if (base_fd != 0 && base_fd->magic != FD_MAGIC ) {
        return MCErr_base_FD_file_wrong_byte_order;
    }

    loader_init(&gp->fdg);

    if (base_fd != 0) {
        first_fdbuf = base_fd;
    } else if (class_data != 0) {
        first_fdbuf = (FDHeader *)class_data;
    } else {
        first_fdbuf = 0;
    }
    if ((base_fd != 0) && (class_data != 0)) {
        if (((FDHeader *)class_data)->base_crc == 0) {
            /* The class specified is not an incremental FD file */
            /* Ignore the base FD file and just run the supplied file */
            first_fdbuf = class_data;
            base_fd = 0;
        }
    }

    if (first_fdbuf != 0) {
        ram_header = (FDHeader *)PDalloc(sizeof(FDHeader));
        if (!ram_header) {
            return MCErr_nomem_first_ram_header;
        }
        convert_fdbuf_to_pointers((FDHeader_FDR_File_Data *)first_fdbuf, ram_header);
        if (ram_header->base_crc != 0) {
            return MCErr_no_base_FD_file;
        }
        if ((class_data != 0) && (base_fd != 0)) {
            extra_classes = ((FDHeader *)class_data)->num_classes;
        }
        fderr = init_base_classes(&gp->fdg, ram_header, extra_classes);
        if (fderr != ERR_none) {
            return (MCError)(MCErrGrp_init | MCErrGrp_cload | MCErrGrp_fderr | fderr);
        }
        /* JCW (NDS) - handle backwards compatability - CQ10938 & CQ11088.
        This version of the VM (2.3) can handle version 2.2 and 2.3 FDR files. */
        if (minorVersionOK(ram_header->minor_version)) {
            vmerr = add_fdbuf_to_clinit_list(gp, ram_header, extra_classes);
            if (vmerr != ERR_none) {
                return (MCError)(MCErrGrp_init | vmerr);
            }
        }

        if ((vmerr = allocate_fd_runtime_structures(gp, 0)) != ERR_none) {
            return (MCError)(MCErrGrp_init | vmerr);
        }
        MC_TRACE_CLOAD(("Base FD buffer 0x%p 0x%lx\n", ram_header, first_fdbuf));

        if ((class_data != 0) && (base_fd != 0)) {
            /* Only get into this block if this is an incremental FDR */
            ram_header = (FDHeader *)PDalloc(sizeof(FDHeader));
            if (!ram_header) {
                return MCErr_nomem_incr_ram_header;
            }
            convert_fdbuf_to_pointers((FDHeader_FDR_File_Data *)class_data, ram_header);
            if (add_fdbuf_to_list(&gp->fdg, ram_header) != ERR_none) {
                return MCErr_nomem_fd_buffers;
            }
            if (add_classes_to_list(&gp->fdg, ram_header) != ERR_none) {
                return MCErr_nomem_class_list;
            }
            /* JCW (NDS) - handle backwards compatability - CQ10938 & CQ11088.
            This version of the VM (2.3) can handle version 2.2 and 2.3 FDR files. */
            if (minorVersionOK(ram_header->minor_version)) {
                vmerr = add_fdbuf_to_clinit_list(gp, ram_header, 0);
                if (vmerr != ERR_none) {
                    return (MCError)(MCErrGrp_init | vmerr);
                }
            }
            fderr = update_name_trees_from_incremental(&gp->fdg, ram_header);
            if (fderr != ERR_none) {
                return (MCError)(MCErrGrp_init | MCErrGrp_cload | MCErrGrp_fderr | fderr);
            }
            /* Update the incremental FDR based on the current base FDR. The incremental may have
            been built against a different base, so all references to the base from the incremental
            need to be updated */

            fderr = build_base_fdr_class_lookup_table(&gp->fdg);
            fderr |= build_inc_fdr_class_lookup_tables(&gp->fdg, ram_header,LOOKUP_TABLE_INC);
            if(fderr != ERR_none) {
                EPGE_ERROR_DBG(("initialize_classes :: Build class lookup table failed"));
                return (MCError)(MCErrGrp_init | MCErrGrp_cload | MCErrGrp_fderr | fderr);
            }

/*CQ#246523 - kill the application if anything goes wrong while fixing the references from incremental fdr*/
           fderr = update_class_super_name(&gp->fdg, ram_header);
            if(fderr == ERR_none)
            {
            	fderr = update_method_owner_class(&gp->fdg, ram_header);
            	if(fderr == ERR_none)
            	{
            	    fderr = update_field_owner_class(&gp->fdg, ram_header);
            	    if(fderr == ERR_none)
            	    {
            	    	fderr = update_external_field_offsets(&gp->fdg, ram_header);
            	    	if(fderr == ERR_none)
            	    	{
            	    	     fderr = update_method_name(&gp->fdg, ram_header);
            	    	     if(fderr == ERR_none)
            	    	     {
            	    		  	fderr = update_external_code_offsets(&gp->fdg, ram_header);
            	    		  	if(fderr == ERR_none)
            	    		  	{
            	    		  		fderr = update_native_method_index(&gp->fdg, ram_header);
            	    		  		if(fderr != ERR_none)
            	    		  		{
            	    		  	      	FD_MSG(("update_native_method_index failed. return status [%d]", fderr));
            	    		  	      	return (MCError) fderr;
            	    		  		}
            	    		  	}
            	    		  	else
            	    		  	{
            	    		  		FD_MSG(("update_external_code_offsets failed. return status [%d]", fderr));
            	    		  		return (MCError) fderr;
            	    		  	}
            	    	     }
            	    	     else
            	    	     {
            	    		 	FD_MSG(("update_method_name failed. return status [%d]", fderr));
            	    		 	return (MCError) fderr;
            	    	     }
            	    	}
            	    	else
            	    	{
            	    	    FD_MSG(("update_external_field_offsets failed. return status [%d]", fderr));
            	    	    return (MCError) fderr;
            	    	}
            	    }
            	    else
            	    {
            	    	FD_MSG(("update_field_owner_class failed. return status [%d]", fderr));
            	    	return (MCError) fderr;
            	    }
            	}
            	else
            	{
		     		FD_MSG(("update_method_owner_class failed. return status [%d]", fderr));
		     		return (MCError) fderr;
            	}
            }
            else
            {
            	FD_MSG(("update_class_super_name failed. return status [%d]", fderr));
            	return (MCError) fderr;
            }


            MC_TRACE_CLOAD(("Incremental FD buffer 0x%p 0x%p\n", ram_header,
                class_data));

            if ((vmerr = allocate_fd_runtime_structures(gp, 1)) != ERR_none) {
                return (MCError)(MCErrGrp_init | vmerr);
            }
        }
    }
#ifdef FEATURE_JAVA_REFLECTION
	mchai_reflect_init_primitive_clsid(gp);
#endif /* FEATURE_JAVA_REFLECTION */

    return MCErr_no_error;
}

/*
* Called from mchai_init to set up the threading subsystem.  Called even
* if threads are disabled - in that case, we set up a single, main thread.
*/
MCError
initialize_threads(Globals *gp)
{
    MCError err;

#ifdef MC_THREADING

      /* CQ#182364 To Remove Compiler Warning regarding unused variable */

    VM_Thread *first_thr;
    int i;
    gp->thread_info = (VM_Thread *)PDalloc(MCP_NUM_THREADS * sizeof(VM_Thread));
    if (!gp->thread_info) {
        return MCErr_nomem_thread_info;
    }
    for (i = 0; i < MCP_NUM_THREADS; i++) {
        gp->thread_info[i].java_obj = 0;
        gp->thread_info[i].frame_stack = 0;
        gp->thread_info[i].data_stack = 0;
        gp->thread_info[i].refs_stack = 0;

        gp->thread_info[i].status = 0;

        gp->thread_info[i].sync_methp = 0;
        gp->thread_info[i].sync_monitor = MON_NULL;

        gp->thread_info[i].monitor = MON_NULL;
        gp->thread_info[i].mnext = THR_NULL;
        gp->thread_info[i].locks_needed = 0;
    /*Mala (NDS): Intialize the next */
     gp->thread_info[i].next = 0;
    }

    gp->monitor_info = (VM_Monitor *)PDalloc(
        MCP_NUM_MONITORS * sizeof(VM_Monitor));
    if (!gp->monitor_info) {
        return MCErr_nomem_monitor_info;
    }
    for (i=0; i < MCP_NUM_MONITORS; i++) {
        gp->monitor_info[i].lock_count = 0;
        gp->monitor_info[i].owner = THR_NULL;
        gp->monitor_info[i].wait_queue = THR_NULL;
        gp->monitor_info[i].lock_queue = THR_NULL;
    }

    err = MCErr_no_error;

    first_thr = allocate_vm_thread(gp, 0, &err);

    if (err != MCErr_no_error) {
        return err;
    }

    first_thr->priority = 5;
    gp->ready_queue = first_thr;
    gp->timer_queue = 0;
#else
    err = MCErr_no_error;

    allocate_vm_thread(gp, 0, &err);

    if (err != MCErr_no_error) {
        return err;
    }

    gp->ready_queue = &(gp->thread_info[0]);
#endif

    return MCErr_no_error;
}

/*
* This routine builds an array/cache to hold java/lang/Class instances
* at runtime.  To save memory, we only keep MCP_CCACHE_SIZE Class objects
* around at once.
*/
MCError
initialize_class_cache(Globals *gp)
{
    int i;
    gp->ccache_used = 0;
    gp->ccache = (u16 *)PDalloc(MCP_CCACHE_SIZE * sizeof(u16));
    if (!gp->ccache) {
        return MCErr_nomem_ccache;
    }
    for (i=0; i < MCP_CCACHE_SIZE; i++) {
        gp->ccache[i] = 0;
    }
    return MCErr_no_error;
}

/*
* Before we use the first Java thread object to run user code, we need
* to run the <init> method of the thread, to initialize thread variables.
* This is done only if threading is enabled.
*/
MCError
run_main_thread_init(Globals *gp)
{
#ifdef MC_THREADING
    FDMethod *init_methp;
    VM_Thread *thr = gp->thread_info;

    init_methp = find_meth_by_name(gp, CLSID_THREAD,
        METHNAME_INIT, METHSIG_VOID);

    if (init_methp == 0) {
        return MCErr_thread_init_not_found;
    }

    if (!push_frame(gp, init_methp, thr, 0)) {
        return MCErr_main_thread_init;
    }

    /* push thread ref */
    gp->thread_info->data_stack[MCP_JAVASTACK_SIZE - 1] = (i32)(thr->java_obj);
    gp->thread_info->refs_stack[MCP_JAVASTACK_SIZE - 1] = 1;

    gp->ready_queue = thr;
    return (execute_bytes(gp, thr) == MCErr_no_error) ?
MCErr_no_error : MCErr_main_thread_fail_init;
#else
    (void)gp;
    return MCErr_no_error;
#endif
}

/*
* Alternative entry points into MicroChai
*/

/*
* Initializes the VM.  It is either called directly from the platform-specific
* code, or is called from mchai_execute.  Global data structures are
* allocated, class data is loaded, and the threading system is
* initialized.
*
* class_data should point to either a standalone or
* incremental FD file, or be null.
*
* main_class should be name of the main class to load.  This class will
* be looked for first in any base or incremental FD files.  If it is
* not found, and class loading is enabled, the VM will attempt to load
* it dynamically.
*
* pstatus is the return value (a MCErr) from mchai_init.
*
* app_globals is an opaque data structure supplied by platform specific
* code, which is passed onto platform_init.
*
* params is another opaque data structure, which actually represent
* the variable parameter information for the VM.  It is just passed
* onto initialize_memory, which in turn passes it to initialize_params.
*
* If mchai_init is successful, it returns a non-null, valid, _globals
* structure.  If it fails for any reason, *pstatus will be non-null,
* and null is returned.
*/
struct _globals *
mchai_init(void *class_data, char *main_class, i32 *pstatus,
           void *app_globals)
{
    Globals *gp = 0;
    VM_Thread *thr;
    FDMethod *main_methp;
    ClassID main_cls = 0;

#ifdef FEATURE_MCHAI_DEBUGGER
	init_JDWP();
#endif

    EPGE_DBG(("mchai_init -> calling initialize_memory "));
    if ((*pstatus = initialize_memory(&gp)) != 0) {
        goto mchai_init_fail;
    }
#ifdef FEATURE_MCHAI_DEBUGGER
	gp->frame_pop = 1;
	gp->method_entry = 0;
	gp->method_exit = 0;
	gp->field_access = 1;
	gp->exception = 1;
	gp->exception_catch = 0;
	gp->user_defined_event = 1;
	gp->thread_end = 1;
	gp->thread_start = 1;
	gp->class_load = 1;
	gp->class_unload = 1;
	gp->class_prepare = 1;
	gp->vm_death = 1;
	gp->vm_init = 1;
#endif

    EPGE_DBG(("mchai_init -> calling initialize_classes "));
    if ((*pstatus = initialize_classes(gp, class_data, main_class)) != 0) {
        goto mchai_init_fail;
    }
    EPGE_DBG(("mchai_init -> calling allocate_object "));
    /* Need to create an OutOfMemoryError object here, just in case */
    gp->nomem_exception = allocate_object(gp, FD_errNO_MEMORY, 0);
    if (!gp->nomem_exception) {
        *pstatus = MCErr_nomem_alloc_nomem_obj;
        goto mchai_init_fail;
    }

    EPGE_DBG(("mchai_init -> calling initialize_threads "));
    if ((*pstatus = initialize_threads(gp)) != 0) {
        *pstatus |= MCErrGrp_init;
        goto mchai_init_fail;
    }
    EPGE_DBG(("mchai_init -> calling run_main_thread_init "));

    if ((*pstatus = run_main_thread_init(gp)) != 0) {
        goto mchai_init_fail;
    }

    thr = &(gp->thread_info[0]);

    /* reset the thread */
    thr->top_frame = -1;
    thr->clinit_frame = -1;

	PROFILING_INITIALIZE;

    if (gFdrMinorVersion >= 4)
    {
		if(gp->fdg.fd_buffers[0]->num_classes + gp->fdg.fd_buffers[1]->num_classes >= CLS_MASK)
		{
			EPGE_RAW_DBG((" Total classes beyond limit ! - BaseClasses (%d), IncrementalClasses (%d) \n", gp->fdg.fd_buffers[0]->num_classes, gp->fdg.fd_buffers[1]->num_classes ));
			goto mchai_init_fail;
		}
        if(gp->fdg.fd_buffers[0]->num_methods >= MAX_TREE_NODES)
        {
        	EPGE_RAW_DBG((" Number of methods in base fdr beyond limit : number of methods in base fdr (%d), Maximum number of methods supported in one fdr(%d)", gp->fdg.fd_buffers[0]->num_methods, MAX_TREE_NODES));
        	goto mchai_init_fail;
        }
        if(gp->fdg.fd_buffers[1]->num_methods >= MAX_TREE_NODES)
        {
        	EPGE_RAW_DBG((" Number of methods in application fdr beyond limit : number of methods in application fdr (%d), Maximum number of methods supported in one fdr(%d)", gp->fdg.fd_buffers[1]->num_methods, MAX_TREE_NODES));
        	goto mchai_init_fail;
        }
        if(gp->fdg.fd_buffers[0]->num_fields >= 0x7FFF)
        {
        	EPGE_RAW_DBG((" Number of fields in base fdr beyond limit : number of fields in base fdr (%d), Maximum number of fields supported in one fdr(%d)", gp->fdg.fd_buffers[0]->num_fields, 0x7FFF));
        	goto mchai_init_fail;
        }
        if(gp->fdg.fd_buffers[1]->num_fields >= 0x7FFF)
        {
        	EPGE_RAW_DBG((" Number of fields in application fdr beyond limit : number of fields in application fdr (%d), Maximum number of fields supported in one fdr(%d)", gp->fdg.fd_buffers[1]->num_fields, 0x7FFF));
        	goto mchai_init_fail;
        }
	}

    if (gFdrMinorVersion >= 4)
    {
        /* 2.4 version FDR has hash of main class, not ID */
        u16 i;
        for (i=0; i < gp->fdg.fd_buffers[0]->num_classes; i++)
        {
            if (gp->fdg.fd_buffers[gp->fdg.next_buffer_id-1]->main_class_hash ==
                gp->fdg.fd_buffers[0]->classes.clsp[i].hash_id)
            {
                main_cls = gp->fdg.fd_buffers[0]->classes.clsp[i].name;
                break;
            }
        }
        if (main_cls == 0)
        {
            for (i=0; i < gp->fdg.fd_buffers[1]->num_classes; i++)
            {
                if (gp->fdg.fd_buffers[gp->fdg.next_buffer_id-1]->main_class_hash ==
                    gp->fdg.fd_buffers[1]->classes.clsp[i].hash_id)
                {
                /* The name of the found class may well need mapping. Cannot use the GET_CLASSID
                macro here though as the g_fd_buffer_id variable is not set yet, use the guts
                    of the macro instead. Note : use [1] to index the incremental FDR mapping table*/
                    main_cls =(ClassID) gClassLookupTable[1][gp->fdg.fd_buffers[1]->classes.clsp[i].name];
                    break;
                }
            }
        }
    }
    else
    {
        /* <= 2.3 version FDR has ID of main class */
        main_cls = gp->fdg.fd_buffers[gp->fdg.next_buffer_id-1]->main_class;
    }

    EPGE_DBG(("mchai_init -> calling find_meth_by_name "));
    main_methp = find_meth_by_name(gp, main_cls,
        METHNAME_MAIN, METHSIG_STRING_ARR);

    if (main_methp == 0) {
        *pstatus = MCErr_mainmeth_not_found;
        goto mchai_init_fail;
    }
    EPGE_DBG(("mchai_init -> calling push_frame "));

    /* TODO: acquire lock here if main is synchronized */
    if(push_frame(gp, main_methp, thr, 0) == 0) {
        *pstatus = MCErrGrp_init | MCErr_frame_overflow;
        goto mchai_init_fail;
    }
	if (gFdrMinorVersion >= 4)
	{
		EPGE_RAW_DBG(("mchai_init -> BaseClasses[0]: %d,  IncClasses[1]: %d \n", gp->fdg.fd_buffers[0]->num_classes, gp->fdg.fd_buffers[1]->num_classes));
    	EPGE_RAW_DBG(("mchai_init -> BaseMethods[0]: %d,  IncMethods[1]: %d \n", gp->fdg.fd_buffers[0]->num_methods, gp->fdg.fd_buffers[1]->num_methods));
    	EPGE_RAW_DBG(("mchai_init -> BaseFields[0]: %d,  IncFields[1]: %d \n", gp->fdg.fd_buffers[0]->num_fields, gp->fdg.fd_buffers[1]->num_fields));
	}

#ifdef MC_THREADING
    gp->ready_queue = thr;
#endif

    return gp;

mchai_init_fail:
    if (gp) {
        mchai_cleanup(gp);
    }

    return 0;
}

/*
* Runs application
*/
i32
mchai_run(struct _globals *gp, i8 argc, u8 **argv)
{
    MCError retval;

#if GC_STRESS
    do_gc = 1;
#endif
    /* No argument support, just push null */
    gp->thread_info[0].data_stack [MCP_JAVASTACK_SIZE - 1] = 0;
    gp->thread_info[0].refs_stack [MCP_JAVASTACK_SIZE - 1] = 0;

    EPGE_DBG(("mchai_run -> calling execute_bytes "));
    retval = execute_bytes(gp, gp->ready_queue);
#ifdef MC_THREADING
    g_event_being_handled = 0;
#endif
    EPGE_DBG(("mchai_run -> returning retval = 0x%x ", retval));
    return (int)retval;
}

/*
* Cleansup MicroChai
*/
void
mchai_cleanup(struct _globals *gp)
{
    EPGE_DBG(("mchai_cleanup -> calling run_finalizers"));
#ifdef FEATURE_MCHAI_DEBUGGER
	if(gp->vm_death)
	{
		VMDeath();
	}
#endif
    run_finalizers(gp);
    EPGE_DBG(("mchai_cleanup -> calling release_memory"));
    release_memory(gp);
    f_err_code = (BOOLEAN)OUT_OF_MEMORY;/*ULive01147564*/
}

/* JamesW (NDS) added mchai_abort() routine. Purpose is just to set the exit event flag
in the global context. This flag is detected on the next instruction get by the VM loop
and will cause the VM to exit. This code is a copy of that in the native implementation
of the java.lang.Runtime.exit() method */
void mchai_abort(void)
{
    if (g_mchai_gp != NULL)
    {
        EPGE_DBG(("mchai_abort -> MC_EVENT_EXIT added to eventmask"));
        g_mchai_gp->event_mask |= MC_EVENT_EXIT;
        g_mchai_gp->event_counter = 0;
        g_mchai_gp->exit_status = 0;
    }
}

/*
* This is the main entry point into the MicroChai library.
* It should be called with a pointer to the class data in FreezeDry format.
*
* SteveCoul(NDS), we are using a setjmp/longjmp pair to allow the platform routine
* PDAbort(..) to trap within here, this allows us to run our finalizers before
* killing the java context.
*/
i32
mchai_execute(void *class_data, char *main_class, void * app_globals)
{
    i32 retval = MCErr_platform_init;
    int error;

    if ( setjmp(gLongjmpBuf) == 0 )
    {
        EPGE_DBG(("mchai_execute -> calling mchai_init "));


#ifdef __JAVA_PROFILE__
        gbProfilingEnabled = 0;
        EPGE_DBG(("mchai_execute: gbProfilingEnabled = %d\n", gbProfilingEnabled));
#endif
        g_mchai_gp = mchai_init(class_data, main_class, &retval, 0);
        if ( g_mchai_gp != NULL )
        {
#ifdef FEATURE_MCHAI_DEBUGGER
			if(g_mchai_gp->vm_init)
			{
				VMInit();
			}
#endif
            error = setjmp(gLongjmpBuf);
            if (error == 0)
            {
                EPGE_DBG(("mchai_execute -> calling mchai_run "));
                retval = mchai_run(g_mchai_gp, 0, NULL);

                /* CQ21147 WG : Check the return value in the same manner performed when
                invoking a Java event handler. This will allow us to shutdown the VM
                engine if System.exit() was called within the start() method or if
                some other unrecoverable error ocurred internally. */
                CheckCallVoidMethodReturn(retval);
            }
            else if (error == -1)
            {
                EPGE_DBG(("mchai_execute -> MCErr_unknown on calling setjmp"));
                retval = MCErr_unknown;
            }
        }
    }

    return retval;
}

#ifdef FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
/* Java EPG is not completely shutdown. Only the thread stack is released
 * All other data stored as backup to start the Java EPG for the next launch
 */
i32 mchai_freeze(Globals *gp)
{
    i32 pstatus = 0;
#ifdef MC_THREADING
    int i;
#endif

#ifdef MC_THREADING
    EPGE_DBG(("mchai_freeze -> freeing available frame_stacks "));
    if (gp->thread_info != 0) {
        for (i=0; i < gp->threads_used; i++) {
            if (gp->thread_info[i].frame_stack) {
                EPGE_DBG(("mchai_freeze -> freeing frame_stack = 0x%x", gp->thread_info ));
                PDfree(gp->thread_info[i].frame_stack);
                gp->thread_info[i].frame_stack = NULL;
            }
        }
    }
    EPGE_DBG(("mchai_freeze -> freeing thread_info = 0x%x", gp->thread_info ));
    if (gp->thread_info) {
        PDfree(gp->thread_info);
    }
    EPGE_DBG(("mchai_freeze -> freeing monitor_info = 0x%x", gp->monitor_info ));
    if (gp->monitor_info) {
        PDfree(gp->monitor_info);
    }
#else
    /* In single threading, kill the stack */
    if ( gp->thread_info[0].frame_stack )
    {
        PDfree( gp->thread_info[0].frame_stack );
        gp->thread_info[0].frame_stack = NULL;
    }
#endif

    return pstatus;
}

/*
* This is the main entry point into the MicroChai library for Java EPG
* using the stored (freezed) Java EPG data from second time launch onwards
*
*/
i32 mchai_unfreeze(Globals *gp)
{
    FDMethod *main_methp = NULL;
    ClassID main_cls = 0;
    i32 retval = MCErr_platform_init;
    VM_Thread *new_thr = NULL;

    EPGE_DBG(("mchai_unfreeze -> calling initialize_threads"));
    if ((retval = initialize_threads(gp)) != 0) {
        retval |= MCErrGrp_init;
        goto mchai_init_fail;
    }
    EPGE_DBG(("mchai_unfreeze -> calling run_main_thread_init"));

    if ((retval = run_main_thread_init(gp)) != 0) {
        goto mchai_init_fail;
    }

    /* Start with the main thread at index 0 */
    new_thr = &(gp->thread_info[0]);

    if (gFdrMinorVersion >= 4)
    {
        /* 2.4 version FDR has hash of main class, not ID */
        u16 i;
        for (i=0; i < gp->fdg.fd_buffers[0]->num_classes; i++)
        {
            if (gp->fdg.fd_buffers[gp->fdg.next_buffer_id-1]->main_class_hash ==
                gp->fdg.fd_buffers[0]->classes.clsp[i].hash_id)
            {
                main_cls = gp->fdg.fd_buffers[0]->classes.clsp[i].name;
                break;
            }
        }
        if (main_cls == 0)
        {
            for (i=0; i < gp->fdg.fd_buffers[1]->num_classes; i++)
            {
                if (gp->fdg.fd_buffers[gp->fdg.next_buffer_id-1]->main_class_hash ==
                    gp->fdg.fd_buffers[1]->classes.clsp[i].hash_id)
                {
                    /* The name of the found class may well need mapping. Cannot use the GET_CLASSID
                       macro here though as the g_fd_buffer_id variable is not set yet, use the guts
                       of the macro instead. Note : use [1] to index the incremental FDR mapping table*/
                    main_cls =(ClassID) gClassLookupTable[1][gp->fdg.fd_buffers[1]->classes.clsp[i].name];
                    break;
                }
            }
        }
    }
    else
    {
        /* <= 2.3 version FDR has ID of main class */
        main_cls = gp->fdg.fd_buffers[gp->fdg.next_buffer_id-1]->main_class;
    }

    EPGE_DBG(("mchai_unfreeze -> calling find_meth_by_name"));
    main_methp = find_meth_by_name(gp, main_cls,
        METHNAME_MAIN, METHSIG_STRING_ARR);

    if (main_methp == 0) {
        retval = MCErr_mainmeth_not_found;
        goto mchai_init_fail;
    }
    EPGE_DBG(("mchai_unfreeze -> calling push_frame"));

    if(push_frame(gp, main_methp, new_thr, 0) == 0) {
        retval = MCErrGrp_init | MCErr_frame_overflow;
        goto mchai_init_fail;
    }

    /*
     *  setjmp() is not used here since, any failure in VM Engine, PDabort()
     *  will be called which will cleanup the VM Engine and use the jump
     *  buffer to launch VM Engine again. So, setjmp() will be used before
     *  unfreezeing, since any failure will result in relaunch of VM Engine
     *  freshly as per the existing implementation.
     */
    EPGE_DBG(("mchai_unfreeze -> calling mchai_run"));
    retval = mchai_run(g_mchai_gp, 0, NULL);

    CheckCallVoidMethodReturn(retval);

    mchai_init_fail:
    return retval;
}
#endif /* FEATURE_EPG_FREEZE_ON_ITV_TRANSITION */


#ifdef MC_THREADING

/*
* Add a thread to the list of threads ready to run, sorted by priority.
* If there are other threads at the same priority as the new thread, the
* thread is added at the end of the list of threads at the same priority.
*/
void
add_ready_thread(Globals *gp, VM_Thread *thr, int position)
{
    VM_Thread *rq = gp->ready_queue;
    VM_Thread *prev_rq = NULL;
    BOOLEAN found = FALSE;

    if (thr == NULL) return;

    while (rq != NULL)
    {
        if (thr == rq)
        {
            found = TRUE;
            break;
        }
        prev_rq = rq;
        rq = rq->next;
    }

    if (!found)
    {
        rq = gp->ready_queue;
        if (position == NORMAL)
        {
    if (!rq || (thr->priority > rq->priority)) {
        thr->next = rq;
        gp->ready_queue = thr;
    } else {
        while (rq->next) {
            if (thr->priority > rq->next->priority) {
                break;
            }
            rq = rq->next;
        }
        thr->next = rq->next;
        rq->next = thr;
    }
        }
        else if (position == FRONT)
        {
            thr->next = gp->ready_queue;
            gp->ready_queue = thr;
        }
        MC_TRACE_THREADS(("Added thread %d to ready queue\n",
            THR2IDX(gp, thr)));
    }
    else
    {
        if (position == FRONT)
        {
            if (prev_rq != NULL )
            {
                /*rq cannot be null at this point*/
                prev_rq->next = rq->next;
                thr->next = gp->ready_queue;
                gp->ready_queue = thr;
            }
        }
        /* Mala (NDS): If found and the position is at Normal nothing to be done just return*/

    }
    MC_TRACE_THREADS(("Added thread %d to ready queue\n",
        THR2IDX(gp, thr)));
}

/*
* Add the supplied thread to the timer_queue in the globals object.
* Threads on this queue are sorted by when they need to wake up, with
* threads waking up sooner earlier in the list.
*/
void
add_timer_thread(Globals *gp, VM_Thread *thr)
{
    VM_Thread *tq = gp->timer_queue;
#ifdef MC_THREADING
    while (tq)
    {
        if (thr == tq)
        {
            MC_TRACE_THREADS(("Thread %d is in the ready queue as well as in timer_queue\n",
                    THR2IDX(gp, gp->ready_queue)));
            tq->wakeup_time_sec = thr->wakeup_time_sec;
            tq->wakeup_time_usec = thr->wakeup_time_usec;
            return;
        }
        tq = tq->next;
    }

    tq = gp->timer_queue;
#endif
    if (!tq || (thr->wakeup_time_sec < tq->wakeup_time_sec) ||
        (thr->wakeup_time_sec == tq->wakeup_time_sec &&
        thr->wakeup_time_usec < tq->wakeup_time_usec)) {
        thr->next = tq;
        gp->timer_queue = thr;
        MC_TRACE_THREADS(("Added thread %d to head of timer queue\n",
            THR2IDX(gp, thr)));
        return;
    }
    while (tq->next) {
        if ((thr->wakeup_time_sec < tq->next->wakeup_time_sec) ||
            (thr->wakeup_time_sec == tq->next->wakeup_time_sec &&
            thr->wakeup_time_usec < tq->next->wakeup_time_usec)) {
            break;
        }
        tq = tq->next;
    }
    MC_TRACE_THREADS(("Added thread %d to timer queue\n", THR2IDX(gp, thr)));
    thr->next = tq->next;
    tq->next = thr;
}

/*
* Check to see if any threads sitting on the timer queue have expired.
* Return 1 if we need to reschedule due to threads waking up, 0 if the
* ready_queue is unchanged.
*/
int
check_timer_queue(Globals *gp, u32 curr_sec, u32 curr_usec)
{
    VM_Thread *thr;
    VM_Thread *old_ready;

    old_ready = gp->ready_queue;
    while (((thr = gp->timer_queue) != 0) &&
        ((thr->wakeup_time_sec < curr_sec) ||
        (thr->wakeup_time_sec == curr_sec &&
        thr->wakeup_time_usec <= curr_usec))) {
        gp->timer_queue = gp->timer_queue->next;
        MC_TRACE_THREADS(("Thread %d woke up\n", THR2IDX(gp, thr)));

        thr->wakeup_time_sec = 0;
        thr->wakeup_time_usec = 0;

        if(thr->monitor != MON_NULL) {
            VM_Monitor *mon = gp->monitor_info + thr->monitor;

            /* timed wait on monitor comes to an end */
            /* remove it from monitor wait queue */
            remove_notify_waiter_known(gp, mon, thr);
            thr->monitor = MON_NULL;

            /* try and acquire monitor lock */
            if(mon->owner == THR_NULL) {
                MC_TRACE_MONITORS(("Thread %d acquired monitor %d lock"
                    " (count %d)\n", THR2IDX(gp, thr), MON2IDX(gp, mon),
                    thr->locks_needed));

                mon->owner = THR2IDX(gp, thr);
                mon->lock_count = thr->locks_needed;
                add_ready_thread(gp, thr,FRONT);
            } else {
                /* in use, wait till its released */
                MC_TRACE_MONITORS(("Thread %d blocking on monitor %d lock"
                    " (count %d)\n", THR2IDX(gp, thr), MON2IDX(gp, mon),
                    mon->lock_count));

                add_lock_waiter(gp, mon, thr);
            }
        }
        else
            /* sleep event */
            add_ready_thread(gp, thr,FRONT);
    }
    if (old_ready != gp->ready_queue) {
        /* We need to reschedule! */
        gp->event_mask |= MC_EVENT_RESCHEDULE;
        gp->event_counter = 0;
        return 1;
    } else {
        return 0;
    }
}
#endif


/*
* Routine that can be called by platform-specific code which has an
* event handler.  This routine indicates how long a native call to get
* the next event (or any other potentially blockin call) can take.
* -1 is returned if the call can block forever, because there is only
* one thread.  0 is returned if the call cannot block.  In the future,
* a positive value may be returned to indicate the number of milliseconds
* the call could block.  But, that part isn't implemented for now.
*/
int
thread_event_time(Globals *gp)
{
#ifdef MC_THREADING
    if ((gp->ready_queue && gp->ready_queue->next) ||
        gp->timer_queue)
        return 0;
#else
    (void)gp;
#endif

    return -1;
}

/*
* Called when a new Java method is being invoked.  Is not used when we
* are invoking a native method. This routine, if successful, returns a
* pointer to the first bytecode of the method being called.  If it is not
* successful (due to a frame stack or opstack overflow), 0 is returned.
*
* A new Java stack frame is allocated for the supplied thread.  A stack
* frame includes the method this frame is for, the current jpc as an index
* (always * initialized to 0), the start of the local variables, as an
* index, the current value of the operand stack, as an index, and
* the current refs mask, which is initialized to 0.
*
* The Java data stack grows from high memory to low memory.  The locals
* are allocated first, starting at the end of the Java data stack.
* The start of the opstack follows.  Since items are pushed on the Java
* stack by pre-decrementing, the opstack is initially set to the
* same value as the last local variable.  If the argument "locals" is
* non-0, than this indicates where the locals for the new stack frame
* should start - it is based on the value of the caller's operand
* stack, and the number of arguments being passed to the callee.
* For the very first frame, we don't have an existing frame, so locals
* is 0, and the locals are allocated at the end of the Java data stack.
*/
u8 *
push_frame(Globals *gp, FDMethod *methp, VM_Thread *thr, i32 *locals)
{
    Class *clsp;
    i16 top_frame;
	PROFILING_JAVA_VAR_DECL_PUSH;
#if defined VM_DEBUG && defined CONSISTENCY_CHECKS
    if (thr->top_frame >= 0) {
        if (((thr->frame_stack[thr->top_frame].locals -
            thr->frame_stack[thr->top_frame].opstack)+1) >
            (thr->frame_stack[thr->top_frame].methp->num_locals +
            thr->frame_stack[thr->top_frame].methp->max_stack)) {
            PDabort("BAD!  opstack set too large");
        }
    }
#endif
    top_frame = ++thr->top_frame;
    if (top_frame >= MCP_MAX_FRAMES) {
        EPGE_ERROR_DBG(("Frame stack overflow!!\n"));
        thr->top_frame--;
        gp->vmerr_info = MCErr_frame_overflow;
        return 0;
    }

	PROFILING_JAVA_CAPTURE_DATA_PUSH;

    g_fd_buffer_id = methp->fd_buffer_id;

    clsp = GET_CLASS(gp, methp->owner_cls);

    thr->frame_stack[top_frame].methp = methp;
    thr->frame_stack[top_frame].jpc = BYTECODES(methp, CODE_HEADER(methp));
    if (locals)
    {
        thr->frame_stack[top_frame].locals =
            (u16)(PTR_DIFF(locals, thr->data_stack));
    } else {
        /* first frame */
        thr->frame_stack[top_frame].locals =(u16) MCP_JAVASTACK_SIZE - 1;
    }
    thr->frame_stack[top_frame].opstack = (thr->frame_stack[top_frame].locals -
        methp->num_locals) + 1;
    /*ULive00761922 start*/
	if((thr->frame_stack[top_frame].opstack - methp->num_locals + methp->num_args) < 0)
	{
        EPGE_ERROR_DBG(("ref_stack overflow!!!!"));
        thr->top_frame--;
        gp->vmerr_info = MCErr_opstack_overflow;
        return 0;
	}
	/*ULive00761922 end*/
    PDmemset(thr->refs_stack+thr->frame_stack[top_frame].opstack,
        0, ((methp->num_locals - methp->num_args) * sizeof(i32)));

    if ((thr->frame_stack[top_frame].opstack - methp->max_stack) < 0) {
        /* overflow */
        EPGE_ERROR_DBG(("Operand stack overflow!!\n"));
        thr->top_frame--;
        gp->vmerr_info = MCErr_opstack_overflow;
        return 0;
    }
#ifdef MC_THREADING
    thr->frame_stack[top_frame].monitor = 0;
#endif

    thr->frame_stack[top_frame].fd_buffer = GET_CLSP_FDBUF(gp, clsp);

    MC_TRACE_INVOKE_V(("%*sPushing frame: meth = %d buf ID = %d buf = %p "
        "nargs = %d, nlocals = %d, maxstack = %d\n",
        top_frame, " ",
        (u16)(methp - METHODS(GET_CLSP_FDBUF(gp, clsp))),
        g_fd_buffer_id,
        thr->frame_stack[top_frame].fd_buffer,
        methp->num_args,
        methp->num_locals,
        methp->max_stack));
#if defined(NAME_TREES)
    if (gEnableMethodTrace)
    {
        if (gp->fdg.buf.data || gp->fdg.buf.base_data)
        {
            u8 *cls, *name, *sig;
            int i;
            char tmp[100];
            cls = get_tree_node_by_hash(gp->fdg.cls_tree, methp->owner_cls_hash);
            name = get_tree_node_by_hash(gp->fdg.fld_meth_tree, methp->name_hash);
            sig = get_tree_node_by_hash(gp->fdg.meth_sig_tree, methp->sig_hash);
            sprintf ((char*)tempStringBuffer, "%*sCalling %s.%s.%s (",
                thr->top_frame," ",
                cls, name, sig);
            if (gp->Op_stack != NULL)
            {
                if (methp->num_args > 0)
                {
                    for (i=methp->num_args-1; i >= 1; i--)
                    {
                        sprintf (tmp, "0x%ld,",gp->Op_stack[i]);
                        strcat ((char*)tempStringBuffer, tmp);
                    }
                    sprintf (tmp, "0x%ld",gp->Op_stack[i]);
                    strcat ((char*)tempStringBuffer, tmp);
                }
            }
            strcat ((char*)tempStringBuffer, ")\n");
#if MC_ENABLE_TRACE_INVOKE >= 1
            /* send to same place as all other VM debug */
            EPGE_DBG(((char*)tempStringBuffer));
#else
            /* Send to the log file */
            PDwrite_log_file((char*)tempStringBuffer);
#endif
        }
    }
#endif

#if (defined __JAVA_PROFILE__) || (defined JAVA_PROFILE)
    if (gbProfilingEnabled)
    {
        PDget_profiling_time (&thr->frame_stack[top_frame].enter_time_sec, &thr->frame_stack[top_frame].enter_time_usec);
    }
#endif

#ifdef ENABLE_JAVA_CALL_STACK_WARNING/*ULive00870360 */
#if (defined _DEBUG  || defined WIN32)

                if (top_frame == CALL_STACK_WARNING_DEPTH)
                {
		EPGE_DBG(("call stack depth crossing [%d] -> printing stack trace", CALL_STACK_WARNING_DEPTH));
		EPGE_DBG(("***********stack trace start***********"));
		#ifdef NAME_TREES
		print_thread_stack(gp, thr);
		#endif
		EPGE_DBG(("***********stack trace end***********"));
	}
#endif/* (defined _DEBUG  || defined WIN32) */
#endif /*ENABLE_JAVA_CALL_STACK_WARNING*/
    return thr->frame_stack[top_frame].jpc;
}

int
pop_frame(Globals *gp, VM_Thread *thr)
{

    /*
    CQ#182364 To Remove Compiler Warning regarding unused variable
    i32 *locals;
    i32 *opstack;
    */
	u8       is_methname_clinit = 0;
    FDMethod *methp;
#ifdef MC_THREADING
    VM_Thread *clinit_thr;
#endif
PROFILING_JAVA_VAR_DECL_POP;

    if (thr->top_frame < 0) {
        return 1;
    }

#ifdef MC_THREADING
    /* release held monitor if any */
    {
        VM_Monitor *monitor;
        if( (monitor = thr->frame_stack[thr->top_frame].monitor) )
            release_monitor_lock(gp, monitor, thr);
    }
#endif

    methp = thr->frame_stack[thr->top_frame].methp;

    if (gFdrMinorVersion <= 3) {
        is_methname_clinit = (methp->meth_prop.name_id.name == METHNAME_CLINIT);
    } else {
        is_methname_clinit = (methp->name_hash == METHNAME_HASH_CLINIT);
    }

    if (is_methname_clinit) {
        if (gp->thrown_exception != 0) {
            gp->clinits[methp->owner_cls].init_status = CLINIT_ERROR;
            MC_TRACE_CLINIT(("Class %s clinit failed initialization\n",
                get_cls_name(gp, methp->owner_cls)));
        } else {
            gp->clinits[methp->owner_cls].init_status = CLINIT_DONE;
            MC_TRACE_CLINIT(("Class %s is inited (frame popped)\n",
                get_cls_name(gp, methp->owner_cls)));
        }
        thr->clinit_frame = -1;
#ifdef MC_THREADING
        while (thr->clinit_waiters != 0) {
            /* wake everyone up for now */
            clinit_thr = thr->clinit_waiters;
            thr->clinit_waiters = thr->clinit_waiters->next;
            add_ready_thread(gp, clinit_thr,NORMAL);
        }
#endif
    }
#if (defined __JAVA_PROFILE__) || (defined JAVA_PROFILE)
    if (gbProfilingEnabled)
    {
#ifdef __JAVA_PROFILE__
        i32 time_sec = 0;
        i32 time_usec = 0;
        int rc = 0;

        struct mchai_lib_meth_info_s info;

        PDget_profiling_time(&time_sec, &time_usec);

	memset(&info, 0, sizeof(struct mchai_lib_meth_info_s));
        info.profiler_flag = PROFILER_FLAG_FUNC;
        info.u.func.class_hash = methp->owner_cls_hash;
        info.u.func.meth_hash  = methp->name_hash;
        info.u.func.sig_hash   = methp->sig_hash;
        info.u.func.entry_time = thr->frame_stack[thr->top_frame].enter_time_sec*1000000 +
            thr->frame_stack[thr->top_frame].enter_time_usec;
        info.u.func.exit_time  = time_sec*1000000 + time_usec;
        info.u.func.stack_frame = ((unsigned short)thr->top_frame);
        rc = sendto(j_socket_fd, (char *)&info, sizeof(info), 0, (struct sockaddr *)&j_sa, sizeof(j_sa));
        if(rc <= 0){
            printf("%s:%d sendto returned %d, errno = %d (%s)\n", __FUNCTION__, __LINE__,
            rc, errno, strerror(errno));
            mchai_stop_profiling();
        }
#else   /*When __JAVA_PROFILE__ is not defined, use the old one*/
        if (gp->fdg.buf.data || gp->fdg.buf.base_data) {
            u8 *cls, *name, *sig;
            i32 time_sec = 0;
            i32 time_usec = 0;
            PDget_profiling_time(&time_sec, &time_usec);

            time_sec -= thr->frame_stack[thr->top_frame].enter_time_sec;
            time_usec -= thr->frame_stack[thr->top_frame].enter_time_usec;
            if(time_usec < 0) {
                time_usec += 1000000;
                time_sec--;
            }
            PDmethod_called(
                ((cls =
                get_tree_node_by_hash(gp->fdg.cls_tree, methp->owner_cls_hash)) != 0) ?
cls : (u8 *)"x",
      ((name = get_tree_node_by_hash(gp->fdg.fld_meth_tree, methp->name_hash))
      != 0) ?  name : (u8 *)"x",
      ((sig = get_tree_node_by_hash(gp->fdg.meth_sig_tree, methp->sig_hash))
      != 0) ? sig : (u8 *)"x",
      time_sec, time_usec);
        }
#endif
    }
#endif /* JAVA_PROFILE */

	PROFILING_JAVA_CAPTURE_DATA_POP;

    if (thr->top_frame == thr->clinit_frame) {
        thr->clinit_frame = -1;
    }

    gp->curr_frame--;
    if(--thr->top_frame >= 0)
    {
        /* int nargs;*/

        MC_TRACE_INVOKE_V(("%*sPopping frame: meth = %d\n", thr->top_frame, " ",
            (u16)(gp->curr_frame[1].methp -
            METHODS(gp->curr_frame[1].fd_buffer))));

        /* restore interpreter context */
        /* nargs = gp->methp->num_args; */
        if (thr->top_frame > 0)
        {
            gp->methp = gp->curr_frame->methp;
        } else {
            gp->methp = gp->curr_frame->methp;
        }
        g_fd_buffer_id = gp->methp->fd_buffer_id;


        /* TODO: first_jpc may now be obsolete */
        gp->first_jpc = BYTECODES(gp->methp, CODE_HEADER(gp->methp));
        gp->Jpc = gp->curr_frame->jpc;
        /*
        CQ#182364 To Remove Compiler Warning regarding unused variable
        opstack = gp->Op_stack = gp->Locals + 1;
        locals = gp->Locals = (i32 *)&(thr->data_stack[gp->curr_frame->locals]);
        */
        gp->Op_stack = gp->Locals + 1;
        gp->Locals = (i32 *)&(thr->data_stack[gp->curr_frame->locals]);

#if MC_ENABLE_TRACE_INVOKE && defined(NAME_TREES)
        if (gp->fdg.buf.data || gp->fdg.buf.base_data) {
            u8 *cls, *name, *sig;
            FDMethod *methp = gp->methp;
            MC_TRACE_INVOKE_V(("%*sResuming %s.%s.%s at jpc %d\n",
                thr->top_frame, " ",
                ((cls =
                get_tree_node_by_hash(gp->fdg.cls_tree, methp->owner_cls_hash)) != 0) ?
cls : (u8 *)"x",
      ((name = get_tree_node_by_hash(gp->fdg.fld_meth_tree, methp->name_hash))
      != 0) ?  name : (u8 *)"x",
      ((sig = get_tree_node_by_hash(gp->fdg.meth_sig_tree, methp->sig_hash))
      != 0) ? sig : (u8 *)"x"));
        }
#endif
#ifdef FEATURE_MCHAI_DEBUGGER
		if(thr->method_exit)
		{
			MethodExit(gp->ready_queue, gp->methp);
		}
#endif
        return 0;
    } else {
        MC_TRACE_INVOKE_V(("Popping frame: meth = %d\n",
            (u16)(gp->curr_frame[1].methp -
            METHODS(gp->curr_frame[1].fd_buffer))));
    }
#ifdef FEATURE_MCHAI_DEBUGGER
	if(thr->method_exit)
	{
		MethodExit(gp->ready_queue, gp->methp);
	}
#endif
    return 1;
}

/*
* Routine used to search up a classes inheritance heirarchy, looking
* for a specific implementation of a method.  This is used during
* invokevirtual and invokeinterface when the class of the method being
* invoked does not match the class of the "this" object.
* Arguments: methp is the original method being called.  obj_cls is
* the type of the "this" object.
* Once the method is found, a pointer to it is returned.  This routine
* is never expected to fail for valid class files.
*/
FDMethod *
find_meth_in_cls(Globals *gp, FDMethod *methp, u16 obj_cls)
{
    FDMethod *meths;
    Class *clsp;
    u16 i;
    u16 len;
    ClassID start_cls = methp->owner_cls;
    u16 meth_name = methp->meth_prop.name_id.name;
    u16 meth_sig = methp->meth_prop.name_id.sig;
    int is_public = ((methp->flags & (ATT_PUBLIC|ATT_PROTECTED)) != 0);
    NameID start_pkg;


    clsp = GET_CLASS(gp, obj_cls);

    if (IS_ARRAY(clsp)) {
        /* the only virtual methods for arrays classes */
        /* are the ones in Object */
        obj_cls = CLSID_OBJECT;
        clsp = GET_CLASS(gp, obj_cls);
    }

    while (1) {
        meths = get_method(GET_CLSP_FDBUF(gp, clsp), clsp->first_method_index);
        len = clsp->num_methods;
        if (gFdrMinorVersion <= 3)
        {
            /* <= 2.3 FDR format does not have hash field for methods & fields */
            for (i = 0; i < len; i++) {
                if ((meths->meth_prop.name_id.name == meth_name) && (meths->meth_prop.name_id.sig == meth_sig)) {
                    if (is_public) {
                        return meths;
                    } else {
                        start_pkg = GET_CLASS(gp, start_cls)->package;
                        if (start_pkg == clsp->package) {
                            return meths;
                        }
                    }
                }
                meths = (FDMethod *)((u8 *)meths + SIZEOF_2_3_FDMETHOD);
            }
        }
        else
        {
            for (i = 0; i < len; i++, meths++) {
                if ((meths->name_hash == methp->name_hash) &&
                    (meths->sig_hash == methp->sig_hash))
                {
                    if (is_public) {
                        return meths;
                    } else {
                        start_pkg = GET_CLASS(gp, start_cls)->package;
                        if (start_pkg == clsp->package) {
                            return meths;
                        }
                    }
                }
            }
        }

        if (obj_cls == CLSID_OBJECT) {
            break;
        }

        obj_cls = (u16)clsp->super_name;
        clsp = GET_CLASS(gp, obj_cls);
        if (obj_cls == start_cls) {
            return methp;
        }
    }
    return 0;
}

typedef struct {
    Class *cls;
    u16 idx;
} Inst_Stack;


/*
* Checks if given target interface is a superinterface of given
* class/interface
* Returns 1 if true, 0 otherwise
* Given class/interface must be different from the target interface
* It is non-recursive and reuses the GC marking stack to traverse the
* interface inheritance hierarchy, starting from the given class or
* interface
*/
#define CHECK_INTERFACE
#ifdef CHECK_INTERFACE
int
is_superinterface(Globals *gp, Class *target_intfc, Class *cls)
{
    Class *sup_intfc=0;
    ClassID *intfs = 0;
    register Inst_Stack *sp;
    Inst_Stack *spnew;
    Inst_Stack *stack = (Inst_Stack*) gp->mark_stack;
    Inst_Stack *stack_max = (Inst_Stack *)
        &gp->mark_stack[MCP_MARK_STACK_DEPTH-1];

    sp = stack;
    sp->cls = cls;
    sp->idx = 0;

    while (1) {
        /* check out next direct superinterface */
        if (sp->cls->num_interfaces > 0) {
            /* sp->firstInterfcID is valid */
            /* The class ID comes from the FDClass structure, rather than
            from the code, so the class's own fd_buffer_id flag is used
            rather than the g_fd_buffer_id, to determine whether it
            requires modification before using it as an index into the
            classes array.

              This deals with the case where code from an incremental
              FDR tries to e.g. assign an object of a class from the
              base FDR to an array of one of its interfaces (also
              from the base FDR).  In this case, the base FDR's
              lookup needs to be used, even though the incremental is
            currently executing. */
            intfs = INTERFACES(GET_CLSP_FDBUF(gp, sp->cls)) +
                sp->cls->first_interface_index;
            for(
                sup_intfc = GET_CLASS(gp, GET_CLASSID_FROM_BUF(gp,intfs[sp->idx], sp->cls->fd_buffer_id));
            sp->idx < sp->cls->num_interfaces;
            sp->idx++, sup_intfc = GET_CLASS(gp, GET_CLASSID_FROM_BUF(gp,intfs[sp->idx], sp->cls->fd_buffer_id))
                ) {
                if (sup_intfc == target_intfc)
                    return 1;

                /* has superinterfaces? */
                if (sup_intfc->num_interfaces)
                    break;
            }
        }

        if (sp->idx < sp->cls->num_interfaces) {
            /* recurse */

            spnew = sp+1;
            if(spnew < stack_max) {
                spnew->cls = sup_intfc;
                spnew->idx = 0;

                sp->idx++;
                sp = spnew;
            } else {
                /* stack overflow */

                signal_exception(gp, FD_errVM_ERROR, MCErr_intf_stack);
                return 1;   /* causes quick error propagation */
            }
        } else {
            if(sp != stack) {
                sp--;
            } else
                /* stack empty */
                return 0;
        }
    }
}
#endif


/*
* Return 1 if src_cls can be cast to target_cls (ie. src_cls is an
* instance of target_cls).  Return 0 if src_cls cannot be converted
* to a target_cls.
* Does not handle the simple cases of the objects being the same type,
* or of the source object being null, or of the target object being
* java/lang/Object, since these are handled by code which calls this
* method (ie. the interpreter loop).
* Currently this routine doesn't handle the case where target_cls is
* an interface which is a superinterface of an interface directly
* implemented by a class.
*/
int
is_instanceof(Globals *gp, ClassID src_cls, ClassID target_cls)
{
    Class *target_clsp;
    Class *src_clsp;
    FDArray *s_arrp, *t_arrp;
#ifndef CHECK_INTERFACE
    int i;
    short *intfs;
    int n;
#endif

    target_clsp = GET_CLASS(gp,target_cls);
    src_clsp = GET_CLASS(gp,src_cls);

    if (IS_ARRAY(src_clsp)) {
        if (!IS_ARRAY(target_clsp)) {
            /* We already checked for Object, so any other Class */
            /* is not valid */
            return 0;
        }

        s_arrp = (FDArray *)src_clsp;
        t_arrp = (FDArray *)target_clsp;

        if(s_arrp->depth < t_arrp->depth)
            return 0;

        if(s_arrp->depth > t_arrp->depth)
            /* target base type must be Object */
            return !(IS_PRIM_ARRAY(t_arrp) ||
            (getArrayBaseType (gp, target_cls) == CLSID_OBJECT));
        /* arrays depths have to be identical now */

        if(IS_PRIM_ARRAY(s_arrp) || IS_PRIM_ARRAY(t_arrp))
            /* since we already know they are not the same */
            return 0;

        /* check for Object */
        if (t_arrp->base_type == CLSID_OBJECT)
            return 1;

        /* reduce it to the non-array case */
        /* JamesW : Incremental FDR support : The class ID is read from the code and may
        therefore require modification before using it as an index into the classes
        array */
        target_cls = getArrayBaseType(gp, target_cls);
        src_cls = getArrayBaseType(gp, src_cls);
    }


    /* normal class */
    if (IS_INTERFACE(target_clsp)) {
        /* source is normal class, target is interface */
        /* source must eventually implement target */

        /* if src_clsp is Object, bail out now, since Object */
        /* doesn't implement any interfaces */
#ifndef CHECK_INTERFACE
        while (src_clsp->super_name < INVALID_ID_U16 ) {
            n = src_clsp->num_interfaces;
            if (n > 0) {
            /* JamesW : the class ID's held in *intfs are read directly from the code stream and may therefore
                require translation for incremental FDR support. */
                intfs = INTERFACES(gp->fd_buffer) +
                    src_clsp->first_interface_index;

                for (i = 0; i < n; i++, intfs++) {
                    if (GET_CLASSID(gp,*intfs) == target_cls) {
                        return 1;
                    }
                }
            }
            src_clsp = GET_CLASS[src_clsp->super_name];
        }
#else

        if (IS_INTERFACE(src_clsp)) {
            /* interface to interface */
            return is_superinterface(gp, target_clsp, src_clsp);
        } else {
            /* class to interface */
            /* check superinterface hierarchy of every superclass */
            while (1) {
                if(is_superinterface(gp, target_clsp, src_clsp))
                    return 1;

                if( (src_clsp->super_name == 0) || (src_clsp->super_name == INVALID_ID_U16) )
                    break;

                src_clsp = GET_CLASS(gp,src_clsp->super_name);
            }
        }
#endif
    } else {
        /* normal class/interface to normal class - go up the heirarchy */
        while (((src_clsp->super_name < INVALID_ID_U16) && (src_clsp->super_name != 0)) &&
            (src_clsp->super_name != target_cls))
        {
            src_clsp = GET_CLASS(gp,src_clsp->super_name);
        }
        if ((src_clsp->super_name < INVALID_ID_U16) && (src_clsp->super_name != 0)) {
            return 1;
        }
    }
    return 0;
}

/*
* Called whenever we do an initialization-related operation, and the status
* of the class in the global clinits array is not CLINIT_DONE.
* Handles cases where initialization is needed, initialization is in progress,
* and where initialization has already failed.
* Returns 1 if the interpreter should just continue, or 0 if it needs to
* run initializers or throw an exception.
*/
int
handle_clinit(Globals *gp, VM_Thread *thr, u8 *orig_jpc, ClassID clsid)
{
    Class *clsp;
    FDMethod *clinit_methp;
    int retval = 1;
#ifdef MC_THREADING
    u8 thread_id;
#endif

    if (gp->clinits[clsid].init_status == CLINIT_NEEDED) {
#ifdef MC_THREADING
        thread_id = THR2IDX(gp, thr);
#endif
        clsp = GET_CLASS(gp, clsid);
        gp->curr_frame->jpc = orig_jpc;
        gp->curr_frame->opstack = (u16)PTR_DIFF(gp->Op_stack,
            gp->ready_queue->data_stack);
        while (HAS_CLINIT(clsp) || NEEDS_CLINIT(clsp)) {
            if (HAS_CLINIT(clsp)) {
                if (gp->clinits[clsid].init_status == CLINIT_NEEDED) {
                    clinit_methp = find_meth_by_name(gp, clsid,
                        (u16)METHNAME_CLINIT, (u16)METHSIG_VOID);
                    /* update local pointers for new stack frame */
                    gp->methp = clinit_methp;
                    gp->Locals = gp->Op_stack-1;
                    gp->Op_stack = gp->Op_stack - gp->methp->num_locals;
                    gp->first_jpc = gp->Jpc =
                        push_frame(gp, clinit_methp, thr, gp->Locals);
                    MC_TRACE_CLINIT(("Pushing clinit for %s\n",
                        get_cls_name(gp, clsid)));
                    if (gp->Jpc == 0) {
                        signal_exception(gp, FD_errVM_ERROR, gp->vmerr_info);
                        return 0;
                    } else {
                        gp->clinits[clsid].init_status = CLINIT_IN_PROGRESS;
                        if (thr->clinit_frame != -1) {
                            thr->clinit_frame = thr->top_frame;
                        }
                        ++(gp->curr_frame);
                        retval = 0;
                    }
#ifdef MC_THREADING
                    gp->clinits[clsid].thread_id = thread_id;
#endif
                }
            } else {
                MC_TRACE_CLINIT(("Marking %s as inited (has super init)\n",
                    get_cls_name(gp, clsid)));
                gp->clinits[clsid].init_status = CLINIT_DONE;
            }
            if (clsp->super_name != INVALID_ID_U16) {
                clsid = clsp->super_name;
                clsp = GET_CLASS(gp,clsid);
            }
        }
        MC_TRACE_CLINIT(("%s run clinit\n", (retval ? "Do not need to" :
        "Must")));
        return retval;
    } else if (gp->clinits[clsid].init_status == CLINIT_IN_PROGRESS) {
#ifdef MC_THREADING
        if (THR2IDX(gp, thr) == gp->clinits[clsid].thread_id) {
            return 1;
        } else {
            VM_Thread *clinit_thread;
            remove_thread(thr, &gp->ready_queue);
            clinit_thread = IDX2THR(gp, gp->clinits[clsid].thread_id);
            thr->next = clinit_thread->clinit_waiters;
            gp->Jpc = gp->curr_frame->jpc = orig_jpc;
            gp->curr_frame->opstack = (u16)PTR_DIFF(gp->Op_stack,
                gp->ready_queue->data_stack);
            clinit_thread->clinit_waiters = thr;
            gp->event_mask |= MC_EVENT_RESCHEDULE;
            gp->event_counter = 0;
            return 0;
        }
#else
        return 1;
#endif
    } else if (gp->clinits[clsid].init_status == CLINIT_ERROR) {
        /* TODO: add a MCErr here */
        signal_exception(gp, FD_errRUNTIME, (MCError)0);
        return 0;
    }
    return 1;
}

/*
* Called when an exception is thrown.  The exception object thrown
* is stored in the thrown_exception field of Globals.  We need to find
* the appropriate handler, if one exists, and go there.  If no handler
* is found, we need to schedule another thread to run, if any, or cause
* the interpreter loop to exit with an unhandled exception.
* If a null refernence is returned, this indicates that we did not find
* a handler.  The VM will exit.  If a non-null reference is returned,
* it should be pushed on the current stack frame.
*/
ObjRef
handle_exception(Globals *gp, VM_Thread *thr)
{
    u8 num_excep;
    ExceptionEntry *handlers;
    int i;
    u16 jpc;
    u16 catch_cls;
    u16 thrown_cls;
    ObjRef ret_exception;
    CodeHeader *codehp;
#ifdef FEATURE_MCHAI_DEBUGGER
	i16 catch_frame_pos;
	StackFrame* catch_frame;
	int caught;
#endif

    gp->curr_frame->jpc = gp->Jpc;
    gp->curr_frame->opstack = (u16)PTR_DIFF(gp->Op_stack,
        gp->ready_queue->data_stack);
    ret_exception = gp->thrown_exception;
    thrown_cls = (u16)GET_OBJTYPE(ret_exception);

#ifdef NAME_TREES
    /* Create a stack trace and store it in the exception */
    {
        ObjRef traceObj;
        i16 ti;
        i16 tlen;
        u32 *data;
        u32 *excep;

        excep = (ObjRef *)GET_OBJPTR(gp, ret_exception);
        /* Only generate a stack trace once for a given exception */
        /* Note that the data built up here is used in print_stack_trace() */
        if (excep[1] == 0) {
            tlen = thr->top_frame + 1;
            traceObj = allocate_primarray(gp, T_INT, (tlen*4) + 1);
            if (traceObj) {
                data = (u32*) JARRAY_INT_DATA(gp, traceObj);
                *data++ = tlen;
                for (ti = tlen-1; ti >= 0; ti--) {
#ifdef DEBUG_JDWP_NEW_CORE
                    *data++ = (thr->frame_stack[ti].methp->owner_cls + 1);
                    *data++ = ((thr->frame_stack[ti].methp->name << 16) | (thr->frame_stack[ti].methp->sig & INVALID_ID_U16));
#else
                    *data++ = thr->frame_stack[ti].methp->owner_cls_hash;
                    *data++ = thr->frame_stack[ti].methp->name_hash;
#endif
                    *data++ = thr->frame_stack[ti].methp->sig_hash;
                    *data++ = (i16)(thr->frame_stack[ti].jpc -
                        BYTECODES(thr->frame_stack[ti].methp,
                        CODE_HEADER(thr->frame_stack[ti].methp)));
                }
                excep = (ObjRef *)GET_OBJPTR(gp, ret_exception);
                excep[1] = traceObj;
            }
            else {
                /* Probably an outOfMemoryError is thrown !!!
                   Anyways Trace Object creation failed,
                   so attempting to print the trace here itself.
                */

                EPGE_DBG(("############## Trace Object creation failed ##############\n"));
                print_thread_stack(gp, thr);
                EPGE_DBG(("##########################################################\n"));
            }
        }
    }
#endif
#ifdef FEATURE_MCHAI_DEBUGGER
	if((gp->exception) || (gp->ready_queue->exception))
	{
		catch_frame_pos = gp->ready_queue->top_frame;
		catch_frame = &gp->ready_queue->frame_stack[catch_frame_pos];
		caught = 0;

		while (1)
		{
			if ((!IS_NATIVE(catch_frame->methp->flags)) &&
								(catch_frame->methp->code.code_offset != 0)) {

				codehp = CODE_HEADER(catch_frame->methp);
				num_excep = catch_frame->methp->num_exceptions;
				if (num_excep > 0) {
						/* Subtract one to make the comparison to the exclusive */
						/* end-of-range value easier */
					jpc = (u16)(catch_frame->jpc - BYTECODES(catch_frame->methp, codehp)) - 1;
						/* SIZEOF FIX */
					handlers = (ExceptionEntry *)((u8 *)codehp + SIZEOF_CODEHEADER);
					for (i = 0; i < num_excep; i++, handlers++) {
						if ((jpc >= handlers->start_pc) &&
													(jpc < handlers->end_pc)) {
							catch_cls = handlers->catch_type;
							/* JamesW - as the class comes from the code generated by the compiler, the
							   class requires translation */
							if (catch_cls != INVALID_ID_U16)
							{
								catch_cls = (u16)(gFdrMinorVersion>=4?gClassLookupTable[catch_frame->methp->fd_buffer_id][catch_cls]:catch_cls);
							}
							if ((catch_cls == INVALID_ID_U16) ||
								(catch_cls == 0) || ((thrown_cls == catch_cls) ||
									(is_instanceof(gp,
											thrown_cls, catch_cls)))) {
								jlocation location;
								jlocation catch_location;
								u8 *Jpc;

								Jpc = gp->Jpc;

								location.hi = 0;
								location.lo = ((unsigned int)gp->Jpc - (unsigned int)BYTECODES(gp->methp, CODE_HEADER(gp->methp)));
								catch_location.hi = 0;
								catch_location.lo = ((unsigned int)(BYTECODES(catch_frame->methp, codehp) + handlers->handler_pc) - (unsigned int)BYTECODES(catch_frame->methp, CODE_HEADER(catch_frame->methp)));

								Exception(gp->ready_queue, gp->methp, location, ret_exception, catch_frame->methp, catch_location);
								gp->Jpc = Jpc;

								caught = 1;
								break;
							}
						}
					}
				}
			}
			if(caught)
			{
				break;
			}
			catch_frame_pos--;
			if(catch_frame_pos < 0)
			{
				break;
			}
			catch_frame = &gp->ready_queue->frame_stack[catch_frame_pos];
		}/* End While loop */
		if(!caught)
		{
			jlocation location;
			jlocation catch_location;
			u8 *Jpc;

			Jpc = gp->Jpc;

			location.hi = 0;
			location.lo = ((unsigned int)gp->Jpc - (unsigned int)BYTECODES(gp->methp, CODE_HEADER(gp->methp)));
			catch_location.hi = 0;
			catch_location.lo = 0;

			Exception(gp->ready_queue, gp->methp, location, ret_exception, 0, catch_location);
			gp->Jpc = Jpc;
		}
	}
#endif /* End FEATURE_MCHAI_DEBUGGER */
    while (1)
	{
        if ((!IS_NATIVE(gp->methp->flags)) &&
            (gp->methp->code.code_offset != 0)) {

            codehp = CODE_HEADER(gp->methp);
            num_excep = gp->methp->num_exceptions;
            if (num_excep > 0) {
                /* Subtract one to make the comparison to the exclusive */
                /* end-of-range value easier */
                jpc = (u16)(gp->Jpc - gp->first_jpc) - 1;
                /* SIZEOF FIX */
                handlers = (ExceptionEntry *)((u8 *)codehp + SIZEOF_CODEHEADER);
                for (i = 0; i < num_excep; i++, handlers++) {
                    if ((jpc >= handlers->start_pc) &&
                        (jpc < handlers->end_pc)) {
                        catch_cls = handlers->catch_type;
                        /* JamesW - as the class comes from the code generated by the compiler, the
                        class requires translation */
                        if (catch_cls != INVALID_ID_U16)
                        {
                            catch_cls = GET_CLASSID(gp, catch_cls);
                        }
                        if ((catch_cls == INVALID_ID_U16) ||
                            (catch_cls == 0) || ((thrown_cls == catch_cls) ||
                            (is_instanceof(gp,
                            thrown_cls, catch_cls)))) {
                            break;
                        }
                    }
                }

                /* We found a handler */
                if (i < num_excep) {
                    /* clear the operand stack */
                    gp->Op_stack = gp->Locals + 1 - gp->methp->num_locals;

                    gp->Jpc = gp->first_jpc + handlers->handler_pc;

                    /*CQ#68702. if the array size is greater than 65534
                    it should give an IllegalArgumentException
                    */
                    if(f_err_code != (BOOLEAN)ILLEGAL_ARRAY_INDEX)
                    {
                        /* Need to push exception back on the stack */
                        gp->thrown_exception = 0;
#ifdef FEATURE_MCHAI_DEBUGGER
					if((gp->exception_catch) || (gp->ready_queue->exception_catch))
					{
						jlocation location;
						u8 *Jpc;

						Jpc = gp->Jpc;

						location.hi = 0;
						location.lo = ((unsigned int)gp->Jpc - (unsigned int)BYTECODES(gp->methp, CODE_HEADER(gp->methp)));

						ExceptionCatch(gp->ready_queue, gp->methp, location, ret_exception);
						gp->Jpc = Jpc;
					}
#endif /* End FEATURE_MCHAI_DEBUGGER */
                    return ret_exception;
                }
            }
        }
        /* pop frame */
        if (pop_frame(gp, thr)) {
            /* Reached the top of the frame stack */
            /* For now, for simplicity, if any thread dies with an unhandled */
            /* exception, the VM will exit */
            return 0;
        }
    }
}
}
#ifdef NAME_TREES
void
print_stack_trace(Globals *gp, ObjRef thrown)
{
    u16 len;
    u16 i;
    u32 *data;
    ObjRef * object = (ObjRef *)GET_OBJPTR(gp, thrown);
    if(object == 0 || object[1] == 0)
        return;
    data = (u32*) JARRAY_INT_DATA(gp, object[1]);
    if(data == 0)
        return;

    len = (u16) *data++;
#ifdef DEBUG_JDWP_NEW_CORE
	{
		jclass clazz = (jclass)(1+(jclass)GET_OBJTYPE(thrown));
		LogException(clazz, (unsigned int*)data, (int)len);
	}
#endif

#ifdef ENG_MCHAI_DBG
    EPGE_RAW_DBG(("%s\n", get_tree_node(gp->fdg.cls_tree, GET_OBJTYPE(thrown))));
#else
    PDdbg_msg("%s\n", get_tree_node(gp->fdg.cls_tree, GET_OBJTYPE(thrown)));
#endif

    for (i = 0; i < len; i++) {
#ifdef ENG_MCHAI_DBG
        EPGE_RAW_DBG(("\t%s.%s%s:%d\n",
            get_tree_node_by_hash(gp->fdg.cls_tree, data[0]),
            get_tree_node_by_hash(gp->fdg.fld_meth_tree, data[1]),
            get_tree_node_by_hash(gp->fdg.meth_sig_tree, data[2]),
            data[3]));
#else
        PDdbg_msg("\t%s.%s%s:%d\n",
            get_tree_node_by_hash(gp->fdg.cls_tree, data[0]),
            get_tree_node_by_hash(gp->fdg.fld_meth_tree, data[1]),
            get_tree_node_by_hash(gp->fdg.meth_sig_tree, data[2]),
            data[3]);
#endif

        data += 4;
    }
}


void
print_thread_stack(Globals *gp, VM_Thread *thr)
{
    i16 tlen = thr->top_frame + 1;
    i16 ti;

    for (ti = tlen-1; ti >= 0; ti--) {
#ifdef ENG_MCHAI_DBG
        EPGE_RAW_DBG(("\t%s.%s%s:%d\n",
            get_tree_node_by_hash(gp->fdg.cls_tree, thr->frame_stack[ti].methp->owner_cls_hash),
            get_tree_node_by_hash(gp->fdg.fld_meth_tree, thr->frame_stack[ti].methp->name_hash),
            get_tree_node_by_hash(gp->fdg.meth_sig_tree, thr->frame_stack[ti].methp->sig_hash),
            (i16)(thr->frame_stack[ti].jpc - BYTECODES(thr->frame_stack[ti].methp, CODE_HEADER(thr->frame_stack[ti].methp)))
            ));
#else
        PDdbg_msg("\t%s.%s%s:%d\n",
            get_tree_node_by_hash(gp->fdg.cls_tree,
            thr->frame_stack[ti].methp->owner_cls_hash),
            get_tree_node_by_hash(gp->fdg.fld_meth_tree,
            thr->frame_stack[ti].methp->name_hash),
            get_tree_node_by_hash(gp->fdg.meth_sig_tree,
            thr->frame_stack[ti].methp->sig_hash),
            (i16)(thr->frame_stack[ti].jpc -
            BYTECODES(thr->frame_stack[ti].methp,
            CODE_HEADER(thr->frame_stack[ti].methp)))
            );
#endif

    }
}

#if defined(MC_THREADING)       /* SJC(NDS) added defined() to remove the next two functions when not using threads */
int do_print_all_threads = 0;
void
print_all_threads(Globals *gp)
{
    i16 index;

    for (index = 0; index < gp->threads_used; index++) {
        VM_Thread *thread = &gp->thread_info[index];
        EPGE_DBG(("Thread%c ID %x obj %x counter %x priority %x "
            "sync_monitor %x monitor %x\n",
            thread == gp->ready_queue? '*' : ' ',
            THR2IDX(gp, thread),
            thread->java_obj, thread->counter, thread->priority,
            thread->sync_monitor, thread->monitor));
        print_thread_stack(gp, thread);
    }
}

void
print_all_monitors(Globals *gp)
{
    i16 i;

    for (i=0; i < MCP_NUM_MONITORS; i++) {
        EPGE_DBG((
            "Monitor ID %x lock_count %x owner %x "
            "wait_queue %x lock_queue %x\n",
            MON2IDX(gp, &gp->monitor_info[i]),
            gp->monitor_info[i].lock_count,
            gp->monitor_info[i].owner,
            gp->monitor_info[i].wait_queue,
            gp->monitor_info[i].lock_queue));
    }
}
#endif      /* SJC(NDS) to remove the previous two functions when not using threads */
#endif

#ifdef MC_TRACE_DUMP
void
dump_java_heap(Globals *gp)
{
    u32 *data;
    u32 len;
    u32 offset;
    ObjRef obj_header;
    u16 obj_size;
    int i;
    u16 clsid;
    data = gp->java_heap->data;
    offset = 0;
    len = gp->java_heap->next_free;
    while (offset < len) {
        obj_header = (ObjRef)*(data + offset);
        obj_size = get_obj_size(gp, obj_header);
        ++obj_size;
        EPGE_DBG(("\n0x%08lx: %s 0x%08lx obj_size = %d, offset = %d\n",
            data + offset,
            (obj_header & GC_MARK_BIT) ? "marked " : "garbage",
            obj_header, obj_size, offset));
        for (i = 0; i < obj_size; i++) {
            if ((i % 4) == 0) {
                EPGE_DBG(("\n0x%08lx: ", data + offset + i));
            }
            EPGE_DBG(("0x%08lx ", *(data + offset + i)));
        }
        EPGE_DBG(("\n"));
        clsid = GET_OBJTYPE(obj_header);
        if ((clsid == CLSID_STRING) || (clsid == CLSID_PRIMARR_C)) {
            /* Dump the string representation also */
            int array_len = JARRAY_LEN(gp, obj_header);
            u16 *array_data = JARRAY_CHAR_DATA(gp, obj_header);
            EPGE_DBG(("\""));
            for (i = 0; i < array_len; i++) {
                EPGE_DBG(("%c", (char)array_data[i]));
            }
            EPGE_DBG(("\"\n"));
        }
        EPGE_DBG(("\n"));
        offset += obj_size;
    }
}
#endif

/*
* Returns 0 if this object reference does not contain references to
* other objects.  Returns the number of words of references if this
* object does contain references, otherwise.  The clspp pointer is
* filled in if the object refers to a normal class, which could possibly
* inherit fields from a superclass.  Returning it from this routine
* saves us from recalculating it in mark_object.  It is OK for obj to
* be null if clsid refers to an array class.
*/
u16
contains_references(Globals *gp, ClassID clsid, ObjRef obj,
                    int *is_array, Class **clspp)
{
    Class *clsp;
    FDArray *arrp;
    u16 len;

    *clspp = 0;
    clsp = GET_CLASS(gp, clsid);
    if (IS_ARRAY(clsp)) {
        arrp = (FDArray *)clsp;
        if (IS_PRIM_ARRAY(arrp) && arrp->depth == 1) {
            /* Primitive array - no embedded references */
            return 0;
        }

        *is_array = 1;
    } else {
        clsp = GET_CLASS(gp, clsid);
        *is_array = 0;
        *clspp = clsp;
    }
    if (!IS_ARRAY(clsp) && (clsp->num_instance_obj_fields == 0)) {
        return 0;
    }
    if (IS_ARRAY(clsp)) {
        /* Add 1 to account for length field */
        len = JARRAY_LEN(gp, obj) + 1;
    } else {
        len = clsp->num_instance_obj_fields;
    }
    return len;
}

/*
* Instead of storing the class ID in the heap, we could just store the
* size, so we don't have to compute it now.
*/
u16
get_obj_size(Globals *gp, ObjRef obj)
{
    ClassID clsid;
    Class *clsp;
    u16 len;
    u32 array_size;
    FDArray *arrp;

    if (GET_OBJPTR(gp, obj) == 0) {
        return 0;
    }
    clsid = GET_OBJTYPE(obj);
    /* Strings are special - they're really just character arrays */
    if (clsid == CLSID_STRING) {
        clsid = CLSID_PRIMARR_C;
    }
    clsp = GET_CLASS(gp, clsid);
    if (IS_ARRAY(clsp)) {
        arrp = (FDArray *)clsp;
        if (IS_PRIM_ARRAY(arrp) && arrp->depth == 1) {
            /* Use the same logic as when we created the array */
            array_size = JARRAY_LEN(gp, obj);
            /* JamesW : Incremental FDR support : The class ID is read from the code and may
            therefore require modification before using it as an index into the classes
            array */
            clsid = getArrayBaseType (gp, clsid);
            array_size *= (u16)(1 << (clsid & 0x3));
            array_size += 2;
            if (clsid & 0x2) {
                array_size += 2;
            }
            array_size = ROUNDUP4(array_size);
            array_size >>= 2;
            return (u16) array_size;
        }
        len = JARRAY_LEN(gp, obj);
        ++len;

    } else {
        clsp = GET_CLASS(gp, clsid);
        len = clsp->instance_size;
    }
        return len;
}



/*
* This routine takes an object reference, and systematically marks all
* other objects it refers to.  It is not a recursive routine.  Instead,
* it uses a fixed-size marking stack to traverse all objects referred to
* by the supplied object.
* Note that since we depend on knowing that all reference fields are
* grouped together, we need to traverse up an object's inheritance heirarchy
* to mark inherited reference fields.  This routine assumes Object has
* no fields.  This is a somewhat slow thing to do, but is part of the price
* of exact pointer finding.
*/
void
mark_object(Globals *gp, ObjRef obj)
{
    Mark_Entry current;
    Mark_Entry *stack = gp->mark_stack;
    u16 stack_index = 0;
    u16 len;
    ObjRef embed_obj;
    int is_array = 0;
    Class **clstab;
    Class *clsp;
    ClassID clsid;
    i32* objdata;

    if(obj) {
        u8* ptr = GET_OBJPTR(gp, obj);

#ifdef ENABLE_LP64_SUPPORT
        if((uintptr_t) ptr & 0xFFFFFFFFFFFFFFFEL)
#else
        if((u32) ptr & 0xFFFFFFFEL)
#endif
            /* not a zero-length object */
            if(ptr < (u8 *) gp->java_heap->data ||
                ptr >= ((u8 *) (gp->java_heap->data + gp->java_heap->next_free))) {
                MC_TRACE_GC(("Marking invalid object 0x%lx\n", obj));
                PDabort("Fatal error - GC marking invalid object");
            }
    }

    MC_TRACE_GC(("Marking obj 0x%lx\n", obj));

    if( !obj )
        /* don't deref null */
        return;

    objdata = (i32*) GET_OBJPTR(gp, obj);

    if(!objdata) {
    /*
    * Zero-length object.
    * Since there is no heap storage, mark object
    * by setting its object table entry to 1
        */
#ifdef OFFSET_BASED_FREEZE
        gp->object_table[obj & 0xFFFFL] = 1;
#else
        gp->object_table[obj & 0xFFFFL] = (u32*) 1;
#endif
        return;
    }

#ifdef MCHAI_64K_CLASSES_SUPPORTED
if((u32) objdata == 1 || IS_MARKED(gp, obj)) {
#else
#ifdef ENABLE_LP64_SUPPORT
    if((uintptr_t) objdata == 1 || IS_MARKED_OBJ(objdata)) {
#else
    if((u32) objdata == 1 || IS_MARKED_OBJ(objdata)) {
#endif
#endif
        return;
    }

#ifdef VM_DEBUG
    if (IS_GRAYED_OBJ (objdata))
        MC_TRACE_GC(("Marked object is gray: 0x%lx\n", obj));
#endif
#ifdef MCHAI_64K_CLASSES_SUPPORTED
    MARK(gp, obj);
    UNGRAY (gp, obj);
#else
    MARK_OBJ(objdata);
    UNGRAY_OBJ (objdata);
#endif

    /* CQ159309 */
    if (doPrintGCMark == TRUE)
    {
        clsid = GET_OBJTYPE(obj);
        /*PDdbg_msg("\t%s",get_cls_name(gp, clsid));*/
        sprintf ((char*) tempStringBuffer, "<obj clsName=\"%s\" size=\"%u\" hashcode=\"%lu\"><objects>",
                                    get_cls_name(gp, clsid),
                                    (get_obj_size(gp, obj) * 4),
                                    (u32) obj);
        WRITE_TO_XML_DUMP((char*)tempStringBuffer);
    }

    /* If this routine doesn't contain any references, and couldn't */
    /* have any inherited fields, mark it and return */
    clsid = GET_OBJTYPE(obj);
    if (!(len = contains_references(gp, clsid, obj, &is_array, &clsp)) &&
        (!clsp || ((clsp->super_name == CLSID_OBJECT) || (clsp->super_name == INVALID_ID_U16) ))) {

            /* CQ159309 */
            if (doPrintGCMark == TRUE)
            {
                WRITE_TO_XML_DUMP("</objects></obj>");
            }

        return;
    }

    clstab = gp->fdg.classes;
    current.obj_data = (i32 *)objdata;
    current.position = (u16)(is_array ? 1 : clsp->instance_flds_offset);
    current.clsp = (void *)clsp;
    current.length = (u16)(is_array ? len : (current.position + len));

    while (1) {
        while (current.position < current.length) {
            embed_obj = (ObjRef)current.obj_data[current.position++];

            if (!embed_obj) {
                continue;
            }

            objdata = (i32*) GET_OBJPTR(gp, embed_obj);
            MC_TRACE_GC(("pos = %d, embed_obj = %lx, objdata = %lx\n",
                current.position - 1, embed_obj, objdata));
            if (!objdata) {
                /* mark zero-length object */
#ifdef OFFSET_BASED_FREEZE
                gp->object_table[embed_obj & 0xFFFFL] = 1;
#else
                gp->object_table[embed_obj & 0xFFFFL] = (u32*) 1;
#endif
                MC_TRACE_GC(("marking 0 length embed_obj\n"));
                continue;
            }

#ifdef ENABLE_LP64_SUPPORT
            if ((uintptr_t)objdata == 1) {
#else
            if ((u32)objdata == 1) {
#endif
                MC_TRACE_GC(("not marking objdata due to 1\n"));
            } else if (IS_MARKED(gp, embed_obj)) {
                MC_TRACE_GC(("not marking embed_obj - already marked\n"));
            }
#ifdef ENABLE_LP64_SUPPORT
            if((uintptr_t) objdata == 1|| IS_MARKED(gp, embed_obj)) {
#else
            if((u32) objdata == 1|| IS_MARKED(gp, embed_obj)) {
#endif
                continue;
            }

            if (stack_index >= MCP_MARK_STACK_DEPTH) {
                /* set gc stack overflow event */
                MC_TRACE_GC(("Skipping gray object: 0x%lx\n", embed_obj));

                SET_GC_STK_OVFLOW (gp);
#ifdef MCHAI_64K_CLASSES_SUPPORTED
                GRAY (gp, embed_obj);
#else
                GRAY_OBJ (objdata);
#endif
                continue;
            }
            if (embed_obj) {
                u8* ptr = GET_OBJPTR(gp, embed_obj);

#ifdef ENABLE_LP64_SUPPORT
                if((uintptr_t) ptr & 0xFFFFFFFFFFFFFFFEL)
#else
                if((u32) ptr & 0xFFFFFFFEL)
#endif
                    /* not a zero-length object */
                    if(ptr < (u8 *) gp->java_heap->data ||
                        ptr >= ((u8 *) (gp->java_heap->data +
                        gp->java_heap->next_free))) {
                        MC_TRACE_GC(("Marking invalid object 0x%lx\n",
                            embed_obj));
                        PDabort("Fatal error - GC marking invalid object");
                    }
            }


            MC_TRACE_GC(("Marking obj 0x%lx\n", embed_obj));
            MC_TRACE_GC(("Stack index is %d\n", stack_index));
            MARK(gp, embed_obj);

            /* CQ159309 */
            if (doPrintGCMark == TRUE)
            {
                    clsid = GET_OBJTYPE(embed_obj);
                    /*PDdbg_msg("\t\t%s",get_cls_name(gp, clsid));*/
                    WRITE_TO_XML_DUMP("<obj clsName=\"%s\" size=\"%u\" hashcode=\"%lu\"><objects>",
                                            get_cls_name(gp, clsid),
                                            (get_obj_size(gp, embed_obj) * 4),
                                            (u32)embed_obj);
            }

            clsid = GET_OBJTYPE(embed_obj);
            if (((len = contains_references(gp, clsid, embed_obj,
                &is_array, &clsp)) > 0) ||
                (clsp && ((clsp->super_name != 0) && (clsp->super_name < INVALID_ID_U16)))) {
                stack[stack_index++] = current; /* struct copy */
                current.obj_data = objdata;
                current.position = (u16)(is_array ? 1 :
                clsp->instance_flds_offset);
                current.clsp = (void *)clsp;
                current.length = (u16)(is_array ? len :
                (current.position + len));
            }
            else
            {
                /* CQ159309 */
                if (doPrintGCMark == TRUE)
                {
                    WRITE_TO_XML_DUMP("</objects></obj>");
                }
            }
        }

        /* Check out the object's superclass */
        clsp = current.clsp;
        if (clsp && ((clsp->super_name != 0) && (clsp->super_name < INVALID_ID_U16))) {
            clsid = clsp->super_name;
            clsp = clstab[clsid];
            if ((len = contains_references(gp, clsid, 0, &is_array, &clsp)) ||
					(clsp || ((clsp->super_name != 0) && (clsp->super_name < INVALID_ID_U16))) ) {
                current.position = clsp->instance_flds_offset;
                current.clsp = (void *)clsp;
                current.length = current.position + len;

                continue;
            }
        }

        /* Done with the current object, try to pop another off the stack */
        if (stack_index) {
            current = stack[--stack_index];
            clsp = current.clsp;

            /* CQ159309 */
            if (doPrintGCMark == TRUE)
            {
                WRITE_TO_XML_DUMP("</objects></obj>");
            }

        } else {

            /* CQ159309 */
            if (doPrintGCMark == TRUE)
            {
                WRITE_TO_XML_DUMP("</objects></obj>");
            }

            return;
        }
    }
}



#define OBJECT_MARKUP_START_BUFFER_LEN (strlen(OBJECT_MARKUP_START)+strlen(OBJECT_COLLECTION_MARKUP_START)+1) * sizeof(char)
#define OBJECT_MARKUP_CLOSE_BUFFER_LEN (strlen(OBJECT_COLLECTION_MARKUP_CLOSE)+strlen(OBJECT_MARKUP_CLOSE)+1) * sizeof(char)

void
mark_object_prefix(Globals *gp, ObjRef obj)
{
    Mark_Entry current;
    Mark_Entry *stack = gp->mark_stack;
    u16 stack_index = 0;
    u16 len;
    ObjRef embed_obj;
    int is_array = 0;
    Class **clstab;
    Class *clsp;
    ClassID clsid;
    i32* objdata;

    char *objectMarkUpTempStartBuffer = NULL;
    char *objectMarkUpTempCloseBuffer = NULL;
    UBYTE isLeaf =0;

    if(obj) {
        u8* ptr = GET_OBJPTR(gp, obj);

#ifdef ENABLE_LP64_SUPPORT
        if((uintptr_t) ptr & 0xFFFFFFFFFFFFFFFEL)
#else
        if((u32) ptr & 0xFFFFFFFEL)
#endif
            /* not a zero-length object */
            if(ptr < (u8 *) gp->java_heap->data ||
                ptr >= ((u8 *) (gp->java_heap->data + gp->java_heap->next_free))) {
                MC_TRACE_GC(("Marking invalid object 0x%lx\n", obj));
                PDabort("Fatal error - GC marking invalid object");
            }
    }

    MC_TRACE_GC(("Marking obj 0x%lx\n", obj));

    if( !obj )
        /* don't deref null */
        return;

    objdata = (i32*) GET_OBJPTR(gp, obj);

    if(!objdata) {
    /*
    * Zero-length object.
    * Since there is no heap storage, mark object
    * by setting its object table entry to 1
        */
#ifdef OFFSET_BASED_FREEZE
        gp->object_table[obj & 0xFFFFL] = 1;
#else
        gp->object_table[obj & 0xFFFFL] = (u32*) 1;
#endif
        return;
    }


#ifdef ENABLE_LP64_SUPPORT
    if((uintptr_t) objdata == 1  ) {
#else
    if((u32) objdata == 1  ) {
#endif
        return;
    }

#ifdef VM_DEBUG
#ifdef MCHAI_64K_CLASSES_SUPPORTED
    if (IS_GRAYED_OBJ (obj))
#else
    if (IS_GRAYED_OBJ (objdata))
#endif
        MC_TRACE_GC(("Marked object is gray: 0x%lx\n", obj));
#endif

	objectMarkUpTempStartBuffer = (char*)PDalloc(OBJECT_MARKUP_START_BUFFER_LEN);
	memset(objectMarkUpTempStartBuffer,0, OBJECT_MARKUP_START_BUFFER_LEN);
	strcpy(objectMarkUpTempStartBuffer,OBJECT_MARKUP_START);
	strcat(objectMarkUpTempStartBuffer,OBJECT_COLLECTION_MARKUP_START);

	objectMarkUpTempCloseBuffer = (char*)PDalloc(OBJECT_MARKUP_CLOSE_BUFFER_LEN);
	memset(objectMarkUpTempCloseBuffer,0, OBJECT_MARKUP_CLOSE_BUFFER_LEN);
	strcpy(objectMarkUpTempCloseBuffer,OBJECT_COLLECTION_MARKUP_CLOSE);
	strcat(objectMarkUpTempCloseBuffer,OBJECT_MARKUP_CLOSE);
#ifdef MCHAI_64K_CLASSES_SUPPORTED
	if((u32) objdata == 1 || IS_MARKED(gp, obj))
#else
#ifdef ENABLE_LP64_SUPPORT
    if((uintptr_t) objdata == 1 || IS_MARKED_OBJ(objdata))
#else
	if((u32) objdata == 1 || IS_MARKED_OBJ(objdata))
#endif
#endif
	{
		/* CQ159309 */
		if (doPrintGCMark == TRUE)
		{

			clsid = GET_OBJTYPE(obj);

			sprintf ((char*) tempStringBuffer, objectMarkUpTempStartBuffer,
			                           get_cls_name(gp, clsid),
			                            (get_obj_size(gp, obj) * 4),
			                            (u32) obj,1);

			WRITE_TO_XML_DUMP((char*)tempStringBuffer);

			WRITE_TO_XML_DUMP(objectMarkUpTempCloseBuffer);
		}

		if(objectMarkUpTempStartBuffer != NULL)
		{
			PDfree(objectMarkUpTempStartBuffer);
			objectMarkUpTempStartBuffer =NULL;
		}

		if(objectMarkUpTempCloseBuffer != NULL)
		{
			PDfree(objectMarkUpTempCloseBuffer);
			objectMarkUpTempCloseBuffer =NULL;
		}
		return;
	}
#ifdef MCHAI_64K_CLASSES_SUPPORTED
	MARK(gp, obj);
	UNGRAY (gp, obj);
#else
    MARK_OBJ(objdata);
    UNGRAY_OBJ (objdata);
#endif

	/* CQ159309 */
	if (doPrintGCMark == TRUE)
	{

		clsid = GET_OBJTYPE(obj);

		sprintf ((char*) tempStringBuffer, objectMarkUpTempStartBuffer,
		                           get_cls_name(gp, clsid),
		                            (get_obj_size(gp, obj) * 4),
		                            (u32) obj,0);

		WRITE_TO_XML_DUMP((char*)tempStringBuffer);
	}

	/* If this routine doesn't contain any references, and couldn't */
	/* have any inherited fields, mark it and return */
	clsid = GET_OBJTYPE(obj);


	len = contains_references(gp, clsid, obj, &is_array, &clsp);

	if (!(len) &&
        (!clsp || ((clsp->super_name == CLSID_OBJECT) || (clsp->super_name == INVALID_ID_U16) )))/*sabir added 17march*/
	{
		/* CQ159309 */
		if (doPrintGCMark == TRUE)
		{
			WRITE_TO_XML_DUMP(objectMarkUpTempCloseBuffer);
		}
		if(objectMarkUpTempStartBuffer != NULL)
		{
			PDfree(objectMarkUpTempStartBuffer);
			objectMarkUpTempStartBuffer =NULL;
		}
		if(objectMarkUpTempCloseBuffer != NULL)
		{
			PDfree(objectMarkUpTempCloseBuffer);
			objectMarkUpTempCloseBuffer =NULL;
		}
		return;
	}

	clstab = gp->fdg.classes;
	current.obj_data = (i32 *)objdata;
	current.position = (u16)(is_array ? 1 : clsp->instance_flds_offset);
	current.clsp = (void *)clsp;
	current.length = (u16)(is_array ? len : (current.position + len));

	while (1) {
		while (current.position < current.length) {
			embed_obj = (ObjRef)current.obj_data[current.position++];

			if (!embed_obj) {
				continue;
			}

			objdata = (i32*) GET_OBJPTR(gp, embed_obj);
			MC_TRACE_GC(("pos = %d, embed_obj = %lx, objdata = %lx\n",
			current.position - 1, embed_obj, objdata));
			if (!objdata) {
			/* mark zero-length object */
#ifdef OFFSET_BASED_FREEZE
			gp->object_table[embed_obj & 0xFFFFL] = 1;
#else
			gp->object_table[embed_obj & 0xFFFFL] = (u32*) 1;
#endif
			MC_TRACE_GC(("marking 0 length embed_obj\n"));
			continue;
			}

#ifdef ENABLE_LP64_SUPPORT
            if ((uintptr_t)objdata == 1) {
#else
			if ((u32)objdata == 1) {
#endif
				MC_TRACE_GC(("not marking objdata due to 1\n"));
			} else if (IS_MARKED(gp, embed_obj)) {
				MC_TRACE_GC(("not marking embed_obj - already marked\n"));
			}
#ifdef ENABLE_LP64_SUPPORT
            if((uintptr_t) objdata == 1) {
#else
			if((u32) objdata == 1) {
#endif
				continue;
			}

			if (stack_index >= temp_Stack_Depth) {
				/* set gc stack overflow event */
				MC_TRACE_GC(("Skipping gray object: 0x%lx\n", embed_obj));

				SET_GC_STK_OVFLOW (gp);
#ifdef MCHAI_64K_CLASSES_SUPPORTED
				GRAY (gp, embed_obj);
#else
				GRAY_OBJ (objdata);
#endif
				continue;
			}

			if (embed_obj) {
				u8* ptr = GET_OBJPTR(gp, embed_obj);

#ifdef ENABLE_LP64_SUPPORT
                if((uintptr_t) ptr & 0xFFFFFFFFFFFFFFFEL)
#else
                if((u32) ptr & 0xFFFFFFFEL)
#endif
				/* not a zero-length object */
				if(ptr < (u8 *) gp->java_heap->data ||
				ptr >= ((u8 *) (gp->java_heap->data +
				gp->java_heap->next_free))) {
					MC_TRACE_GC(("Marking invalid object 0x%lx\n",
					embed_obj));
					PDabort("Fatal error - GC marking invalid object");
				}
			}


			MC_TRACE_GC(("Marking obj 0x%lx\n", embed_obj));
			MC_TRACE_GC(("Stack index is %d\n", stack_index));

			if(IS_MARKED(gp, embed_obj))
			{
				/* CQ159309 */
				if (doPrintGCMark == TRUE)
				{

					clsid = GET_OBJTYPE(embed_obj);

					sprintf ((char*) tempStringBuffer, objectMarkUpTempStartBuffer,
					                           get_cls_name(gp, clsid),
					                            (get_obj_size(gp, embed_obj) * 4),
					                            (u32) embed_obj,1);


					WRITE_TO_XML_DUMP((char*)tempStringBuffer);

					WRITE_TO_XML_DUMP(objectMarkUpTempCloseBuffer);
				}
			}
			else
			{
				MARK(gp, embed_obj);
				/* CQ159309 */
				if (doPrintGCMark == TRUE)
				{

					clsid = GET_OBJTYPE(embed_obj);

					sprintf ((char*) tempStringBuffer, objectMarkUpTempStartBuffer,
					                           get_cls_name(gp, clsid),
					                            (get_obj_size(gp, embed_obj) * 4),
					                            (u32) embed_obj,0);

					WRITE_TO_XML_DUMP((char*)tempStringBuffer);
				}


				clsid = GET_OBJTYPE(embed_obj);
				len = contains_references(gp, clsid, embed_obj,&is_array, &clsp);

				if (((len >0 ) || (clsp && ((clsp->super_name != 0) && (clsp->super_name != INVALID_ID_U16) )))&& isLeaf ==0) {
					stack[stack_index++] = current; /* struct copy */
					current.obj_data = objdata;
					current.position = (u16)(is_array ? 1 :
					clsp->instance_flds_offset);
					current.clsp = (void *)clsp;
					current.length = (u16)(is_array ? len :
					(current.position + len));
				}
				else
				{
					/* CQ159309 */
					if (doPrintGCMark == TRUE)
					{
						WRITE_TO_XML_DUMP(objectMarkUpTempCloseBuffer);
					}
				}
			}
		}

		/* Check out the object's superclass */
		clsp = current.clsp;
		if (clsp && ((clsp->super_name != CLSID_OBJECT) && (clsp->super_name != INVALID_ID_U16) )) {
			clsid = clsp->super_name;
			clsp = clstab[clsid];

			if ((len = contains_references(gp, clsid, 0, &is_array, &clsp)) ||
					(clsp || ((clsp->super_name != CLSID_OBJECT) && (clsp->super_name != INVALID_ID_U16) ))) {
				current.position = clsp->instance_flds_offset;
				current.clsp = (void *)clsp;
				current.length = current.position + len;
				continue;
			}
		}

		/* Done with the current object, try to pop another off the stack */
		if (stack_index) {
			current = stack[--stack_index];
			clsp = current.clsp;

			/* CQ159309 */
			if (doPrintGCMark == TRUE)
			{
				WRITE_TO_XML_DUMP(objectMarkUpTempCloseBuffer);
			}

		} else {

			/* CQ159309 */
			if (doPrintGCMark == TRUE)
			{
				WRITE_TO_XML_DUMP(objectMarkUpTempCloseBuffer);
			}

			if(objectMarkUpTempCloseBuffer != NULL)
			{
				PDfree(objectMarkUpTempCloseBuffer);
				objectMarkUpTempCloseBuffer =NULL;
			}
			if(objectMarkUpTempStartBuffer != NULL)
			{
				PDfree(objectMarkUpTempStartBuffer);
				objectMarkUpTempStartBuffer =NULL;
			}

			return;
		}
	}
}



void
mark_gray_objects (Globals *gp)
{
    u32 *data;
    u32 len, offset;
    u16 obj_size;
    ObjRef obj_header;

    MC_TRACE_GC(("In mark_gray_objects\n"));

    /* while gray objects exist */
    while (GET_GC_STK_OVFLOW (gp))
    {
        CLR_GC_STK_OVFLOW (gp);

        data = gp->java_heap->data;
        offset = 0;
        len = gp->java_heap->next_free;

        /* traverse heap marking gray objects */
        while (offset < len) {
            obj_header = (ObjRef) data [0];
            obj_size = get_obj_size(gp, obj_header);
            obj_size++;
#ifdef MCHAI_64K_CLASSES_SUPPORTED
			if (IS_GRAYED(gp, obj_header)) {
#else
			 if ((obj_header & GC_GRAY_BIT) == GC_GRAY_BIT) {
#endif
                mark_object (gp, obj_header);
            }

            offset += obj_size;
            data += obj_size;
        }
    }

    MC_TRACE_GC(("Finished marking gray_objects\n"));
}

void
mark_java_stack(Globals *gp, VM_Thread *thr)
{
    int i;
    u16 b, limit;
    StackFrame *frame = thr->frame_stack;
    i32 *refs_stack = thr->refs_stack;

    /* JamesW(NDS) thr->top_frame could be at -1 if collect_garbage
    is called after main() has finished executing. Not checking it
    results in memory corruption! */
    if (thr->top_frame >= 0)
    {
        if (thr == gp->ready_queue) {
            limit = (u16)PTR_DIFF(gp->Op_stack, thr->data_stack);
            thr->frame_stack[thr->top_frame].opstack = limit;
        } else {
            limit = thr->frame_stack[thr->top_frame].opstack;
        }

#if MC_ENABLE_TRACE_GC
        MC_TRACE_GC(("Marking stack of thread %d\n", THR2IDX(gp, thr)));
        for (i = limit; i < MCP_JAVASTACK_SIZE; i++) {
            MC_TRACE_GC(("[%x] %08lx 0x%08lx %ld", i, &thr->data_stack[i],
                thr->data_stack[i], thr->refs_stack[i]));
            if ((GET_OBJTYPE(thr->data_stack[i]) <= gp->fdg.num_classes) &&
                (GET_OBJTYPE(thr->data_stack[i]) > 0) &&
                (GET_OBJID(thr->data_stack[i]) <= MCP_OBJTABLE_SIZE) &&
                (GET_OBJID(thr->data_stack[i]) > 0) &&
                (thr->refs_stack[i] == 0)) {
                MC_TRACE_GC((" [wrong?]\n"));
            } else {
                MC_TRACE_GC(("\n"));
            }
        }
#endif

        /*
        * Limit checking is required, since the some instructions (eg astore)
        * and the native code stubs don't update the refs mask. This makes
        * it redundant to update the mask for pops
        */
        for (i = 0; i <= thr->top_frame; i++, ++frame) {

            /* CQ159309 */
            if (doPrintGCMark == TRUE)
            {
                #ifdef NAME_TREES
                    u8 *cls, *name, *sig;
                    cls = get_tree_node_by_hash(gp->fdg.cls_tree, frame->methp->owner_cls_hash);
                    name = get_tree_node_by_hash(gp->fdg.fld_meth_tree, frame->methp->name_hash);
                    sig = get_tree_node_by_hash(gp->fdg.meth_sig_tree, frame->methp->sig_hash);
                    sprintf ((char*)tempStringBuffer, "<frame id=\"%d\"><sig>%s :: %s %s</sig><objects>",
                                            i, cls, name, sig);
                #else
                    sprintf ((char*)tempStringBuffer, "<frame id=\"%d\"><sig>%lu :: %lu %lu</sig><objects>",
                                            i, frame->methp->owner_cls_hash, frame->methp->name_hash, frame->methp->sig_hash);

                #endif
                WRITE_TO_XML_DUMP((char*)tempStringBuffer);
            }

            MC_TRACE_GC(("frame %d, locals = %d, opstack = %d, "
                "limit = (%d)%d, usage = %d\n",
                i, frame->locals, frame->opstack, frame,
                (frame->locals - limit) + 1, limit,
                (frame->methp->num_locals + frame->methp->max_stack)));


            for (b = frame->locals; b >= frame->opstack; --b) {
                if (refs_stack[b] != 0) {
                    MC_TRACE_GC(("Found ref at bit %d in frame %d\n",
                        (frame->locals - b), i));
                    mark_object(gp, (ObjRef)(thr->data_stack[b]));
                }
            }

            /* CQ159309 */
            if (doPrintGCMark == TRUE)
            {
                WRITE_TO_XML_DUMP("</objects></frame>");
            }

        }
    }
}



void
mark_java_stack_prefix(Globals *gp, VM_Thread *thr)
{
    int i;
    u16 b, limit;
    StackFrame *frame = thr->frame_stack;
    i32 *refs_stack = thr->refs_stack;




    /* JamesW(NDS) thr->top_frame could be at -1 if collect_garbage
    is called after main() has finished executing. Not checking it
    results in memory corruption! */
    if (thr->top_frame >= 0)
    {
        if (thr == gp->ready_queue) {
            limit = (u16)PTR_DIFF(gp->Op_stack, thr->data_stack);
            thr->frame_stack[thr->top_frame].opstack = limit;
        } else {
            limit = thr->frame_stack[thr->top_frame].opstack;
        }

#if MC_ENABLE_TRACE_GC
        MC_TRACE_GC(("Marking stack of thread %d\n", THR2IDX(gp, thr)));
        for (i = limit; i < MCP_JAVASTACK_SIZE; i++) {
            MC_TRACE_GC(("[%x] %08lx 0x%08lx %ld", i, &thr->data_stack[i],
                thr->data_stack[i], thr->refs_stack[i]));
            if ((GET_OBJTYPE(thr->data_stack[i]) <= gp->fdg.num_classes) &&
                (GET_OBJTYPE(thr->data_stack[i]) > 0) &&
                (GET_OBJID(thr->data_stack[i]) <= MCP_OBJTABLE_SIZE) &&
                (GET_OBJID(thr->data_stack[i]) > 0) &&
                (thr->refs_stack[i] == 0)) {
                MC_TRACE_GC((" [wrong?]\n"));
            } else {
                MC_TRACE_GC(("\n"));
            }
        }
#endif

        /*
        * Limit checking is required, since the some instructions (eg astore)
        * and the native code stubs don't update the refs mask. This makes
        * it redundant to update the mask for pops
        */
        for (i = 0; i <= thr->top_frame; i++, ++frame) {

            /* CQ159309 */
            if (doPrintGCMark == TRUE)
            {
                #ifdef NAME_TREES
                    u8 *cls, *name, *sig;
                    cls = get_tree_node_by_hash(gp->fdg.cls_tree, frame->methp->owner_cls_hash);
                    name = get_tree_node_by_hash(gp->fdg.fld_meth_tree, frame->methp->name_hash);
                    sig = get_tree_node_by_hash(gp->fdg.meth_sig_tree, frame->methp->sig_hash);
                    sprintf ((char*)tempStringBuffer, "<frame id=\"%d\"><sig>%s :: %s %s</sig><Oo>",
                                            i, cls, name, sig);
                #else
                    sprintf ((char*)tempStringBuffer, "<frame id=\"%d\"><sig>%lu :: %lu %lu</sig><Oo>",
                                            i, frame->methp->owner_cls_hash, frame->methp->name_hash, frame->methp->sig_hash);

                #endif
                WRITE_TO_XML_DUMP((char*)tempStringBuffer);
            }

            MC_TRACE_GC(("frame %d, locals = %d, opstack = %d, "
                "limit = (%d)%d, usage = %d\n",
                i, frame->locals, frame->opstack, frame,
                (frame->locals - limit) + 1, limit,
                (frame->methp->num_locals + frame->methp->max_stack)));


            for (b = frame->locals; b >= frame->opstack; --b) {
                if (refs_stack[b] != 0) {
                    MC_TRACE_GC(("Found ref at bit %d in frame %d\n",
                        (frame->locals - b), i));
                    mark_object_prefix(gp, (ObjRef)(thr->data_stack[b]));
                }
            }

            /* CQ159309 */
            if (doPrintGCMark == TRUE)
            {
                WRITE_TO_XML_DUMP("</Oo></frame>");
            }

        }
    }

}


#ifdef MC_THREADING

/*
* This marks all objects with an associated monitor which is active.
* This is required to identify live java.lang.Class instances,
* since they are specially handled via the class cache
*/
void
mark_monitor_objects(Globals *gp)
{
    int i;

    for(i=0; i < MCP_NUM_MONITORS; i++) {
        VM_Monitor *mon = IDX2MON(gp, i);

        if(mon->owner != THR_NULL || mon->wait_queue != THR_NULL) {
            /* monitor is active */
            /* missing class id doesn't really matter */
            mark_object(gp, mon->object_id);
        }
    }
}

#endif

/*
* Called when the VM is about to shut down.  Searches the Java heap for
* any objects that require finalizers.
*/
void
run_finalizers(Globals *gp)
{
#if 0
    u32 offset, len;
    u32 *data;
    ObjRef obj_header;
    u16 obj_size;
    /* u16 table_index; */

    if (gp->java_heap == 0) {
        return;
    }
    data = gp->java_heap->data;
    offset = 0;
    len = gp->java_heap->next_free;
    while (offset < len) {
        obj_header = (ObjRef)*(data + offset);
        obj_size = get_obj_size(gp, obj_header);
        obj_size++;
        /*
        CQ#182364 To Remove Compiler Warning regarding unused variable
        table_index = (u16)(obj_header & 0xFFFFL);
        */
        if ((obj_header & GC_FINALIZE_BIT) == GC_FINALIZE_BIT) {
            /* if object is marked as a finalize object, attempt to */
            /* call the finalizer before deleting the object */
            finalize(gp, obj_header);
        }
        offset += obj_size;
    }
#endif
}

/*
* If an object is about to be collected, but has its finalize bit set,
* this routine is called to locate a native finalizer and run it.
*/
void
finalize(Globals *gp, ObjRef obj)
{
    FDMethod *methp;
    Class *clsp;
    u16 i;
    ClassID cls;
	u8 is_meth_finalize = 0;

    if (GET_OBJPTR(gp, obj) == 0) {
        return;
    }
    cls = GET_OBJTYPE(obj);
    clsp = gp->fdg.classes[cls];

    methp = get_method(gp->fdg.fd_buffers[clsp->fd_buffer_id],
        clsp->first_method_index);

    for (i = 0; i < clsp->num_methods; i++, methp++) {
        if (gFdrMinorVersion <= 3) {
            is_meth_finalize = ((methp->meth_prop.name_id.name == METHNAME_FINALIZE) && \
                                (methp->meth_prop.name_id.sig == METHSIG_VOID));
        } else {
            is_meth_finalize = ((methp->name_hash == METHNAME_HASH_FINALIZE) && \
                                (methp->sig_hash == METHSIG_HASH_VOID));
        }
        if (is_meth_finalize) {
            if (IS_NATIVE(methp->flags)) {
                /* push the object instance on the stack */
                *--(gp->Op_stack) = obj;
                call_method(gp, methp);
                break;
            } else {
#ifdef VM_DEBUG
#ifdef NAME_TREES
                EPGE_DBG(("Finalizer for %s class must be native!\n",
                    get_tree_node_by_hash(gp->fdg.cls_tree, methp->owner_cls_hash)));
#else
                EPGE_DBG(("Finalizer for %d class must be native!\n", cls));
#endif
#endif
            }
            /* ignore any non-native finalizers - must be native */
        }
    }
    return;
}

/* JamesW(NDS) added support for persistent objects */
void
mark_persistent_objects(Globals *gp)
{
    u32 offset, len;
    u32 *data;
    ObjRef obj_header;
    u16 obj_size;
    /*
    u16 table_index;
    */
    MC_TRACE_GC(("In mark_persistent_objects\n"));
    if (gp->java_heap == 0) {
        return;
    }
    data = gp->java_heap->data;
    offset = 0;
    len = gp->java_heap->next_free;
    while (offset < len)
    {
        obj_header = (ObjRef) data [0];
        obj_size = get_obj_size(gp, obj_header);
        obj_size++;
        /*
        CQ#182364 To Remove Compiler Warning regarding unused variable
        table_index = (u16)(obj_header & 0xFFFFL);
        */
#ifdef MCHAI_64K_CLASSES_SUPPORTED
	    if (IS_PERSISTENT(gp, obj_header))
#else
        if ((obj_header & GC_PERSISTENT_BIT) == GC_PERSISTENT_BIT)
#endif
        {
            mark_object (gp, obj_header);
        }
        offset += obj_size;
        data += obj_size;
    }
}




void
mark_persistent_objects_prefix(Globals *gp)
{
    u32 offset, len;
    u32 *data;
    ObjRef obj_header;
    u16 obj_size;
    /*
    u16 table_index;
    */
    MC_TRACE_GC(("In mark_persistent_objects\n"));
    if (gp->java_heap == 0) {
        return;
    }
    data = gp->java_heap->data;
    offset = 0;
    len = gp->java_heap->next_free;
    while (offset < len)
    {
        obj_header = (ObjRef) data [0];
        obj_size = get_obj_size(gp, obj_header);
        obj_size++;
        /*
        CQ#182364 To Remove Compiler Warning regarding unused variable
        table_index = (u16)(obj_header & 0xFFFFL);
        */
#ifdef MCHAI_64K_CLASSES_SUPPORTED
        if (IS_PERSISTENT(gp, obj_header))
#else
        if ((obj_header & GC_PERSISTENT_BIT) == GC_PERSISTENT_BIT)
#endif
        {
            mark_object_prefix(gp, obj_header);
        }
        offset += obj_size;
        data += obj_size;
    }
}


/*
* Called as the first step of collecting garbage.  This routine is
* responsible for determining and marking the root set of the VM.
* It looks at all Java stacks, all Java threads, and the static variables
* of all classes.  When it returns, all "live" objects have been marked.
*/
void
mark(Globals *gp)
{
    int i;
    int j;
    u16 len;
    Class **clspp;
    Class *clsp;

    MC_TRACE_GC(("In mark\n"));

#ifdef MC_THREADING

    for (i = 0; i < gp->threads_used; i++) {
        if (gp->thread_info[i].java_obj != 0) {
            mark_object(gp, gp->thread_info[i].java_obj);
            mark_java_stack(gp, &(gp->thread_info[i]));
        }
    }

    mark_monitor_objects(gp);

#else

    /* CQ159309 */
    if (doPrintGCMark == TRUE)
    {
        WRITE_TO_XML_DUMP("<frames>");
    }

   mark_java_stack(gp, &(gp->thread_info[0]));

    /* CQ159309 */
    if (doPrintGCMark == TRUE)
    {
        WRITE_TO_XML_DUMP("</frames>");
    }

#endif

    len = gp->fdg.num_classes;
    clspp = gp->fdg.classes;
    MC_TRACE_GC(("About to mark static variables\n"));

    /* CQ159309 */
    if (doPrintGCMark == TRUE)
    {
        WRITE_TO_XML_DUMP("<StaticObjs>");
    }

    for (i = 0; i < len; i++) {
        clsp = clspp[i];
        if (clsp != NULL && clsp->num_static_obj_fields > 0) {
            for (j = 0; j < clsp->num_static_obj_fields; j++) {
                MC_TRACE_GC(("Marking static obj %lx\n",
                    (ObjRef)
                    (GET_CLSP_FDBUF(gp, clsp)->
                    static_buffer[clsp->static_flds_offset+j])));
                mark_object(gp, (ObjRef)
                    (GET_CLSP_FDBUF(gp, clsp)->
                    static_buffer[clsp->static_flds_offset+j]));
            }
        }
    }

    /* CQ159309 */
    if (doPrintGCMark == TRUE)
    {
        WRITE_TO_XML_DUMP("</StaticObjs>");

        WRITE_TO_XML_DUMP("<CachedObjs>");
    }


    mark_object(gp, gp->nomem_exception);
    mark_object(gp, gp->thrown_exception);

    /* CQ159309 */
    if (doPrintGCMark == TRUE)
    {
        WRITE_TO_XML_DUMP("</CachedObjs>");

        WRITE_TO_XML_DUMP("<PersistentObjs>");
    }

    /* JamesW(NDS) added support for persistent objects */
    mark_persistent_objects(gp);

    /* CQ159309 */
    if (doPrintGCMark == TRUE)
    {
        WRITE_TO_XML_DUMP("</PersistentObjs>");
    }

    /* handle mark stack overflows */
    if (GET_GC_STK_OVFLOW (gp)) {
        /* CQ159309 */
        if (doPrintGCMark == TRUE)
        {
            WRITE_TO_XML_DUMP("<GrayObjs>");
        }

        mark_gray_objects (gp);

        /* CQ159309 */
        if (doPrintGCMark == TRUE)
        {
            WRITE_TO_XML_DUMP("</GrayObjs>");
        }
    }
}



void
mark_prefix(Globals *gp , jobject obj)
{
    int i;
    int j;
    u16 len;
    Class **clspp;
    Class *clsp;

    MC_TRACE_GC(("In mark_prefix \n"));


#ifdef MC_THREADING

    for (i = 0; i < gp->threads_used; i++) {
        if (gp->thread_info[i].java_obj != 0) {
            mark_object(gp, gp->thread_info[i].java_obj);
            mark_java_stack(gp, &(gp->thread_info[i]));
        }
    }

    mark_monitor_objects(gp);

#else

    if(obj == 0)
    {

        temp_Stack_Depth =MARK_FRAMES_STACK_DEPTH;

	    if (doPrintGCMark == TRUE)
	    {
           WRITE_TO_XML_DUMP("<frames>");
        }


	    mark_java_stack_prefix(gp, &(gp->thread_info[0]));

     temp_Stack_Depth=MCP_MARK_STACK_DEPTH;
	 if (doPrintGCMark == TRUE)
        {
            WRITE_TO_XML_DUMP("</frames>");
        }
   }
#endif
     if( obj == 0 ){

    len   = gp->fdg.num_classes;
    clspp = gp->fdg.classes;
    MC_TRACE_GC(("About to mark static variables\n"));

    /* CQ159309 */
    if (doPrintGCMark == TRUE)
    {
        WRITE_TO_XML_DUMP("<StaticObjs>");
    }

    for (i = 0; i < len; i++) {
        clsp = clspp[i];
        if (clsp != NULL && clsp->num_static_obj_fields > 0) {
            for (j = 0; j < clsp->num_static_obj_fields; j++) {
                MC_TRACE_GC(("Marking static obj %lx\n",
                    (ObjRef)
                    (GET_CLSP_FDBUF(gp, clsp)->
                    static_buffer[clsp->static_flds_offset+j])));
                mark_object_prefix(gp, (ObjRef)
                    (GET_CLSP_FDBUF(gp, clsp)->
                    static_buffer[clsp->static_flds_offset+j]));
            }
        }
    }

   }
	 else{

        if (doPrintGCMark == TRUE)
       {
         WRITE_TO_XML_DUMP("<StaticObjs>");
       }
		mark_object_prefix(gp, (ObjRef)obj);

	 }

       /* CQ159309 */
    if (doPrintGCMark == TRUE)
    {
        WRITE_TO_XML_DUMP("</StaticObjs>");

        WRITE_TO_XML_DUMP("<CachedObjs>");
    }


    mark_object_prefix(gp, gp->nomem_exception);
    mark_object_prefix(gp, gp->thrown_exception);

    /* CQ159309 */
    if (doPrintGCMark == TRUE)
    {
        WRITE_TO_XML_DUMP("</CachedObjs>");

        WRITE_TO_XML_DUMP("<PersistentObjs>");
    }

    /* JamesW(NDS) added support for persistent objects */
    mark_persistent_objects_prefix(gp);

    /* CQ159309 */
    if (doPrintGCMark == TRUE)
    {
        WRITE_TO_XML_DUMP("</PersistentObjs>");
    }


}


/*
* After all live objects have been found, traverse the Java heap and
* move up all live objects to the start of the heap.  The fact that each
* Java object starts with its own reference is used here to determine whether
* the object has been marked or not.
* The algorithm I was planning on using requires the reference value to
* be saved in the heap, so you can look back.  ack.  an extra 4 bytes
* overhead per Java object.
*/
void
compact(Globals *gp)
{
    u32 *data;
#ifdef OFFSET_BASED_FREEZE
    u32 *ptr;
    u16  first_slot = 0;
#else
    u32 **ptr;
#endif
    u32 len;
    u32 offset;
    ObjRef obj_header;
    u32 dest;
    u16 obj_size;
    u16 table_index;
    u32 src;
#if MC_ENABLE_TRACE_GC
    u32 objs_freed = 0;
    u32 words_freed = 0;
#endif

    MC_TRACE_GC(("In compact\n"));

    /* clear the class cache entries which aren't live */
    /* NOTE: possibly compact entries? */
    for(src=0; src<gp->ccache_used; src++) {
        u16 slot = gp->ccache[src];
        if (slot && !IS_MARKED(gp, slot)) {
            gp->ccache[src] = 0;
        }
    }

    /* clear the ldc cache entries which aren't live */
    for (src = 0; src < gp->fdg.next_buffer_id; src++) {
        if (gp->fdg.fd_buffers[src] != NULL && gp->fdg.fd_buffers[src]->ldc_cache != NULL) {
            u32 i;
            ObjRef o;
            for (i = 0; i < gp->fdg.fd_buffers[src]->num_constants; i++) {
                o = gp->fdg.fd_buffers[src]->ldc_cache[i];
                if ((o != 0) && (GET_OBJPTR(gp, o) != (u8 *)1) &&
                    (GET_OBJPTR(gp, o) == (u8 *)0 || !IS_MARKED(gp, o))) {
                    MC_TRACE_GC(("clearing constant %ld %ld %lx\n", src, i, o));
                    gp->fdg.fd_buffers[src]->ldc_cache[i] = 0;
                }
            }
        }
    }


    data = gp->java_heap->data;
    offset = 0;
    dest = 0;
    len = gp->java_heap->next_free;
    while (offset < len) {
        obj_header = (ObjRef)*(data + offset);
        obj_size = get_obj_size(gp, obj_header);
        obj_size++;
        table_index = (u16)(obj_header & 0xFFFFL);
#ifdef MCHAI_64K_CLASSES_SUPPORTED
        if (IS_MARKED(gp, obj_header)) {
            /* This object is marked, so keep it around */
			UN_MARK(gp, obj_header);
#else
 		if ((obj_header & GC_MARK_BIT) == GC_MARK_BIT) {
            /* This object is marked, so keep it around */
            *(ObjRef *)(data + offset) &= ~GC_MARK_BIT;
#endif
            if (dest != offset) {
#ifdef OFFSET_BASED_FREEZE
                gp->object_table[table_index] = dest + 1;
#else
                gp->object_table[table_index] = (data + dest + 1);
#endif

                PDmemmove(data+dest, data + offset, obj_size<<2);
            }
            offset += obj_size;
            dest += obj_size;
        } else {
        #if 0
            if ((obj_header & GC_FINALIZE_BIT) == GC_FINALIZE_BIT) {
                /* if object is marked as a finalize object, attempt to */
                /* call the finalizer before deleting the object */
                finalize(gp, obj_header);
            }
        #endif
            /* Unreferenced object */
            /* Link the table entry back into the free list */
            MC_TRACE_GC(("Freeing obj 0x%lx\n", obj_header));
            uChaiInvokeFinalizer( gp, obj_header );     /* NATIVE_FINALIZERS: */
#ifdef OFFSET_BASED_FREEZE
            gp->object_table[table_index] = gp->free_list;
            gp->free_list = table_index;
#else
            gp->object_table[table_index] = (u32 *)gp->free_list;
            gp->free_list = &(gp->object_table[table_index]);
#endif
            gp->free_slots++;

			PROFILING_OBJECT_COMPACT;

            offset += obj_size;
#if MC_ENABLE_TRACE_GC
            objs_freed++;
            words_freed += obj_size;
#endif
#if HEAP_STATS
            gp->objects_collected++;
            gp->bytes_collected += (obj_size * sizeof(u32));
#endif
        }
    }
    /* Reset the next_free counter now */
    gp->java_heap->next_free = dest;

#ifdef OFFSET_BASED_FREEZE
    first_slot = (*(gp->java_heap->data) & 0xFFFFL);

    /* Release unused zero-length object table slots */
    for (table_index = MCP_OBJTABLE_START_OFFSET; table_index < MCP_OBJTABLE_SIZE; table_index++) {
        ptr = &gp->object_table[table_index];

        if((*ptr) == 0) {
            /* add it to the free list */
            *ptr = gp->free_list;
            gp->free_list = table_index;
            gp->free_slots++;

			PROFILING_OBJECT_COMPACT;


#if MC_ENABLE_TRACE_GC
            objs_freed++;
#endif
        } else if((u32) (*ptr) == 1) {
            if (first_slot == table_index)
            {
                /*
                 *  First object in the heap will have the index as 1 in the
                 *  object_table. Marked object's slots will be also have the
                 *  value in object_table as 1. This section will remove the
                 *  marked objects. Avoiding this removal, if the index matches
                 *  with that of first object's slot index.
                 */
                continue;
            }
            /* live zero-length object */
            *ptr = 0;
        }
    }

#else /* OFFSET_BASED_FREEZE */

    /* Release unused zero-length object table slots */
    for (table_index = 1, ptr = &gp->object_table[1];
    table_index < MCP_OBJTABLE_SIZE; table_index++, ptr++) {
        if(!(*ptr)) {
            /* add it to the free list */
            *ptr = (u32*) gp->free_list;
            gp->free_list = ptr;

            gp->free_slots++;

			PROFILING_OBJECT_COMPACT;

#if MC_ENABLE_TRACE_GC
            objs_freed++;
#endif
#ifdef ENABLE_LP64_SUPPORT
        } else if((uintptr_t) (*ptr) == 1) {
#else
        } else if((u32) (*ptr) == 1) {
#endif
            /* live zero-length object */
            *ptr = 0;
        }
    }
#endif /* OFFSET_BASED_FREEZE */

#if MC_ENABLE_TRACE_GC
    MC_TRACE_GC(("compact: freed %ld objs and %ld words\n", objs_freed,
        words_freed));
#endif
}

#if defined VM_DEBUG && defined CONSISTENCY_CHECKS
void
validate_free_list(Globals *gp) {
#ifdef OFFSET_BASED_FREEZE
    u32 free_list = gp->free_list;
    u32 free_slots = gp->free_slots;

    while (free_slots-- > 0) {
        int idx = free_list;

        if (idx <= MCP_OBJTABLE_START_OFFSET || idx >= MCP_OBJTABLE_SIZE) {
            PDabort("Invalid free list element");
        }
        free_list =  gp->object_table[free_list];
    }

    if (free_list != MCP_OBJTABLE_SIZE) {
        PDabort("Error verifying free list tail");
    }
#else /* OFFSET_BASED_FREEZE */
    u32** free_list = gp->free_list;
    u32 free_slots = gp->free_slots;

    while (free_slots-- > 0) {
        int idx = free_list - gp->object_table;

        if (idx <= 1 || idx >= MCP_OBJTABLE_SIZE) {
            PDabort("Invalid free list element");
        }
        free_list = (u32 **) *(free_list);
    }

    if (free_list != &gp->object_table[MCP_OBJTABLE_SIZE]) {
        PDabort("Error verifying free list tail");
    }
#endif /* OFFSET_BASED_FREEZE */
}
#endif


/*Function to clear Marking -sabir */
void ClearMarking(Globals *gp)
{
	u16 table_index = 0;
#ifndef MCHAI_64K_CLASSES_SUPPORTED
    u32 *objdata = 0;

#ifdef OFFSET_BASED_FREEZE
    u32 *ptr = 0;
	table_index =  MCP_OBJTABLE_START_OFFSET;
#else
    u32 **ptr = 0;
	table_index = 1;
#endif
	while(table_index < MCP_OBJTABLE_SIZE)
	{
        ptr = &gp->object_table[table_index];

        if((*ptr) != 0)	/* Taking care of Zero-length objects */
        {
#ifdef OFFSET_BASED_FREEZE
           objdata = ((u32*) (gp->java_heap->data + (*ptr)));

#else
            objdata = ((*ptr));
#endif

#ifdef ENABLE_LP64_SUPPORT
                if((uintptr_t) objdata == 1  ) {
#else
			    if((u32) objdata == 1  ) {
#endif
					table_index++;
					continue;
			}
            /* Clear the high order bits used by GC */
            /* objdata[0] &= GC_BITS_MASK;*/
			if(IS_MARKED_OBJ(objdata)){

			UN_MARK_OBJ(objdata);

			}
		}

		table_index++;
    }
#else
	for(table_index = 0 ; table_index < MCP_OBJTABLE_SIZE; table_index ++)
	{
		UN_MARK(gp, table_index);
	}
#endif
}

/*
* Main garbage collection routine.  Marks all live objects, and then
* compacts the Java heap. No error status is returned.  Usually, callers
* of this routine will re-try their allocation after calling
* collect_garbage once.  If the allocation fails a second time, then
* we are really out of memory, and should throw an exception.
*
* Usually, an object is marked by setting a special bit in its
* heap memory.
* But zero-length objects (e.g. java.lang.Object instance or empty strings),
* have no heap storage, only an object table entry which is null. During
* GC, we mark a zero length objects by setting its object table entry to
* 1 (which is not a valid word pointer).
*/
void
collect_garbage(Globals *gp)
{
	PROFILING_AUTO_GC_START;

#if defined VM_DEBUG && defined CONSISTENCY_CHECKS
    u32 free_slots = gp->free_slots;
#endif
    MC_TRACE_GC(("In collect_garbage\n"));
    MC_TRACE_GC(("Before GC: free objs = %ld/%d, free words = %ld/%ld\n",
        gp->free_slots, MCP_OBJTABLE_SIZE,
        (gp->java_heap->size - gp->java_heap->next_free),
        gp->java_heap->size));

#ifdef VM_DEBUG
    gp->gc_counter++;
#endif

#if HEAP_STATS
    gp->gc_called++;
#endif

    mark(gp);

#ifdef MC_TRACE_DUMP
    dump_java_heap(gp);
#endif

    compact(gp);

#if defined VM_DEBUG && defined CONSISTENCY_CHECKS
    if (free_slots > gp->free_slots) {
        PDabort("GC consumed free slots!");
    }
    validate_free_list(gp);
#endif

#ifdef MC_TRACE_DUMP
    dump_java_heap(gp);
#endif
    MC_TRACE_GC(("After GC: free objs = %ld, free words = %ld\n",
        gp->free_slots, (gp->java_heap->size - gp->java_heap->next_free)));

	PROFILING_AUTO_GC_END;
}


/*
* Ensures that there is sufficient memory in the java heap, to allocate
* given number of objects. Garbage collection is performed if necessary,
* but atmost once.
*
* words:       total raw object memory, in 32 bit words
* objects:     number of objects
*
* Returns 1 if there is sufficient memory, 0 otherwise
*/
int ensure_memory(Globals *gp, u16 words, u16 objects)
{
    int did_gc;
    Heap *h;

    /* need extra word (back ref) for each object */
    words += objects;

    h = gp->java_heap;
    did_gc = 0;

#if GC_STRESS
    if (do_gc) {
        collect_garbage(gp);
        did_gc = 1;
    }
#endif

    while((gp->free_slots < objects) || (h->size - h->next_free) < words) {
        if(did_gc) {
            MC_TRACE_GC(("Ensure memory failed!\n"));
            MC_TRACE_GC(("Need %d words, %d objects\n", words, objects));
            MC_TRACE_GC(("Have %d words, %d objects\n", h->size - h->next_free,
                gp->free_slots));
            if (gp->free_slots < objects) {
                gp->vmerr_info = MCErr_nomem_out_of_objects;
            }
            return 0;
        }

        did_gc = 1;
        MC_TRACE_GC(("Triggering GC: want %d words\n", words));
#if HEAP_STATS
        if (gp->free_slots < objects) {
            gp->gc_called_objtable++;
        }
        if ((h->size - h->next_free) < words) {
            gp->gc_called_bytes++;
        }
#endif
        collect_garbage(gp);
    }

#if HEAP_DEBUG
    /*
    This reallocation helps detect bad pointers to heap objects,
    which may be invalidated by GC.
    */
    if(!heap_debug_skip) {
        PDdebug_heap_reallocate(gp);
    }
#endif

    return 1;
}


/*
* When allocating a new Java object, use the class ID to get the
* FDClass data structure.  This will tell us how big the object needs
* to be.  We also need to allocate an entry in the object table.
* If we are out of object table entries, we need to run GC.
* Once we have an object table entry, we need to allocate space in the
* global Java heap for the object.  The allocated object is initialized
* to 0.
* If a non-zero size argument is supplied, then it is used instead of getting
* the size from the cls object.  This is useful in creating string objects.
* The size argument is the number of 32-bit words to allocate.
*/
ObjRef
allocate_object(Globals *gp, ClassID cls, u32 size)
{
#if defined __JAVA_PROFILE__
    if(gbProfilingEnabled){
        Class *clspTemp = GET_CLASS(gp,cls);
        u32 instanceSize = clspTemp->instance_size;
        struct mchai_lib_meth_info_s info;
        FDMethod *methp;
        VM_Thread *thr = gp->thread_info;
        StackFrame *st_fr = thr->frame_stack;
        int rc = 0;

        if(st_fr){
            methp = st_fr[thr->top_frame].methp;
            info.profiler_flag = PROFILER_FLAG_MEM;
            info.u.mem.class_hash = clspTemp->hash_id;
            info.u.mem.meth_hash  = methp->name_hash;
            info.u.mem.owner_class_hash = methp->owner_cls_hash;
            info.u.mem.instance_size = instanceSize;
            info.u.mem.reserved = 0;
            rc = sendto(j_socket_fd, (char *)&info, sizeof(info), 0, (struct sockaddr *)&j_sa, sizeof(j_sa));
            if(rc <= 0){
                printf("%s:%d sendto returned %d, errno = %d (%s)\n", __FUNCTION__, __LINE__,
                rc, errno, strerror(errno));
                mchai_stop_profiling();
            }
        }
    }
#endif /* __JAVA_PROFILE__ */

    ObjRef retval = 0;
    u16 obj_slot = 0;
    Class *clsp;
    u32 objsize;
    u32 *objdata;
    u32 i;
	PROFILING_OBJECT_ALLOC_DECL;

    if (size > 0xFFFFL)
    {
    /*CQ#68702.
    If the array size is greater than 65535
    it should give an IllegalArgumentException
        */
        f_err_code = (BOOLEAN)ILLEGAL_ARRAY_INDEX;
        return 0;
    }

    if (size > 0)
    {
        objsize = (u16)size;
    } else {
        clsp = GET_CLASS(gp, cls);
        objsize = clsp->instance_size;
    }

    /* NOTE: for a zero length object, this check is off by a word */
    if(ensure_memory(gp, (u16)objsize, 1) == 0) {
        return 0;
    }

    /* allocate slot */
#ifdef OFFSET_BASED_FREEZE
    obj_slot = (u16)gp->free_list;
    gp->free_list = gp->object_table[gp->free_list];
#else
    obj_slot = (u16)(PTR_DIFF(gp->free_list, gp->object_table));
    gp->free_list = (u32 **)*(gp->free_list);
#endif
    gp->free_slots--;
#if HEAP_STATS
    if ((MCP_OBJTABLE_SIZE - gp->free_slots) > gp->max_objtable) {
        gp->max_objtable = MCP_OBJTABLE_SIZE - gp->free_slots;
    }
    gp->objects_allocated++;
#endif

    if (objsize > 0) {
        /* need an extra word for back-reference to object table slot */
        objsize += 1;

        /* this can't fail */
        objdata = (u32 *) Heap_allocate(gp->java_heap, objsize);

        if(objdata == 0) {
            PDabort("Internal error during object allocation");
        }

#ifdef OFFSET_BASED_FREEZE
        /* Let the user see only the real data, not the back pointer */
        gp->object_table[obj_slot] = objdata + 1 - gp->java_heap->data;
#else
        gp->object_table[obj_slot] = objdata+1;
#endif

        for (i = 1; i < (int)objsize; i++) {
            objdata[i] = 0;
        }
    } else {
        objdata = 0;
        gp->object_table[obj_slot] = 0;
    }
    MC_TRACE_GC(("Allocated slot 0x%x with pointer 0x%08lx, class 0x%x,"
        " size %d\n",
        obj_slot,
        gp->object_table[obj_slot], cls, objsize));

    /* Save the object type in the reference */
    retval |= ((u32)cls << 16);

    /* Clear the high order bits used by GC */
#ifndef MCHAI_64K_CLASSES_SUPPORTED
    retval &= GC_BITS_MASK;
#else
	SET_GC_BYTE_SLOT(gp, obj_slot, 0);
#endif
    /* Save the object table id */
    retval |= obj_slot;
    if (objdata) {
        objdata[0] = (u32)retval;
    }

	PROFILING_OBJECT_ALLOCATE;

    return retval;
}

/*
* Use the Java stack as temporary storage when creating the dimensions
* of this array.  We need two words per dimension of temporary storage,
* so make sure we have that much space on the Java stack before starting.
* Create nested arrays depth first.  Even though the operand stack is
* used a scratch storage in this routine, this routine does not push
* the final array on the stack - we let the main interpreter loop do
* that. cls must refer to an array class.
*/
ObjRef
allocate_multidimarray(Globals *gp, ClassID cls, u8 num_dims, i32 *dims,
                       i32 *neg_dim)
{
    FDArray *arrp;
    int max_dim;
    int elem_size;
    int curr_dim; /* current dimension we're working on */
    i32 ele_index; /* number of elems left to create in current dimension */
    i32 dim_size;
    u32 num_bytes;
    ObjRef new_array;
    short base_type;
    int len_size;
    ClassID curr_cls;
    ObjRef *arr_addr;
    i32 *sp;
    i32 req_mem = 0, num_arrays, num_slots;
	u16 *local_pointer = NULL;

#if defined VM_DEBUG && defined CONSISTENCY_CHECKS
    u32 gc_cnt;
#endif

    *neg_dim = 0;

    if ((PTR_DIFF(dims, gp->ready_queue->data_stack)) < ((u32)num_dims * 2)) {
        /* We don't have enough room on the data stack for temp storage */
        return 0;
    }
    arrp = (FDArray *)GET_CLASS(gp, cls);
    max_dim = arrp->depth;

    /* Make all dimension lengths 0-based */
    max_dim--;
    num_dims--;
    /* JamesW : Incremental FDR support : The class ID is read from the code and may
    therefore require modification before using it as an index into the classes
    array */
    base_type = getArrayBaseType (gp, cls);

    if (IS_PRIM_ARRAY(arrp)) {
        elem_size = 1 << (base_type & 0x3);
        if (base_type & 0x2) {
            len_size = 4;
        } else {
            len_size = 2;
        }
    } else {
        elem_size = sizeof(ObjRef);
        len_size = 4;
    }

    /* first pass calculates required amount of memory */

    num_slots = 0;      /* total refs to allocate */
    num_arrays = 1;     /* num of arrays for given dimension */
    for(curr_dim = 0; curr_dim <= num_dims; curr_dim++) {
        dim_size = dims[num_dims - curr_dim];

        if(dim_size < 0) {
            *neg_dim = 1;
            return 0;
        }

        if (dim_size >= 0xFFFFL) {
            /* required to prevent numeric overflow */
            return 0;
        }

        if (curr_dim == max_dim) {
            /* Actually allocating elements, not arrays */

            num_bytes = (u32)dim_size * elem_size;
            num_bytes += len_size;
            num_bytes = ROUNDUP4(num_bytes);
        } else {
            num_bytes = dim_size * sizeof(ObjRef);
            num_bytes += 4;
        }

        req_mem += (i32)(num_bytes >> 2) * num_arrays;

        if(req_mem >= 0xFFFFL)
            return 0;

        num_slots += num_arrays;
        num_arrays *= dim_size;

        if(dim_size == 0)
            break;
    }

    if(ensure_memory(gp, (u16)req_mem, (u16)num_slots) == 0) {
        return 0;
    }

    sp = dims;
    curr_dim = 0;
    ele_index = 1;
    curr_cls = cls;
    arr_addr = (ObjRef *)(--sp);

#if defined VM_DEBUG && defined CONSISTENCY_CHECKS
    gc_cnt = gp->gc_counter;
#endif

    while (1) {
        dim_size = dims[num_dims - curr_dim];
        if (curr_dim == max_dim) {
            /* Actually allocating elements, not arrays */
            num_bytes = (u32)(dim_size * elem_size);
            num_bytes += len_size;
            num_bytes = ROUNDUP4(num_bytes);
            cls = curr_cls;
        } else {
            num_bytes = dim_size * sizeof(ObjRef);
            num_bytes += 4;
            cls = curr_cls;
        }

#if HEAP_DEBUG
        /*we called ensure_memory up front, so we don't want to move heap now*/
        heap_debug_skip = 1;
#endif
#if GC_STRESS
        do_gc = 0;
#endif
        new_array = allocate_object(gp, cls, (u16)(num_bytes >> 2));
#if HEAP_DEBUG
        heap_debug_skip = 0;
#endif
#if GC_STRESS
        do_gc = 1;
#endif
        if (!new_array) {
            return 0;
        }
		if((local_pointer = (u16 *)GET_OBJPTR(gp, new_array)) != NULL)
		{
			*(local_pointer) = (u16)dim_size;
		}
		if(arr_addr != NULL)
		{
        	*arr_addr++ = new_array;
		}
		else
		{
			return 0;
		}
        ele_index--;
        if (curr_dim < num_dims && (dims[num_dims - curr_dim] > 0)) {
            /* We have more levels to go, so save the address of the next */
            /* array to be created on the stack, along with the type */
            /* and current index. */
#ifdef ENABLE_LP64_SUPPORT
            /*Split the address in two parts and store in two stack words. One stack word is 32 bit.*/
            *--sp = (i32)(((unsigned long int)arr_addr & (unsigned long int)0xFFFFFFFF00000000) >> 32);
            *--sp = (i32)((unsigned long int)arr_addr & (unsigned long int)0x00000000FFFFFFFF);
#else
            *--sp = (i32)arr_addr;
#endif
            --sp;
            *(u16 *)sp = (u16)ele_index;
            *(((ClassID *)sp) + 1) = cls;
            arr_addr = JARRAY_OBJREF_DATA(gp, new_array);
            ele_index = dims[num_dims - curr_dim];
            /* JamesW : Incremental FDR support : The class ID is read from the code and may
            therefore require modification before using it as an index into the classes
            array */
            curr_cls = getArrayElemType (gp, cls);
            /* Need to get the cls of the "superclass" of this array */
            curr_dim++;
            continue;
        }

        while (ele_index == 0) {
            if (curr_dim == 0) {
                break;
            }
            /* Pop off the current dimension and go back up one */
            --curr_dim;
            ele_index = *(u16 *)sp;
            curr_cls = *(((ClassID *)sp) + 1);
            ++sp;
#ifdef ENABLE_LP64_SUPPORT
            /*Read the complete address value from stack and increment stack pointer by 64 (32*2)*/
            arr_addr = (ObjRef *) *(uintptr_t *)sp;
            sp++;
            sp++;
#else
            arr_addr = (ObjRef *)(*sp++);
#endif
        }
        if ((ele_index == 0) && (curr_dim == 0)) {
            break;
        }
    }

#if defined VM_DEBUG && defined CONSISTENCY_CHECKS
    if(gc_cnt != gp->gc_counter)
        PDabort("Error: gc called in allocate_multidimarray");
#endif

    new_array = (ObjRef)(*sp++);
    return new_array;
}


/*
Allocates a primitive array from heap
Returns the new object reference
*/
ObjRef
allocate_primarray(Globals *gp, i16 array_type, i32 length)
{
    ObjRef tmpObj;
    u32 array_size;
	u16 *local_pointer = NULL;

    if (length >= 0xFFFFL) {
        /* required to prevent numeric overflow */
        f_err_code = (BOOLEAN)ILLEGAL_ARRAY_INDEX;
        /*CQ#68702. if the array size is greater than 65534
        it should give an IllegalArgumentException
        */
        return 0;
    }

    /* JamesW (NDS) added comments as to how this works.... ref the Java VM
    spec, section 6, description of newarray opcode
    array_type value   array base type    (array_type&0x3)  (1 << array_type&0x3)
    4  (0100)           boolean             0               1
    5  (0101)           char                1               2
    6  (0110)           float               2               4
    7  (0111)           double              3               8
    8  (1000)           byte                0               1
    9  (1001)           short               1               2
    10 (1010)           int                 2               4
    11 (1011)           long                3               8
    */

    array_size = (u32)(length*((u32)1 << (array_type & 0x3)));
    array_size += 2; /* to store length of array */
    if (array_type & 0x2) {
        /* add padding for float, double, int & long array types */
        array_size += 2; /* padding before first array element */
    }
    array_size = ROUNDUP4(array_size);
    array_size >>= 2;   /* make into 32 bit word allocation size */

    /* All arrays basically act like objects, sort of */
    tmpObj = allocate_object(gp, array_type, array_size);
    if (tmpObj)
	{
		if((local_pointer = (u16 *)GET_OBJPTR(gp, tmpObj)) != NULL)
			*(local_pointer) = (u16)length;
	}
    return tmpObj;
}


/*
Create and return a string object of the specified length, containing
the data pointed to by utf8_data.  This function is used to implement
the ldc instruction for strings. The utf8 string needs to be expanded
into Java characters.  A string object contains 2 bytes of size information
followed by the actual Java characters.  Since this is not an object
that can be represented using normal Java syntax, all string methods
must be implemented inside the VM.
*/
ObjRef
create_string_constant(Globals *gp, i32 utf8_len, u8 *utf8_data)
{
    u16 *java_chars;
    i32 i, length;
    int obj_size;
    ObjRef str_obj;

    if(!utf8_len) {
        str_obj = allocate_object(gp, CLSID_STRING, (u16)0);
        return str_obj;
    }

    /* compute string length */
    length = utf8_len;
#ifndef NO_UNICODE
    for(i=0; i<utf8_len; i++)
        if(utf8_data[i] & 0x80) {
            if( utf8_data[i] & 0x20 ) {
                length--; i++;
            }
            length--; i++;
        }
#endif

        obj_size = (int)(length + 1);
        obj_size = ROUNDUP2(obj_size);
        obj_size >>= 1;
        str_obj = allocate_object(gp, CLSID_STRING, (u16)obj_size);
        if (!str_obj) {
            return str_obj;
        }
        java_chars = (u16 *)(GET_OBJPTR(gp, str_obj) + sizeof(u16));
		if(java_chars != NULL)
		{
        	java_chars[-1] = (u16)length;
		}

#ifndef NO_UNICODE
        /* Convert from utf8 format */
        for (i = 0; i < length; i++)
            if( (*utf8_data) & 0x80 ) {
                if ((*utf8_data) & 0x20) {
                    java_chars[i] = (u16)((*utf8_data++ & 0xf) << 12);
                    java_chars[i] += (u16)((*utf8_data++ & 0x3f) << 6);
                }
                else {
                    java_chars[i] = (u16)((*utf8_data++ & 0x1f) << 6);
                }
                java_chars[i] += (u16)((*utf8_data++) & 0x3f);
            }
            else
                java_chars[i] = *utf8_data++;
#else
            /* Treat as ascii */
            for (i = 0; i < length; i++) {
                java_chars[i] = utf8_data[i];
            }
#endif

            return str_obj;
}

/*
Allocate data for an existing zero-length string, including the 2
bytes of size information.
Returns a pointer to the string data
*/
u16 *
allocate_string(Globals *gp, ObjRef obj, jint length)
{
    int new_len = (int)(ROUNDUP4((length+1)<<1) >> 2);
    ObjRef *new_carrP;

    if(ensure_memory(gp, (u16)new_len, 1) == 0)
        return 0;

    new_carrP = (ObjRef *) Heap_allocate(gp->java_heap, (u16)(new_len+1));

    if(new_carrP == 0) {
        PDabort("Internal error during object allocation");
    }

    *new_carrP = obj;
    ++new_carrP;
    SET_OBJPTR(gp, obj, (u32 *)new_carrP);
    MC_TRACE_GC(("Setting string obj %lx to pointer %lx\n", obj, new_carrP));

    *(u16 *)new_carrP = (u16)length; /* set string length */

	PROFILING_OBJECT_ALLOC_STRING;

    return (u16 *)new_carrP;
}

/* Pull in execute_native() implementation */
/* #include "mchai_native_intf.c" */

/*
* This function finds implementations for all the native methods
* required by the application. If any method implementation cannot
* be found, an error is returned.
* Otherwise, the natv_idx_map structure (described below) is constructed
* and zero is returned.
*
* The following data structures are used:
*
* vm_natvfn_tab:
*  table which describes each native method implemented by the VM. Currently
*  it only has a 32-bit unsigned int which is a hash value generated
*  from the fully qualified java native method name. The index of a native
*  method in this table is known as the 'VM index'. During runtime, the
*  VM uses this index (in conjuction with a big switch statment) to map
*  bytecode invocations to the native method implementation.
*  Code for the vm_natvfn_tab table and the switch statement are generated
*  by the NativeGen tool.
*
* fd_natvfn_tab:
*  this table is a portion of a FreezeDry file, which describes all the
*  native methods required by the application. Currently this only
*  contains a 32-bit unsigned int, which is a hash value generated from
*  the fully qualified java native method name. The index of a native
*  method in this array is known as the 'FD index'. FD indexes are
*  sequentially assigned, starting from zero, in an arbitrary fashion,
*  by the FreezeDry concentrator tool. The method info structure for
*  a native method contains its 'FD index'.
*
* natv_idx_map:
*  this is an array of unsigned integers, which maps an 'FD index' to the
*  corresponding 'VM index'.
*
* NOTE:
*  the mapping from native method names to hash values must be unique.
*  it is assumed that collisions are handled in NativeGen or the
*  FreezeDry concentrator.
*/
MCError
resolve_natv_meths(Globals *gp, u16 fd_buffer_id) {
    FDHeader *fdbuf = gp->fdg.fd_buffers[fd_buffer_id];
    u32 *fd_natvfn_tab = NATIVE_HASH(fdbuf);
    u16 natv_count = fdbuf->num_native_methods;
    u16 i, j;

    if (natv_count == 0) {
        return MCErr_no_error;
    }

    /* Allocate the map */
    gp->natv_idx_map = PDalloc(sizeof(u16) *(u32) natv_count);
    if (!gp->natv_idx_map) {
        return MCErr_nomem_natv_idx_map;
    }

    for (i=0; i<natv_count; i++)
    {
        /* for each required native method, */
        /* search for its implementation in VM */
        j = (u16)vm_natv_idx(fd_natvfn_tab[i]);

        if (j < NATVFN_COUNT)
        {
            /* implementation was found */
            /* setup a mapping from FD index to VM index */
            gp->natv_idx_map[i] = j;
        }
        else
        {
            /* no implementation exists */
            /* catch the error at runtime if the method is called */
            gp->natv_idx_map[i] = INVALID_ID_U16;
            /* but print a warning message anyway */
            EPGE_DBG(("Cannot locate native method implementation for "
                " idx = %d  hash = 0x%x\n", i, fd_natvfn_tab[i]));
        }
    }

    return MCErr_no_error;
}


/*
* Call this routine to register that an exception has occurred on the
* current thread.  The class type of the exception is supplied in
* excep_id, and an exception object is created and saved in the
* thrown_exception field of Globals.  The third argument is extra
* information about the exception (used mainly for VirtualMachine errors),
* which can either be 0 or a non-zero MCErr value.  Note that only if
* info is non-zero will it be saved in the vmerr_info field of Globals.
*/
void
signal_exception(Globals *gp, i16 excep_id, MCError info)
{
    ObjRef tmpObj;
    f_MchaiErrorState = excep_id;
    switch (excep_id)
    {
    case FD_errTHROWABLE:
        MC_TRACE_EXCEP(("Handling exception FD_errTHROWABLE"));
        break;
    case FD_errEXCEPTION:
        MC_TRACE_EXCEP(("Handling exception FD_errEXCEPTION"));
        break;
    case FD_errERROR:
        MC_TRACE_EXCEP(("Handling exception FD_errERROR"));
        break;
    case FD_errRUNTIME:
        MC_TRACE_EXCEP(("Handling exception FD_errRUNTIME"));
        break;
    case FD_errMATH:
        MC_TRACE_EXCEP(("Handling exception FD_errMATH"));
        break;
    case FD_errINDEX:
        MC_TRACE_EXCEP(("Handling exception FD_errINDEX"));
        break;
    case FD_errARRAY_INDEX:
        MC_TRACE_EXCEP(("Handling exception FD_errARRAY_INDEX"));
        break;
    case FD_errNEG_ARRAY_SIZE:
        MC_TRACE_EXCEP(("Handling exception FD_errNEG_ARRAY_SIZE"));
        break;
    case FD_errARRAY_STORE:
        MC_TRACE_EXCEP(("Handling exception FD_errARRAY_STORE"));
        break;
    case FD_errCLASS_CAST:
        MC_TRACE_EXCEP(("Handling exception FD_errCLASS_CAST"));
        break;
    case FD_errSTRING_INDEX:
        MC_TRACE_EXCEP(("Handling exception FD_errSTRING_INDEX"));
        break;
    case FD_errNULL_PTR:
        MC_TRACE_EXCEP(("Handling exception FD_errNULL_PTR"));
        break;
    case FD_errILLEGAL_MONITOR:
        MC_TRACE_EXCEP(("Handling exception FD_errILLEGAL_MONITOR"));
        break;
    case FD_errILLEGAL_THREAD:
        MC_TRACE_EXCEP(("Handling exception FD_errILLEGAL_THREAD"));
        break;
    case FD_errILLEGAL_ARG:
        MC_TRACE_EXCEP(("Handling exception FD_errILLEGAL_ARG"));
        break;
    case FD_errNUM_FORMAT:
        MC_TRACE_EXCEP(("Handling exception FD_errNUM_FORMAT"));
        break;
    case FD_errNO_SUCH_ELEM:
        MC_TRACE_EXCEP(("Handling exception FD_errNO_SUCH_ELEM"));
        break;
    case FD_errNO_MEMORY:
        MC_TRACE_EXCEP(("Handling exception FD_errNO_MEMORY"));
        break;
    case FD_errVM_ERROR:
        MC_TRACE_EXCEP(("Handling exception FD_errVM_ERROR"));
        break;
    default:
        MC_TRACE_EXCEP(("Handling unknown exception (%d)\n", excep_id));
        break;
    }
    /* Need to create a new exception object first */
    tmpObj = allocate_object(gp, excep_id, 0);
    if (!tmpObj) {
        tmpObj = gp->nomem_exception;
    }
    gp->event_mask |= MC_EVENT_EXCEPTION;
    gp->event_counter = 0;
    gp->thrown_exception = tmpObj;
    if (info != 0) {
        gp->vmerr_info = info;
    }
}
jobject signalExceptionEx(Globals *gp, i16 excep_id)
{
    ObjRef tmpObj;
	f_MchaiErrorState = excep_id;
    /* Need to create a new exception object first */
    tmpObj = allocate_object(gp, excep_id, 0);
    if (!tmpObj)
    {
       tmpObj = gp->nomem_exception;
    }
	gp->event_mask |= MC_EVENT_EXCEPTION;
    gp->event_counter = 0;
    gp->thrown_exception = tmpObj;
	return tmpObj;
}
i16 VM_GetLastErrorCode(void)
{
    return f_MchaiErrorState;
}

/*
* For a non-native method, this pushes a frame
* A native method is directly called
*/
void
call_method(Globals *gp, FDMethod *methp)
{
#ifdef NAME_TREES
        VM_Thread *thr = NULL;
#endif

#ifdef MC_THREADING
    VM_Monitor *monitor;
#endif
    int nargs;
    u16 mattr;
    /*
    CodeHeader *codehp;
    i32 *locals;
    */
    i32 *opstack;
#if (defined __JAVA_PROFILE__) || (defined JAVA_PROFILE)
    i32 enter_time_sec, enter_time_usec, time_sec, time_usec;
    short top_frame = (gp->ready_queue->top_frame) + 1;
#endif

    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
	PROFILING_TIME_DECLARATION(prev_time_native,curr_time_native,diff_time_native);

    gp->methp = methp;
    /*
    CQ#182364 To Remove Compiler Warning regarding unused variable
    codehp = CODE_HEADER(gp->methp);
    */

    /* check if any monitor was acquired for method */
#ifdef MC_THREADING
    if(gp->ready_queue->sync_monitor != MON_NULL) {
        monitor = IDX2MON(gp, gp->ready_queue->sync_monitor);
        gp->ready_queue->sync_monitor = MON_NULL;
    } else
        monitor = 0;
#endif

    mattr = gp->methp->flags;

    /* check to see if method is native - if so, handle differently */
    if ((mattr & ATT_NATIVE) == ATT_NATIVE) {
        u16 idx = (u16)gp->methp->code.native_index;

	PROFILING_JAVA_GET_START_TIME;
	PROFILING_NATIVE_GET_START_TIME;

#ifdef NAME_TREES
        thr = gp->ready_queue;
        if (gEnableMethodTrace)
        {
            if (gp->fdg.buf.data || gp->fdg.buf.base_data)
            {
                u8 *cls, *name, *sig;
                int i;
                char tmp[100];
                cls = get_tree_node_by_hash(gp->fdg.cls_tree, gp->methp->owner_cls_hash);
                name = get_tree_node_by_hash(gp->fdg.fld_meth_tree, gp->methp->name_hash);
                sig = get_tree_node_by_hash(gp->fdg.meth_sig_tree, gp->methp->sig_hash);
                sprintf ((char*)tempStringBuffer, "%*sCalling native method %d, %s.%s.%s (",
                    thr->top_frame," ",
                    idx, cls, name, sig);
                if (gp->Op_stack != NULL)
                {
                    if (gp->methp->num_args > 0)
                    {
                        for (i=gp->methp->num_args-1; i >= 1; i--)
                        {
                            sprintf (tmp, "0x%ld,",gp->Op_stack[i]);
                            strcat ((char*)tempStringBuffer, tmp);
                        }
                        sprintf (tmp, "0x%ld",gp->Op_stack[i]);
                        strcat ((char*)tempStringBuffer, tmp);
                    }
                }
                strcat ((char*)tempStringBuffer, ")\n");
#if MC_ENABLE_TRACE_INVOKE >= 1
                /* send to same place as all other VM debug */
                EPGE_DBG(((char*)tempStringBuffer));
#else
                /* Send to the log file */
                PDwrite_log_file((char*)tempStringBuffer);
#endif
            }
        }
#endif /* NAME_TREES */

#if (defined __JAVA_PROFILE__) || (defined JAVA_PROFILE)
        if (gbProfilingEnabled)
        {
            PDget_profiling_time(&enter_time_sec, &enter_time_usec);
        }
#endif

        execute_native(gp, idx);

		/*Reset the Flag to out of memory*/
		if(f_err_code == (BOOLEAN)ILLEGAL_ARRAY_INDEX)
		{
		  EPGE_ERROR_DBG(("Warning - ILLEGAL_ARRAY_INDEX exception thrown in Native !!!!"));
		  f_err_code = (BOOLEAN)OUT_OF_MEMORY;
		}

#if (defined __JAVA_PROFILE__) || (defined JAVA_PROFILE)
        if (gbProfilingEnabled)
        {
#ifdef __JAVA_PROFILE__
            i32 time_sec = 0;
            i32 time_usec = 0;
            struct mchai_lib_meth_info_s info;
            int rc = 0;
            PDget_profiling_time(&time_sec, &time_usec);

	    memset(&info, 0, sizeof(struct mchai_lib_meth_info_s));
            info.profiler_flag = PROFILER_FLAG_FUNC;
            info.u.func.class_hash = methp->owner_cls_hash;
            info.u.func.meth_hash  = methp->name_hash;
            info.u.func.sig_hash   = methp->sig_hash;
            info.u.func.entry_time = enter_time_sec*1000000 + enter_time_usec;
            info.u.func.exit_time  = time_sec*1000000 + time_usec;
            info.u.func.stack_frame = top_frame; /*gp->ready_queue->top_frame;*/
            rc = sendto(j_socket_fd, (char *)&info, sizeof(info), 0, (struct sockaddr *)&j_sa, sizeof(j_sa));
            if(rc <= 0){
                printf("sendto returned %d, errno = %d (%s)\n", rc, errno, strerror(errno));
                mchai_stop_profiling();
            }
#else /*The following code is for old JAVA profiling*/
            if (gp->fdg.buf.data || gp->fdg.buf.base_data) {
                u8 *cls, *name, *sig;

                PDget_profiling_time(&time_sec, &time_usec);
                time_sec -= enter_time_sec;
                time_usec -= enter_time_usec;
                if(time_usec < 0) {
                    time_usec += 1000000;
                    time_sec--;
                }
                PDmethod_called(
                    ((cls =
                    get_tree_node_by_hash(gp->fdg.cls_tree, methp->owner_cls_hash))
                    != 0) ?  cls : (u8 *)"x",
                    ((name = get_tree_node_by_hash(gp->fdg.fld_meth_tree, methp->name_hash))
                    != 0) ?  name : (u8 *)"x",
                    ((sig = get_tree_node_by_hash(gp->fdg.meth_sig_tree, methp->sig_hash))
                    != 0) ? sig : (u8 *)"x",
                    time_sec, time_usec);
            }
#endif
        }
#endif /* __JAVA_PROFILE__*/

        opstack = gp->Op_stack;
        /*
        CQ#182364 To Remove Compiler Warning regarding unused variable
        locals = gp->Locals;
        */
        if (IS_OBJECT(mattr)) {
            SET_REF(gp, TOS_P());
        } else if (!IS_VOID(mattr)) {
            if (IS_TWO_WORDS(mattr)) {
                CLEAR_REF2(gp, TOS_P());
            } else {
                CLEAR_REF(gp, TOS_P());
            }
        }

        /* Class.newInstance() fix */
        /* Since above native method pushes a stack frame */
        /* using a previously saved method doesn't work */
        /* Instead, recompute meth from top stack frame */

        /* gp->methp = prev_methp; */
        gp->methp = gp->curr_frame->methp;

#ifdef MC_THREADING
        /* release monitor lock if any */
        /* beware, thread may no longer be most eligible */
        if(monitor) release_monitor_lock(gp, monitor, thr);
#endif

		PROFILING_NATIVE_GET_TIME_DIFF;
		PROFILING_JAVA_GET_TIME_DIFF;

        return;
    }

    if (gp->methp->code.code_offset == 0) {
#ifdef NAME_TREES
        u8 *cls, *name, *sig;
        MC_TRACE_VMERR(("call_method: no code for method %s.%s%s\n",
            ((cls =
            get_tree_node_by_hash(gp->fdg.cls_tree, gp->methp->owner_cls_hash))
            != 0) ?  cls : (u8 *)"x",
            ((name = get_tree_node_by_hash(gp->fdg.fld_meth_tree, gp->methp->name_hash))
            != 0) ?  name : (u8 *)"x",
            ((sig = get_tree_node_by_hash(gp->fdg.meth_sig_tree, gp->methp->sig_hash))
            != 0) ? sig : (u8 *)"x"));
#else
        MC_TRACE_VMERR(("call_method: no code for method\n"));
#endif
        signal_exception(gp, FD_errVM_ERROR, MCErr_missing_code);
        return;
    }
    nargs = gp->methp->num_args;

    MC_TRACE_INVOKE_V(("Pre call: "
        "locals = %p, opstack = %p\n", gp->Locals, gp->Op_stack));
    /* save current pointer values to the current stack frame */
    gp->curr_frame->jpc = gp->Jpc;
    gp->curr_frame->opstack = (u16)PTR_DIFF(gp->Op_stack,
        gp->ready_queue->data_stack);
    /* update local pointers for new stack frame */
    gp->Locals = gp->Op_stack + nargs - 1;
    gp->Op_stack = gp->Op_stack + nargs - gp->methp->num_locals;
    /* allocate a new stack frame */
    gp->first_jpc = gp->Jpc = push_frame(gp, gp->methp, gp->ready_queue,
        gp->Locals);
    if (gp->Jpc == 0) {
#ifdef MC_THREADING
        /* release monitor lock if any */
        if(monitor) release_monitor_lock(gp, monitor, gp->ready_queue);
#endif

        MC_TRACE_VMERR(("call_method: Couldn't push new frame\n"));
        signal_exception(gp, FD_errVM_ERROR, gp->vmerr_info);
        return;
    }
    ++gp->curr_frame;

#ifdef MC_THREADING
    /* save monitor in the stack frame */
    if(monitor) gp->curr_frame->monitor = monitor;
#endif

    MC_TRACE_INVOKE_V(("New call: "
        "locals = %p, opstack = %p\n", gp->Locals, gp->Op_stack));
#ifdef FEATURE_MCHAI_DEBUGGER
	if(gp->ready_queue->method_entry == 1)
	{
		jlocation location;
		location.hi = 0;
		location.lo = ((unsigned int)gp->Jpc - (unsigned int)BYTECODES(gp->methp, CODE_HEADER(gp->methp)));
		MethodEntry(gp->ready_queue, gp->methp);
	}
#endif
}


/*
* Utility routine used by interpreter for array load/store ops
* Top two items on operand stack must be the array index and the
* array object ref respectively.
*
* The array ref isn't popped off. The offset parameter indicates
* the position of the elements, relative to the start of the array
*
* Returns:
*   array index, if successful, with pdata pointing to the array elements
*   -1 if unsuccessful. An exception is signalled.
*/
i32
fetch_array_TOS(Globals *gp, i32 *opstack, void **parr_data, int offset)
{
    i32 tmp_i32 = POP(); /* index */
    ObjRef tmpObj = (ObjRef)TOS();
    gp->Op_stack = opstack;

    if (!tmpObj) {
        signal_exception(gp, FD_errNULL_PTR, (MCError)0);
    } else if ((tmp_i32 < 0) || (tmp_i32 >= JARRAY_LEN(gp, tmpObj))) {
        signal_exception(gp, FD_errARRAY_INDEX,(MCError) 0);
    } else {
        *parr_data = GET_OBJPTR(gp, tmpObj) + offset;
        return tmp_i32;
    }

    return -1;
}


/*
* Pushes a long onto the stack
*/
i32 *
push_long(i32 *opstack, i64 l)
{
    PUSH(I64_HI(l));
    PUSH(I64_LO(l));
    return opstack;
}

/*
* Utility function to pop off 2 longs from stack
*/
i32 *
pop_longs(i32 *opstack, i64 *pl1, i64 *pl2)
{
    i32 i1, i2;
    i1 = POP();
    i2 = POP();
    *pl1 = I64_MAKE(i1, i2);

    i1 = POP();
    i2 = POP();
    *pl2 = I64_MAKE(i1, i2);
    return opstack;
}

#if (defined _DEBUG  || defined WIN32 || defined FEATURE_PERSIST_CRITICAL_ERROR)
/* Function: get_exception_name().
* Returns the name of the exception class of the specified excpetion object.
* when name trees are avaiable it gets the name of any class. When name
* tree is not available it returns the hardcoded class names of only the
* known java\lang exceptions */
static char* get_exception_name(Globals *gp, i32 exception_obj)
{

    /* extract the class ID from the object ID  */
    u16     classID = GET_OBJTYPE(exception_obj);
    char*   exception_name = NULL;

    /* if name tree is available then the get the class name directly
    * Otherwise, get the harcoded names for the known exceptions */
#ifdef NAME_TREES
    exception_name = get_cls_name(gp,classID);
#else
    switch (classID)
    {
    case FD_errTHROWABLE:
        exception_name = "java/lang/Throwable";
        break;
    case FD_errEXCEPTION:
        exception_name = "java/lang/Exception";
        break;
    case FD_errERROR:
        exception_name = "java/lang/Error";
        break;
    case FD_errRUNTIME:
        exception_name = "java/lang/RuntimeException";
        break;
    case FD_errMATH:
        exception_name = "java/lang/ArithmeticException";
        break;
    case FD_errINDEX:
        exception_name = "java/lang/IndexOutOfBoundsException";
        break;
    case FD_errARRAY_INDEX:
        exception_name = "java/lang/ArrayIndexOutOfBoundsException";
        break;
    case FD_errNEG_ARRAY_SIZE:
        exception_name = "java/lang/NegativeArraySizeException";
        break;
    case FD_errARRAY_STORE:
        exception_name = "java/lang/ArrayStoreException";
        break;
    case FD_errCLASS_CAST:
        exception_name = "java/lang/ClassCastException";
        break;
    case FD_errSTRING_INDEX:
        exception_name = "java/lang/StringIndexOutOfBoundsException";
        break;
    case FD_errNULL_PTR:
        exception_name = "java/lang/NullPointerException";
        break;
    case FD_errILLEGAL_MONITOR:
        exception_name = "java/lang/IllegalMonitorStateException";
        break;
    case FD_errILLEGAL_THREAD:
        exception_name = "java/lang/IllegalThreadStateException";
        break;
    case FD_errILLEGAL_ARG:
        exception_name = "java/lang/IllegalArgumentException";
        break;
    case FD_errNUM_FORMAT:
        exception_name = "java/lang/NumberFormatException";
        break;
    case FD_errNO_SUCH_ELEM:
        exception_name = "java/lang/NoSuchElementException";
        break;
    case FD_errNO_MEMORY:
        exception_name = "java/lang/OutOfMemoryError";
        break;
    case FD_errVM_ERROR:
        exception_name = "java/lang/VirtualMachineError";
        break;
    default:
        exception_name = "<Class name not available>";
        break;
    }
#endif
    return exception_name;

}
#endif

/*
* This is the main loop of the Java interpreter.  It is passed a starting
* "thread" of execution (even if only one thread is enabled), which is
* used to retrieve and store the entire execution context
* 0 is returned if the starting method of the thread returns successfully.
* A non-zero return code indicates an error occured
*/
MCError
execute_bytes(Globals *gp, VM_Thread *thr)
{
    /* These variables depend on the current thread and current frame */
    /* When method calls occur, or when threads are re-scheduled, */
    /* these fields need to be saved and restored, either from a thread */
    /* or frame context */
    int opcode;
    MCError rc = MCErr_no_error;

#ifdef FEATURE_JAVA_REFLECTION
    unsigned char reflection_flag = ENG_REFLECT_METHOD_INVOKE_NOT_CALLED;
    jlong tempReturn;
#endif
    /* Temporary variables used to implement various instructions */
    register u8 *jpc;
    register i32 *opstack;
    register i32 *locals;

#ifdef MC_THREADING
    u32 curr_sec = 0, curr_usec = 0;
#endif

    i32 tmp_i32;
    i32 tmp2_i32=0;
    int nargs;
    u16 methid;
    u16 fldid;
    ClassID clsid;
    register ObjRef tmpObj;
    ObjRef thisObj = 0;
    i32 *tp;
    u8 *cp;
    FDMethod *new_methp;
    FDField *fldp;
    FDHeader *fdbuf;
    /* i16 excep_id; */
    i64 tmp_i64;
    i64 tmp2_i64;
    jboolean just_done_jsr = MC_FALSE;
#ifdef MC_THREADING
    VM_Monitor *monitor;
    g_exec_interrupted_for_ev_hndling = 0;
#endif

#ifdef FEATURE_PERSIST_CRITICAL_ERROR
	UBYTE err[CRITICAL_ERROR_MSG_SIZE] = {0};
	USHORT len = 0;
#endif

    gp->curr_frame = &(thr->frame_stack[thr->top_frame]);
    gp->Locals = (i32 *)&(thr->data_stack[gp->curr_frame->locals]);
    gp->Op_stack = (i32 *)&(thr->data_stack[gp->curr_frame->opstack]);
    gp->methp = gp->curr_frame->methp;
    gp->Jpc = gp->curr_frame->jpc;
    gp->first_jpc = gp->Jpc;
    gp->event_counter = MCP_EVENT_TIMER;

    gp->thrown_exception = 0;   /* CQ9855 don't keep exception store from exception */
    gp->event_mask = 0;         /* Originally this routine wasn't re-entrant within a VM runtime */
    /* but now it is - so there is more state we need to init */

    opstack = gp->Op_stack;
    locals = gp->Locals;
    jpc = gp->Jpc;

    MC_TRACE_INVOKE_V(("Start: locals = %p, opstack = %p\n", locals, opstack));
    while (1) {
#ifdef FEATURE_MCHAI_DEBUGGER
		if(thr && thr->single_step)
		{
			jlocation location;
			location.hi = 0;
			location.lo = ((unsigned int)jpc - (unsigned int)BYTECODES(gp->methp, CODE_HEADER(gp->methp)));

			MC_SAVE_THREAD_CONTEXT(thr);
			ReachedSingleStepPosition(thr, gp->methp, location);
		}
#endif

#if defined(NAME_TREES) && defined(MC_THREADING) /* SJC(NDS) added defined(MC_THREADING) to remove the thread context output when not using threads */
        if (do_print_all_threads) {
            print_all_threads(gp);
            print_all_monitors(gp);
            do_print_all_threads = 0;
        }
#endif

        if (--gp->event_counter < 0) {
            /* Need to check system events and optionally switch threads */

            if (gp->event_mask != 0) {

                /* Handle exit events before anything */
                if ((gp->event_mask & MC_EVENT_EXIT) != 0) {
                    /* return MCErr_exit_called; */
                    rc = MCErr_exit_called;
					#ifdef ENABLE_EPG_RELOAD
					thr->top_frame = -1;
					#endif
                         goto do_status_return;
                }
                /* Handle exception events before thread events */
                if ((gp->event_mask & MC_EVENT_EXCEPTION) != 0) {
                    /* Note that the jpc saved here is pointing to */
                    /* to the instruction after the one that threw */
                    /* the exception */
                    /* SAVE_REGS */
                    gp->Locals = locals;
                    gp->Jpc = jpc;
                    gp->Op_stack = opstack;
                    tmpObj = handle_exception(gp, thr);
                    if (!tmpObj) {
                        EPGE_RAW_DBG(("Unhandled exception %s (0x%lx) - exiting\n",
                            get_exception_name(gp, gp->thrown_exception),
                            gp->thrown_exception));

#ifdef FEATURE_PERSIST_CRITICAL_ERROR
						len = strlen(get_exception_name(gp, gp->thrown_exception));
						if(len >= CRITICAL_ERROR_MSG_SIZE) {
							len = CRITICAL_ERROR_MSG_SIZE - 1;
						}
						strncpy(err, get_exception_name(gp, gp->thrown_exception), len);
						STORE_CRITICAL_ERROR(err, TRUE);
#endif /*FEATURE_PERSIST_CRITICAL_ERROR*/

                        if ( gp->vmerr_info & MCErrGrp_nds )
                        {
                            EPGE_DBG(("Associated NDS STATUS Code = %s\n", platform_GetErrorString( (u16)(gp->vmerr_info & 0x0FFFF) ) ));
                        }
#ifdef NAME_TREES
                        print_stack_trace(gp, gp->thrown_exception);
                        dump_live_java_objects_prefix(gp, NULL,0); /* CQ159309 */
#endif

                        /* return MCErr_unhandled_exception;*/
                        rc = MCErr_unhandled_exception;
                             goto do_status_return;
                    }
                    /*CQ#68702. if the array size is greater than 65534 it should give an IllegalArgumentException*/
                    if (f_err_code == (BOOLEAN)ILLEGAL_ARRAY_INDEX)
                    {
                        /*Reset the Flag to out of memory*/
                        f_err_code = (BOOLEAN)OUT_OF_MEMORY;
                        EPGE_RAW_DBG(("Unhandled exception %s (0x%lx) exiting.\n",
                            get_exception_name(gp, gp->thrown_exception),
                            gp->thrown_exception));
                        if ( gp->vmerr_info & MCErrGrp_nds )
                        {
                            EPGE_DBG(("Associated NDS STATUS Code = %s\n", platform_GetErrorString( (u16)(gp->vmerr_info & 0x0FFFF) ) ));
                        }
#ifdef NAME_TREES
                        print_stack_trace(gp, gp->thrown_exception);
                        dump_live_java_objects_prefix(gp, NULL,0); /* CQ159309 */


#endif

                        /* return MCErr_unhandled_exception; */
                        rc = MCErr_unhandled_exception;
                           goto do_status_return;
                    }
                    /* RESTORE_REGS */
                    locals = gp->Locals;
                    jpc = gp->Jpc;
                    opstack = gp->Op_stack;
                    PUSH(tmpObj);
                    SET_REF(gp, TOS_P());
                }
#ifdef MC_THREADING
                if ((gp->event_mask & MC_EVENT_RESCHEDULE) != 0) {
                    if (thr) {
                        MC_SAVE_THREAD_CONTEXT(thr);
                        MC_TRACE_THREADS(("saving %d context at jpc = %d\n",
                            THR2IDX(gp, thr), (int)(jpc - gp->first_jpc)));
                    }
                    APIIsAppEventQueueEmpty(&g_app_event_queue_empty);
                    if (!g_event_being_handled && (g_app_event_queue_empty == FALSE) )
                    {
                        MC_TRACE_THREADS(("Event Reschedue - App Event Queue is not Empty. Handle the Event\n"));
                        g_exec_interrupted_for_ev_hndling = 1;
                        return MCErr_no_error;;
                    }
                    thr = gp->ready_queue;
                    if (thr) {
                        MC_RESTORE_THREAD_CONTEXT(thr);
                        MC_TRACE_THREADS((
                            "Event Reschedule Restoring thr %d: locals = %p, opstack = %p, jpc = %d\n",
                            THR2IDX(gp, thr), locals, opstack,
                            (int)(jpc - gp->first_jpc)));

                        if(thr->sync_methp != 0) {
                            /* thread waiting for method sychronization */
                            /* just woke up */

                            FDMethod *sync_methp = thr->sync_methp;
                            thr->sync_methp = 0;

                            /* complete method invocation */
                            /* SAVE_REGS */
                            gp->Locals = locals;
                            gp->Jpc = jpc;
                            gp->Op_stack = opstack;
                            call_method(gp, sync_methp);
                            /* RESTORE_REGS */
                            locals = gp->Locals;
                            jpc = gp->Jpc;
                            opstack = gp->Op_stack;
                        }
                    }
                }
#endif

                gp->event_mask = 0;
            } else {
#ifdef MC_THREADING
                MC_TRACE_THREADS(("Threads Used %d\n",gp->threads_used));
                MC_TRACE_THREADS(("Threads Running %d\n",gp->threads_running));
                if (( (gp->ready_queue) && (gp->ready_queue->next != NULL)) ||
                     (gp->ready_queue && gp->ready_queue != gp->thread_info))
                {
                        if(thr)
                        {
                            MC_SAVE_THREAD_CONTEXT(thr);
                            MC_TRACE_THREADS(("RRScheduleing saving Thread %d context at jpc = %d\n",
                                THR2IDX(gp, thr), (int)(jpc - gp->first_jpc)));

                            gp->ready_queue = gp->ready_queue->next;
                            add_ready_thread(gp, thr,NORMAL);
                            APIIsAppEventQueueEmpty(&g_app_event_queue_empty);
                            if (!g_event_being_handled && (g_app_event_queue_empty == FALSE) )
                            {
                                MC_TRACE_THREADS(("App Event Queue is not Empty. Handle the Event\n"));
                                g_exec_interrupted_for_ev_hndling = 1;
                                return MCErr_no_error;
                            }

                            MC_TRACE_THREADS(("Next Thread in the ReadyQueue %d\n",THR2IDX(gp,gp->ready_queue)));
                    thr = gp->ready_queue;
                    MC_RESTORE_THREAD_CONTEXT(thr);
                    MC_TRACE_THREADS((
                                    "RRScheduling: thr %d: locals = %p, opstack = %p, jpc = %d\n",
                        THR2IDX(gp, thr), locals, opstack,
                        (int)(jpc - gp->first_jpc)));
                }
            }
#endif
            }

            if (thr) {
                gp->event_counter = MCP_EVENT_TIMER;
            } else {
                /* If there is no current thread object, then we are idle */

#ifdef MC_THREADING
                if(!gp->timer_queue) {
                    MC_TRACE_THREADS(("top-level return, no other threads\n"));
                    /* return MCErr_no_error; */
                    rc = MCErr_no_error;
                         goto do_status_return;
                }

                /* no ready thread, but the VM can't terminate */
                /* yield CPU */
                /* Keep the event counter at 0 so we keeping checking */
                /* the timer queue */

                curr_sec = gp->timer_queue->wakeup_time_sec - curr_sec;
                if (curr_usec > gp->timer_queue->wakeup_time_usec) {
                    curr_sec--;
                    curr_usec = gp->timer_queue->wakeup_time_usec + 1000000
                        - curr_usec;
                } else {
                    curr_usec = gp->timer_queue->wakeup_time_usec - curr_usec;
                }
                PDyield ((i32) curr_sec, (i32) curr_usec);

                gp->event_counter = 0;
                rc = MCErr_no_error;
                    goto do_status_return;
#else
                /* return MCErr_no_error; */
                rc = MCErr_no_error;
                    goto do_status_return;
#endif
            }
        }

#ifdef MC_TRACE_JPC
#if MC_ENABLE_TRACE_INST == 0
        EPGE_DBG(("0x%08x\n", jpc));
#else
        switch (*jpc)
        {
        case opc_newarray:
        case opc_sipush:
        case opc_bipush:
        case opc_aload:
        case opc_iload:
        case opc_istore:
        case opc_astore:
        case opc_ldc:
        case opc_ldc_String:
        case opc_lload:
        case opc_lstore:
            /* these opcodes take parameter in code stream, dump this too. */
            if(thr->status & THR_STATUS_WIDE) {
                tmp_i32 = jpc[1];
                tmp_i32 = (tmp_i32 << 8) + jpc[2];
            }
            else
            {
                tmp_i32 = jpc[1];
            }
            EPGE_DBG(("%s(0x%X) [0x%X, 0x%X 0x%X]\n", opnames[*(jpc)], tmp_i32, opstack[0], opstack[1], opstack[2]));
            break;
        case opc_getstatic:
        case opc_getfield:
        case opc_putfield:
        case opc_putstatic:
        case opc_ifeq:
        case opc_ifne:
        case opc_iflt:
        case opc_ifgt:
        case opc_ifle:
        case opc_ifge:
        case opc_if_icmple:
        case opc_if_icmpgt:
        case opc_if_icmpge:
        case opc_if_icmplt:
        case opc_if_icmpne:
        case opc_if_acmpne:
        case opc_if_icmpeq:
        case opc_if_acmpeq:
        case opc_goto_w:
        case opc_goto:
        case opc_anewarray:
        case opc_invokevirtual:
        case opc_invokenonvirtual:
        case opc_invokestatic:
        case opc_ldc_w:
        case opc_ldc_w_String:
        case opc_ldc2_w:
        case opc_checkcast:
        case opc_instanceof:
        case opc_new:
            /* two bytes in code stream for params */
            tmp_i32 = jpc[1];
            tmp_i32 = (tmp_i32 << 8) + jpc[2];
            if (*jpc == opc_goto_w)
            {
                /* 32 bit offset */
                tmp_i32 = (tmp_i32 << 8) + jpc[3];
                tmp_i32 = (tmp_i32 << 8) + jpc[4];
            }
            EPGE_DBG(("%s(0x%X) [0x%X, 0x%X, 0x%X]\n", opnames[*(jpc)], tmp_i32, opstack[0], opstack[1], opstack[2]));
            break;
        case opc_iinc:
            /* iinc index,const */
            EPGE_DBG(("%s(0x%X,0x%X) [0x%X, 0x%X, 0x%X]\n", opnames[*(jpc)], jpc[1],jpc[2], opstack[0], opstack[1], opstack[2]));
            break;
        case opc_multianewarray:
            /* index1,index2,dimensions */
            tmp_i32 = jpc[1];
            tmp_i32 = (tmp_i32 << 8) + jpc[2];
            EPGE_DBG(("%s(0x%X,0x%X) [0x%X, 0x%X, 0x%X]\n", opnames[*(jpc)], tmp_i32, jpc[3], opstack[0], opstack[1], opstack[2]));
            break;
        case opc_invokeinterface:
            /* index1,index2,count,0 */
            tmp_i32 = jpc[1];
            tmp_i32 = (tmp_i32 << 8) + jpc[2];
            EPGE_DBG(("%s(0x%X,0x%X,0x%X) [0x%X, 0x%X, 0x%X]\n", opnames[*(jpc)], tmp_i32, jpc[3], jpc[4], opstack[0], opstack[1], opstack[2]));
            break;
        default:
            /* simple instruction with no parameters */
            EPGE_DBG(("%s, [0x%X, 0x%X, 0x%X]\n", opnames[*(jpc)], opstack[0], opstack[1], opstack[2]));
            break;
        }
#endif
#endif
        opcode = *(jpc)++;
#ifdef FEATURE_MCHAI_DEBUGGER
jdwp_halt_restart:
#endif
        switch (opcode) {

        case opc_aconst_null:
        case opc_iconst_0:
            tmp_i32 = 0;
            {
#ifdef FEATURE_JAVA_REFLECTION
				ObjRef objRef = 0;;
                if((IS_ENGINE_METHOD_INVOKE((thr->frame_stack[thr->top_frame].methp))) && (reflection_flag == ENG_REFLECT_METHOD_INVOKE_CALLED)){
					objRef = mchai_reflect_GetObjectFromReturnParameter((void *)gp, &tempReturn);
					if ( 0 != objRef)
                    {
						TOS() = (i32)objRef;
						SET_REF(gp, TOS_P());

						break;
					} else {
						goto push_int_const;
					}
                }
                else
#endif /* FEATURE_JAVA_REFLECTION */
                    goto push_int_const;
            }

        case opc_iconst_1:
            tmp_i32 = 1;
            goto push_int_const;

        case opc_iconst_2:
            tmp_i32 = 2;
            goto push_int_const;

        case opc_iconst_3:
            tmp_i32 = 3;
            goto push_int_const;

        case opc_iconst_4:
            tmp_i32 = 4;
            goto push_int_const;

        case opc_iconst_5:
            tmp_i32 = 5;
            goto push_int_const;

        case opc_iconst_m1:
            tmp_i32 = -1;
            /* fall through */

push_int_const:
            PUSH(tmp_i32);
            CLEAR_REF(gp, TOS_P());     /* okay for null ref (aconst_null) */
            break;

        case opc_astore:

            tmp_i32 = *jpc++;
            if(thr->status & THR_STATUS_WIDE) {
                CLEAR_WIDE_STATUS(thr->status);
                tmp_i32 = (tmp_i32 << 8) + *jpc++;
            }

            tp = locals - tmp_i32;
            goto astore_n;

        case opc_astore_3:
            tp = locals - 3;
            goto astore_n;

        case opc_astore_2:
            tp = locals - 2;
            goto astore_n;

        case opc_astore_1:
            tp = locals - 1;
            goto astore_n;

        case opc_astore_0:
            tp = locals;
astore_n:
            *tp = POP();
            /* JamesW(NDS) - check to see if the astore instruction follows a jsr. If so then don't
            set the reference bit as what is actually on the stack is a return address, not an
            object reference */
            if (just_done_jsr)
            {
                just_done_jsr = MC_FALSE;
            }
            else
            {
                SET_REF(gp, tp);
            }
            break;

        case opc_istore:

            tmp_i32 = *jpc++;
            if(thr->status & THR_STATUS_WIDE) {
                CLEAR_WIDE_STATUS(thr->status);
                tmp_i32 = (tmp_i32 << 8) + *jpc++;
            }

            tp = locals - tmp_i32;
            goto istore_n;

        case opc_istore_3:
            tp = locals - 3;
            goto istore_n;

        case opc_istore_2:
            tp = locals - 2;
            goto istore_n;

        case opc_istore_1:
            tp = locals - 1;
            goto istore_n;

        case opc_istore_0:
            tp = locals;
istore_n:
            *tp = POP();
            CLEAR_REF(gp, tp);
            break;

        case opc_iload_0:
            tmp_i32 = 0;
            goto push_int_local;

        case opc_iload_1:
            tmp_i32 = 1;
            goto push_int_local;

        case opc_iload_2:
            tmp_i32 = 2;
            goto push_int_local;

        case opc_iload_3:
            tmp_i32 = 3;
            goto push_int_local;

        case opc_iload:
            tmp_i32 = (u8) *jpc++;
            if(thr->status & THR_STATUS_WIDE) {
                CLEAR_WIDE_STATUS(thr->status);
                tmp_i32 = (tmp_i32 << 8) + (u8) *jpc++;
            }

push_int_local:
            tp = locals - tmp_i32;
            PUSH(*tp);
            CLEAR_REF(gp, TOS_P());
            break;

        case opc_aload:
            tmp_i32 = *jpc++;
            if(thr->status & THR_STATUS_WIDE) {
                CLEAR_WIDE_STATUS(thr->status);
                tmp_i32 = (tmp_i32 << 8) + *jpc++;
            }
            tp = locals - tmp_i32;
            goto aload_n;

        case opc_aload_3:
            tp = locals - 3;
            goto aload_n;

        case opc_aload_2:
            tp = locals - 2;
            goto aload_n;

        case opc_aload_1:
            tp = locals - 1;
            goto aload_n;
aload_n:
            tmp_i32 = *tp;
            PUSH(tmp_i32);
            if (tmp_i32) {
                SET_REF(gp, TOS_P());
            }
            break;

        case opc_aload_0:
            tmp_i32 = *locals;
            PUSH(tmp_i32);
            if (tmp_i32) {
                SET_REF(gp, TOS_P());
            }
            break;

        case opc_bipush:
            tmp_i32 = *(i8 *)jpc++;
            goto push_int_const;

        case opc_sipush:
            READ16(tmp_i32, jpc);
            goto push_int_const;

        case opc_iastore:
            {
                i32 *arr_data;
                tmp_i32 = POP(); /* value */

                tmp2_i32 = fetch_array_TOS(gp, opstack, (void **) &arr_data, 4);
                /* RESTORE_REGS small */
                opstack = gp->Op_stack;
                if(tmp2_i32 >= 0) {
                    arr_data[tmp2_i32] = tmp_i32;
                    (void)POP();
                }
            }
            break;

        case opc_bastore:
            {
                i8 *arr_data;
                tmp_i32 = POP(); /* value */

                tmp2_i32 = fetch_array_TOS(gp, opstack, (void **) &arr_data, 2);
                /* RESTORE_REGS small */
                opstack = gp->Op_stack;
                if(tmp2_i32 >= 0) {
                    arr_data[tmp2_i32] = (i8) tmp_i32;
                    (void)POP();
                }
            }
            break;

        case opc_castore:
        case opc_sastore:
            {
                i16 *arr_data;
                tmp_i32 = POP(); /* value */

                tmp2_i32 = fetch_array_TOS(gp, opstack, (void **) &arr_data, 2);
                /* RESTORE_REGS small */
                opstack = gp->Op_stack;
                if(tmp2_i32 >= 0) {
                    arr_data[tmp2_i32] = (i16)tmp_i32;
                    (void)POP();
                }
            }
            break;

        case opc_aastore:
            {
                i32 *arr_data;
                CLEAR_REF(gp, TOS_P());
                tmp_i32 = POP(); /* value */

                /* save the array type */
                clsid = (i16)(GET_OBJTYPE((ObjRef) TOSN(1)));

                tmp2_i32 = fetch_array_TOS(gp, opstack, (void **) &arr_data, 4);
                /* RESTORE_REGS small */
                opstack = gp->Op_stack;
                if(tmp2_i32 >= 0) {
                    if (tmp_i32) {
                        /* casting check */

                        ClassID src_cls = GET_OBJTYPE(tmp_i32);

                        /* compute array component type */
                        /* JamesW : Incremental FDR support : The class ID is read from the code and may
                        therefore require modification before using it as an index into the classes
                        array */
                        clsid = getArrayElemType (gp, clsid);
                        if (clsid != CLSID_OBJECT && clsid != src_cls &&
                            !is_instanceof(gp, src_cls, clsid)) {
                            THROW(FD_errARRAY_STORE);
                        }
                    }

                    arr_data[tmp2_i32] = tmp_i32;
                    (void)POP();
                }
            }
            break;

        case opc_iaload:
            {
                i32 *arr_data;

                tmp_i32 = fetch_array_TOS(gp, opstack, (void **) &arr_data, 4);
                /* RESTORE_REGS small */
                opstack = gp->Op_stack;
                if(tmp_i32 >= 0) {
                    TOS() = arr_data[tmp_i32];
                    CLEAR_REF(gp, TOS_P());
                }
            }
            break;

        case opc_baload:
            {
                i8 *arr_data;

                tmp_i32 = fetch_array_TOS(gp, opstack, (void **) &arr_data, 2);
                /* RESTORE_REGS small */
                opstack = gp->Op_stack;
                if(tmp_i32 >= 0) {
                    TOS() = arr_data[tmp_i32];
                    CLEAR_REF(gp, TOS_P());
                }
            }
            break;

        case opc_saload:
        case opc_caload:
            {
                i16 *arr_data;

                tmp_i32 = fetch_array_TOS(gp, opstack, (void **) &arr_data, 2);
                /* RESTORE_REGS small */
                opstack = gp->Op_stack;
                if(tmp_i32 >= 0) {
                    TOS() = arr_data[tmp_i32];
                    CLEAR_REF(gp, TOS_P());
                }
            }
            break;

        case opc_aaload:
            {
                i32 *arr_data;

                tmp_i32 = fetch_array_TOS(gp, opstack, (void **) &arr_data, 4);
                /* RESTORE_REGS small */
                opstack = gp->Op_stack;
                if(tmp_i32 >= 0) {
                    TOS() = arr_data[tmp_i32];
                    /* no need to clear ref bit */
                }
            }
            break;

        case opc_pop2:
            (void)POP();
            /* fall into pop case to pop second word */

        case opc_pop:
            (void)POP();
            break;

        case opc_dup:
        /* ..., word  ==>
            ..., word, word */
            tmp_i32 = TOS();
            PUSH(tmp_i32);
            if (IS_REF(gp, TOSN_P(1))) {
                SET_REF(gp, TOS_P());
            } else {
                CLEAR_REF(gp, TOS_P());
            }
            break;

        case opc_dup_x1:
        /* ..., word2, word1  ==>
            ..., word1, word2, word1 */
            tmp_i32 = TOS();
            tmp2_i32 = TOS_REF();

            TOS() = TOSN(1);
            TOS_REF() = TOSN_REF(1);

            TOSN(1) = tmp_i32;
            TOSN_REF(1) = tmp2_i32;

            PUSH(tmp_i32);
            TOS_REF() = tmp2_i32;
            break;

        case opc_dup_x2:
        /* ..., word3, word2, word1  ==>
            ..., word1, word3, word2, word1 */
            tmp_i32 = TOS();
            tmp2_i32 = TOS_REF();

            TOS() = TOSN(1);
            TOS_REF() = TOSN_REF(1);

            TOSN(1) = TOSN(2);
            TOSN_REF(1) = TOSN_REF(2);

            TOSN(2) = tmp_i32;
            TOSN_REF(2) = tmp2_i32;

            PUSH(tmp_i32);
            TOS_REF() = tmp2_i32;
            break;

        case opc_dup2:
        /* ..., word2, word1  ==>
            ..., word2, word1, word2, word1 */
            tmp_i32 = TOS();
            tmp2_i32 = TOSN(1);
            PUSH(tmp2_i32);
            PUSH(tmp_i32);

            tmp_i32 = TOSN_REF(2);
            tmp2_i32 = TOSN_REF(3);
            TOS_REF() = tmp_i32;
            TOSN_REF(1) = tmp2_i32;
            break;

        case opc_dup2_x1:
        /* ..., word3, word2, word1  ==>
            ..., word2, word1, word3, word2, word1 */
            tmp_i32 = TOS();
            tmp2_i32 = TOSN(1);
            TOS() = TOSN(2);
            TOSN(1) = tmp_i32;
            TOSN(2) = tmp2_i32;
            PUSH(tmp2_i32);
            PUSH(tmp_i32);

            tmp_i32 = TOSN_REF(2);
            tmp2_i32 = TOSN_REF(3);
            TOS_REF() = tmp_i32;
            TOSN_REF(1) = tmp2_i32;
            TOSN_REF(2) = TOSN_REF(4);
            TOSN_REF(3) = tmp_i32;
            TOSN_REF(4) = tmp2_i32;

            break;

        case opc_dup2_x2:
        /* ..., word4, word3, word2, word1  ==>
            ..., word2, word1, word4, word3, word2, word1 */
            tmp_i32 = TOS();
            tmp2_i32 = TOSN(1);
            TOS() = TOSN(2);
            TOSN(1) = TOSN(3);
            TOSN(2) = tmp_i32;
            TOSN(3) = tmp2_i32;
            PUSH(tmp2_i32);
            PUSH(tmp_i32);

            tmp_i32 = TOSN_REF(2);
            tmp2_i32 = TOSN_REF(3);
            TOS_REF() = tmp_i32;
            TOSN_REF(1) = tmp2_i32;
            TOSN_REF(2) = TOSN_REF(4);
            TOSN_REF(3) = TOSN_REF(5);
            TOSN_REF(4) = tmp_i32;
            TOSN_REF(5) = tmp2_i32;

            break;

        case opc_swap:
        /* ..., word2, word1  ==>
            ..., word1, word2 */
            tmp_i32 = TOS();
            TOS() = TOSN(1);
            TOSN(1) = tmp_i32;
            if (IS_REF(gp, TOS_P())) {
                if (!IS_REF(gp, TOSN_P(1))) {
                    CLEAR_REF(gp, TOS_P());
                    SET_REF(gp, TOSN_P(1));
                }
            } else {
                if (IS_REF(gp, TOSN_P(1))) {
                    CLEAR_REF(gp, TOSN_P(1));
                    SET_REF(gp, TOS_P());
                }
            }
            break;

        case opc_goto:
            READ16(tmp_i32, jpc);
            jpc += tmp_i32 - 3;
            break;

        case opc_goto_w:
            READ32(tmp_i32, jpc);
            jpc += tmp_i32 - 5;
            break;

        case opc_ifnull:
            /* fall through to opc_ifeq to test value*/

        case opc_ifeq:
            if (POP() == 0) {
                READ16(tmp_i32, jpc);
                jpc += tmp_i32 - 3;
            } else {
                jpc += 2;
            }
            break;

        case opc_ifnonnull:
            /* fall through to opc_ifne to test value*/

        case opc_ifne:
            if (POP() != 0) {
                READ16(tmp_i32, jpc);
                jpc += tmp_i32 - 3;
            } else {
                jpc += 2;
            }
            break;

        case opc_iflt:
            if (POP() < 0) {
                READ16(tmp_i32, jpc);
                jpc += tmp_i32 - 3;
            } else {
                jpc += 2;
            }
            break;

        case opc_ifgt:
            if (POP() > 0) {
                READ16(tmp_i32, jpc);
                jpc += tmp_i32 - 3;
            } else {
                jpc += 2;
            }
            break;

        case opc_ifle:
            if (POP() <= 0) {
                READ16(tmp_i32, jpc);
                jpc += tmp_i32 - 3;
            } else {
                jpc += 2;
            }
            break;

        case opc_ifge:
            if (POP() >= 0) {
                READ16(tmp_i32, jpc);
                jpc += tmp_i32 - 3;
            } else {
                jpc += 2;
            }
            break;

        case opc_if_acmpeq:
            tmp_i32 = POP();
            tmp2_i32 = POP();
            if (tmp_i32 == tmp2_i32) {
                READ16(tmp_i32, jpc);
                jpc += tmp_i32 - 3;
            } else if ((GET_OBJTYPE(tmp_i32) == CLSID_STRING) &&
                (GET_OBJTYPE(tmp2_i32) == CLSID_STRING)) {
                u16 len1, len2;
                len1 = JSTRING_LEN(gp, tmp_i32);
                len2 = JSTRING_LEN(gp, tmp2_i32);
                if (len1 == len2) {
                    if (Java_java_lang_String_regionMatches(gp, tmp_i32, 0,
                        0, tmp2_i32, 0, len1)) {
                        READ16(tmp_i32, jpc);
                        jpc += tmp_i32 - 3;
                    } else {
                        jpc += 2;
                    }
                } else {
                    jpc += 2;
                }
            } else {
                jpc += 2;
            }
            break;

        case opc_if_icmpeq:
            tmp_i32 = POP();
            if (POP() == tmp_i32) {
                READ16(tmp_i32, jpc);
                jpc += tmp_i32 - 3;
            } else {
                jpc += 2;
            }
            break;

        case opc_if_acmpne:
            tmp_i32 = POP();
            tmp2_i32 = POP();
            if (tmp_i32 == tmp2_i32) {
                jpc += 2;
            } else if ((GET_OBJTYPE(tmp_i32) == CLSID_STRING) &&
                (GET_OBJTYPE(tmp2_i32) == CLSID_STRING)) {
                u16 len1, len2;
                len1 = JSTRING_LEN(gp, tmp_i32);
                len2 = JSTRING_LEN(gp, tmp2_i32);
                if (len1 == len2) {
                    if (Java_java_lang_String_regionMatches(gp, tmp_i32, 0,
                        0, tmp2_i32, 0, len1)) {
                        jpc += 2;
                    } else {
                        READ16(tmp_i32, jpc);
                        jpc += tmp_i32 - 3;
                    }
                } else {
                    READ16(tmp_i32, jpc);
                    jpc += tmp_i32 - 3;
                }
            } else {
                READ16(tmp_i32, jpc);
                jpc += tmp_i32 - 3;
            }
            break;


        case opc_if_icmpne:
            tmp_i32 = POP();
            if (POP() != tmp_i32) {
                READ16(tmp_i32, jpc);
                jpc += tmp_i32 - 3;
            } else {
                jpc += 2;
            }
            break;

        case opc_if_icmplt:
            tmp_i32 = POP();
            if (POP() < tmp_i32) {
                READ16(tmp_i32, jpc);
                jpc += tmp_i32 - 3;
            } else {
                jpc += 2;
            }
            break;

        case opc_if_icmpge:
            tmp_i32 = POP();
            if (POP() >= tmp_i32) {
                READ16(tmp_i32, jpc);
                jpc += tmp_i32 - 3;
            } else {
                jpc += 2;
            }
            break;

        case opc_if_icmpgt:
            tmp_i32 = POP();
            if (POP() > tmp_i32) {
                READ16(tmp_i32, jpc);
                jpc += tmp_i32 - 3;
            } else {
                jpc += 2;
            }
            break;

        case opc_if_icmple:
            tmp_i32 = POP();
            if (POP() <= tmp_i32) {
                READ16(tmp_i32, jpc);
                jpc += tmp_i32 - 3;
            } else {
                jpc += 2;
            }
            break;

        case opc_iinc:

            if(thr->status & THR_STATUS_WIDE) {
                CLEAR_WIDE_STATUS(thr->status);

                tmp_i32 = *jpc++;
                tmp_i32 = (tmp_i32 << 8) + *jpc++;
                tp = locals - tmp_i32;

                READ16(tmp_i32, jpc);
            } else {
                tp = locals - *jpc++;
                tmp_i32 = *(i8 *)jpc++;
            }
            *tp += tmp_i32;
            break;

        case opc_iadd:
            tmp_i32 = POP();
            TOS() += tmp_i32;
            break;

        case opc_isub:
            tmp_i32 = POP();
            TOS() -= tmp_i32;
            break;

        case opc_imul:
            tmp_i32 = POP();
            TOS() *= tmp_i32;
            break;

        case opc_idiv:
            tmp_i32 = POP();
            if (tmp_i32 == 0) {
                THROW(FD_errMATH);
            }
#ifdef DIVISION_OVERFLOW_CHECK
            /*See platform.h for description of division overflow*/
            if ( TOS() != 0x80000000 || tmp_i32 != -1)
#endif
            {
                TOS() /= tmp_i32;
            }
            break;

        case opc_irem:
            tmp_i32 = POP();
            if (tmp_i32 == 0) {
                THROW(FD_errMATH);
            }
#ifdef DIVISION_OVERFLOW_CHECK
            /*See platform.h for description of division overflow*/
            /*For efficiency check the divisor only*/
            if (tmp_i32 == -1) {
                TOS() = 0;
            }
            else
#endif
            {
                TOS() %= tmp_i32;
            }
            break;

        case opc_ineg:
            TOS() = - TOS();
            break;

        case opc_ishl:
            tmp_i32 = POP();
            TOS() <<= tmp_i32;
            break;

        case opc_ishr:
            tmp_i32 = POP();
            TOS() >>= tmp_i32;
            break;

        case opc_iushr:
            tmp_i32 = POP();
            /* MW compiler doesn't like the TOS macro here */
            (*(u32 *)opstack) >>= (u32)tmp_i32;
            break;

        case opc_iand:
            tmp_i32 = POP();
            TOS() &= tmp_i32;
            break;

        case opc_ior:
            tmp_i32 = POP();
            TOS() |= tmp_i32;
            break;

        case opc_ixor:
            tmp_i32 = POP();
            TOS() ^= tmp_i32;
            break;

        case opc_int2byte:
            {
                i8 tmp_byte;
                tmp_byte = (i8)(TOS() & 0xFF);
                TOS() = (i32)tmp_byte; /* sign extend */
            }
            break;

        case opc_int2char:
            TOS() &= 0xFFFFL; /* do not sign extend */
            break;

        case opc_int2short:
            {
                i16 tmp_short;
                tmp_short = (i16)(TOS() & 0xFFFFL);
                TOS() = (i32)tmp_short; /* sign extend */
            }
            break;

        case opc_new:
            READ16(tmp_i32, jpc);
            if (tmp_i32 == -1) {
                THROW_VM(FD_errVM_ERROR, MCErr_missing_class);
            }

            /* SAVE_REGS small */
            gp->Op_stack = opstack;
            /* JamesW : Incremental FDR support : The class ID is read from the code and may
            therefore require modification before using it as an index into the classes
            array */
            tmp_i32 = (ClassID)GET_CLASSID(gp,tmp_i32);
			/*CQ#246523 - This check is added to validate if the class exists in system*/
            if(tmp_i32 == INVALID_ID_U16)
            {
                PDdbg_msg("One of the base class referred by application is missing\n");
                THROW_VM(FD_errVM_ERROR, MCErr_missing_class);
            }
            if (gp->clinits[tmp_i32].init_status != CLINIT_DONE) {
                /* SAVE_REGS */
                gp->Locals = locals;
                gp->Jpc = jpc;
                gp->Op_stack = opstack;
                if (!handle_clinit(gp, thr, jpc-3, (ClassID)tmp_i32)) {
                    /* RESTORE_REGS */
                    locals = gp->Locals;
                    jpc = gp->Jpc;
                    opstack = gp->Op_stack;
                    break;
                }
            }
            tmpObj = allocate_object(gp, (ClassID)tmp_i32, 0);
            if (tmpObj == 0) {
                THROW(FD_errNO_MEMORY);
            }
            PUSH(tmpObj);
            SET_REF(gp, TOS_P());
            break;

        case opc_newarray:
            {
                i16 array_type;
                i32 array_len;
                u16 *lenp;
                array_type = *jpc++;
                array_len = TOS();
                if (array_len < 0) {
                    THROW(FD_errNEG_ARRAY_SIZE);
                }

                /* SAVE_REGS small */
                gp->Op_stack = opstack;
                tmpObj = allocate_primarray(gp, array_type, array_len);
                /*CQ#68702. if the array size is greater than 65534
                  it should give an IllegalArgumentException
                */
                if (!tmpObj)
                {
                    if (f_err_code == (BOOLEAN)ILLEGAL_ARRAY_INDEX)
                    {
                        THROW(FD_errARRAY_INDEX);
                    }
                    else
                    {
                        THROW(FD_errNO_MEMORY);
                    }
                }
                /* store the array length in the 1st 16 bit word of the allocation */
                lenp = (u16 *)GET_OBJPTR(gp, tmpObj);
                *lenp = (u16)array_len;
                TOS() = (i32)tmpObj;
                SET_REF(gp, TOS_P());
            }
            break;

        case opc_anewarray:
            {
                i32 array_len;
                u32 array_size;
                u16 *lenp;
                array_len = TOS();
                /* array_len is limited to 16 bits.  However, allocate_object */
                /* will fail if array_len > 0xFFFF */
                READ16(tmp_i32, jpc); /* type of array */
                if (tmp_i32 == -1) {
                    THROW_VM(FD_errVM_ERROR, MCErr_missing_array);
                }
                if (array_len < 0) {
                    THROW(FD_errNEG_ARRAY_SIZE);
                }
                array_size = (u32)(array_len + 1); /* account for the header */
                /* SAVE_REGS small */
                gp->Op_stack = opstack;
                /* All arrays basically act like objects, sort of */
                /* JamesW : Incremental FDR support : The class ID is read from the code and may
                therefore require modification before using it as an index into the classes
                array */
                tmpObj = allocate_object(gp, (ClassID)GET_CLASSID(gp,tmp_i32), array_size);
                if (!tmpObj) {
                    THROW(FD_errNO_MEMORY);
                }
                lenp = (u16 *)GET_OBJPTR(gp, tmpObj);
                *lenp = (u16)array_len;
                TOS() = (i32)tmpObj;
                SET_REF(gp, TOS_P());
            }
            break;

        case opc_multianewarray:
        /* bytecodes:
        multianewarray indexbyte1 indexbyte2 dimensions
        stack:
        count1, [count2, ...] => arrayref
            */
            READ16(clsid, jpc);
            /* JamesW : Incremental FDR support : The class ID is read from the code and may
            therefore require modification before using it as an index into the classes
            array */
            clsid = GET_CLASSID(gp,clsid);
            if (clsid == INVALID_ID_U16) {
                THROW_VM(FD_errVM_ERROR, MCErr_missing_array);
            }
            tmp_i32 = *jpc++; /* number of dimensions to allocate */
            /* SAVE_REGS small */
            gp->Op_stack = opstack;
            tmpObj = allocate_multidimarray(gp, clsid, (u8)tmp_i32,
                TOS_P(), &tmp2_i32);
            if (!tmpObj) {
                if (tmp2_i32) {
                    /* array dimension was negative */
                    THROW(FD_errNEG_ARRAY_SIZE);
                } else {
                    /* no memory */
                    THROW(FD_errNO_MEMORY);
                }
            }
            TOS_P() += tmp_i32;
            PUSH(tmpObj);
            SET_REF(gp, TOS_P());
            break;

        case opc_arraylength:
            {
                u16 *the_array;
                tmpObj = (ObjRef)TOS();
                if (!tmpObj) {
                    THROW(FD_errNULL_PTR);
                }
                the_array = (u16 *)GET_OBJPTR(gp, tmpObj);
                TOS() = (i32)(*the_array);
                CLEAR_REF(gp, TOS_P());
            }

            break;

        case opc_checkcast:
        case opc_instanceof:
            READ16(tmp_i32, jpc);
            /* JamesW : Incremental FDR support : The class ID is read from the code and may
            therefore require modification before using it as an index into the classes
            array */
            tmp_i32 = GET_CLASSID(gp,tmp_i32);
            if (tmp_i32 == INVALID_ID_U16) {
                THROW_VM(FD_errVM_ERROR, MCErr_missing_class);
            }
            tmpObj = (ObjRef)TOS();
            clsid = (i16)GET_OBJTYPE(tmpObj);
            gp->Op_stack = opstack;

            if (!tmpObj)
                tmp_i32 = (opcode == opc_checkcast)? 1 : 0;
            else {
                tmp_i32 = ((clsid == tmp_i32) || (tmp_i32 == CLSID_OBJECT) ||
                    is_instanceof(gp, clsid, (ClassID)tmp_i32))? 1 : 0;
            }

            if (opcode == opc_instanceof) {
                TOS() = tmp_i32;
                CLEAR_REF(gp, TOS_P());
            } else {
                if(!tmp_i32) {
                    THROW(FD_errCLASS_CAST);
                }
            }

            break;

        case opc_getfield:
            READ16(fldid, jpc);
            if (fldid == INVALID_ID_U16) {
                THROW_VM(FD_errVM_ERROR, MCErr_missing_field);
            }
            tmpObj = (ObjRef)TOS();
            if (!tmpObj) {
                THROW(FD_errNULL_PTR);
            }
            tp = (i32 *)GET_OBJPTR(gp, tmpObj);
            fldp = get_field(gp->curr_frame->fd_buffer, fldid);

            if(IS_TWO_WORDS(fldp->flags)) {
                TOS() = tp[(fldp->offset)+1];
                CLEAR_REF(gp, TOS_P());
                PUSH(1);        /* dummy, subsequently overwritten */
            }

            TOS() = tp[fldp->offset];
            if (!(IS_OBJECT(fldp->flags))) {
                CLEAR_REF(gp, TOS_P());
            } else {
                SET_REF(gp, TOS_P());
            }
            MC_TRACE_FIELD(("getfield %d of obj %p = %lx &%p\n", fldid,
                tmpObj, tp[fldp->offset], &(tp[fldp->offset])));
            break;

        case opc_putfield:
            READ16(fldid, jpc);
            if (fldid == INVALID_ID_U16) {
                THROW_VM(FD_errVM_ERROR, MCErr_missing_field);
            }
            fldp = get_field(gp->curr_frame->fd_buffer, fldid);
            tmp_i32 = POP(); /* value */

            if (IS_TWO_WORDS(fldp->flags)) {
                tmp2_i32 = POP();
            }

            tmpObj = (ObjRef)POP(); /* object */
            if (!tmpObj) {
                THROW(FD_errNULL_PTR);
            }
            tp = (i32 *)GET_OBJPTR(gp, tmpObj);
            tp[fldp->offset] = tmp_i32;

            if (IS_TWO_WORDS(fldp->flags)) {
                tp[(fldp->offset)+1] = tmp2_i32;
            }

            MC_TRACE_FIELD(("putfield %d (off=%d) of obj %p = %lx &%p\n", fldid,
                fldp->offset, tmpObj, tp[fldp->offset],
                &(tp[fldp->offset])));
            break;

        case opc_putstatic:
            READ16(fldid, jpc);
            if (fldid == INVALID_ID_U16) {
                THROW_VM(FD_errVM_ERROR, MCErr_missing_field);
            }
            MC_TRACE_FIELD(("putstatic %d", fldid));
            fldp = get_field(gp->curr_frame->fd_buffer, fldid);
            if (gp->clinits[fldp->owner_cls].init_status != CLINIT_DONE) {
                /* SAVE_REGS */
                gp->Locals = locals;
                gp->Jpc = jpc;
                gp->Op_stack = opstack;
                if (!handle_clinit(gp, thr, jpc-3, fldp->owner_cls)) {
                    MC_TRACE_FIELD((" doing CLINIT\n"));
                    /* RESTORE_REGS */
                    locals = gp->Locals;
                    jpc = gp->Jpc;
                    opstack = gp->Op_stack;
                    break;
                }
            }
            tmp_i32 = POP(); /* value */
            if (IS_EXTERNAL(fldp->flags)) {
                fdbuf = GET_CLS_FDBUF(gp, fldp->owner_cls);
            } else {
                fdbuf = gp->curr_frame->fd_buffer;
            }
            fdbuf->static_buffer[fldp->offset] = tmp_i32;
            if (IS_TWO_WORDS(fldp->flags)) {
                fdbuf->static_buffer[(fldp->offset)+1] = POP();
            }
            MC_TRACE_FIELD(("of cls %d = %lx &%p offset=%d, hash=0x%X fdbuf=0x%X\n",
                fldp->owner_cls, fdbuf->static_buffer[fldp->offset],
                &(fdbuf->static_buffer[fldp->offset]), fldp->offset, fldp->hash, fdbuf));
            break;

        case opc_getstatic:
            READ16(fldid, jpc);
            if (fldid == INVALID_ID_U16) {
                THROW_VM(FD_errVM_ERROR, MCErr_missing_field);
            }
            MC_TRACE_FIELD(("getstatic %d", fldid));
            fldp = get_field(gp->curr_frame->fd_buffer, fldid);
            if (IS_EXTERNAL(fldp->flags)) {
                fdbuf = GET_CLS_FDBUF(gp, fldp->owner_cls);
            } else {
                fdbuf = gp->curr_frame->fd_buffer;
            }
            if (gp->clinits[fldp->owner_cls].init_status != CLINIT_DONE) {
                /* SAVE_REGS */
                gp->Locals = locals;
                gp->Jpc = jpc;
                gp->Op_stack = opstack;
                if (!handle_clinit(gp, thr, jpc-3, fldp->owner_cls)) {
                    MC_TRACE_FIELD((" doing CLINIT\n"));
                    /* RESTORE_REGS */
                    locals = gp->Locals;
                    jpc = gp->Jpc;
                    opstack = gp->Op_stack;
                    break;
                }
            }
            if (IS_TWO_WORDS(fldp->flags)) {
                PUSH(fdbuf->static_buffer[(fldp->offset)+1]);
                CLEAR_REF(gp, TOS_P());
            }
            PUSH(fdbuf->static_buffer[fldp->offset]);
            if ((IS_OBJECT(fldp->flags))) {
                SET_REF(gp, TOS_P());
            } else {
                CLEAR_REF(gp, TOS_P());
            }
            MC_TRACE_FIELD(("of cls %d = %lx &%p offset=%d, hash=0x%X, fdbuf=0x%X\n",
                fldp->owner_cls, fdbuf->static_buffer[fldp->offset],
                &(fdbuf->static_buffer[fldp->offset]), fldp->offset, fldp->hash, fdbuf));
            break;

        case opc_invokevirtual:
            {
            READ16(methid, jpc);
            if (methid == INVALID_ID_U16) {
                THROW_VM(FD_errVM_ERROR, MCErr_missing_method);
            }
            new_methp = get_method(gp->curr_frame->fd_buffer, methid);
#ifdef FEATURE_JAVA_REFLECTION
            if (IS_ENGINE_METHOD_INVOKE((new_methp))) {
                reflection_flag = ENG_REFLECT_METHOD_INVOKE_CALLING;
            }
#endif
            /* nargs includes the "this" object */
            nargs = new_methp->num_args;
            thisObj = (ObjRef)TOSN(nargs-1);
            if (thisObj == 0) {
                THROW(FD_errNULL_PTR);
            }

lookup_method:
            if (new_methp->owner_cls != GET_OBJTYPE(thisObj)) {
                /* Need to search for correct method */
                /* Look in the list of methods in the current object, */
                /* and work up the superclass chain */
#ifdef NAME_TREES
                FDMethod *copy_of_methp = new_methp;
#endif
                new_methp = find_meth_in_cls(gp, new_methp, (u16)GET_OBJTYPE(thisObj));
                if (!new_methp)
                {
#ifdef NAME_TREES
                    u8 *cls, *name, *sig;
                    cls = get_tree_node_by_hash(gp->fdg.cls_tree, copy_of_methp->owner_cls_hash);
                    name = get_tree_node_by_hash(gp->fdg.fld_meth_tree, copy_of_methp->meth_prop.name_id.name);
                    sig = get_tree_node_by_hash(gp->fdg.meth_sig_tree, copy_of_methp->meth_prop.name_id.sig);

                    MC_TRACE_VMERR(("execute_bytes: virtual method lookup failure (%s.%s%s)\n",cls,name,sig));
#else
                    MC_TRACE_VMERR(("execute_bytes: virtual method lookup failure\n"));
#endif  /* NAME_TREES */
                    THROW_VM(FD_errVM_ERROR, MCErr_method_not_found);
                    /* Should this ever happen? */
                }
                methid = (u16)(new_methp - METHODS(gp->curr_frame->fd_buffer));
            }


call_method:
            /* SAVE_REGS */
            gp->Locals = locals;
            gp->Jpc = jpc;
            gp->Op_stack = opstack;
#ifdef MC_THREADING
            if ((new_methp->flags & ATT_SYNCHRONIZED) == ATT_SYNCHRONIZED) {
                if(opcode == opc_invokestatic) {
                    /* for a static method, */
                    /* compute the class object to lock */
                    /* done here for performance */

                    thisObj = get_object_class(gp, new_methp->owner_cls);
                    if(!thisObj) {
                        /* Failed to allocate class 1st time, try GC and try again */
                        collect_garbage((Globals *)gp);
                        thisObj = get_object_class(gp, new_methp->owner_cls);
                        if(!thisObj)
                        {
                            signal_exception(gp, FD_errNO_MEMORY, 0);
                        }
                        continue;
                    }
                }

                if( (monitor = get_object_monitor(gp, GET_OBJID(thisObj))) ) {
                    thr->sync_monitor = MON2IDX(gp, monitor);
                    if(acquire_monitor_lock(gp, monitor, 1)) {
                        thr->sync_methp = new_methp;

                        continue;
                        /* proceed to a context switch */
                        /* Important: the thread may not throw an */
                        /* exception before being rescheduled */
                        /* otherwise the monitor will be excessively unlocked */
                    } else
                        thr->sync_methp = 0;
                    /* proceed to call_method */
                } else
                    /* proceed to handle exception */
                    continue;
            }
#endif

            call_method(gp, new_methp);
            /* RESTORE_REGS */
            locals = gp->Locals;
            jpc = gp->Jpc;
            opstack = gp->Op_stack;
#ifdef FEATURE_JAVA_REFLECTION
            if(reflection_flag == ENG_REFLECT_METHOD_INVOKE_CALLING){
                jobjectArray arg1;
                jobject arg0;
                jobject obj;

                reflection_flag = ENG_REFLECT_METHOD_INVOKE_CALLED;

                /* opc_aload_0 */
                tmp_i32 = *locals;
                PUSH(tmp_i32);
                if (tmp_i32) {
                    SET_REF(gp, TOS_P());
                }
                /* opc_aload_1 */
                tp = locals - 1;
                tmp_i32 = *tp;
                PUSH(tmp_i32);
                if (tmp_i32) {
                    SET_REF(gp, TOS_P());
                }
                /* opc_aload_2 */
                tp = locals - 2;
                tmp_i32 = *tp;
                PUSH(tmp_i32);
                if (tmp_i32) {
                    SET_REF(gp, TOS_P());
                }

                gp->Locals = locals;
                gp->Jpc = jpc;
                gp->Op_stack = opstack;

                arg1 = (jobjectArray)*(gp->Op_stack)++;
                arg0 = (jobject)*(gp->Op_stack)++;
                obj = (jobject)*(gp->Op_stack)++;
				mchai_reflect_ReflectionStack_Push(obj);

                Java_java_lang_reflect_Method_natInvoke((void*)gp , obj, arg0, arg1, &tempReturn);

                locals = gp->Locals;
                jpc = gp->Jpc;
                opstack = gp->Op_stack;
            }
#endif /* FEATURE_JAVA_REFLECTION */
            }
            break;

        case opc_invokenonvirtual:
            READ16(methid, jpc);
            if (methid == INVALID_ID_U16) {
                THROW_VM(FD_errVM_ERROR, MCErr_missing_method);
            }

            /* get the methp for the index from the FD buffer */
            new_methp = get_method(gp->curr_frame->fd_buffer, methid);
            /* if threads are enabled, may need to synchronize call */
            /* determine number of arguments to new method */
            /* nargs includes the "this" object */
            nargs = new_methp->num_args;

            thisObj = (ObjRef)TOSN(nargs - 1);
            if (thisObj == 0) {
                THROW(FD_errNULL_PTR);
            }
            goto call_method;

            /*
            CQ#182364 To Remove Compiler Warning regarding unreached statement
            break;
            */

        case opc_invokestatic:
            /* Get the index of the method from the next 2 bytes of jpc */
            READ16(methid, jpc);
            if (methid == INVALID_ID_U16) {
                THROW_VM(FD_errVM_ERROR, MCErr_missing_method);
            }
            /* get the methp for the index from the FD buffer */
            new_methp = get_method(gp->curr_frame->fd_buffer, methid);

            if (gp->clinits[new_methp->owner_cls].init_status != CLINIT_DONE) {
                /* SAVE_REGS */
                gp->Locals = locals;
                gp->Jpc = jpc;
                gp->Op_stack = opstack;
                if (!handle_clinit(gp, thr, jpc-3, new_methp->owner_cls)) {
                    /* RESTORE_REGS */
                    locals = gp->Locals;
                    jpc = gp->Jpc;
                    opstack = gp->Op_stack;
                    break;
                }
            }

            /* if threads are enabled, may need to synchronize call */
            /* determine number of arguments to new method */
            nargs = new_methp->num_args;

            /* everything else here is generic to all calls */
            goto call_method;

            /*
            CQ#182364 To Remove Compiler Warning regarding unreached statement
            break;
            */

        case opc_invokeinterface:
            /* Get the index of the method from the next 2 bytes of jpc */
            READ16(methid, jpc);
            if (methid == INVALID_ID_U16) {
                THROW_VM(FD_errVM_ERROR, MCErr_missing_method);
            }

            nargs = *jpc++;
            ++jpc;

            /* get the methp for the index from the FD buffer */
            new_methp = get_method(gp->curr_frame->fd_buffer, methid);

            thisObj = (ObjRef)TOSN(nargs - 1);
            if (thisObj == 0) {
                THROW(FD_errNULL_PTR);
            }
            goto lookup_method;

            /*
            CQ#182364 To Remove Compiler Warning regarding unreached statement
            break;
            */

        case opc_return:
            /* SAVE_REGS small */
            gp->Locals = locals;
            if (pop_frame(gp, thr)) {
#ifdef MC_THREADING
                gp->ready_queue = gp->ready_queue->next;
                if ((thr == gp->thread_info) && g_event_being_handled)
                {
                    g_event_being_handled = 0;
                }

                release_vm_thread(gp, thr);

                MC_TRACE_THREADS(("Thread %d is finished\n",
                    THR2IDX(gp, thr)));
                thr = 0;

                /* trigger context switch */
                gp->event_mask |= MC_EVENT_RESCHEDULE;
                gp->event_counter = 0;
#else
                /* return MCErr_no_error; */
                rc = MCErr_no_error;
                    goto do_status_return;
#endif
            }
            /* RESTORE_REGS */
            locals = gp->Locals;
            jpc = gp->Jpc;
            opstack = gp->Op_stack;
            MC_TRACE_INVOKE_V(("Return: "
                "locals = %p, opstack = %p\n", locals, opstack));
            break;

        case opc_areturn:
            /* Fall through to ireturn to handle rest of instruction */

        case opc_ireturn:
            tmp_i32 = TOS();
            /* SAVE_REGS small */
            gp->Locals = locals;
#ifdef FEATURE_JAVA_REFLECTION
            {
                FDMethod *methp = thr->frame_stack[thr->top_frame].methp;
                if((!IS_ENGINE_METHOD_INVOKE(methp)) && mchai_reflect_IsCalledMethodInReflectionQueue(methp)
                    && (reflection_flag == ENG_REFLECT_METHOD_INVOKE_CALLED)){
					if (opcode != opc_areturn) {
						mchai_reflect_SetReturnType((i32)OBJECT_TYPE_INTEGER);
					} else {
						mchai_reflect_SetReturnType((i32)OBJECT_TYPE_OBJECT);
					}
                    tempReturn.lo = tmp_i32;
                }
            }
#endif /* FEATURE_JAVA_REFLECTION */
            if (pop_frame(gp, thr)) {
#ifdef MC_THREADING
                PUSH(tmp_i32);

                gp->ready_queue = gp->ready_queue->next;
                MC_TRACE_THREADS(("Release the running thread ireturn %d\n",THR2IDX(gp,thr)));
                if ((thr == gp->thread_info) && g_event_being_handled)
                {
                    g_event_being_handled = 0;
                }
                release_vm_thread(gp, thr);

                MC_TRACE_THREADS(("Thread %d is finished\n",
                        THR2IDX(gp, thr)));
                MC_TRACE_THREADS(("Thread %d is in ReadyQueue\n",
                        THR2IDX(gp, gp->ready_queue)));
                thr = 0;
                /* trigger context switch */
                gp->event_mask |= MC_EVENT_RESCHEDULE;
                gp->event_counter = 0;
#endif
            }
            /* RESTORE_REGS */
            locals = gp->Locals;
            jpc = gp->Jpc;
            opstack = gp->Op_stack;
            PUSH(tmp_i32);
            if (tmp_i32 && (opcode == opc_areturn)) {
                SET_REF(gp, TOS_P());
            } else {
                CLEAR_REF(gp, TOS_P());
            }
            MC_TRACE_INVOKE_V(("IReturn: "
                "locals = %p, opstack = %p\n", locals, opstack));
            break;

        case opc_ldc:
            tmp_i32 = *jpc++;
            tp = (i32 *)(CONSTANTS(gp->curr_frame->fd_buffer) +
                (GET_CLASS(gp, gp->methp->owner_cls)->constants_offset));
            tp += tmp_i32;
            PUSH(*tp);
            CLEAR_REF(gp, TOS_P());
            break;

        case opc_ldc_w:
            READ16(tmp_i32, jpc);
            tp = (i32 *)(CONSTANTS(gp->curr_frame->fd_buffer) +
                (GET_CLASS(gp, gp->methp->owner_cls)->constants_offset));
            tp += tmp_i32;
            PUSH(*tp);
            CLEAR_REF(gp, TOS_P());
            break;

        case opc_ldc_w_String:
            READ16(tmp_i32, jpc);
            goto ldc_string_cont;

        case opc_ldc_String:
            tmp_i32 = *jpc++;
ldc_string_cont:
            tp = (i32 *)(CONSTANTS(gp->curr_frame->fd_buffer) +
                (GET_CLASS(gp, gp->methp->owner_cls)->constants_offset));
            tp += tmp_i32;
            tmp2_i32 = tmp_i32 +
                GET_CLASS(gp, gp->methp->owner_cls)->constants_offset;
            tmpObj = (ObjRef)gp->curr_frame->fd_buffer->ldc_cache[tmp2_i32];
            if (tmpObj == 0) {
                cp = ((u8 *)tp + *tp);
                /* cp now points to the string data, with the string */
                /* length in the preceding 2 bytes */
                cp -= 2;
                READ16(tmp_i32, cp);
                /* SAVE_REGS small */
                gp->Op_stack = opstack;
                tmpObj = create_string_constant(gp, tmp_i32, cp);
                if (!tmpObj) {
                    THROW(FD_errNO_MEMORY);
                }
                gp->curr_frame->fd_buffer->ldc_cache[tmp2_i32] = (u32)tmpObj;
            }
            PUSH(tmpObj);
            SET_REF(gp, TOS_P());
            break;

        case opc_tableswitch:
            {
                int pad;
                i32 def;
                i32 low;
                i32 high;
                pad = (int)((jpc - gp->first_jpc) & 0x3);
                cp = jpc;
                if (pad) {
                    cp += 4 - pad;
                }
                tmp_i32 = POP();
                READ32(def, cp);
                READ32(low, cp);
                READ32(high, cp);
                if ((tmp_i32 >= low) && (tmp_i32 <= high)) {
                    cp += (tmp_i32 - low) << 2;
                    READ32(def, cp);
                }
                jpc += (def - 1);
            }
            break;

        case opc_lookupswitch:
            {
                int pad;
                i32 def;
                i32 npairs;
                i32 key;
                pad = (int)((jpc - gp->first_jpc) & 0x3);
                cp = jpc;
                if (pad) {
                    cp += 4 - pad;
                }
                tmp_i32 = POP();
                READ32(def, cp);
                READ32(npairs, cp);
                while (npairs--) {
                    READ32(key, cp);
                    if (tmp_i32 == key) {
                        READ32(def, cp);
                        break;
                    } else {
                        cp += 4;
                    }
                }
                jpc += (def - 1);
            }
            break;

        case opc_athrow:
            tmpObj = (ObjRef)POP();
            /* Loop up the stack frame until we find an exception */
            /* handler.  If none found, exit with error */
            MC_TRACE_EXCEP(("Throwing exception %s %d\n",
                get_cls_name(gp, GET_OBJTYPE(tmpObj)), GET_OBJTYPE(tmpObj)));
            if (!tmpObj) {
                /* SAVE_REGS small */
                gp->Op_stack = opstack;
                tmpObj = allocate_object(gp, FD_errNULL_PTR, 0);
                if (!tmpObj) {
                    tmpObj = gp->nomem_exception;
                }
            }
            gp->event_mask |= MC_EVENT_EXCEPTION;
            gp->event_counter = 0;
            gp->thrown_exception = tmpObj;

            break;

        case opc_monitorenter:
            tmpObj = (ObjRef)POP();
            gp->Op_stack = opstack; /* needed for get_object_monitor */
#ifdef MC_THREADING
            {
                VM_Monitor *mon = get_object_monitor(gp, GET_OBJID(tmpObj));
                if(mon)
                    acquire_monitor_lock(gp, mon, 1);
            }
#endif
            break;

        case opc_monitorexit:
            tmpObj = (ObjRef)POP();
            gp->Op_stack = opstack; /* needed for get_object_monitor */
#ifdef MC_THREADING
            {
                VM_Monitor *mon = get_object_monitor(gp, GET_OBJID(tmpObj));

                if(mon) {
                    release_monitor_lock(gp, mon, gp->ready_queue);
                }
                /* else VM handles exception */
            }
#endif
            break;

        case opc_wide:
            thr->status |= THR_STATUS_WIDE;
            break;

        case opc_jsr:
            READ16(tmp_i32, jpc);
#ifdef ENABLE_LP64_SUPPORT
            PUSH((uintptr_t)jpc);
#else
            PUSH((i32)jpc);
#endif
            CLEAR_REF(gp, TOS_P());
            jpc += tmp_i32 - 3;
            just_done_jsr = MC_TRUE;
            break;

        case opc_ret:
            tp = locals - *jpc++;
            jpc = (u8 *)*tp;
            break;

        case opc_nop:
            break;

            /* The high word is always pushed first and popped second */
        case opc_lconst_0:
            PUSH(0);
            PUSH(0);
            CLEAR_REF2(gp, TOS_P());
            break;

        case opc_lconst_1:
            PUSH(0);
            PUSH(1);
            CLEAR_REF2(gp, TOS_P());
            break;

        case opc_lload:
            tmp_i32 = *jpc++;
            if(thr->status & THR_STATUS_WIDE) {
                CLEAR_WIDE_STATUS(thr->status);
                tmp_i32 = (tmp_i32 << 8) + *jpc++;
            }
            tp = locals - tmp_i32;

lload_n:
            PUSH(*tp--);
            PUSH(*tp);
            CLEAR_REF2(gp, TOS_P());
            break;

        case opc_lload_0:
            tp = locals;
            goto lload_n;

        case opc_lload_1:
            tp = locals - 1;
            goto lload_n;

        case opc_lload_2:
            tp = locals - 2;
            goto lload_n;

        case opc_lload_3:
            tp = locals - 3;
            goto lload_n;

        case opc_ldc2_w:
            READ16(tmp_i32, jpc);
            tp = (i32 *)(CONSTANTS(gp->curr_frame->fd_buffer) +
                (GET_CLASS(gp, gp->methp->owner_cls)->constants_offset));
            tp += tmp_i32;
            PUSH(*tp);
            PUSH(*(tp+1));
            CLEAR_REF2(gp, TOS_P());
            break;

            /* Point at the low-order word on the stack */
        case opc_lstore:
            tmp_i32 = *jpc++;
            if(thr->status & THR_STATUS_WIDE) {
                CLEAR_WIDE_STATUS(thr->status);
                tmp_i32 = (tmp_i32 << 8) + *jpc++;
            }
            tp = locals - tmp_i32 - 1;
            goto lstore_n;

        case opc_lstore_3:
            tp = locals - 4;
            goto lstore_n;

        case opc_lstore_2:
            tp = locals - 3;
            goto lstore_n;

        case opc_lstore_1:
            tp = locals - 2;
            goto lstore_n;

            /*
            CQ#182364 To Remove Compiler Warning regarding unreached statement
            break;
            */
        case opc_lstore_0:
            tp = locals - 1;
lstore_n:
            CLEAR_REF2(gp, tp);
            *tp++ = POP();
            *tp = POP();
            break;

        case opc_i2l:
            tmp_i32 = TOS();
            PUSH(tmp_i32);
            if (tmp_i32 < 0) {
                TOSN(1) = -1;
            } else {
                TOSN(1) = 0;
            }

            CLEAR_REF(gp, TOS_P());
            break;

        case opc_l2i:
            tmp_i32 = POP();
            TOS() = tmp_i32;
            break;

        case opc_lreturn:
            tmp_i32 = TOS();
            tmp2_i32 = TOSN(1);
            /* SAVE_REGS small */
            gp->Locals = locals;
#ifdef FEATURE_JAVA_REFLECTION
			{
                FDMethod *methp = thr->frame_stack[thr->top_frame].methp;
                if((!IS_ENGINE_METHOD_INVOKE(methp)) && mchai_reflect_IsCalledMethodInReflectionQueue(methp)
                    && (reflection_flag == ENG_REFLECT_METHOD_INVOKE_CALLED)){
					mchai_reflect_SetReturnType((i32)OBJECT_TYPE_LONG);
					tempReturn.lo = tmp_i32;
					tempReturn.hi = tmp2_i32;
                }
            }
#endif /* FEATURE_JAVA_REFLECTION */
            if (pop_frame(gp, thr)) {
#ifdef MC_THREADING
                PUSH(tmp2_i32);
                PUSH(tmp_i32);
                gp->ready_queue = gp->ready_queue->next;

                if ((thr == gp->thread_info) && g_event_being_handled)
                {
                    g_event_being_handled = 0;
                }

                release_vm_thread(gp, thr);

                MC_TRACE_THREADS(("Thread %d is finished\n",
                        THR2IDX(gp, thr)));
                MC_TRACE_THREADS(("Thread %d is in ReadyQueue\n",
                        THR2IDX(gp, gp->ready_queue)));
                thr = gp->ready_queue;
                /* trigger context switch */
                gp->event_mask |= MC_EVENT_RESCHEDULE;
                gp->event_counter = 0;
#endif
            }
            /* RESTORE_REGS */
            locals = gp->Locals;
            jpc = gp->Jpc;
            opstack = gp->Op_stack;
            PUSH(tmp2_i32);
            PUSH(tmp_i32);
            CLEAR_REF2(gp, TOS_P());
            MC_TRACE_INVOKE_V(("LReturn: "
                "locals = %p, opstack = %p\n", locals, opstack));
            break;

        case opc_lcmp:

            opstack = pop_longs(opstack, &tmp_i64, &tmp2_i64);
            PUSH(I64_CMP(tmp2_i64, tmp_i64));
            break;

        case opc_laload:
            {
                i32 *arr_data;

                tmp_i32 = fetch_array_TOS(gp, opstack, (void **) &arr_data, 4);
                /* RESTORE_REGS small */
                opstack = gp->Op_stack;
                if(tmp_i32 >= 0) {
                    tmp_i32 <<= 1;  /* double the array index */
                    TOS() = arr_data[tmp_i32+1]; /* hi word */
                    PUSH(arr_data[tmp_i32]);   /* lo word */
                    CLEAR_REF2(gp, TOS_P());
                }
            }
            break;

        case opc_lastore:
            {
                i32 *arr_data, array_index;
                tmp_i32 = POP(); /* lo value */
                tmp2_i32 = POP(); /* hi value */

                array_index = fetch_array_TOS(gp, opstack, (void **) &arr_data, 4);
                /* RESTORE_REGS small */
                opstack = gp->Op_stack;
                if(array_index >= 0) {
                    array_index <<= 1;            /* double the index */
                    arr_data[array_index+1] = tmp2_i32;       /* hi word */
                    arr_data[array_index] = tmp_i32;      /* lo word */
                    (void)POP();
                }
            }
            break;

        case opc_ladd:

            opstack = pop_longs(opstack, &tmp_i64, &tmp2_i64);
            opstack = I64_PUSH(I64_ADD(tmp2_i64, tmp_i64));
            break;

        case opc_lsub:

            opstack = pop_longs(opstack, &tmp_i64, &tmp2_i64);
            opstack = I64_PUSH(I64_SUB(tmp2_i64, tmp_i64));
            break;

        case opc_lmul:

            opstack = pop_longs(opstack, &tmp_i64, &tmp2_i64);
            opstack = I64_PUSH(I64_MUL(tmp2_i64, tmp_i64));
            break;

        case opc_ldiv:

            opstack = pop_longs(opstack, &tmp_i64, &tmp2_i64);
            if (I64_CMPZ(tmp_i64) == 0) {
                THROW(FD_errMATH);
            }
            opstack = I64_PUSH(I64_DIV(tmp2_i64, tmp_i64));
            break;

        case opc_lrem:

            opstack = pop_longs(opstack, &tmp_i64, &tmp2_i64);
            if (I64_CMPZ(tmp_i64) == 0) {
                THROW(FD_errMATH);
            }

            opstack = I64_PUSH(I64_REM(tmp2_i64, tmp_i64));
            break;

        case opc_lneg:
            tmp_i32 = POP();
            tmp2_i32 = POP();
            tmp_i64 = I64_MAKE(tmp_i32, tmp2_i32);
            opstack = I64_PUSH(I64_NEG(tmp_i64));
            break;

        case opc_lshl:
            {
                i32 bits;

                bits = POP();
                tmp_i32 = POP();
                tmp2_i32 = POP();
                tmp_i64 = I64_MAKE(tmp_i32, tmp2_i32);
                opstack = I64_PUSH(I64_SHL(tmp_i64, bits));
            }
            break;

        case opc_lushr:
            {
                i32 bits;

                bits = POP();
                tmp_i32 = POP();
                tmp2_i32 = POP();
                tmp_i64 = I64_MAKE(tmp_i32, tmp2_i32);
                opstack = I64_PUSH(I64_USHR(tmp_i64, bits));
            }
            break;

        case opc_land:

            opstack = pop_longs(opstack, &tmp_i64, &tmp2_i64);
            opstack = I64_PUSH(I64_AND(tmp2_i64, tmp_i64));
            break;

        case opc_lor:

            opstack = pop_longs(opstack, &tmp_i64, &tmp2_i64);
            opstack = I64_PUSH(I64_OR(tmp2_i64, tmp_i64));
            break;

        case opc_lxor:

            opstack = pop_longs(opstack, &tmp_i64, &tmp2_i64);
            opstack = I64_PUSH(I64_XOR(tmp2_i64, tmp_i64));
            break;

        case opc_lshr:
            {
                i32 bits;

                bits = POP();
                tmp_i32 = POP();
                tmp2_i32 = POP();
                tmp_i64 = I64_MAKE(tmp_i32, tmp2_i32);
                opstack = I64_PUSH(I64_SHR(tmp_i64, bits));
            }
            break;

#ifdef FEATURE_MCHAI_DEBUGGER
		/* we have hit a halt op, need to inform debugger and get opcode which was replaced */
		case opc_breakpoint:
			{
				jlocation location;
				*jpc--;

				MC_SAVE_THREAD_CONTEXT(thr);

				location.hi = 0;
				location.lo = ((unsigned int)jpc - (unsigned int)BYTECODES(gp->methp, CODE_HEADER(gp->methp)));
				opcode = ReachedBreakPosition(thr, gp->methp, location);
				*jpc++;
				goto jdwp_halt_restart;
			}
			break;
#endif
        default:
            EPGE_DBG(("Unsupported opcode %ld!\n", opcode));
            rc = MCErr_bad_opcode;
            goto do_status_return;
            /* break; */

        } /* switch(opcode) */
    } /* while(1) */

do_status_return:
   /* CQ#182364 To Remove Compiler Warning regarding unreached variable */
    return rc;
}

/*
* Implementation of non-platform-dependant native methods.
*/
/*
* Standard Object routines
*/

NATEXPORT jclass NATCALL Java_java_lang_Object_getClass(NatEnv* env, jobject obj)
{
    Globals *gp = (Globals *) env;
    ObjRef class_obj = get_object_class(gp, GET_OBJTYPE(obj));
    CLASS *jni_class = NULL;

    if(!class_obj)
    {
        /* Failed to allocate class 1st time, try GC and try again */
        collect_garbage((Globals *)env);
        class_obj = get_object_class(gp, GET_OBJTYPE(obj));
        if(!class_obj)
        {
            signal_exception(gp, FD_errNO_MEMORY, (MCError)0);
        }
    }

	/* This should always be class type object as this method is invoked from Object */
    jni_class = (CLASS *)GET_OBJPTR(env, class_obj);
	if(jni_class != NULL)
	{
    	jni_class->type = OBJECT_TYPE_OBJECT;
	}

    return class_obj;
}


/*
* Object routines relating to multi-threaded apps
*/

/* Generic notify routine */
void
monitor_notify(Globals *gp, jobject this_obj, u8 one_only)
{
#ifdef MC_THREADING
    VM_Thread *wait_thr;
    VM_Monitor *mon = get_object_monitor(gp, GET_OBJID(this_obj));

    if(IDX2THR(gp, mon->owner) != gp->ready_queue) {
        signal_exception(gp, FD_errILLEGAL_MONITOR, 0);
        return;
    }

    /* NOTE: this should remove thread from timer queue, if its on it */
    while((wait_thr = remove_notify_waiter(gp, mon))) {
        MC_TRACE_MONITORS(("Thread %d notified on monitor %d\n",
            THR2IDX(gp, wait_thr), MON2IDX(gp, mon)));

        wait_thr->monitor = MON_NULL;

        /* move it to the lock queue */
        add_lock_waiter(gp, mon, wait_thr);

        if(wait_thr->wakeup_time_sec || wait_thr->wakeup_time_usec)
            remove_thread(wait_thr, &gp->timer_queue);

        if(one_only) break;
    }
#else
    (void)gp;
    (void)this_obj;
    (void)one_only;
#endif
}

NATEXPORT void NATCALL Java_java_lang_Object_notify(NatEnv* env, jobject this_obj)
{
    monitor_notify( (Globals *)env, this_obj, 1);
}

NATEXPORT void NATCALL Java_java_lang_Object_notifyAll(NatEnv* env, jobject this_obj)
{
    monitor_notify( (Globals *)env, this_obj, 0);
}

NATEXPORT void NATCALL Java_java_lang_Object_wait__(NatEnv* env, jobject this_obj)
{
#ifdef MC_THREADING
    do_monitor_wait((Globals *)env, this_obj, 0, 0);
#endif
}

NATEXPORT void NATCALL Java_java_lang_Object_wait__J(NatEnv* env, jobject this_obj, jlong millis)
{
#ifdef MC_THREADING
    u32 secs, usecs;
#ifdef USE_SIMULATED_LONG
    i64 thou;
#endif

    /* throw IllegalArgumentException if millis < 0 */
    if(I64_CMPZ(millis) < 0) {
        signal_exception((Globals *) env, FD_errILLEGAL_ARG, 0);
    }

#ifdef USE_SIMULATED_LONG
    thou = I64_MAKE(1000, 0);
    secs = I64_LO(I64_DIV(millis, thou));
    usecs = I64_LO(I64_REM(millis, thou));
#else
    secs = (u32) (millis / 1000);
    usecs = (u32) (millis % 1000);
#endif

    usecs *= 1000;
    do_monitor_wait((Globals *) env, this_obj, secs, usecs);
#endif
}

NATEXPORT void NATCALL Java_java_lang_Object_wait__JI(NatEnv* env, jobject this_obj,
                               jlong millis, jint nanos)
{
#ifdef MC_THREADING

    u32 secs, usecs;
#ifdef USE_SIMULATED_LONG
    i64 thou;
#endif

    /* throw IllegalArgumentException if millis or nanos < 0 */
    if(I64_CMPZ(millis) < 0 || nanos < 0) {
        signal_exception((Globals *) env, FD_errILLEGAL_ARG, 0);
    }

#ifdef USE_SIMULATED_LONG
    thou = I64_MAKE(1000, 0);
    secs = I64_LO(I64_DIV(millis, thou));
    usecs = I64_LO(I64_REM(millis, thou));
#else
    secs = (u32) (millis / 1000);
    usecs = (u32) (millis % 1000);
#endif

    usecs *= 1000;
    usecs += (u32)(nanos/1000);
    do_monitor_wait((Globals *) env, this_obj, secs, usecs);
#endif
}

/*
* One key String routine
*/
/*
Routine to implement string constructors.

  Copies into a String object from a source char array or String object.
  The object reference has already been allocated for the string, but not
  its heap data. Function computes the appropriate size, and then
  allocates the data.

    Any bounds checking must be performed by the caller.
*/
NATEXPORT void NATCALL Java_java_lang_String_setChars(NatEnv* env, jobject obj,
                               jcharArray carr, jint offset, jint length)
{
    Globals *gp = (Globals *)env;
    /* int i, d; */
    i16 excep_id;

    if(!carr) {
        excep_id = FD_errNULL_PTR;
        goto do_throw;
    }

    if(length)
    {
        u16 *new_carrP = allocate_string(gp, obj, length);
        u16 *carrP = (u16 *)GET_OBJPTR(env, carr);
        if( !new_carrP ) {
            excep_id = FD_errNO_MEMORY;
            goto do_throw;
        }

        ++carrP; /* skip length in source */
        PDmemcpy(new_carrP+1, carrP+(int)offset, (size_t)(length<<1));
    }
    return;

do_throw:
    EPGE_ERROR_DBG(("lang_String_setChars -> raising an exception, excep_id = 0x%x", excep_id));
    signal_exception(gp, excep_id, (MCError)0);
}

NATEXPORT void NATCALL Java_java_lang_String_setBytesDVB(NatEnv* env, jobject obj,
                                  jbyteArray barr, jint offset, jint length)
{
    u16 len;
    u8* dvbStr;
    u16 *src;
    u16 *dest;
    int i, d;
    jstring str;
    i16 excep_id;
    Globals *gp = (Globals *) env;

    if(!barr) {
        excep_id = FD_errNULL_PTR;
        goto do_throw;
    }
    length-=2; /* DVB prefix one byte + String terminator 1 byte */

    if(length) {
        dvbStr = (u8 *)GET_OBJPTR(gp, barr);
        dvbStr += 2; /* skip length in source */

        str = allocateJavaStringFromDVBString(env, dvbStr);
        len = (USHORT)JSTRING_LEN(env, str);
        src = (u16 *)JSTRING_CHARS(gp, str);

        dest = allocate_string(gp, obj, len);
        if( !dest ) {
            excep_id = FD_errNO_MEMORY;
            goto do_throw;
        }

        /* Don't PDmemcpy, since arrays are of different types */
		if(src != NULL){
			for (d = 1, i = (int)offset; d <= len; i++, d++) {
				dest[d] = src[i];
			}
		}
    }
    return;

do_throw:
    EPGE_ERROR_DBG(("lang_String_setBytesDVB -> raising an exception, excep_id = 0x%x", excep_id));
    signal_exception(gp, excep_id, (MCError)0);
}

/*
Routine to implement string constructors.

  Copies into a String object from a source byte array.
  The object reference has already been allocated for the string, but not
  its heap data. Function computes the appropriate size, and then
  allocates the data.

    Any bounds checking must be performed by the caller.
*/
NATEXPORT void NATCALL Java_java_lang_String_setBytes(NatEnv* env, jobject obj,
                               jbyteArray barr, jint offset, jint length)
{
    i16 excep_id;
    Globals *gp = (Globals *) env;
    u8 *barrP;
    u16 *new_carrP;
    int i, d;

    if(!barr) {
        excep_id = FD_errNULL_PTR;
        goto do_throw;
    }

    if(length) {
        new_carrP = allocate_string(gp, obj, length);
        if( !new_carrP ) {
            excep_id = FD_errNO_MEMORY;
            goto do_throw;
        }
        barrP = (u8 *)GET_OBJPTR(gp, barr);
        barrP += 2; /* skip length in source */

        /* Don't PDmemcpy, since arrays are of different types */
        for (d = 1, i = (int)offset; d <= length; i++, d++) {
            new_carrP[d] = (u16) barrP[i];
        }
    }

    return;

do_throw:
    EPGE_ERROR_DBG(("lang_String_setBytes -> raising an exception, excep_id = 0x%x", excep_id));
    signal_exception(gp, excep_id,(MCError)0);
}

/* string constructor routine to copy in unicode format */
NATEXPORT void NATCALL Java_java_lang_String_setBytesUnicode(NatEnv* env, jobject obj,
                               jbyteArray barr, jint offset, jint length)
{
    i16 excep_id;
    Globals *gp = (Globals *) env;
    u8 *barrP;
    u16 *new_carrP;
    int i, d;
    if(!barr) {
        excep_id = FD_errNULL_PTR;
        goto do_throw;
    }
    if(length) {
        new_carrP = allocate_string(gp, obj, length/2);
        if( !new_carrP ) {
            excep_id = FD_errNO_MEMORY;
            goto do_throw;
        }
        barrP = (u8 *)GET_OBJPTR(gp, barr);
        barrP += 2; /* skip length in source */

        /* Don't PDmemcpy, since arrays are of different types */
        for (d = 1, i = (int)offset; d <= length/2; i+=2, d++) {
            new_carrP[d] = MC_MAKEUNICODE(barrP[i], barrP[i+1] );
        }

    }

    return;

do_throw:
    EPGE_ERROR_DBG(("Java_java_lang_String_setBytesUnicode -> raising an exception, excep_id = 0x%x", excep_id));
    signal_exception(gp, excep_id,(MCError)0);
}

/*
Returns character at specified position in the string
or -1 for an invalid index
*/
NATEXPORT jint NATCALL Java_java_lang_String_getChar(NatEnv* env, jobject this_obj, jint char_index)
{
    u16 *carrP = (u16 *)GET_OBJPTR(env, this_obj);

    return ( carrP && (char_index >= 0) && (char_index < *carrP) ) ?
        (jint) carrP[char_index+1] : -1;
}

/*
Converts string to a byte array
*/
NATEXPORT jbyteArray NATCALL Java_java_lang_String_getBytes(NatEnv* env, jobject obj)
{
    u16 *carrP = (u16 *)GET_OBJPTR(env, obj);
    u16 len = carrP ? *carrP : 0;
    u8 *new_arrP;
    jbyteArray new_obj;
    int i;

    new_obj = allocate_primarray((Globals *) env, T_BYTE, (i32)len);
    if( new_obj )
    {
        new_arrP = (u8 *)GET_OBJPTR(env, new_obj);

        /* skip length fields */
        new_arrP += 2;

        carrP = (u16 *)GET_OBJPTR(env, obj);
        carrP++;

        /* No PDmemcpy since source and dest are of different types */
        for(i=0; i<len; i++)
            *(new_arrP++) = (u8) *(carrP++);
    }

    return new_obj;
}

/*
Converts string to a char array
*/
NATEXPORT void NATCALL Java_java_lang_String_getCharsSafe(NatEnv* env, jobject this_obj,
                                   jint s_begin, jint s_end, jcharArray carr_obj, jint d_begin)
{
    u16 *this_arrP = (u16 *)GET_OBJPTR(env, this_obj);
    u16 *carrP = (u16 *)GET_OBJPTR(env, carr_obj);
    /* int i; */

    if(!this_arrP || !carrP)
        return;

    this_arrP += 1 + s_begin;
    carrP += 1 + d_begin;
    PDmemcpy(carrP, this_arrP, (size_t)((s_end - s_begin)<<1));
}

/*
Returns a substring, with no bounds checking
WARNING: do not call Java_java_lang_String_getString with an empty
string - it will crash.
*/
NATEXPORT jstring NATCALL Java_java_lang_String_getString(NatEnv* env, jobject str, jint begin, jint end)
{
    Globals *gp = (Globals *) env;
    u16 len = (u16)(end - begin);
    jstring substr = allocate_object(gp, CLSID_STRING, (ROUNDUP2((u32)len+1)>>1));

    if(substr) {
        jchar *data = JSTRING_CHARS(gp, substr);
		if(data != NULL){
        	data[-1] = len;
        	/* copy chars into substring */
        	PDmemcpy(data, JSTRING_CHARS(gp, str)+begin, len << 1);
		}
    } else {
        EPGE_ERROR_DBG(("lang_String_getString -> raising an exception, FD_errNO_MEMORY"));
        /* trigger out of memory exception */
        signal_exception(gp, FD_errNO_MEMORY, (MCError)0);
    }
    return substr;
}

/*
Returns length of a String object
*/
NATEXPORT jint NATCALL Java_java_lang_String_length(NatEnv* env, jobject obj)
{
    u16 *carrP = (u16 *)GET_OBJPTR(env, obj);

    return carrP ? *carrP : 0;
}


/*
Generic String comparision routine
*/
NATEXPORT jboolean NATCALL Java_java_lang_String_regionMatches(NatEnv* env, jobject this_obj, jboolean nocase, jint toff, jstring other, jint ooff, jint len)
{
    u16 *t_carrP = (u16 *)GET_OBJPTR(env, this_obj);
    u16 *o_carrP = (u16 *)GET_OBJPTR(env, other);
    u16 tlen, olen, i;

    if(!this_obj || ! other) {
        EPGE_ERROR_DBG(("lang_String_regionMatches -> raising an exception, FD_errNULL_PTR"));
        signal_exception((Globals *) env, FD_errNULL_PTR, (MCError)0);
        return 0;
    }

    t_carrP = (u16 *)GET_OBJPTR(env, this_obj);
    o_carrP = (u16 *)GET_OBJPTR(env, other);

    tlen = t_carrP ? *t_carrP : 0;
    olen = o_carrP ? *o_carrP : 0;

    if( toff < 0 || ooff < 0 || len > (tlen - toff) || len > (olen - ooff))
        return 0;

    if( !len)
        return 1;

    t_carrP += toff + 1;
    o_carrP += ooff + 1;
    if(nocase == 0)
    {
        for(i=0; i<len; i++)
            if( *(t_carrP++) != *(o_carrP++) )
                return 0;
    }
    else
        for(i=0; i<len; i++)
        {
            u16 ch1 = *(t_carrP++);
            u16 ch2 = *(o_carrP++);

            if(ch1 >= 'A' && ch1 <= 'Z')
                ch1 += ('a' - 'A');
            if(ch2 >= 'A' && ch2 <= 'Z')
                ch2 += ('a' - 'A');

            if(ch1 != ch2)
                return 0;
        }

        return 1;
}

NATEXPORT jint NATCALL Java_java_lang_String_compareTo(NatEnv* env, jobject this_obj, jstring str)
{
    u16 *t_carrP;
    u16 *s_carrP;
    u16 my_len;
    u16 str_len;
    u16 min;
    u16 i;

    if (str == 0) {
        EPGE_ERROR_DBG(("lang_String_compareTo -> raising an exception, FD_errNULL_PTR"));
        signal_exception((Globals *)env, FD_errNULL_PTR, (MCError)0);
        return 0;
    }

    t_carrP = (u16 *)GET_OBJPTR(env, this_obj);
    s_carrP = (u16 *)GET_OBJPTR(env, str);

    my_len = t_carrP ? *t_carrP++ : 0;
    str_len = s_carrP ? *s_carrP++ : 0;

    min = (my_len < str_len) ? my_len : str_len;

    for (i=0; i < min; i++) {
        if (t_carrP[i] != s_carrP[i]) {
            return (jint)t_carrP[i] - (jint)s_carrP[i];
        }
    }
    return (jint)my_len - (jint)str_len;
}

/*
* Thread routines
*/
NATEXPORT jboolean NATCALL Java_java_lang_Thread_thread_1start(NatEnv* env, jobject this_obj, jint pri)
{
#ifdef MC_THREADING
    VM_Thread *new_thr;
    VM_Thread *old_ready;
    MCError err = MCErr_no_error;
    FDMethod *run_methp;
    Globals *gp = (Globals *)env;

    new_thr = allocate_vm_thread(gp, this_obj, &err);
    if (!new_thr) {
        signal_exception(gp, FD_errNO_MEMORY, MCErr_nomem_out_of_threads);
        return 0;
    }
    new_thr->priority = (i16)pri;

    /* Need to insert it in the ready queue, sorted by priority */
    old_ready = gp->ready_queue;
    add_ready_thread(gp, new_thr,NORMAL);
    if (old_ready != gp->ready_queue) {
        /* We need to reschedule! */
        gp->event_mask |= MC_EVENT_RESCHEDULE;
        gp->event_counter = 0;
    }
    run_methp = find_meth_by_name(gp, CLSID_THREAD,
        METHNAME_RUN_STUB, METHSIG_VOID);

    if (!push_frame(gp, run_methp, new_thr, 0)) {
        /* Must be stack overflow */
        return 0;
    }
    /* Must put "this_obj" as the first local on the opstack */
    new_thr->data_stack[new_thr->frame_stack[0].locals] = (i32)this_obj;
    new_thr->refs_stack[new_thr->frame_stack[0].locals] = 1;

    /*
    * Note that ideally we should clear the locals here, but we don't
    * for performance. However the refs mask is cleared and that
    * prevents GC from even looking at any uninitialized local var
    */

    return 1;
#else
    (void)env;
    (void)this_obj;
    (void)pri;
    return 0;
#endif
}

/*
* Causes the current thread to give up the CPU.  If there is another
* thread at the same priority, it will get to run.  The current thread
* will be moved to the end of the list of threads with the same
* priority.  If no other thread is at the same priority, nothing happens.
*/
NATEXPORT void NATCALL Java_java_lang_Thread_yield(NatEnv* env, jclass thisClass)
{
#ifdef MC_THREADING
    Globals *gp = (Globals *)env;
    VM_Thread *curr_thr = gp->ready_queue;
    VM_Thread *next_thr;
    VM_Thread *prev_thr;

    if (curr_thr->next == 0) {
        return;
    }
    if (curr_thr->next->priority == curr_thr->priority) {
        /* We've found another thread to share the CPU with */
        /* Move ourselves to the end of this priority */
        MC_TRACE_THREADS(("thread %d is yielding to thread %p\n",
            THR2IDX(gp, curr_thr), THR2IDX(gp, curr_thr->next)));
        gp->ready_queue = curr_thr->next;
        gp->event_mask |= MC_EVENT_RESCHEDULE;
        gp->event_counter = 0;
        prev_thr = gp->ready_queue;
        next_thr = gp->ready_queue->next;
        while (next_thr && next_thr->priority >= curr_thr->priority) {
            prev_thr = next_thr;
            next_thr = next_thr->next;
        }
        curr_thr->next = prev_thr->next;
        prev_thr->next = curr_thr;
    }
#else
    (void)env;
#endif
}

NATEXPORT jint NATCALL Java_java_lang_Thread_activeCount (NatEnv* env, jclass thisClass)
{
/* SJC(NDS) Modified conditional compilation to do something useful when not using threads.
This is the form used for *most* of the other thread methods below, but this one
    was missed out */
#ifdef MC_THREADING
    return ((Globals *) env)->threads_running;
#else
    return 1;
#endif
}

NATEXPORT jobject NATCALL Java_java_lang_Thread_currentThread(NatEnv* env, jclass thisClass)
{
#ifdef MC_THREADING
    Globals *gp = (Globals *)env;
    VM_Thread *curr_thr = gp->ready_queue;
    return curr_thr->java_obj;
#else
    (void)env;
    return 0;
#endif
}

NATEXPORT jboolean NATCALL Java_java_lang_Thread_isThreadMain(NatEnv* env, jclass thisClass, jobject t)
{
#ifdef MC_THREADING
    return (jboolean) (((Globals *) env)->thread_info->java_obj == t);
#else
    return 1;
#endif
}

NATEXPORT jboolean NATCALL Java_java_lang_Thread_mainActive(NatEnv* env, jclass thisClass)
{
#ifdef MC_THREADING
    Globals *gp = (Globals *)env;

    return (jboolean)((gp->thread_info->top_frame < 0) ? 0 : 1);
#else
    (void)env;
    return 1;
#endif
}


/*
* Change the priority of the specified thread object.  This may cause
* the current thread object to change.
*/
NATEXPORT void NATCALL Java_java_lang_Thread_thread_1set_1priority(NatEnv* env, jobject thr, jint pri)
{
#ifdef MC_THREADING
    Globals *gp = (Globals *)env;
    VM_Thread *vm_thr;
    VM_Thread *curr_thr;
    int i;

    for (i = 0; i < gp->threads_used; i++) {
        if (gp->thread_info[i].java_obj == thr) {
            break;
        }
    }

    if(i == gp->threads_used)
        return;

    vm_thr = &(gp->thread_info[i]);
    if (vm_thr->priority == pri) {
        return;
    }
    vm_thr->priority = (i16)pri;

    /* If this thread is on the ready_queue, may need to adjust its */
    /* position in the list. If not found, just continue */
    curr_thr = gp->ready_queue;
    if (!remove_thread(vm_thr, &gp->ready_queue)) {
        return;
    }
    add_ready_thread(gp, vm_thr,NORMAL);
    if (curr_thr != gp->ready_queue) {
        /* Need to reschedule - the next-to-run thread has changed */
        gp->event_mask |= MC_EVENT_RESCHEDULE;
        gp->event_counter = 0;
    }
#else
    (void)env;
    (void)thr;
    (void)pri;
#endif
}

NATEXPORT void NATCALL Java_java_lang_Thread_sleep(NatEnv* env, jclass thisClass, jlong millis)
{
#ifdef MC_THREADING
    u32 secs, usecs;
#ifdef USE_SIMULATED_LONG
    i64 thou = I64_MAKE(1000, 0);

    secs = I64_LO(I64_DIV(millis, thou));
    usecs = I64_LO(I64_REM(millis, thou));
#else
    secs = (u32) (millis / 1000);
    usecs = (u32) (millis % 1000);
#endif

    usecs *= 1000;
    thread_sleep((Globals *)env, secs, usecs);
    /*
    thread_sleep((Globals *)env, millis/1000, 1000*(millis%1000));
    */
#endif
}

/*
* java/lang/Runtime native methods
*/

NATEXPORT void NATCALL Java_java_lang_Runtime_exit(NatEnv* env, jobject the_runtime, jint status)
{
    Globals *gp = (Globals *)env;

    (void)the_runtime;
    gp->event_mask |= MC_EVENT_EXIT;
    gp->event_counter = 0;
    gp->exit_status = status;
}

NATEXPORT jlong NATCALL Java_java_lang_Runtime_freeMemory(NatEnv* env, jobject the_runtime)
{
    u32 freemem = (((Globals *)env)->java_heap->size -
        ((Globals *)env)->java_heap->next_free) << 2;

    EPGE_DBG(("lang_Runtime_freeMemory -> returning freemem = %ld", freemem ));
    (void)the_runtime;
#ifdef USE_SIMULATED_LONG
    return I64_MAKE(freemem, 0);
#else
    return freemem;
#endif
}

NATEXPORT jlong NATCALL Java_java_lang_Runtime_totalMemory(NatEnv* env, jobject the_runtime)
{
    u32 freemem = ((Globals *)env)->java_heap->size << 2;

    (void)the_runtime;
#ifdef USE_SIMULATED_LONG
    return I64_MAKE(freemem, 0);
#else
    EPGE_DBG(("lang_Runtime_totalMemory -> returning freemem = %ld", freemem ));
    return freemem;
#endif
}

NATEXPORT jlong NATCALL Java_java_lang_Runtime_getTotalFreeCMM(NatEnv* env, jobject obj)
{
    u32         freeCMM = 0;
    MODULE_MEM_STATS module_mem_stats;
    MEMORY_MODULE module = APP_AND_ENG_MODULE;

    if (APIModuleMemoryGetStats(module, &module_mem_stats) == OK)
    {
        freeCMM = module_mem_stats.free_module_memory;
    }
#ifdef USE_SIMULATED_LONG
    return I64_MAKE(freeCMM, 0);
#else
    EPGE_DBG(("lang_Runtime_getTotalFreeCMM -> returning freeCMM = %ld", freeCMM ));
    return freeCMM;
#endif
}

NATEXPORT jlong NATCALL Java_java_lang_Runtime_getUnfragCMM(NatEnv* env, jobject obj)
{
    u32         freeCMM = 0;
    CMM_STATS   stats;

    if (APIMemoryGetStats(&stats)==OK)
    {
        freeCMM = stats.unfrag_memory;
    }
#ifdef USE_SIMULATED_LONG
    return I64_MAKE(freeCMM, 0);
#else
    EPGE_DBG(("lang_Runtime_getUnfragCMM -> returning freeCMM = %ld", freeCMM ));
    return freeCMM;
#endif
}

NATEXPORT jlong NATCALL Java_java_lang_Runtime_getTotalCMM(NatEnv* env, jobject obj)
{
    u32         totalCMM = 0;
    MODULE_MEM_STATS module_mem_stats;
    MEMORY_MODULE module = APP_AND_ENG_MODULE;
    if (APIModuleMemoryGetStats(module, &module_mem_stats) == OK)
    {
        totalCMM = module_mem_stats.total_module_memory;
    }
    #ifdef USE_SIMULATED_LONG
        return I64_MAKE(totalCMM, 0);
    #else
        EPGE_DBG(("lang_Runtime_getTotalCMM -> returning totalCMM = %ld", totalCMM ));
        return totalCMM;
    #endif
}
NATEXPORT jlong NATCALL Java_java_lang_Runtime_natGetTotalFreeGraphicsMemory(NatEnv* env, jclass thisClass)
{

    u32  freeMemory = 0;
    APIDavinci_GetFreeMemory(&freeMemory);
    EPGE_DBG(("lang_Runtime_natGetTotalFreeGraphicsMemory-> returning freeMemory = %ld", freeMemory ));
#ifdef USE_SIMULATED_LONG
    return I64_MAKE(freeMemory, 0);
#else
    return freeMemory;
#endif

}
NATEXPORT jlong NATCALL Java_java_lang_Runtime_natGetTotalGraphicsMemory(NatEnv* env, jclass thisClass)
{
    u32  totalMemory = 0;
    APIDavinci_GetTotalMemory(&totalMemory);
    EPGE_DBG(("lang_Runtime_natGetTotalGraphicsMemory -> returning totalMemory = %ld", totalMemory ));
#ifdef USE_SIMULATED_LONG
    return I64_MAKE(totalMemory, 0);
#else
    return totalMemory;
#endif
}
NATEXPORT jlong NATCALL Java_java_lang_Runtime_natGetUnfragGraphicsMemory(NatEnv* env, jclass thisClass)
{

    u32 unfragMemory = 0;
    APIDavinci_GetUnfragMemory(&unfragMemory);
    EPGE_DBG(("lang_Runtime_natGetUnfragGraphicsMemory -> returning unfragMemory = %ld", unfragMemory ));
#ifdef USE_SIMULATED_LONG
    return I64_MAKE(unfragMemory, 0);
#else
    return unfragMemory;
#endif

}
NATEXPORT jlong NATCALL Java_java_lang_Runtime_getTotalFreeCoreHeap(NatEnv* env, jobject obj)
{
    u32         freeHeap = 0;
    u32         largestBlockSize = 0;
    APIHeapGetMemStats(&freeHeap, &largestBlockSize);
    #ifdef USE_SIMULATED_LONG
        return I64_MAKE(freeHeap, 0);
    #else
        EPGE_DBG(("lang_Runtime_getTotalFreeCoreHeap -> returning freeHeap = %ld", freeHeap));
        return freeHeap;
    #endif
}

NATEXPORT jlong NATCALL Java_java_lang_Runtime_getUnfragCoreHeap(NatEnv* env, jobject obj)
{
    u32         freeHeap = 0;
    u32         largestBlockSize = 0;
    APIHeapGetMemStats(&freeHeap, &largestBlockSize);
    #ifdef USE_SIMULATED_LONG
        return I64_MAKE(largestBlockSize, 0);
    #else
        EPGE_DBG(("lang_Runtime_getUnfragCoreHeap -> returning largestBlockSize = %ld", largestBlockSize));
        return largestBlockSize;
    #endif
}

NATEXPORT void NATCALL Java_java_lang_Runtime_gc(NatEnv* env, jobject the_runtime)
{
    (void)the_runtime;
    collect_garbage((Globals *)env);
}

NATEXPORT jint NATCALL Java_java_lang_Class_getClsId(NatEnv* env, jclass thisClass, jobject obj)
{
    (void)env;
    return (jint)GET_OBJTYPE(obj);
}

NATEXPORT void NATCALL Java_java_lang_Runtime_traceMethodCalls(NatEnv* env, jclass thisClass, jboolean on)
{
#if MC_ENABLE_TRACE_INVOKE==0
    /* If a developer has turned the trace flag on then ignore this call */
    gEnableMethodTrace = on;
    if (gEnableMethodTrace)
    {
        PDstart_logging();
    }
    else
    {
        PDstop_logging();
    }
#endif
}

/* java.lang.Class api */
NATEXPORT jclass NATCALL Java_java_lang_Class_findClass(NatEnv* env, jclass thisClass, jbyteArray ref)
{
    ObjRef class_obj = 0;
    ClassID clsid = find_class((Globals *)env,
        (u8*) JARRAY_BYTE_DATA(env, ref),
        JARRAY_LEN(env, ref));

    if (clsid != INVALID_ID_U16) {
        class_obj = get_object_class((Globals *)env, clsid);
        if (!class_obj) {
            /* Failed to allocate class 1st time, try GC and try again */
            collect_garbage((Globals *)env);
            class_obj = get_object_class((Globals *)env, clsid);
            if (!class_obj) {
                signal_exception((Globals *) env, FD_errNO_MEMORY,(MCError)0);
            }
        }
    }

    return class_obj;
}

NATEXPORT jstring NATCALL Java_java_lang_Class_getClsName(NatEnv* env, jclass thisClass, jint clsid)
{
#ifdef NAME_TREES
               char *name = get_cls_name((Globals *)env, (u16)clsid);
               /* CQ#188813 - Removal of ARM Compilation Errors for Dogan - Please donot remove the typecasting (u8 *)name in next line */
               ObjRef str_obj = createStringConstantFromANSI((Globals *)env, (u16)strlen(name), (u8 *)name);
              return str_obj;
#else
       return 0;
#endif
}

NATEXPORT void NATCALL Java_java_lang_Throwable_printStackTrace(NatEnv* env, jobject thrown)
{
#ifdef NAME_TREES
    print_stack_trace((Globals *)env, (ObjRef)thrown);
#endif
}

NATEXPORT jboolean NATCALL Java_java_lang_Class_canAssign(NatEnv* env, jclass thisClass, jint fromcls, jint tocls)
{
    if (!tocls || fromcls == tocls)
        return 1;
    return (jboolean)is_instanceof((Globals *) env, (ClassID) fromcls, (ClassID) tocls);
}

/*
* Initialize the class, if necessary
* IMPORTANT NOTE: Like the newInstance function below, this function cannot
* return a value, since it may push a new stack frame on the call stack.
*/
NATEXPORT void NATCALL Java_java_lang_Class_checkInit(NatEnv* env, jclass thisClass, jint clsid)
{
    Globals *gp = (Globals *) env;

    if (gp->clinits[(ClassID)clsid].init_status != CLINIT_DONE) {
        handle_clinit(gp, gp->ready_queue, gp->Jpc, (ClassID)clsid);
    }
}

/*
* Allocates an object & sets up a call to the default initializer
*
* IMPORTANT NOTE:
*  This can't return a value, otherwise this call stack for the
*  default initializer will get messed. The reference bit would
*  also be improperly updated in call_method, after this native
*  method returns
*/
NATEXPORT void NATCALL Java_java_lang_Class_newInstance(NatEnv* env, jclass thisClass, jint clsid, jobjectArray oarr)
{
    Globals *gp = (Globals *) env;
    FDMethod *methp;
    ObjRef *pobj = JARRAY_OBJREF_DATA(gp, oarr);
    i32 *opstack = gp->Op_stack;
    Class *clsp;
    ClassID refcls;
    Class *refclsp;
    ObjRef instance;

	if(pobj != NULL)
	{
    	pobj[0] = 0;
	}

    clsp = GET_CLASS(gp, (ClassID)clsid);

    if (IS_ARRAY(clsp) || IS_INTERFACE(clsp) ||
        IS_ABSTRACT(clsp->access_flags)) {
        DBG_MSG(("Class.newInstance failed: class is an interface, abstract "
            "or an array!\n"));
        return;
    }

    /* locate the default constructor */
    methp = find_meth_by_name(gp, (ClassID)clsid, METHNAME_INIT, METHSIG_VOID);
    if (methp == 0) {
        DBG_MSG(("Class.newInstance failed: no default constructor found!\n"));
        return;
    }
    refcls = gp->ready_queue->frame_stack[gp->ready_queue->top_frame-1].methp->owner_cls;

    refclsp = GET_CLASS(gp, refcls);
    if (check_member_access(&gp->fdg, (ClassID)clsid, clsp->package,
        refcls, refclsp->package, methp->flags, 0) !=
        ERR_none) {
        DBG_MSG(("Class.newInstance failed: no access rights!\n"));
        signal_exception(gp, FD_errILLEGAL_ARG,(MCError)0);
        return;
    }

    /* Allocate class instance */
    instance = allocate_object((Globals *)env, (ClassID)clsid, 0);
    pobj = JARRAY_OBJREF_DATA(gp, oarr);
	if(pobj != NULL)
	{
		pobj[0] = instance;
		if (pobj[0] == 0) {
        return;
		}
	}

    /* call the default construction here */
    if (IS_NATIVE(methp->flags)) {
    /* NOTE:
    *  All the native constructors we support do nothing.
    *  Hence this case can be safely ignored
        */
    } else {
        /* push object ref */
        PUSH(pobj[0]);

        MC_TRACE_INVOKE_V(("Pre call: "
            "locals = %p, opstack = %p\n", gp->Locals, gp->Op_stack));

        gp->Op_stack = opstack;
        /* save current pointer values to the current stack frame */
        gp->curr_frame->jpc = gp->Jpc;
        gp->curr_frame->opstack = (u16)PTR_DIFF(gp->Op_stack,
            gp->ready_queue->data_stack);

        /* update local pointers for new stack frame */
        gp->methp = methp;
        gp->Locals = gp->Op_stack;
        gp->Op_stack = gp->Op_stack + 1 - gp->methp->num_locals;

        /* allocate a new stack frame */
        gp->first_jpc = gp->Jpc =
            push_frame(gp, methp, gp->ready_queue, gp->Locals);
        if (gp->Jpc == 0) {
            MC_TRACE_VMERR(("Class.newInstance: Couldn't push new frame\n"));
            signal_exception(gp, FD_errVM_ERROR, gp->vmerr_info);
        } else {
            ++(gp->curr_frame);
            MC_TRACE_INVOKE_V(("New call: "
                "locals = %p, opstack = %p\n", gp->Locals, gp->Op_stack));
        }
    }
}

NATEXPORT jboolean NATCALL Java_java_lang_Class_probeClass(NatEnv* env, jclass thisClass, jint clsid, jint type)
{
    Globals *gp = (Globals *) env;
    Class *clsp = GET_CLASS(gp, clsid);

    if (type)
        return (jboolean)(IS_ARRAY(clsp) ? 1 : 0);
    else
        return (jboolean)(IS_INTERFACE(clsp) ? 1 : 0);
}

/* java.util.TimeZone methods */

NATEXPORT jboolean NATCALL Java_java_util_TimeZone_getDaylightN(NatEnv* env, jclass thisClass)
{
    i32 offset;
    (void)env;
    return (jboolean)PDget_timezone(&offset);
}

NATEXPORT jint NATCALL Java_java_util_TimeZone_getTimezoneN(NatEnv* env, jclass thisClass)
{
    i32 offset = 0;
    (void)env;
    PDget_timezone(&offset);
    return offset;
}

/*
chai.lang.Runtime
*/

NATEXPORT jint NATCALL Java_com_nds_lang_Runtime_freeMemory(NatEnv* env, jclass thisClass)
{
    return (((Globals *)env)->java_heap->size -
        ((Globals *)env)->java_heap->next_free) << 2;
}

NATEXPORT jint NATCALL Java_com_nds_lang_Runtime_totalMemory(NatEnv* env, jclass thisClass)
{
    return ((Globals *)env)->java_heap->size << 2;
}

NATEXPORT jint NATCALL Java_com_nds_lang_Runtime_getTotalFreeCMM(NatEnv* env, jclass thisClass)
{
    u32         freeCMM = 0;
    MODULE_MEM_STATS module_mem_stats;
    MEMORY_MODULE module = APP_AND_ENG_MODULE;

    if (APIModuleMemoryGetStats(module, &module_mem_stats) == OK)
    {
        freeCMM = module_mem_stats.free_module_memory;
    }
    EPGE_DBG(("nds_lang_Runtime_getTotalFreeCMM -> returning freeCMM = %ld", freeCMM));
    return freeCMM;
}

NATEXPORT jint NATCALL Java_com_nds_lang_Runtime_getUnfragCMM(NatEnv* env, jclass thisClass)
{
    u32         freeCMM = 0;
    CMM_STATS   stats;

    if (APIMemoryGetStats(&stats)==OK)
    {
        freeCMM = stats.unfrag_memory;
    }
    EPGE_DBG(("nds_lang_Runtime_getUnfragCMM -> returning freeCMM = %ld", freeCMM));
    return freeCMM;
}

NATEXPORT jint NATCALL Java_com_nds_lang_Runtime_getTotalCMM(NatEnv* env, jclass thisClass)
{
    u32         totalCMM = 0;
    MODULE_MEM_STATS module_mem_stats;
    MEMORY_MODULE module = APP_AND_ENG_MODULE;
    if (APIModuleMemoryGetStats(module, &module_mem_stats) == OK)
    {
        totalCMM = module_mem_stats.total_module_memory;
    }
    EPGE_ERROR_DBG(("nds_lang_Runtime_getTotalCMM -> returning totalCMM = %ld", totalCMM));
    return totalCMM;
}

NATEXPORT jint NATCALL Java_com_nds_lang_Runtime_getTotalFreeCoreHeap(NatEnv* env, jclass thisClass)
{
    u32         freeHeap = 0;
    u32         largestBlockSize = 0;
    APIHeapGetMemStats(&freeHeap, &largestBlockSize);
    EPGE_DBG(("nds_lang_Runtime_getTotalFreeCoreHeap -> returning freeHeap = %ld", freeHeap));
    return freeHeap;
}

NATEXPORT jint NATCALL Java_com_nds_lang_Runtime_getUnfragCoreHeap(NatEnv* env, jclass thisClass)
{
    u32         freeHeap = 0;
    u32         largestBlockSize = 0;
    APIHeapGetMemStats(&freeHeap, &largestBlockSize);
    EPGE_DBG(("nds_lang_Runtime_getUnfragCoreHeap -> returning largestBlockSize = %ld", largestBlockSize));
    return largestBlockSize;
}

NATEXPORT void NATCALL Java_com_nds_lang_Runtime_markFinalizable(NatEnv* env, jclass thisClass, jobject o)
{
    if (o != 0 && (GET_OBJPTR(env, o) != 0)) {
        FINALIZE(env, o);
    }
}

NATEXPORT void NATCALL Java_com_nds_lang_Runtime_clearFinalizable(NatEnv* env, jclass thisClass, jobject o)
{
    if (o != 0 && (GET_OBJPTR(env, o) != 0)) {
        CLEAR_FINALIZE(env, o);
    }
}

NATEXPORT void NATCALL Java_com_nds_lang_Runtime_enableProfiling(NatEnv* env, jclass thisClass, jboolean enable)
{
#if (defined __JAVA_PROFILE__) || (defined JAVA_PROFILE)
#ifndef __JAVA_PROFILE__
    gbProfilingEnabled = (u8)enable;
#endif
    if (enable)
    {
        /* Ensure that profiling is dumped if it has been enabled */
        gbDumpProfile = 1;
    }
#endif
}

/*
chai.lang.Thread
*/

NATEXPORT void NATCALL Java_com_nds_lang_Thread_sleep(NatEnv* env, jclass thisClass, jint sec, jint usec)
{
/* SJC(NDS) Modified conditional compilation to do something useful when not using threads.
This is the form used for *most* of the other thread methods below, but this one
    was missed out */
#ifdef MC_THREADING
    thread_sleep((Globals *) env, (u32)sec, (u32)usec);
#endif
}

NATEXPORT void NATCALL Java_com_nds_lang_Thread_wait(NatEnv* env, jclass thisClass, jobject obj, jint sec, jint usec)
{
/* SJC(NDS) Modified conditional compilation to do something useful when not using threads.
This is the form used for *most* of the other thread methods below, but this one
    was missed out */
#ifdef MC_THREADING
    do_monitor_wait((Globals *) env, obj, (u32)sec, (u32)usec);
#endif
}

/*
chai.lang.SystemEvent

NATEXPORT void NATCALL Java_com_nds_lang_SystemEvent_init(NatEnv* env, jclass thisClass, jobjectArray a) {
    (void) env;
    (void) a;
}
*/

/* JamesW (NDS) : added support for "Java callbacks" */
/*****************************************************************************
*
* Function Name :   CallStaticVoidMethod
* Description   :   Call the specified Java method. This call is synchronous.
*                   Note that parameters must be i32 in size and must be either be constants
*                   or object references.
*
* Parameters    :   methp : FDMethod pointer of method to call, got on java
*                           callback registration.
*                   o     : Objref of the java callback for the "this" param.
*                   ref_flags  : A 32-bit bit field. If a bit is set it indicates
*                                that the corresponding parameter is an object
*                                reference. If the bit is clear it indicates that
*                                the corresponding parameter is a value. The LSB
*                                (0x00000001) of the bit field relates to the first
*                                parameter in the list, the MSB (0x80000000) relates
*                                to the last parameter in the list.
*                   num_params : Number of parameters to pass to the method
*                   ...        : num_params number of parameters (i32 values). Max 32.
* Changes       :
* Returns       :   A VM error code.
*
*****************************************************************************/
i32 CallVoidMethod(FDMethod *methp, jobject o, unsigned long ref_flags, int num_params, ...)
{
    i32 ret;
	PROFILING_AUTO_CALL_VOID_START;

    if (g_mchai_gp != NULL)
    {
        if (num_params <= 32)
        {
            VM_Thread *thr = g_mchai_gp->thread_info;
            va_list args;
            i32 stack_index;
            i32 arg_cnt;
            unsigned long bit_mask = 0x00000001;
#ifdef MC_THREADING
            g_exec_interrupted_for_ev_hndling = 0;
            g_event_being_handled = 1;
#endif
            va_start(args, num_params);

			PROFILING_JAVA_SET_GLOBAL_FLAG;

            push_frame(g_mchai_gp, methp, thr, 0);
#ifdef  MC_THREADING
        add_ready_thread(g_mchai_gp, thr, FRONT);
#else
        g_mchai_gp->ready_queue = thr;
#endif
            stack_index = thr->frame_stack->locals;
            /* Push the hidden 'this' param */
            thr->data_stack[stack_index] = (i32)(o);
            /* Push the method parameters */
            for (arg_cnt=0; arg_cnt < num_params; arg_cnt++)
            {
                stack_index--;
                thr->data_stack[stack_index] = (i32)(va_arg(args, i32));
                if ((ref_flags & bit_mask) != 0)
                {
                    /* This parameter is an object ref */
                    SET_REF(g_mchai_gp, &thr->data_stack[stack_index]);
                }
                else
                {
                    /* This parameter is a value */
                    CLEAR_REF(g_mchai_gp, &thr->data_stack[stack_index]);
                }
                bit_mask <<= 1;
            }

            if ( setjmp(gLongjmpBuf) == 0 )
            {
                ret = execute_bytes(g_mchai_gp, thr);

				PROFILING_JAVA_RESET_GLOBAL_FLAG;

#ifdef MC_THREADING
                g_event_being_handled = 0;
#endif
            }
            else
            {
                /* execute bytes aborted on fatal error - return error */
                ret = MCErr_exec_method;
            }
            va_end(args);
        }
        else
        {
            /* num_params > 32 */
            ret = MCErr_frame_overflow;
        }
    }
    else
    {
        /* g_mchai_gp == null */
        ret = MCErr_exec_method;
    }

	PROFILING_AUTO_CALL_VOID_END;
    return ret;
}

/* JamesW(NDS) added support for persistent objects */
ObjRef set_persistent_flag(Globals *gp, ObjRef o)
{
	ObjRef ret = 0;
    MC_TRACE_GC(("set_persistent_flag 0x%X\n",o));
	if(GET_OBJPTR(gp,o))
	{
    SET_PERSISTENT(gp, o);
		ret = o;
	}
	else
	{
		EPGE_ERROR_DBG(("set persistent flag Failed."));
	}
	return ret;
}

/* JamesW(NDS) added support for persistent objects */
void clear_persistent_flag(Globals *gp, ObjRef o)
{
    MC_TRACE_GC(("clear_persistent_flag 0x%X\n",o));
	if(GET_OBJPTR(gp,o))
	{
    CLEAR_PERSISTENT(gp, o);
	}
	else
	{
		EPGE_ERROR_DBG(("Clear persistent flag failed"));
	}
}
/* *************************************************** */
/* reverseString function has been moved to com_nds.c as part of JNI standardisation */
/*****************************************************************************
*
* Function Name :   reverseString
* Description   :   Reverses the string
*
* Parameters    :   env        : Environment pointer
*                   charset    : To identify Character set
*                   src        : The source string to be reversed
* Changes       :
* Returns       :   Reversed String
*
*****************************************************************************/
#if 0
jstring reverseString(void *env, int charset, jstring src)
{
    APPMGR_MODIFY_TEXT_BUFFER_FN pfPreModify = NULL;
    APPMGR_MODIFY_TEXT_BUFFER_FN pfPostModify = NULL;
    STATUS  status;
    u8      *srcDVBString;
    u8      *dstDVBString;
    jstring ret = 0;
    jchar   *java_chars;
    u16     java_len;
    i16     error;

    status =  APPMGRGetTextModifiers((UBYTE)charset,
                                     &pfPreModify,
                                     &pfPostModify);
    if ((status == OK) && ((pfPreModify != NULL) || (pfPostModify != NULL)))
    {
        /* Convert Java string -> DVB string */
        java_len = JSTRING_LEN(env, src) + 1;   /* Hebrew text reversal algo. requires O/P string
                                                   be 1 char larger than I/P!! */
        java_chars = JSTRING_CHARS(env, src);
        /* java_len is the number of characters in the Java string, i.e. byte count is
           java_len * 2 + 2 (for double null termination) */
        srcDVBString = PDalloc(((u32)java_len + 2));  /* DVB string is single byte (1 char = 1 byte).
                                                  Add 2 for DVB prefix (1 byte) & terminator (1 byte) */
        dstDVBString = PDalloc(((u32)java_len + 2));  /* dest is same length as src, +1 because reversal
                                                  code requires dest len to be > src len */
        if ((srcDVBString != NULL) && (dstDVBString != NULL))
        {
            /* Although the dest buffer has to be larger than the src buffer for the reversal code, the
               length supplied to convertJavaUnicodeToDVB has to be correct, otherwise we get spurious
               characters in the DVB string, so subtract 1 here. Yuck! */
            error = convertJavaUnicodeToDVB((u16)(java_len-1), (u16)charset, java_chars, srcDVBString);
            if (error==0)
            {
                /* Do the reversal */
                pfPostModify ((UBYTE *)srcDVBString,     /* src */
                              (UBYTE *)dstDVBString,     /* dest */
                              (USHORT)(java_len+2),       /* size of dest buffer */
                              TRUE              /* RTL */
                             );
                /* Convert reversed DVB string back to Java Unicode */
                ret = allocateJavaStringFromDVBString(env, dstDVBString);
            }
            PDfree(srcDVBString);
            PDfree(dstDVBString);
        }
        else
        {
            /* If one of the two allocatoins fails, make sure that we free which-ever was allocated */
            if(srcDVBString)
            {
                PDfree(srcDVBString);
            }
            else if(dstDVBString)
            {
                PDfree(dstDVBString);
            }
        }
    }
    return ret;
}
#endif

/* Initiates Garbage Collection and enable printing of all the objects in the Java Heap. (CQ159309)  */

/*CQ# 484608*/
void dump_live_java_objects_prefix(Globals* gp, char* prefix_name,jobject obj)
{
#if defined (XML_LOG_REDIRECT_TO_FILE)
    char *default_prefix = "JavaHeapLog";
    char *filename = NULL;
    char timestamp[128];
    int len=0;
    NDS_TIME nds_time = {0};
    struct tm ansi_time;
#endif

    jint javaFreeMem = Java_com_nds_lang_Runtime_freeMemory(gp, 0);
    jint javaTotalMemory = Java_com_nds_lang_Runtime_totalMemory(gp, 0);

#if defined (XML_LOG_REDIRECT_TO_FILE)
    /* For logging in File */
    /* Getting the current date and time */
    APIGetUtcNdsCurrentTime(&nds_time);
    APIConvertUtcTimeToLocalTime(&nds_time);
    APIConvertNdsTimeToAnsiTime(&nds_time, (void*)&ansi_time);
#if WIN32
    if((g_bEnableJavaHeapXmlDump))
#endif  /*WIN32*/
{
    if(prefix_name == NULL)
    {
        prefix_name = default_prefix;
    }

	sprintf(timestamp,"_%u_%u_%u_%u.%u.%u_%u.xml",(ansi_time.tm_year + 1900), (ansi_time.tm_mon + 1), ansi_time.tm_mday,
             (ansi_time.tm_hour + 1), (ansi_time.tm_min + 1), (ansi_time.tm_sec + 1), fopenCount);

#ifdef WIN32
    len += strlen((char *)SimStartupDir) + strlen((char *)NFS_FODLER) + strlen((char *)prefix_name) + strlen((char *)timestamp);

    filename = (char*)PDalloc((len * sizeof(char)) + 1);
    sprintf(filename, "%s%s%s%s", SimStartupDir, NFS_FODLER, prefix_name, timestamp);
#else
    len += strlen((char *)NFS_FODLER) + strlen((char *)prefix_name) + strlen((char *)timestamp);

    filename = (char*)PDalloc((len * sizeof(char)) + 1);
    sprintf(filename, "%s%s%s", NFS_FODLER, prefix_name, timestamp);
#endif

#if WIN32
    EPGE_RAW_DBG(("GCMark Log File Location: %s%s",SimStartupDir,NFS_FODLER));
#else
    EPGE_RAW_DBG(("GCMark Log File Location: %s",NFS_FODLER));
#endif
    EPGE_RAW_DBG(("GCMark Log FileName: %s%s", prefix_name,timestamp));
}
#if WIN32
    if((g_bEnableJavaHeapXmlDump))
#endif  /*WIN32*/
    {
        fileHandle = fopen(filename, "w+");
        if (fileHandle != NULL)
            fopenCount++;
    }
    PDfree(filename);
#endif

	PROFILING_OBJECT_GET_HEAP_STATS;

    WRITE_TO_XML_DUMP("<!-- Java Heap Usage Summary \n");
    WRITE_TO_XML_DUMP("Total Java Heap: %d\n", javaTotalMemory);
    WRITE_TO_XML_DUMP("Free Java Heap : %d\n", javaFreeMem);
    WRITE_TO_XML_DUMP("Total No. of objects Alive in Heap: %d\n\n", (MCP_OBJTABLE_SIZE - gp->free_slots));
    WRITE_TO_XML_DUMP("-->");

    doPrintGCMark = TRUE;    /* We want the GC mark to be printed only when we invoke it through this interface */

    WRITE_TO_XML_DUMP("\n<!--################### Marking Started by GC #####################-->\n");
    WRITE_TO_XML_DUMP("<MarkedObjs ver=\"2.0\">");

    mark_prefix(gp , obj);

    WRITE_TO_XML_DUMP("</MarkedObjs>");
    WRITE_TO_XML_DUMP("\n<!--###################  End of Marking by GC #####################-->\n");

    doPrintGCMark = FALSE;

    javaFreeMem = Java_com_nds_lang_Runtime_freeMemory(gp, 0);
    javaTotalMemory = Java_com_nds_lang_Runtime_totalMemory(gp, 0);

    WRITE_TO_XML_DUMP("<!-- Java Heap Usage Summary \n");
    WRITE_TO_XML_DUMP("Total Java Heap: %d\n", javaTotalMemory);
    WRITE_TO_XML_DUMP("Free Java Heap : %d\n", javaFreeMem);
    WRITE_TO_XML_DUMP("Total No. of objects Alive in Heap: %d\n\n", (MCP_OBJTABLE_SIZE - gp->free_slots));
    WRITE_TO_XML_DUMP("-->");

	PROFILING_OBJECT_PRINT_PROF_DATA;

#if defined (XML_LOG_REDIRECT_TO_FILE)
    if (fileHandle != NULL)
    {
        fclose(fileHandle);
    }
#endif

ClearMarking(gp);/*To Clear the Marking done for Java Heap dump XML */

}

/* CQ159309
   Changes for printing object list from Java Heap */
static void logGCMarkingAsXML(const char *msg, ...)
{
    static char debug_str[DEBUG_STR_LEN];
    va_list args;

    debug_str[0] = '\0';
    /* I'd like to use vsnprintf but can't as it's not ANSI :-( */
    va_start (args, msg);
    vsprintf ((char *)debug_str,msg,args);
    va_end(args);

#if defined (XML_LOG_REDIRECT_TO_FILE)
  #if WIN32
    if ((fileHandle != NULL) && (g_bEnableJavaHeapXmlDump))
    {
        fprintf(fileHandle, debug_str);
    }
  #else
    if (fileHandle != NULL)
    {
        fprintf(fileHandle, debug_str);
    }
    else
    {
        PDdbg_out_string(debug_str);
    }
  #endif
#else
    PDdbg_out_string(debug_str);
#endif
}

ObjRef createStringConstantFromANSI(Globals *gp, u16 len, u8 *data)
{
    u16 *java_chars;
    ObjRef str_obj;
    u16 i;
    u16 *java_string_chars;

    if(len==0)
    {
        str_obj = allocate_object(gp, CLSID_STRING, (u16)0);
    }
    else
    {
        str_obj = allocate_object(gp, CLSID_STRING, (u16)(ROUNDUP2(len + 1) >> 1));

        if (str_obj != 0)
        {
            java_string_chars = (u16 *)(GET_OBJPTR(gp, str_obj));
			if(java_string_chars != NULL){

					java_string_chars[0] = (u16)len;    /* element 0 is the str length */
					java_chars = &java_string_chars[1];
					for (i = 0; i < len; i++)
					{
						*java_chars++ = *data++;
					}
			}
        }
    }

    return str_obj;
}

#ifdef MC_THREADING
/*
 * Triggers the Check Timer Queue for every 20ms (Alarm Call Period) to invoke any sleeping threads
 */
void TriggerCheckTimerQueue(Globals *gp)
{
    u32 trg_curr_sec = 0, trg_curr_usec = 0;
    i32 ret;
    PDget_curr_time(gp, &trg_curr_sec, &trg_curr_usec);
    if (gp->timer_queue){
        if (check_timer_queue(gp, trg_curr_sec, trg_curr_usec)) {
            MC_TRACE_THREADS((" Thread %d from Sleeping -> Ready sec %u, usec %u\n", THR2IDX(gp, gp->ready_queue), trg_curr_sec, trg_curr_usec));
            ret = execute_bytes(gp,gp->ready_queue);
            return;
        }
    }
    if (g_exec_interrupted_for_ev_hndling){
        MC_TRACE_THREADS(("Thread %d Ready -> Running State\n",THR2IDX(gp, gp->ready_queue)));
        g_exec_interrupted_for_ev_hndling = 0;
        if (gp->ready_queue != NULL)
            ret = execute_bytes(gp,gp->ready_queue);
#ifdef MC_THREADING
            g_event_being_handled = 0;
#endif
        return;
    }
}
#endif

/* ******************************************************************* */

#ifdef FEATURE_DYNAMIC_CLASS_LOADING
/* Process the new incremental fdr to load the classes */
MCError
    Mchai_LoadFDR(u8* fdr_file_data,u32 length,u16 *fdr_handle)
    {
        MCError     vmerr               = MCErrGrp_vmerr;
        BOOLEAN     attempt_fdr_launch  = MC_FALSE;
        Globals     *gp                 = g_mchai_gp;
        u16         fdr_index           = INVALID_FDR_HANDLE;
        u16         count               = 0;
        u16         slot_index          = 0;
        FDHeader    *ram_header;
        FDHeader_FDR_File_Data    *newfd_header;

        EPGE_DBG(("Mchai_LoadFDR: Fdr Loading start"));

        if(fdr_file_data == NULL)
        {
            EPGE_ERROR_DBG(("Mchai_LoadFDR: new Fdr loading failed"));
            return MCErrGrp_vmerr;
        }

        /* Check for max allowed fdr count */
        if(f_fdr_cache_info.no_of_fdrs >= MAX_NUM_ALLOWED_DYN_FDRS)
        {
            EPGE_ERROR_DBG(("Mchai_LoadFDR: Max allowed fdr limit exceed"));
            return MCErr_exceed_max_dyn_fdr_limit;
        }

        /* First checks the given FDR for same Endian format */
        MicroChai_ProcessFDRFormat(fdr_file_data,&attempt_fdr_launch);
        if(attempt_fdr_launch == MC_FALSE)
        {
            EPGE_ERROR_DBG(("Mchai_LoadFDR: wrong byte order"));
            return MCErr_base_FD_file_wrong_byte_order;
        }

        newfd_header    = (FDHeader_FDR_File_Data *)fdr_file_data;
        if ((newfd_header->major_version == FD_MAJOR_VERSION))
        {
            /* Class loading is supported on FDR version 2.6 & above */
            if ( (newfd_header->minor_version == FD_MINOR_VERSION) ||
                    (newfd_header->minor_version == 6) )
            {
                /* Base fdr will have the base_crc as 00000000 */
                if(newfd_header->base_crc == 0)
                {
                    /* This is not an incremental fdr file */
                    return MCErr_not_incremental_fdr;
                }

                ram_header = (FDHeader *)PDalloc(sizeof(FDHeader));

                if (!ram_header)
                {
                    return MCErrGrp_nomem;
                }

                convert_fdbuf_to_pointers((FDHeader_FDR_File_Data *)newfd_header, ram_header);

                if (ram_header->num_classes > MAX_NUM_CLASSES_IN_DYN_FDR)
                {
                    PDfree(ram_header);
                    EPGE_ERROR_DBG(("Mchai_LoadFDR: FDR loading terminated as no classes exceeds maximum limit"));
                    return MCErr_exceed_max_class_limit;
                }

                /* Check for replacement classes before loading the classes */
                validate_new_classes(&gp->fdg,ram_header,&count);
                if(count > 0)
                {
                    PDfree(ram_header);
                    EPGE_ERROR_DBG(("Mchai_LoadFDR: Class Loading failed as there are some replacement classes in new FDR count=%d",count));
                    return (MCError)(MCErrGrp_init | MCErrGrp_cload | MCErrGrp_fderr);
                }

                /* Add the given fdr to the fd globals list */
                if(add_dynamic_fdbuf_to_list(&gp->fdg, ram_header,&fdr_index) != ERR_none)
                {
                    PDfree(ram_header);
                    EPGE_ERROR_DBG(("Mchai_LoadFDR: Adding FDR to list is failed"));
                    return MCErrGrp_nomem;
                }

                /* FDCON always creates the fdr with fd_buffer_id as
                0000 - for a base .fdr; 0001 - for an incremental .fdr;
                So it need to be updated with given fdr_index */
                update_dynamic_fdr_index(&gp->fdg,ram_header,fdr_index);

                /* Add classes to the JVM class table */
                if (add_dynamic_fdr_classes_to_list(&gp->fdg, ram_header,fdr_index) != ERR_none)
                {
                    remove_dynamic_fdbuff_from_list(&gp->fdg,fdr_index);
                    PDfree(ram_header);
                    EPGE_ERROR_DBG(("Mchai_LoadFDR: Add classes to JVM class table failed"));
                    return MCErrGrp_nomem;
                }

                /* Update the current initialization state of each class */
                vmerr = add_dynamic_fdbuf_to_clinit_list(gp, ram_header, fdr_index);
                if (vmerr != ERR_none)
                {
                    remove_dynamic_fdbuff_from_list(&gp->fdg,fdr_index);
                    remove_dynamic_fdr_classes_from_list(&gp->fdg,ram_header,fdr_index);
                    PDfree(ram_header);
                    return (MCError)(MCErrGrp_init | vmerr);
                }

                /* Update the names tree information for dynamic loaded fdr */
                vmerr = update_dynamic_fdr_name_trees_information(&gp->fdg, ram_header,fdr_index);
                if (vmerr != ERR_none)
                {
                    return (MCError)(MCErrGrp_init | MCErrGrp_cload | MCErrGrp_fderr | vmerr);
                }

                /* Update the incremental FDR based on the current base FDR. The incremental may have
                been built against a different base, so all references to the base from the incremental
                need to be updated */
                vmerr = build_inc_fdr_class_lookup_tables(&gp->fdg, ram_header,fdr_index);
                if(vmerr != ERR_none)
                {
                    /* unload the loaded data */
                    remove_dynamic_fdbuff_from_list(&gp->fdg,fdr_index);
                    remove_dynamic_fdbuf_clinit_list(gp,ram_header,fdr_index);
                    remove_dynamic_fdr_classes_from_list(&gp->fdg,ram_header,fdr_index);
                    PDfree(ram_header);

                    EPGE_ERROR_DBG(("Mchai_LoadFDR: Build class lookup table failed"));
                    return (MCError)(MCErrGrp_init | MCErrGrp_cload | MCErrGrp_fderr | vmerr);
                }

                update_class_name(&gp->fdg, ram_header,fdr_index);
				vmerr = update_class_super_name(&gp->fdg, ram_header);
				if(vmerr == ERR_none)
				{
            		vmerr = update_method_owner_class(&gp->fdg, ram_header);
            		if(vmerr == ERR_none)
            		{
            			vmerr = update_field_owner_class(&gp->fdg, ram_header);
            			if(vmerr == ERR_none)
            			{
            	    		vmerr = update_external_field_offsets(&gp->fdg, ram_header);
            	    		if(vmerr == ERR_none)
            	    		{
            	    			vmerr = update_method_name(&gp->fdg, ram_header);
            	    			if(vmerr == ERR_none)
            	    			{
            	    		  		vmerr = update_external_code_offsets(&gp->fdg, ram_header);
            	    		  		if(vmerr == ERR_none)
            	    		  		{
            	    		  			vmerr = update_native_method_index(&gp->fdg, ram_header);
            	    		  			if(vmerr != ERR_none)
            	    		  			{
            	    		  	      		FD_MSG(("update_native_method_index failed. return status [%d]", vmerr));
            	    		  	      		return (MCError) vmerr;
            	    		  			}
            	    		  		}
            	    		  		else
            	    		  		{
            	    		  			FD_MSG(("update_external_code_offsets failed. return status [%d]", vmerr));
            	    		  			return (MCError) vmerr;
            	    		  		}
            	    			}
            	    			else
            	    			{
            	    		 		FD_MSG(("update_method_name failed. return status [%d]", vmerr));
            	    		 		return (MCError) vmerr;
            	    			}
            	    		}
            	    		else
            	    		{
            	    			FD_MSG(("update_external_field_offsets failed. return status [%d]", vmerr));
            	    			return (MCError) vmerr;
            	    		}
            			}
            			else
            			{
            	    		FD_MSG(("update_field_owner_class failed. return status [%d]", vmerr));
            	    		return (MCError) vmerr;
            			}
            		}
            		else
            		{
		     			FD_MSG(("update_method_owner_class failed. return status [%d]", vmerr));
		     			return (MCError) vmerr;
            		}
				}
				else
				{
            		FD_MSG(("update_class_super_name failed. return status [%d]", vmerr));
            		return (MCError) vmerr;
				}

                if ((vmerr = allocate_fd_runtime_structures(gp,fdr_index)) != ERR_none)
                {
                    return (MCError)(MCErrGrp_init | vmerr);
                }

                /* Get the empty slot in cache(f_fdr_cache_info) */
                get_index_from_fdrhandle(INVALID_FDR_HANDLE,&slot_index);

                /* Cache the new fdr info */
                f_fdr_cache_info.no_of_fdrs++;
                f_fdr_cache_info.mem_allocated = MC_TRUE;
                DYNFDR_CACHE_LIST[slot_index].fdr_handle = ++fdr_handle_alloc;
                DYNFDR_CACHE_LIST[slot_index].buffer_id = fdr_index;

                /* Return the fdr handle as class loading is successful */
                *fdr_handle = fdr_handle_alloc;
                vmerr = MCErr_no_error;
                EPGE_DBG(("Mchai_LoadFDR: new FDR loading is successful"));

            }
            else
            {
                EPGE_ERROR_DBG(("Mchai_LoadFDR: FDR file has incorrect minor version number "));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("Mchai_LoadFDR: FDR file has incorrect major version number "));
        }

        return vmerr;
    }

/* Unload the classes from the given incremental fdr */
MCError
    Mchai_UnloadFDR(i32 fdr_handle)
    {
        u16         slot_index  = 0;
        MCError     vmerr       = MCErrGrp_fderr;
        Globals     *gp         = g_mchai_gp;
        FDHeader    *fd_buffer  = NULL;
        u16         fdr_index   = 0;

        /* Check the fdr handle and get the corresponding index */
        vmerr = get_index_from_fdrhandle(fdr_handle,&slot_index);

        if(vmerr != MCErr_no_error)
        {
            EPGE_ERROR_DBG(("Mchai_UnloadFDR: Invalid fdr handle"));
            return MCErrGrp_fderr;
        }

        /* Do the garbage collection before going for class unloading */
        collect_garbage(g_mchai_gp);

        fdr_index = DYNFDR_CACHE_LIST[slot_index].buffer_id;

        /* The fdr which is unloading */
        fd_buffer = gp->fdg.fd_buffers[fdr_index];

        vmerr = remove_dynamic_fdbuff_from_list(&gp->fdg,fdr_index);

        vmerr |= remove_dynamic_fdbuf_clinit_list(gp,fd_buffer,fdr_index);

        vmerr |= remove_dynamic_fdr_classes_from_list(&gp->fdg,fd_buffer,fdr_index);

        vmerr |= remove_dynamic_fdr_class_lookup_table(&gp->fdg, fdr_index);

        vmerr |= remove_dynamic_fdr_names_tree_information(&gp->fdg, fdr_index);

        vmerr |= free_fd_runtime_structures(fd_buffer);

        PDfree(fd_buffer);

        /* Clear the cache info */
        PDmemset((f_fdr_cache_info.fdr_list + slot_index),0,sizeof(FDR_METADATA));
        f_fdr_cache_info.no_of_fdrs--;

        EPGE_DBG(("Mchai_UnloadFDR: return status = %d",vmerr));

        return vmerr;
    }

/* Get the slot index in the fdr cache info(f_fdr_cache_info) from the given fdr handle */
static MCError
    get_index_from_fdrhandle(i32 fdr_handle,u16 *fdr_index)
    {
        MCError     vmerr   = MCErrGrp_fderr;
        i32         i       = 0;

        for(i = 0; i < MAX_NUM_ALLOWED_DYN_FDRS; i++)
        {
            if(DYNFDR_CACHE_LIST[i].fdr_handle == fdr_handle)
            {
                *fdr_index = (u16)i;
                vmerr = MCErr_no_error;
                break;
            }
        }

        return vmerr;
    }

/* Adds the current class initialization state in mchai globals for the given fdr */
MCError
    add_dynamic_fdbuf_to_clinit_list(Globals *gp, FDHeader *fdbuf, u16 fdr_index)
    {
        ClinitEntry *clinits    = NULL;
        FDClass     *clsp       = NULL;
        u16         i           = 0;
        u16         len         = 0;
        u16         start_index = 0;

        if(f_fdr_cache_info.mem_allocated == MC_FALSE)
        {
            len = (MAX_NUM_CLASSES_IN_DYN_FDR * MAX_NUM_ALLOWED_DYN_FDRS) + gp->clinit_used;

            clinits = PDalloc(sizeof(ClinitEntry) * (u32)((u32)len));
            if (!clinits)
            {
                return MCErr_nomem_clinit_list;
            }
            if (gp->clinit_used > 0)
            {
                PDmemcpy(clinits, gp->clinits,gp->clinit_used * sizeof(ClinitEntry));
                /* memset the data with default values */
                for (i = gp->clinit_used; i < len; i++)
                {
                    clinits[i].thread_id = 0xFF;
                    clinits[i].init_status = 0;
                }
            }
            if (gp->clinits)
            {
                PDfree(gp->clinits);
            }
            gp->clinits = clinits;
            gp->clinit_max = len;
            gp->clinit_used = len;

        } /* End if(f_fdr_cache_info.mem_allocated == MC_FALSE) */

        clsp = CLASSES(fdbuf);

        start_index = CLASS_START_OFFSET((&gp->fdg),fdr_index);
        for (i = start_index; i < start_index + fdbuf->num_classes; i++)
        {
            gp->clinits[i].thread_id = 0xFF;
            if (HAS_CLINIT(clsp) || NEEDS_CLINIT(clsp)) {
                gp->clinits[i].init_status = CLINIT_NEEDED;
            } else if (IS_MISSING(clsp)) {
                gp->clinits[i].init_status = CLINIT_ERROR;
            } else {
                gp->clinits[i].init_status = CLINIT_DONE;
            }

            clsp++;
        }

        return MCErr_no_error;
    }

/* Resets the all class initialization state with default values for the given fdr */
MCError
    remove_dynamic_fdbuf_clinit_list(Globals *gp, FDHeader* fd_buffer,u16 fdr_index)
    {
        u16         i = 0;
        u16         start_index;

        start_index = CLASS_START_OFFSET((&gp->fdg),fdr_index);
        for (i = start_index; i < start_index + fd_buffer->num_classes; i++)
        {
            gp->clinits[i].thread_id = 0xFF;
            gp->clinits[i].init_status = 0;
        }

        return MCErr_no_error;
    }

/* Free the memory allocated for run time structure fileds from the given FDR */
MCError
    free_fd_runtime_structures(FDHeader *fdbuf)
    {
        if( fdbuf->static_buffer != NULL)
        {
            PDfree(fdbuf->static_buffer);
        }

        if( fdbuf->static_bitmap != NULL)
        {
            PDfree(fdbuf->static_bitmap);
        }

        if( fdbuf->ldc_cache != NULL)
        {
            PDfree(fdbuf->ldc_cache);
        }

        return MCErr_no_error;
    }

/* Clears the dynamic fdr cache info: called during the Mchai exit */
void
    classLoader_cleanup(void)
    {
        /* clear the cached loaded fdr info */
        memset(&f_fdr_cache_info,0,sizeof(FDR_LOADED_CACHE_INFO));
    }

#endif /* FEATURE_DYNAMIC_CLASS_LOADING */

jstring Mchai_New_String(void *env, u8* Cstring, u32 length)
	{
		jstring strObject = 0;
		u16 *strPtr = NULL;
		int i;

		strObject = Mchai_Allocate_String(env, length);
		if(strObject != 0)
		{
			strPtr = (u16 *)GET_OBJPTR(env, strObject);
			strPtr ++;/*skip length field*/
			for(i =0; i < length; i++)
			{
				strPtr[i] = (u16)(Cstring[i]);
			}
		}
		return strObject;
}
jstring Mchai_Allocate_String(void *env, jint stringLength)
	{
		u16 objSize;
		u16 *strPtr;
		ObjRef strObject;
		if(0 == stringLength)
		{
			strObject = allocate_object(env, CLSID_STRING, 0);
		}
		else
		{
			objSize = stringLength + 1;
			objSize = ROUNDUP2(objSize);
			objSize = objSize >> 1;

			strObject = allocate_object(env, CLSID_STRING, objSize);
			if(strObject != 0)
			{
				strPtr = (u16 *)GET_OBJPTR(env, strObject);
				if(strPtr != NULL)
				{
					strPtr[0] = stringLength;
				}
			}
		}

		return (jstring)strObject;
	}


/*These function can be used to print VM internal states*/
/*For debug purpose only*/

#ifdef NAME_TREES
/*print method details*/
	void printMethod(Globals *gp, FDMethod* meth)
	{
		char *pc = NULL;
		int j = 0;
		int linebreak = 0;
		CodeHeader *ch = NULL;

		PDdbg_msg("Method Details ----> %x\n", (unsigned int) meth);

		if(meth)
		{
			PDdbg_msg("Name = (%x) %s \n",(unsigned int) (meth->name_hash), get_tree_node_by_hash(gp->fdg.fld_meth_tree, meth->name_hash));
			PDdbg_msg("Owner class = (%x) %s \n",(unsigned int) (meth->owner_cls_hash),get_tree_node_by_hash(gp->fdg.fld_meth_tree, meth->owner_cls_hash) );
			PDdbg_msg("Number of Exceptions = %d \n", meth->num_exceptions);
			PDdbg_msg("Number of Args = %d \n", meth->num_args);
			PDdbg_msg("Number of locals = %d \n", meth->num_locals);
			PDdbg_msg("max stack = %d \n", meth->max_stack);

			pc =  (char *)BYTECODES(meth, CODE_HEADER(meth));
			ch = CODE_HEADER(meth);
#if 1 /*Enable if byte codes need to be printed*/
			if(ch)
			{
				PDdbg_msg("Code Area : \n");
				for(j = 0; j < ch->code_len; j++)
				{
					PDdbg_msg("  %2x", *(pc++) & 0x000000FF);
					if(++linebreak == 16)
					{
						PDdbg_msg("\n");
						linebreak = 0;
					}
				}
				PDdbg_msg("\n");
			}
#endif
		}
	}

/*print methods of a class*/
	void printMethods(Globals *gp, u16 obj_cls)
	{
		FDMethod *meths;
		Class *clsp;
		u16 i;
		u16 len;

		clsp = GET_CLASS(gp, obj_cls);

		if (IS_ARRAY(clsp)) {
			/* the only virtual methods for arrays classes */
			/* are the ones in Object */
			obj_cls = CLSID_OBJECT;
			clsp = GET_CLASS(gp, obj_cls);
		}

		while (1) {
			meths = get_method(GET_CLSP_FDBUF(gp, clsp), clsp->first_method_index);
			len = clsp->num_methods;

			 for (i = 0; i < len; i++, meths++) {
				 printMethod(gp, meths);
			 }


			if (obj_cls == CLSID_OBJECT) {
				break;
			}

			obj_cls = (u16)clsp->super_name;
			clsp = GET_CLASS(gp, obj_cls);
		  }
	}

/*print object details and its contents*/
	void printObject(Globals *gp, jobject obj)
	{
		unsigned int *ptr = NULL;
		int size = 0;
		int i = 0;
		int linebreak = 0;

		if(obj)
		{
			Class *clsp = NULL;
			clsp = GET_CLASS(gp, GET_OBJTYPE(obj));

			if(clsp)
			{
				size = get_obj_size(gp, obj);
				PDdbg_msg("Object ID = %x \n", (unsigned int)obj);
				PDdbg_msg("Object Type: (%x) %s \n", (unsigned int)(clsp->hash_id), get_tree_node_by_hash(gp->fdg.cls_tree, clsp->hash_id));
				PDdbg_msg("Size = %d \n", size);
#if 1/*Enable to print Object content*/
				ptr = (unsigned int *) GET_OBJPTR(gp ,obj);
				if(ptr)
				{
					PDdbg_msg("Object Content : \n");
					for(i = 0; i < size; i ++)
					{
						PDdbg_msg("  %8x ", *(ptr ++));
						if(++linebreak == 16)
						{
							PDdbg_msg("\n");
							linebreak = 0;
						}
					}
					PDdbg_msg("\n");
				}
#endif
			}
		}
	}

/*print a method frame*/
	void printFrame(Globals *gp, VM_Thread *thr, StackFrame *frame)
	{
		FDMethod *meth = NULL;
		int opstack = 0;
		int nargs = 0;
		int i = 0;

		PDdbg_msg("Frame Details --> %x \n", (unsigned int)frame);
		if(frame)
		{
			PDdbg_msg("Jpc = %x \n", (unsigned int)(frame->jpc));
			PDdbg_msg("Locals = %d \n", frame->locals);
			PDdbg_msg("opstack = %d \n", frame->opstack);

			PDdbg_msg("Local Stack : \n");
			meth = frame->methp;
			nargs = meth->num_args + meth->num_locals;
			opstack = frame->opstack;
			for(i = 0; i < nargs; i ++)
			{
				PDdbg_msg("Arg [%d]  : \n", i);
				printObject(gp, thr->data_stack[opstack + i]);
			}
			printMethod(gp, meth);
		}
	}
/*print the current java call stack*/
	void printCallStack(Globals *gp, VM_Thread *thr)
	{
		int mytop;
		int i = 0;
		mytop = thr->top_frame;

		PDdbg_msg("printMyStackTrace-->Start\n");
		for(i = mytop; i >0 ; i--)
		{
			printFrame(gp, thr, &(thr->frame_stack[i]));
			PDdbg_msg("-----------------------------------\n");
		}
	}
#endif


