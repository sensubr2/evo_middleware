#ifndef __OPENTV_PORTING_H__
#define __OPENTV_PORTING_H__

/*
**
**------------------------------------------------------------------**
**																	**
** NATIVE definitions												**
**																	**
**------------------------------------------------------------------**
**
*/
/*	make sure both are defined	*/
#ifdef MLC_IN_OCODE
#ifndef OCODE
#define OCODE
#endif
#endif

#ifdef OCODE
#ifndef MLC_IN_OCODE
#define MLC_IN_OCODE
#endif
#endif

#ifdef MLC_IN_NATIVE
#ifndef NATIVE
#define NATIVE
#endif
#endif

#ifdef NATIVE
#ifndef MLC_IN_NATIVE
#define MLC_IN_NATIVE
#endif
#endif


#ifdef OPENTV
#ifdef NATIVE

#include "opentvx.h"

typedef optv_message o_message;

/*
**
** OpenTV Module related types
**
*/

typedef module_handle_t o_module_handle;
typedef carousel_handle o_carousel_handle;
typedef carousel_id_t o_carousel_id;

typedef struct _client_entry* MW_client_entry;

/*
**
** OpenTV Module related constants
**
*/
#define MODULE_ANY_VERSION ANY_MODULE_VERSION

/*
**
** OpenTV module related functions
**
*/
#define MW_module_get_handle(c,s) module_get_handle(c,s)
#define MW_module_get_requirement(h) module_get_requirement(h)
#define MW_module_stop_load(h) module_stop_load(h)
#define MW_module_get_name(s,h) module_get_name(s,h)
#define MW_module_alloc(h) module_alloc(h)
#define MW_module_free(h,p) module_free(h,p)
#define MW_module_get_flags(h) module_get_flags(h)
#define MW_module_request_buffer(mli,p,size) module_request_buffer(mli,p,size)
#define MW_module_load(mli,client) module_load(mli,client)
#define MW_module_client_add(func,carousel) module_client_add(func,carousel)
#define MW_module_carousel_open(carousel,client) module_carousel_open(carousel,client)
#define MW_module_directory_nb_module(carousel) module_directory_nb_module(carousel)
#define MW_module_directory_requirement(carousel) module_directory_requirement(carousel)
#define MW_module_get_size(h) module_get_size(h)

/* Data compression don't exist yet in NATIVE */
#define MW_data_is_compressed(x) 0
#define MW_data_decompress_requirement(x) 0
#define MW_data_decompress(x,y) 0
/* O_Exit will never be supported */
#define MW_exit() 0
/* Attaching resource modules - Not supported yet */
#define MW_rm_attach_module(x) 0



/*
**
** Module flag definitions copied from opentv.h
**
*/

#ifndef	__O_DIRFLAGS_H__
#define	__O_DIRFLAGS_H__

/*
				Module flags for directory :

 ----- Automatic Loading wihout an application explicit request :

	AutoLoad		means the module should be loaded automatically, at the top
					or the bottom of the memory area allocated, depending on the
					flag BottomLoad, and the loading must be done in parallel
					with the application or before the application starts,
					depending on the flag PreLoad.

	PreLoad			means the application should not start before this module
					is loaded. PreLoad imply AutoLoad, but if the PreLoad flag
					is not set, the data may become accessible only sometime
					after the application starts.

	AutoRun			means the module is an OpenTv application and should
					automatically be started (once loaded). AutoRun imply
					AutoLoad and PreLoad.

	RunMinimized	means that the application should be automatically started
					once loaded in a minimized state. RunMinimized imply
					AutoRun.

 ----- Postprocessing operations :

	AutoUnCompress	if there is a COMP section, this section should be
					automatically decompressed after loading. This is done
					before any other possible operation, except HashCheck or
					SignatureCheck (see below). This flag also indicates that
					the module should be loaded at bottom of required memory
					to speed up decompression.

	AutoReloc		if there is a RELO section, do the relocation automatically
					(apply to DATA section) at the end of the loading.

 ----- Security checking :

	SignatureCheck	means that the module includes a SIGN section and that
					this signature must be checked when the module is loaded,
					before any postprocessing operation.

	HashCheck		means that the module has its signature hash value
					precomputed and stored into the module directory, and that
					this value must be checked when the module is loaded,
					before any postprocessing operation.
					HashCheck and SignatureCheck are exclusive.
*/

#define	MODULE_AUTOLOAD		0x00000001
#define	MODULE_PRELOAD		0x00000003
#define	MODULE_AUTORUN		0x00000007
#define MODULE_RUNMINI		0x0000000f

#define	MODULE_UNCOMPRESS	0x00000010
#define	MODULE_RELOCATE		0x00000020

#define	MODULE_HASHED		0x10000000
#define MODULE_SIGNED		0x20000000

/* 8 bits reserved for the application */

#define MODULE_USER1        0x00000100
#define MODULE_USER2        0x00000200
#define MODULE_USER3        0x00000400
#define MODULE_USER4        0x00000800
#define MODULE_USER5        0x00001000
#define MODULE_USER6        0x00002000
#define MODULE_USER7        0x00004000
#define MODULE_USER8        0x00008000

/* Some useful masks */

#define PRELOAD_MASK		(MODULE_PRELOAD & ~MODULE_AUTOLOAD)
#define RUN_MASK			(MODULE_AUTORUN & ~MODULE_PRELOAD)


#endif	/* __O_DIRFLAGS_H__ */

/*
 * --------------------------------------------------------------------------
 *					message types for class OPTV_MODULE_CLASS
 * --------------------------------------------------------------------------
 */

typedef	enum
{
	MSG_TYPE_MODULE_DOWN		= 0,	/* service is no longer available */
	MSG_TYPE_MODULE_UP			= 1,	/* service is connected and ready */
	MSG_TYPE_MODULE_LOADED		= 2,	/* module successfully loaded */

	MSG_TYPE_DOWNLOAD_FAILED	= 8,	/* load failed due to bad version */
	MSG_TYPE_NEWER_VERSION_SEEN	= MSG_TYPE_DOWNLOAD_FAILED,
	MSG_TYPE_MODULE_BAD_CRC		= 9,	/* load failed due to bad CRC */
	MSG_TYPE_POSTLOAD_FAILED	= 10,	/* load failed during post processing */
	MSG_TYPE_SECURITY_REJECT	= 11,	/* security checking failed */
	MSG_TYPE_LACK_OF_RESOURCES	= 12,	/* ran out of system resources */
	MSG_TYPE_MODULE_SVC_BUSY	= 13,	/* module is already downloading */
	MSG_TYPE_DOWNLOAD_ABORTED	= 14,	/* module download has been aborted */
	MSG_TYPE_NO_SUCH_DOWNLOAD	= 15,	/* request to stop an unknown download */
	MSG_TYPE_NEED_BUFFER		= 17,	/* no buffer provided for module load, size now known */
	MSG_TYPE_CAROUSEL_OPEN		= 18,	/* Carousel is now open */
										/* message 19 is skipped */
	MSG_TYPE_CAROUSEL_UPDATED	= 20	/* Carousel is now open */

} o_module_type;

/*
 * ---------------------------------------------------------------------------
 *						module message fields
 * ---------------------------------------------------------------------------
 */

#define	INFO_MODULE_HANDLE			info.l[0]
#define	INFO_MODULE_LOAD			info.vfp[1]



/* note:
		This definition exists as written here in opentv.h
        but is missing from opentvx.h
*/
typedef unsigned int			o_module_flag;

/*
**
** Some more missing definitions in opentvx.h
**
*/

#define MW_msg_class(_msg) ((_msg)->msg_class)
#define MW_msg_type(_msg)  ((_msg)->type)




/*
**
** Message Class enumeration Copied from OPENTV.h
**
*/
typedef enum
{
	MSG_CLASS_NULL        = 0,			/* empty message (dummy) */
	MSG_CLASS_SOCKET      = 1,			/* Communication system */
	MSG_CLASS_UIMS        = 2,			/* User Interface System */
	MSG_CLASS_REDISPLAY   = 4,			/* Graphic Display System */
	MSG_CLASS_SYSTEM      = 8,			/* System messages, e.g., timer, pop up applications */
	MSG_CLASS_CALLBACK    = 16,			/* Gadget Callback */

	MSG_CLASS_SI          = 32,			/* Service Information */
	MSG_CLASS_VIDEO_AUDIO = 64,			/* Video/Audio Service */

 	MSG_CLASS_CONTROL     = 128,		/* Control class  */
 	MSG_CLASS_USER        = 256,		/* User Defined */

 	MSG_CLASS_PROGRAM     = 512,		/* Program Connection */
	MSG_CLASS_MODULE      = 1024,		/* Module download Service */
	MSG_CLASS_CA	      = 2048,		/* Conditional Access */

	MSG_CLASS_TLTXT       = 4096,
	MSG_CLASS_RESERVED_1  = 8192,
	MSG_CLASS_RESERVED_0  = 16384,

	MSG_CLASS_EXTERNAL    = 32768		/* Implementation defined class */
}  o_message_class;

#define MSG_CLASS_COMM  MSG_CLASS_PROGRAM
#define MSG_CLASS_HTTP	MSG_CLASS_PROGRAM
#define MSG_CLASS_TIMER MSG_CLASS_SYSTEM

#define MSG_CLASS_SMART_CARD	MSG_CLASS_RESERVED_1

#define MSG_CLASS_CI 			MSG_CLASS_RESERVED_1
/* range of message types reserved for CI messages */
#define CI_BASE_EVENT   0x200
#define CI_LAST_EVENT   0x2FF





/*
**
** General OPEN TV replacements
**
*/

#define MW_strtok strtok
#define MW_sprintf sprintf
#define MW_strcpy strcpy
#define MW_strlen strlen
#define MW_strcmp strcmp
#define MW_strncmp strncmp
#define MW_memcpy memcpy
#define MW_printf printf
#define MW_debug printf

#ifndef WIN32
#define strtok o_strtok
#define sprintf o_sprintf
#define strcpy o_strcpy
#define strlen o_strlen
#define strcmp o_strcmp
#define strncmp o_strncmp
#define memset o_memset
#define memcpy o_memcpy
#define printf o_printf
#endif


#define MW_malloc malloc
#define MW_free  free
#define MW_calloc  calloc
#define MW_realloc realloc


#define MW_post_message(msg) app_post_message(msg)


/* Temporary heap cheat */
#define MW_heap_available() 20000
#define MW_heap_biggest() 20000
#define MW_ui_get_event_filtered(x,y) (BAD)


/*
**
**------------------------------------------------------------------**
**																	**
** OCODE definitions												**
**																	**
**------------------------------------------------------------------**
**
*/
#elif defined OCODE

#include "opentv.h"

/*
**
** General OPEN TV replacements
**
*/
#define MW_realloc O_realloc
#define MW_malloc O_malloc
#define MW_free  O_free
#define MW_calloc  O_calloc
#define MW_sprintf  O_sprintf
#define MW_strlen(x)  O_strlen(x)
#define MW_strcpy(x,y)  O_strcpy(x,y)
#define MW_strcmp(x,y)  O_strcmp(x,y)
#define MW_strncmp(x,y)  O_strncmp(x,y)
#define MW_heap_biggest O_heap_biggest
#define MW_heap_available O_heap_available

#define MW_debug O_debug
#define MW_memcpy O_memcpy
#define MW_exit O_exit
#define MW_post_message(msg) O_post_message(msg)
#define MW_ui_get_event_filtered(x,y) O_ui_get_event_filtered(x,y)


#define malloc O_malloc
#define calloc O_calloc
#define strtok O_strtok
#define sprintf O_sprintf
#define strcpy O_strcpy
#define strlen O_strlen
#define strcmp O_strcmp
#define free(x) O_free(x)
#define strncmp O_strncmp

#define MW_msg_class(_msg) O_msg_class(_msg)
#define MW_msg_type(_msg)  O_msg_type(_msg)

typedef void *MW_client_entry;

/*
**
** OpenTV module related functions
**
*/
#define MW_module_get_handle(c,s) O_module_get_handle(c,s)
#define MW_module_get_requirement(h) O_module_get_requirement(h)
#define MW_module_stop_load(h) O_module_stop_load(h)
#define MW_module_get_name(s,h) O_module_get_name(s,h)
#define MW_module_free(h,p) O_module_free(h,p)
#define MW_module_get_flags(h) O_module_get_flags(h)
#define MW_module_request_buffer(mli,p,size) O_module_request_buffer(mli,p,size)
#define MW_module_load(mli,client) O_module_load(mli)

#define MW_module_directory_nb_module O_module_directory_nb_module
#define MW_module_directory_requirement O_module_directory_requirement
#define MW_module_get_size(h) O_module_get_size(h)

#define MW_data_is_compressed(x) O_data_is_compressed(x)
#define MW_data_decompress_requirement(x) O_data_decompress_requirement(x)
#define MW_data_decompress(x,y) O_data_decompress(x,y)

#define MW_rm_attach_module(x) O_rm_attach_module(x)

#define MW_autoload_query(c,s) O_autoload_query(c,s)

#endif

#endif

#endif
