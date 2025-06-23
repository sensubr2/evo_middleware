/* ***************************************************************************
*  Copyright (c) 2001-2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  BDOM Engine
*  Task/Module Name    :  STB Implementation
*  File Name           :  bdom.c
*  Author              :  Steve Coul
*  Originated          :  Steve Coul(reimplementation)
*
*  Description         :  The engine.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.27  $$Author:   avinashp  $$Date:   08 Mar 2007 13:09:56  $
*
**************************************************************************** */

/* ****************************************************************************

  Includes

**************************************************************************** */

#include <stdio.h>
#include <string.h>

#include <stdarg.h>         /* Only used when debug output is enabled below */

#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "api_cmm.h"

#include "ucos.h"
#include "coretask.h"

#include "ofs.h"

#include "bdom.h"
#include "api_ieng.h"

#include "ieng_cfg.h"
#include "api_util.h"
#include "applog.h"



#if (defined _DEBUG  || defined WIN32)
    #define IENG_DBG(params)  IENG_BDOM_DBG(params)
#else
    #define IENG_DBG(params)
#endif




#ifdef BDOM_SUPPORTED


/* ****************************************************************************

  A C T U A L   E N G I N E   I M P L E M E N T A T I O N   S O U R C E

**************************************************************************** */

/* ****************************************************************************

  Config

**************************************************************************** */

/* Maximum length in characters of a URL string. Used to make temporary URL
   buffers which generate files names from a root URL and a module ID number */

#define MAX_URL_LEN (255)

/* Set this define to write debug output to console */

#undef ENABLE_DEBUG

/* Enable this define (WITH ENABLE_DEBUG ALSO) to write a decompilation of incoming
   bdom modules to the debug console */

#undef BDOM_SUPPORT_DECOMPILE


/* Must enable debug if decompile is enabled */

#ifdef BDOM_SUPPORT_DECOMPILE
#define ENABLE_DEBUG
#endif

static STATUS DomNodeType( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE_TYPE *type );
static STATUS DomNodeFirstChild( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **child );
static STATUS DomNodeNextSibling( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **sibling );
static STATUS DomNodeHasChildren( DOM_CONTEXT *context, DOM_NODE *node, BOOLEAN *bHasChildren );
static STATUS DomNodeChildren( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODELIST **children );
static STATUS DomNodeAttributes( DOM_CONTEXT *context, DOM_NODE *node, DOM_NAMEDNODEMAP **attributes );
static STATUS DomElementTagName( DOM_CONTEXT *context, DOM_NODE *elementNode, UBYTE *buffer, ULONG *bufferMaxLen );
static STATUS DomAttributeName( DOM_CONTEXT *context, DOM_NODE *attributeNode, UBYTE *buffer, ULONG *bufferMaxLen );
static STATUS DomAttributeValue( DOM_CONTEXT *context, DOM_NODE *attributeNode, UBYTE *buffer, ULONG *bufferMaxLen );
static STATUS DomTextData( DOM_CONTEXT *context, DOM_NODE *textNode, UBYTE *buffer, ULONG *bufferMaxLen );
static STATUS DomNodeListLength( DOM_CONTEXT *context, DOM_NODELIST *nodeList, ULONG *length );
static STATUS DomNodeListItem( DOM_CONTEXT *context, DOM_NODELIST *nodeList, ULONG list_index, DOM_NODE **item );
static STATUS DomReleaseNodeList( DOM_CONTEXT *context, DOM_NODELIST *nodeList );
static STATUS DomNamedNodeMapItem( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *nodeMap, ULONG item_index, DOM_NODE **item );
static STATUS DomNamedNodeMapNamedItem( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *nodeMap, const UBYTE *name, DOM_NODE **item );
static STATUS DomReleaseNamedNodeMap( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *namedNodeMap );
static STATUS DomMemoryUsage( DOM_CONTEXT *context, ULONG *memInternals, ULONG *memModules );
static STATUS DomReleaseNode( DOM_CONTEXT *context, DOM_NODE *node );

static BOOLEAN  ValidateNode(DOM_NODE *node );
static BOOLEAN  ValidateNodeList (DOM_NODELIST *nodelist );
static BOOLEAN  ValidateNamedNodeMap (DOM_NAMEDNODEMAP *namedNodeMap );
static BOOLEAN  ValidateModule (DOM_MODULE *module );

/* ****************************************************************************

  Heap Abstraction

**************************************************************************** */

#define BDOM_MALLOC_STRUCT( type )      (type *)IENG_MALLOC( sizeof(type) )

/*  Free the memory chunk after setting it to some known pattern (0x00) */
#define BDOM_FREE( ptr )                if ( ptr!=NULL )\
                                        {   memset(ptr, 0x00, APIMemsize((void*)ptr));\
                                            IENG_FREE(ptr );\
                                            ptr = NULL;\
                                        }


/**
 * Reallocate some heap memory.
 *
 * @param   ptr - Pointer to start of memory block allocated by APIMalloc()
 * @param   newsize - Desired size of memory in bytes
 * @return  void* pointer to resized memory block or NULL if malloc failed.
 */
static void*  BDOM_REALLOC(void* ptr, size_t newsize)
{
    void* result = NULL;

    result = IENG_MALLOC(newsize);
    if ((result != NULL) && (ptr != NULL))
    {
        size_t oldsize = APIMemsize(ptr);
        newsize = APIMemsize(result);

    /*
            If old block is smaller than new, then only copy the old number of
            bytes to new.  Otherwise, if the new block is smaller, only copy
            up to 'newsize' bytes.
            */
        memcpy(result, ptr, oldsize < newsize?oldsize:newsize);

        /* Free the memory chunk after setting it to some known pattern (0x00)*/
        BDOM_FREE(ptr);
    }

    return result;
}

/**
 * Allocate some heap memory and copy a string into it.
 *
 * @param   src     Original String.
 * @return  Either a heap pointer to the new copy or NULL if malloc failed.
 */
static
UBYTE *BDOM_MALLOC_STRING( const UBYTE *src )
{
    UBYTE *rc = NULL;
    if ( src != NULL )
    {
        rc = (UBYTE *)IENG_MALLOC( strlen( (char *)src ) + 1 );
        if ( rc != NULL )
        {
            strcpy( (char *)rc, (const char *)src );
        }
    }
    return rc;
}

/* ****************************************************************************

  Engine Globals

**************************************************************************** */

/**
 * Global list of all defined DOM_CONTEXT's.
 */
static
DOM_CONTEXT         *fContextList           =   NULL;

/**
 * An empty node-list structure for returns.
 */
static
DOM_NODELIST        bdomEmptyDOM_NODELIST   =   { 0, NULL, NULL, 0, NULL, NULL, 0 };

/**
 * An empty named-node-map structure for returns.
 */
static
DOM_NAMEDNODEMAP    bdomEmptyDOM_NAMEDNODEMAP=  { 0, NULL, NULL, 0, 0, 0, 0, 0 };

/**
 * Engine protection semaphore.
 */
static
OS_EVENT *bdomSemaphore = NULL;

/* ****************************************************************************

  Non API Prototypes.

**************************************************************************** */

static DOM_CONTEXT *bdomCreateContext( void );
static BOOLEAN bdomDestroyContext( DOM_CONTEXT *context );
static BOOLEAN bdomVerifyContext( DOM_CONTEXT *context );
static STATUS  bdomCreateModule( DOM_CONTEXT *context, DOM_ID moduleId, const UBYTE *url, DOM_MODULE **module );
static BOOLEAN bdomDestroyModule( DOM_MODULE *module );
static STATUS bdomGetModule( DOM_CONTEXT *context, DOM_ID moduleId, DOM_MODULE **module );
static DOM_MODULE *bdomFindModuleById( DOM_CONTEXT *context, DOM_ID moduleId );
static STATUS bdomStartAsyncLoad( DOM_CONTEXT *context, DOM_MODULE *module );
static BOOLEAN bdomDestroyNode( DOM_MODULE *module, DOM_NODE *node, BOOLEAN simple );
static BOOLEAN bdomDestroyNodeList( DOM_CONTEXT *context, DOM_NODELIST *list );
static BOOLEAN bdomDestroyNamedNodeMap( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *ptr );
static UBYTE *bdomElementTableEntry( DOM_MODULE *module, ULONG table_index );

static void bdomPerformPendingUpdates( DOM_CONTEXT *context );

#ifdef BDOM_SUPPORT_DECOMPILE
static void bdomDecompileModule( DOM_MODULE *module );
#endif /* BDOM_SUPPORT_DECOMPILE */

/* ****************************************************************************

  BDomEngine Error Report Writing

**************************************************************************** */

#ifdef ENABLE_DEBUG

#if defined( _WIN32 )
extern void __stdcall OutputDebugStringA(const char *lpOutputString);

/**
 * Write a line of text out to the debug channel.
 *
 * @param   line        text pointer for write.
 * @return  Nothing.
 */
static
void bdomDebugOutputLine( char *line )
{
    OutputDebugStringA( line );
}

#else

static
void bdomDebugOutputLine( char *line )
{
/*#if API == 40
    InteractiveSendRs232Info(line);
#elif defined(_ICC)
    debugmessage( line );
#endif
*/
	IENG_DBG((line));
}
#endif

/**
 * Routine for text output, queues output and actually performs a write whenever
 * a complete line (up to a \n character) is ready.
 *
 * @param   text        Text to write.
 * @return  Nothing.
 */
static
void bdomDebugOutput( char *text )
{

#define DEBUGOUTTAG     "DomEngine: "
#define DEBUGOUTTAGLEN  11

    static  char op[ 255 ] = DEBUGOUTTAG;
    static  index = DEBUGOUTTAGLEN;
    char currChar;

    while (*text!='\0')
    {
        currChar = *text;       /* Force line break if buffer overflowing */
        if ( index >= 255 )
        {
            currChar = '\n';
            text--;
        }
        switch (currChar)
        {
        case '\r':
            text++;
            break;
        case '\n':
            op[index++] = currChar;
            text++;
            op[index] = '\0';
            bdomDebugOutputLine( op );
            index = DEBUGOUTTAGLEN;
            strcpy( op, DEBUGOUTTAG );
            break;
        default:
            op[index++] = *text++;
            op[index] = '\0';
            break;
        }
    }
}

/**
 * Debug output definition. Basically printf()
 * @param   fmt     printf() style format specification.
 * @param   ...     Args for print
 *
 * @return  Nothing.
 */
static
void bdomError( char *fmt, ... )
{
    char op[256];
    va_list     args;
    va_start( args, fmt );
    vsprintf( op, fmt, args );
    va_end( args );
    bdomDebugOutput( op );
}

#endif /* ENABLE_DEBUG */

/* ****************************************************************************

  Semaphore Locking

**************************************************************************** */

static
void    bdomInitialiseSemaphore( void )
{
    if ( bdomSemaphore == NULL )
    {
        bdomSemaphore = OSSemCreate(1);
    }
}

static
void    BDOM_START_SECTION( void )
{
    UBYTE   err;
    bdomInitialiseSemaphore();
    OSSemPend( bdomSemaphore, 0, &err );
}

static
void    BDOM_END_SECTION( void )
{
    if (bdomSemaphore!=NULL )
    {
        OSSemPost( bdomSemaphore );
    }
}

/* ****************************************************************************

  Byte Stream Access

  All data within a BDOM module file is described as byte wide character
  strings, and packed 16 and 32 bit values. These values are all in
  BIG-ENDIAN format.

  These routines provide CPU independant read operations for multibyte
  values.

  Note that this engine implementation assumes that USHORT and ULONG are 16
  and 32 bit, and that the transport stream for bdom also knows this!

**************************************************************************** */

/**
 * Read a big-endian 8 bit value from the given byte stream and update the
 * pointer.
 *
 * @param   ptr     Pointer to the current position in the bytestream.
 * @param   rval    Pointer to storage for read 8 bit value.
 * @return  Modified 'ptr' value.
 */
static
UBYTE *bdomRead8( UBYTE *ptr, UBYTE *rval )
{
    *rval = (UBYTE)( *ptr++ );
    return ptr;
}

/**
 * Read a big-endian 24 bit value from the given byte stream and update the
 * pointer.
 *
 * @param   ptr     Pointer to the current position in the bytestream.
 * @param   rval    Pointer to storage for read 24 bit value.
 * @return  Modified 'ptr' value.
 */
static
UBYTE *bdomRead24( UBYTE *ptr, ULONG *rval )
{
    *rval = ((ULONG)( *ptr++ ) << 16);
    *rval|= ((ULONG)( *ptr++ ) << 8 );
    *rval|= ( *ptr++ );
    return ptr;
}

/**
 * Read a big-endian 16 bit value from the given byte stream and update the
 * pointer.
 *
 * @param   ptr     Pointer to the current position in the bytestream.
 * @param   rval    Pointer to storage for read 16 bit value.
 * @return  Modified 'ptr' value.
 */
static
UBYTE *bdomRead16( UBYTE *ptr, USHORT *rval )
{
    *rval = (USHORT)(( *ptr++ ) << 8);
    *rval|= ( *ptr++ );
    return ptr;
}

/**
 * Skip a 16 bit value from the given byte stream and update the pointer.
 *
 * @param   ptr     Pointer to the current position in the bytestream.
 * @return  Modified 'ptr' value.
 */
static
UBYTE *bdomSkip16( UBYTE *ptr )
{
    return (ptr+sizeof(USHORT));
}

/**
 * Read a big-endian 32 bit value from the given byte stream and update the
 * pointer.
 *
 * @param   ptr     Pointer to the current position in the bytestream.
 * @param   rval    Pointer to storage for read 32 bit value.
 * @return  Modified 'ptr' value.
 */
static
UBYTE *bdomRead32( UBYTE *ptr, ULONG *rval )
{
    *rval = ((ULONG)( *ptr++ ) << 24);
    *rval|= ((ULONG)( *ptr++ ) << 16);
    *rval|= ((ULONG)( *ptr++ ) <<  8);
    *rval|= ( *ptr++ );
    return ptr;
}

/* ****************************************************************************

  Event Dispatch

  The BDOM engine can send a number of status events back to the application
  client. These routines are called from various points within the engine
  implementation to send these events out.

**************************************************************************** */

/**
 * Send the given event/payload to the application.
 * @param   event       Event Id
 * @param   payload     A payload structure.
 * @param   payloadSize Size of the payload.
 * return   Nothing.
 */
static
void bdomSendEventToApp( ULONG event, void *payload, UBYTE payloadSize )
{
    OSQEasyPost( payload, payloadSize, APP_EV_QUEUE, OSGetTaskID(), APP_TASK, event );
}

/**
 * Sends the dom data ready event to the application.
 *
 * @param   context     DOM Context to use in the payload for this event.
 * @return  Nothing.
 */
static
void bdomSendDomDataReady( DOM_CONTEXT *context )
{
    PL_DOM_DATA_READY   payload;

	IENG_ENTRY_DBG((" bdomSendDomDataReady "));

    IENG_DBG(("bdomSendDomDataReady -> sending event EV_DOM_DATA_READY, context = 0x%x ", context));

    payload.context = context;
    bdomSendEventToApp( EV_DOM_DATA_READY, &payload, sizeof(payload) );

	IENG_EXIT_DBG((" bdomSendDomDataReady "));
}

/**
 * Sends the dom data not found event to the application.
 *
 * @param   context     DOM Context to use in the payload for this event.
 * @return  Nothing.
 */
static
void bdomSendDomDataNotFound( DOM_CONTEXT *context )
{
    PL_DOM_DATA_NOT_FOUND   payload;

	IENG_ENTRY_DBG((" bdomSendDomDataNotFound "));

    IENG_DBG(("bdomSendDomDataNotFound -> sending event EV_DOM_DATA_NOT_FOUND, context = 0x%x ", context));

    payload.context = context;

    bdomSendEventToApp( EV_DOM_DATA_NOT_FOUND, &payload, sizeof(payload) );

	IENG_EXIT_DBG((" bdomSendDomDataNotFound "));

}

/**
 * Sends the dom document changed event to the application.
 *
 * @param   context     DOM Context to use in the payload for this event.
 * @return  Nothing.
 */
static
void bdomSendDomDocumentChanged( DOM_CONTEXT *context )
{
    PL_DOM_DOCUMENT_CHANGED payload;

	IENG_ENTRY_DBG((" bdomSendDomDocumentChanged "));

    IENG_DBG(("bdomSendDomDocumentChanged -> sending event EV_DOM_DOCUMENT_CHANGED, context = 0x%x ", context));

	payload.context = context;

    bdomSendEventToApp( EV_DOM_DOCUMENT_CHANGED, &payload, sizeof(payload) );

	IENG_EXIT_DBG((" bdomSendDomDocumentChanged "));

}

/**
 * Sends the dom content changed event to the application.
 *
 * @param   context     DOM Context to use in the payload for this event.
 * @return  Nothing.
 */
static
void bdomSendDomContentChanged( DOM_CONTEXT *context )
{
    PL_DOM_CONTENT_CHANGED  payload;

	IENG_ENTRY_DBG((" bdomSendDomContentChanged "));

    IENG_DBG(("bdomSendDomContentChanged -> sending event EV_DOM_CONTENT_CHANGED, context = 0x%x ", context));

    payload.context = context;
    bdomSendEventToApp( EV_DOM_CONTENT_CHANGED, &payload, sizeof(payload) );

	IENG_EXIT_DBG((" bdomSendDomContentChanged "));

}

/**
 * Sends the dom lack of memory event to the application.
 *
 * @param   context     DOM Context to use in the payload for this event.
 * @return  Nothing.
 */
static
void bdomSendLackOfMemory( DOM_CONTEXT *context )
{
    PL_DOM_OUT_OF_MEMORY    payload;

	IENG_ENTRY_DBG((" bdomSendLackOfMemory "));

    IENG_DBG(("bdomSendLackOfMemory -> sending event EV_DOM_OUT_OF_MEMORY, context = 0x%x ", context));

    context->bStalled = TRUE;
    payload.context = context;
    bdomSendEventToApp( EV_DOM_OUT_OF_MEMORY, &payload, sizeof(payload) );

	IENG_EXIT_DBG((" bdomSendLackOfMemory "));

}

/* ****************************************************************************

  Internal Structure Management

  Routines for managing the various data structures used by the BDOM Engine.

  The following structures are managed:

  DOM_CONTEXT       A global context object for BDOM. A double linked list of
                    active context objects is kept within the engine.

  DOM_MODULE        This structure represents a seperate module file from within
                    a BDOM document. Modules are kept in a dual linked list
                    attached to the owning context (with a backpointer).

  DOM_NODE          This is the engine reference for a specific node. These are
                    attached via a dual linked list to the DOM_MODULE in which
                    the node may be found.

                    Each node stores it's type and it's moduleId/ElementId pair.

                    The exception to the rule for DOM_NODEs is for ATTRIBUTE
                    types. For these nodes and moduleId/ElementId relate to
                    the owning element, and a further pair of references point
                    to the NamedNodeMap which owns these attributes, and the
                    reference within the map for the current attribute node.

  DOM_NODELIST      A nodelist is simply a pair dynamic arrays holding a list
                    of module and element id's to form a particular group.

                    Since a nodelist doesn't directly reference a specific
                    module they are not attached to the module like a DOM_NODE.

  DOM_NAMEDNODEMAP  A named-node-map, is used to describe a set of attributes for
                    a given element. Rather than being a list of node references,
                    a named nodemap stores the module and parent Id's for the
                    owner element, and an offset pointer/count for the attributes
                    themselves. When a node is pulled out of a named-node-map
                    for attribute queries, it will be given a back pointer to
                    this structure.

**************************************************************************** */

/**
 * Creates a new DOM_CONTEXT structure, configures it, and adds to the global
 * chain.
 *
 * @return  A DOM_CONTEXT pointer, or NULL on error.
 */
static
DOM_CONTEXT *bdomCreateContext( void )
{
    DOM_CONTEXT *rc = BDOM_MALLOC_STRUCT( DOM_CONTEXT );

	IENG_ENTRY_DBG((" bdomCreateContext "));

    if ( rc != NULL )
    {

        IENG_DBG(("bdomCreateContext -> context = 0x%x ", rc));

        rc->magic           =   DOM_MAGIC;
        rc->previous        =   NULL;
        rc->next            =   fContextList;
        if ( rc->next != NULL )
        {
            rc->next->previous = rc;
        }
        fContextList = rc;
        rc->bLocked                 =   FALSE;
        rc->bStalled                =   FALSE;
        rc->loadingCount            =   0;
        rc->moduleRootName          =   NULL;
        rc->moduleList              =   NULL;
        rc->rootModule              =   NULL;
        rc->nodelistList            =   NULL;
        rc->namednodemapList        =   NULL;
        rc->countDOM_MODULE         =   0;
        rc->countDOM_NODE           =   0;
        rc->countDOM_NODELIST       =   0;
        rc->countDOM_NAMEDNODEMAP   =   0;
    }

	IENG_EXIT_DBG((" bdomCreateContext "));

    return rc;
}

/**
 * Destroy a DOM_CONTEXT. Also destroys any attached Modules and other memory
 * buffers. A pretty drastic thing to do unless you are closing down :-)
 *
 * @param   context     A valid DOM_CONTEXT structure pointer.
 *
 * @return  OK on success, ERROR on Failure
 */
static
BOOLEAN bdomDestroyContext( DOM_CONTEXT *context )
{
    BOOLEAN rc = FALSE;
    DOM_CONTEXT  *fContextListtmp =  fContextList;

	IENG_ENTRY_DBG((" bdomDestroyContext "));

    if ( bdomVerifyContext( context ) )
    {
        DOM_MODULE *module = context->moduleList;
        DOM_NODELIST *nodelist = context->nodelistList;
        DOM_NAMEDNODEMAP *nodemap = context->namednodemapList;

		IENG_DBG(("bdomDestroyContext -> calling  bdomDestroyNamedNodeMap"));

        /* Kill any node maps belonging to this context */
        while ( nodemap != NULL )
        {
            DOM_NAMEDNODEMAP *next = nodemap->next;
            bdomDestroyNamedNodeMap( context, nodemap );
            nodemap = next;
        }

		IENG_DBG(("bdomDestroyContext -> calling  bdomDestroyNodeList"));

        /* Kill any node lists belonging to this context */
        while ( nodelist != NULL )
        {
            DOM_NODELIST *next = nodelist->next;
            bdomDestroyNodeList( context, nodelist );
            nodelist = next;
        }

		IENG_DBG(("bdomDestroyContext -> calling  bdomDestroyModule"));

        /* Kill any modules belonging to this context */
        while ( module != NULL )
        {
            DOM_MODULE *next = module->next;
            bdomDestroyModule( module );
            module = next;
        }

        /* Kill the memory buffer used for the index root name */
        BDOM_FREE( context->moduleRootName );

        /* Unhook from global list */

        if ( context->previous != NULL )
        {
            context->previous->next = context->next;
        }

        if ( context->next != NULL )
        {
            context->next->previous = context->previous;
        }


        /* Check for the head node first,  else loop through the list to locate it */
        if ( context == fContextList )
        {
            if(context->next != NULL)
            {
                context->next->previous = NULL;
            }
            fContextList = context->next;
        }
        else
        {
            while ( fContextListtmp != NULL )
            {
                if ( fContextListtmp == context )
                {
                    if ( context->previous != NULL )
                    {
                       context->previous->next = context->next;
                    }
                    if ( context->next != NULL )
                    {
                       context->next->previous = context->previous;
                    }
                    break;
                }
                fContextListtmp = fContextListtmp->next;
            }
        }

        IENG_DBG(("bdomDestroyContext -> freeing context = 0x%x ", context));

        /* Finally release the context structure */
        BDOM_FREE( context );
        rc = TRUE;
    }

	IENG_DBG(("bdomDestroyContext -> rc = %d ", rc));

	IENG_EXIT_DBG((" bdomDestroyContext "));

    return rc;
}

/**
 * Verify the acceptability of the given context pointer. The definition of a valid
 * context pointer is : A non-null pointer, which exists in the global linked list,
 * and has a valid element called 'magic' which contains the constant DOM_MAGIC
 *
 * @param   context     A pointer to check.
 *
 * @return  TRUE if 'context' is valid.
 */
static
BOOLEAN bdomVerifyContext( DOM_CONTEXT *context )
{
    BOOLEAN rc = FALSE;
    if ( context != NULL )
    {
        DOM_CONTEXT *check = fContextList;
        while ( check != NULL )
        {
            if ( check == context )
            {
                if ( context->magic == DOM_MAGIC )
                {
                    rc = TRUE;
                    break;
                }
            }
            check = check->next;
        }
    }
    return rc;
}

/**
 * Similar to bdomVerifyContext() except this also fails if the context is marked as "stalled".
 * This happens when the DOM engine runs out of memory, and is use to block any API's except
 * those used to closedown.
 *
 * @param   context     A pointer to check.
 *
 * @return  TRUE if 'context' is valid.
 */
static
BOOLEAN bdomVerifyContextNotStalled( DOM_CONTEXT *context )
{
    BOOLEAN rc = FALSE;
    if ( context != NULL )
    {
        DOM_CONTEXT *check = fContextList;
        while ( check != NULL )
        {
            if ( check == context )
            {
                if ( context->magic == DOM_MAGIC )
                {
                    if ( context->bStalled == FALSE )
                    {
                        rc = TRUE;
                        break;
                    }
                }
            }
            check = check->next;
        }
    }
    return rc;
}

/**
 * Create a new module entry, add to the context list, and begin loading
 * of given module.
 *
 * @param   context     A valid DOM context.
 * @param   moduleId    ID of the module to load. bDOMNULL for index module.
 * @param   url         Source URL when loading index module.
 * @param   rmodule     An optional pointer to storage for the module handle.
 *
 * @return  OK/ERR_DOM_DATA_NOT_AVAILABLE/ERROR
 */
static
STATUS bdomCreateModule( DOM_CONTEXT *context, DOM_ID moduleId, const UBYTE *url, DOM_MODULE **rmodule )
{
    STATUS rc = ERROR;

	IENG_ENTRY_DBG((" bdomCreateModule "));

    if ( bdomVerifyContextNotStalled( context ) )
    {
        DOM_MODULE *module = bdomFindModuleById( context, moduleId );
        if ( module != NULL )                   /* If there is already a reference to this module */
        {
            if ( module->data != NULL )         /* If DATA is valid, this module is loaded and ready for use */
            {
                /* store pointer if requested */
                if ( rmodule != NULL )
                {
                    *rmodule = module;
                }
                rc = OK;                        /* Got data, everything is ready */
            } else {

                /* Okay, if the module data isn't present but a DATA_OBJECT is then
                   an async load is in progress. */

                if ( module->dataObject != 0 )
                {
                    /* Loading is in progress */
                    rc = ERR_DOM_DATA_NOT_AVAILABLE;
                } else {
                    /* Module exists but we have no data and are not loading, therefore
                       a previous load operation probably failed! */
                    IENG_DBG(("bdomCreateModule -> data for module not found. Re-requesting data, module = 0x%x ", module));
                    rc = bdomStartAsyncLoad( context, module );

                    if ( rc == OK )
                    {
                        rc = ERR_DOM_DATA_NOT_AVAILABLE;
                    }
					else
					{
						 rc = ERROR;
					}

                }
            }
        } else {
            /* The module requested isn't linked. Create a new structure */
            module = BDOM_MALLOC_STRUCT( DOM_MODULE );
            if ( module != NULL )
            {
                /* fill in defaults */
                module->context                 =   context;
                module->id                      =   moduleId;
                module->dataObject              =   0;
                module->data                    =   NULL;
                module->dataLen                 =   0;
                module->updatePending           =   FALSE;
                module->sectionCount            =   0;
                module->updateTag               =   0;
#ifdef BDOM_SUPPORT_DECOMPILE
                module->sectionId               =   NULL;
                module->sectionPtr              =   NULL;
                module->sectionLength           =   NULL;
#endif /* BDOM_SUPPORT_DECOMPILE */
                module->stringTable             =   NULL;
                module->typeIndexTable          =   NULL;
                module->elementTable            =   NULL;
                module->modulesTreeTable        =   NULL;
                module->elementTypesTable       =   NULL;
                module->idIndexTable            =   NULL;
                module->attributeTypeTable      =   NULL;
                module->attributeTable          =   NULL;
                module->stringTableCount        =   0;
                module->typeIndexTableCount     =   0;
                module->elementTableCount       =   0;
                module->modulesTreeTableCount   =   0;
                module->elementTypesTableCount  =   0;
                module->idIndexTableCount       =   0;
                module->attributeTypeTableCount =   0;
                module->attributeTableCount     =   0;
                module->attributeTableIsExtended    =   FALSE;
                module->binaryDataTable             =   NULL;
                module->binaryDataTableCount        =   0;
                module->binaryFragmentTable         =   NULL;
                module->binaryFragmentTableSize     =   0;
                module->nodeList                =   NULL;
                module->refCount                =   0;
                module->startmagicmodule        =   START_MAGIC_MODULELIST;
                module->endmagicmodule          =   END_MAGIC_MODULELIST;
                /* attach to context */
                module->previous = NULL;
                module->next = context->moduleList;
                if ( module->next != NULL )
                {
                    module->next->previous = module;
                }
                context->moduleList = module;

                /* Bump instance counter */
                context->countDOM_MODULE++;

                /* Store URL if this is an index request */
                if ( moduleId == bDOMNULL )
                {
                    context->rootModule = module;
                    BDOM_FREE( context->moduleRootName );
                    context->moduleRootName = BDOM_MALLOC_STRING( url );
                }
                /* Fire off load request */
                IENG_DBG(("bdomCreateModule -> Create Module has spawned a load, module = 0x%x ", module));

                rc = bdomStartAsyncLoad( context, module );

                if ( rc == OK )
                {
                    rc = ERR_DOM_DATA_NOT_AVAILABLE;
                }

            } else {
                /* Failed to allocate memory for module structure. Damn!
                   Tell the application via an event. It's unlikely the
                   app can do anything more but alert() and die. */
                bdomSendLackOfMemory( context );
            }
        }
    }

	IENG_EXIT_DBG((" bdomCreateModule "));

    return rc;
}

/**
 * Destroy a DOM_MODULE. Also destroys any attached NODES and other memory
 * buffers.
 *
 * @param   module      A valid DOM_MODULE within the given context.
 *
 * @return  TRUE on success & FALSE on failure
 */
static
BOOLEAN bdomDestroyModule( DOM_MODULE *module )
{
    BOOLEAN rc = FALSE;

	IENG_ENTRY_DBG((" bdomDestroyModule "));

    if( ValidateModule(module))
    {
        if ( module != NULL )
        {
            /* Unhook from owning context (if any) */
            if ( module->context != NULL )
            {
                if ( module->previous != NULL )
                {
                    module->previous->next = module->next;
                }

                if ( module->next != NULL )
                {
                    module->next->previous = module->previous;
                }

                if ( module->context->moduleList == module )
                {
                    module->context->moduleList = module->next;
                }

                if ( module->context->rootModule == module )
                {
                    module->context->rootModule = NULL;
                }

                /* Drop instance counter */
                module->context->countDOM_MODULE--;
            }
        }

        if ( module != NULL )
        {
            DOM_NODE *node = module->nodeList;

            IENG_DBG(("bdomDestroyModule -> calling bdomDestroyNode, node = 0x%x ", node));

            while ( node != NULL )
            {
                DOM_NODE *next = node->next;
                /* "SIMPLE" node destroy, when the refcount hits zero for this module,
                    don't delete it, b'c I need the structure to complete this function! */
                bdomDestroyNode( module, node, TRUE );
                node = next;
            }

            /* Stop asking for module updates */
            if ( module->updateTag != 0 )
            {
                IENG_DBG(("bdomDestroyModule -> OFSRequestStopMonitoringObject on tag = 0x%x ", module->updateTag));

				OFSRequestStopMonitoringObject(module->updateTag);
                module->updateTag = 0;
            }

            /* Release any associated data object */

            if ( module->dataObject != 0 )
            {
                /*
                 * The OFS Object is already open. Object needs to be closed while destroying.
                 * Counter need to be reduced accordingly closing
                 */

                if(module->context->loadingCount > 0)
                {
                    module->context->loadingCount--;
                }

                IENG_DBG(("bdomDestroyModule -> calling OFSClose on dataObject = 0x%x ", module->dataObject));

                OFSClose( module->dataObject );
                module->dataObject = 0;
            }

            /* Release data memory */

            BDOM_FREE( module->data );

            /* Release debug support information */
#ifdef BDOM_SUPPORT_DECOMPILE
            BDOM_FREE( module->sectionId );
            BDOM_FREE( module->sectionPtr );
            BDOM_FREE( module->sectionLength );
#endif /* BDOM_SUPPORT_DECOMPILE */

            /* Finally, kill the module reference */
            BDOM_FREE( module );
            rc = TRUE;
        }
    }

	IENG_EXIT_DBG((" bdomDestroyModule "));

    return rc;
}

/**
 * Walk through a context looking for a DOM_MODULE entry which corresponds
 * to the given Id.
 *
 * @param   context     A valid context.
 * @param   moduleId    Module ID to look for.
 *
 * @return  either a module pointer or a NULL if not found or context is invalid.
 */
static
DOM_MODULE *bdomFindModuleById( DOM_CONTEXT *context, DOM_ID moduleId )
{
    DOM_MODULE *rc = NULL;

	IENG_ENTRY_DBG((" bdomFindModuleById "));

    if ( bdomVerifyContext( context ) )
    {
        rc = context->moduleList;
        while ( rc != NULL )
        {
            if ( rc->id == moduleId ) break;
            rc = rc->next;
        }
    }

	IENG_EXIT_DBG((" bdomFindModuleById "));

    return rc;
}

/**
 * Look up the moduleId in the current context. Return it's data-presence state.
 *
 * @param   context     A valid context.
 * @param   moduleId    ID of the module to query.
 * @param   module      Optional pointer to handle storage.
 *
 * @return  OK (data ready), ERROR (no record of module), or DATA_NOT_AVAIALBEL( loading )
 */
static
STATUS bdomGetModule( DOM_CONTEXT *context, DOM_ID moduleId, DOM_MODULE **module )
{
    STATUS rc = ERROR;

	IENG_ENTRY_DBG((" bdomGetModule "));

    *module = bdomFindModuleById( context, moduleId );
    if ( *module != NULL )
    {
        /* we found the module, check to see if it has data */
        if ( (*module)->data != NULL )
        {
            rc = OK;
        } else {
            if ( (*module)->dataObject != 0 )
            {
                rc = ERR_DOM_DATA_NOT_AVAILABLE;
            }
        }
    }

	IENG_EXIT_DBG((" bdomGetModule "));

    return rc;
}

/**
 * Get a character representation of a hex digit.
 *
 * @param   v   A number between 0 and 15
 * @return  The hex character.
 */
static
UBYTE   bdomHexDigit( UBYTE v )
{
    /* This is a function to save me using data memory for a lookup table */
    v = v & 0x0F;
    if ( v > 9 )
    {
        v+=39;  /* Convert from 10 to 'a' */
    }
    v+='0';
    return v;
}


static
STATUS bdomGetModulePath( DOM_MODULE *module, UBYTE *buffer, ULONG maxLen )
{
    STATUS rc = ERROR;

	IENG_ENTRY_DBG((" bdomGetModulePath "));

    if ( (module!=NULL) && ( buffer!=NULL ) )
    {
        ULONG requiredLength = ((ULONG)strlen( (char*)(module->context->moduleRootName) ) + 1 );
        if ( module->id != bDOMNULL )
        {
            requiredLength+=4;
        }
        if ( requiredLength < maxLen )
        {
            if ( module->id == bDOMNULL )
            {
                strcpy( (char *)buffer, (const char *)(module->context->moduleRootName) );
            } else {
                UBYTE *dst = buffer;
                UBYTE *src = module->context->moduleRootName;
                UBYTE *tst = module->context->moduleRootName;

                while ( *src != '\0' )
                {
                    if ( *src == '.' ) tst = src;
                    src++;
                }

                src = module->context->moduleRootName;
                while ( src != tst )
                {
                    *dst++ = *src++;
                }

                *dst++ = bdomHexDigit( (UBYTE)(module->id >> 12) );
                *dst++ = bdomHexDigit( (UBYTE)(module->id >>  8) );
                *dst++ = bdomHexDigit( (UBYTE)(module->id >>  4) );
                *dst++ = bdomHexDigit( (UBYTE)(module->id      ) );
                while ( *src != '\0' )
                {
                    *dst++ = *src++;
                }
                *dst = '\0';
            }
            rc = OK;
        }

    }

	IENG_EXIT_DBG((" bdomGetModulePath "));

    return rc;
}

/**
 * Trigger the loading for a given module.
 *
 * @param   context     A valid context pointer.
 * @param   module      Pointer to an existing module that has just been created and needs data.
 *
 * @return  An API Status code.
 */
static
STATUS bdomStartAsyncLoad( DOM_CONTEXT *context, DOM_MODULE *module )
{
    STATUS  rc = ERROR;
    UBYTE   pathBuffer[ MAX_URL_LEN + 1 ];

	IENG_ENTRY_DBG((" bdomStartAsyncLoad "));

    rc = bdomGetModulePath( module, pathBuffer, MAX_URL_LEN );

    if ( rc == OK )
    {
		/* Get the iengine to load the requested module, storing the file reference
           within the module structure. */

        IENG_DBG(("bdomStartAsyncLoad ->  New data Object Request: for 0x%x ", pathBuffer ));

      /*
                * This OFS Object is already open. This may happen due to uncollected java node objects
                * for which ofs monitoring is on. so Object should be closed before reopening.
                */

        if(module->dataObject != 0)
        {
            IENG_DBG(("bdomStartAsyncLoad ->  calling OFSClose for 0x%x ", module->dataObject));

            OFSClose(module->dataObject);
            module->dataObject = 0;
            if(context->loadingCount > 0)
            {
                context->loadingCount--;
            }
        }

        context->loadingCount++;

        rc = OFSOpen(pathBuffer, (UBYTE *)"r", 0, &(module->dataObject), IENGINE_EV_QUEUE);
        if ( rc == OK )
        {
            IENG_DBG((" bdomStartAsyncLoad -> Request: for 0x%x accepted. Loading Count = %d ", pathBuffer, module->context->loadingCount));
        } else {
            IENG_DBG((" bdomStartAsyncLoad -> Load request denied for 0x%x ", pathBuffer));
        }
    }

	IENG_EXIT_DBG((" bdomStartAsyncLoad "));

    return rc;
}

/**
 * Look through all defined modules in active context's looking for the owner
 * of the given data object.
 *
 * @param   dataObject      Data Object Handle from the iEngine.
 *
 * @return  Owning DOM_MODULE pointer or NULL.
 */
static
DOM_MODULE *bdomFindModuleForDataObject( OBJ_TAG dataObject )
{
    DOM_MODULE *rc = NULL;
    DOM_CONTEXT *context = fContextList;

	IENG_ENTRY_DBG((" bdomFindModuleForDataObject "));

    while ( context != NULL )
    {
        DOM_MODULE *module = context->moduleList;
        while ( module != NULL )
        {
            if ( module->dataObject == dataObject )
            {
                rc = module;
                break;
            }
            module = module->next;
        }
        context = context->next;
    }

	IENG_EXIT_DBG((" bdomFindModuleForDataObject "));

    return rc;
}

/**
 * Apply incoming module data. This function is called when a data object has
 * been bound to a module. This then decodes the incoming data.
 *
 * @param   module  The module to process.
 *
 * @return  OK/ERROR
 */
static
STATUS bdomApplyModuleData( DOM_MODULE *module, UBYTE *pointer, ULONG size )
{
    STATUS rc = OK;
    UBYTE   *ptr = NULL;
    int     i;

	IENG_ENTRY_DBG((" bdomApplyModuleData "));

    if ( module != NULL )
    {
        if ( module->dataObject != 0 )
        {
            if ( module->data != NULL )
            {
                BDOM_FREE( module->data );
            }

#ifdef BDOM_SUPPORT_DECOMPILE
            if ( module->sectionId != NULL )
            {
                IENG_FREE( (void*)module->sectionId );
            }
            if ( module->sectionPtr != NULL )
            {
                IENG_FREE( (void*)module->sectionPtr );
            }
            if ( module->sectionLength != NULL )
            {
                IENG_FREE( (void*)module->sectionLength );
            }
#endif

            module->dataLen =   size;
            module->data    =   (UBYTE *)IENG_MALLOC( (size_t)size );
            if ( module->data != NULL )
            {
                IENG_DBG((" bdomApplyModuleData -> module->data = 0x%x,  module->dataLen = %ld",
								module->data, module->dataLen));

                memcpy( module->data, pointer, (size_t)size );

                /* Now walk the module's raw data to get our table pointers and counts */

                ptr = module->data;

                /* Get section count */
                ptr = bdomRead16( ptr, &(module->sectionCount) );

#ifdef BDOM_SUPPORT_DECOMPILE
                /* Allocate memory for section descriptions.
                */
                module->sectionId     = (USHORT *)IENG_MALLOC( sizeof( USHORT ) * module->sectionCount );
                module->sectionPtr    = (ULONG *)IENG_MALLOC( sizeof( ULONG ) * module->sectionCount );
                module->sectionLength = (ULONG *)IENG_MALLOC( sizeof( ULONG ) * module->sectionCount );

                if ( (module->sectionId == NULL ) || (module->sectionPtr == NULL) || (module->sectionLength == NULL) )
                {
                }
#endif /* BDOM_SUPPORT_DECOMPILE */

                /* Parse the sections */

                for ( i = 0; i < (int)module->sectionCount; i ++ )
                {
                    USHORT  sectionId;
                    ULONG   sectionPtr;
                    ULONG   sectionLength;

                    UBYTE   *sptr = NULL;

                    ptr = bdomRead16( ptr, &sectionId);
                    ptr = bdomRead32( ptr, &sectionPtr);
                    ptr = bdomRead32( ptr, &sectionLength);

                    sptr    = module->data + sectionPtr;

#ifdef BDOM_SUPPORT_DECOMPILE
                    if ( module->sectionId != NULL )
                    {
                        module->sectionId[ i ] = sectionId;
                    }
                    if ( module->sectionPtr != NULL )
                    {
                        module->sectionPtr[ i ] = sectionPtr;
                    }
                    if ( module->sectionLength != NULL )
                    {
                        module->sectionLength[ i ] = sectionLength;
                    }
#endif /* BDOM_SUPPORT_DECOMPILE */
                    switch( sectionId )
                    {
                    case BDOM_SECTION_ID_ELEM_TYPES:
                        module->elementTypesTable       =   sptr;
                        module->elementTypesTableCount  =   sectionLength / SIZEOF_ELEMENT_TYPE_TABLE_ENTRY;
                        IENG_DBG((" bdomApplyModuleData -> BDOM_SECTION_ID_ELEM_TYPES, module->elementTypesTable = 0x%x,  module->elementTypesTableCount = %ld",
										module->elementTypesTable, module->elementTypesTableCount));
                        break;
                    case BDOM_SECTION_ID_ELEM_ATTRIBUTES:
                        module->attributeTypeTable      =   sptr;
                        module->attributeTypeTableCount =   sectionLength / SIZEOF_ATTRIBUTE_TYPE_TABLE_ENTRY;
                        IENG_DBG((" bdomApplyModuleData -> BDOM_SECTION_ID_ELEM_ATTRIBUTES, module->attributeTypeTable = 0x%x,  module->attributeTypeTableCount = %ld",
										module->attributeTypeTable, module->attributeTypeTableCount));
                        break;
                    case BDOM_SECTION_ID_TYPE_INDEX:
                        module->typeIndexTable          =   sptr;
                        module->typeIndexTableCount     =   sectionLength / SIZEOF_TYPE_INDEX_TABLE_ENTRY;
                        IENG_DBG((" bdomApplyModuleData -> BDOM_SECTION_ID_TYPE_INDEX, module->typeIndexTable = 0x%x,  module->typeIndexTable = %ld",
										module->typeIndexTable, module->typeIndexTableCount));
                        break;
                    case BDOM_SECTION_ID_ID_INDEX:
                        module->idIndexTable            =   sptr;
                        module->idIndexTableCount       =   sectionLength / SIZEOF_ID_INDEX_TABLE_ENTRY;
                        IENG_DBG((" bdomApplyModuleData -> BDOM_SECTION_ID_ID_INDEX, module->idIndexTable = 0x%x,  module->idIndexTableCount = %ld",
										module->idIndexTable, module->idIndexTableCount));
                        break;
                    case BDOM_SECTION_ID_MODULES_TREE:
                        module->modulesTreeTable        =   sptr;
                        module->modulesTreeTableCount   =   sectionLength / SIZEOF_MODULES_TREE_TABLE_ENTRY;
                        IENG_DBG((" bdomApplyModuleData -> BDOM_SECTION_ID_MODULES_TREE, module->modulesTreeTable = 0x%x,  module->modulesTreeTableCount = %ld",
										module->modulesTreeTable, module->modulesTreeTableCount));
                        break;
                    case BDOM_SECTION_ID_ELEMENT:
                        module->elementTable            =   sptr;
                        module->elementTableCount       =   sectionLength / SIZEOF_ELEMENT_TABLE_ENTRY;
                        IENG_DBG((" bdomApplyModuleData -> BDOM_SECTION_ID_ELEMENT, module->elementTable = 0x%x,  module->elementTableCount = %ld",
										module->elementTable, module->elementTableCount));
                        break;
                    case BDOM_SECTION_ID_ATTRIBUTES:
                        if ( sectionLength > 0 )
                        {
                            module->attributeTable          =   sptr;
                            module->attributeTableCount     =   sectionLength / SIZEOF_ATTRIBUTE_TABLE_ENTRY;
                            module->attributeTableIsExtended = FALSE;
                        }
                        IENG_DBG((" bdomApplyModuleData -> BDOM_SECTION_ID_ELEMENT, module->attributeTable = 0x%x,  module->attributeTableCount = %ld, sectionLength = %d",
										module->attributeTable, module->attributeTableCount, sectionLength));
                        break;
                    case BDOM_SECTION_ID_ATTRIBUTES_EXTENDED:
                        module->attributeTable          =   sptr;
                        module->attributeTableCount     =   sectionLength / SIZEOF_ATTRIBUTE_TABLE_ENTRY;
                        module->attributeTableIsExtended = TRUE;
                        IENG_DBG((" bdomApplyModuleData -> BDOM_SECTION_ID_ATTRIBUTES_EXTENDED, module->attributeTable = 0x%x,  module->attributeTableCount = %ld",
										module->attributeTable, module->attributeTableCount));
                        break;
                    case BDOM_SECTION_ID_BINARY_DATA:
                        module->binaryDataTable         =   sptr;
                        module->binaryDataTableCount    =   sectionLength / SIZEOF_BINARY_TABLE_ENTRY;
                        IENG_DBG((" bdomApplyModuleData -> BDOM_SECTION_ID_BINARY_DATA, module->binaryDataTable = 0x%x,  module->binaryDataTableCount = %ld",
										module->binaryDataTable, module->binaryDataTableCount));
                        break;
                    case BDOM_SECTION_ID_BINARY_FRAGMENT:
                        module->binaryFragmentTable     =   sptr;
                        module->binaryFragmentTableSize =   sectionLength;
                        IENG_DBG((" bdomApplyModuleData -> BDOM_SECTION_ID_BINARY_FRAGMENT, module->binaryFragmentTable = 0x%x,  module->binaryFragmentTableSize = %ld",
										module->binaryFragmentTable, module->binaryFragmentTableSize));
                        break;
                    case BDOM_SECTION_ID_STRINGS:
                        {
                            UBYTE   *endPtr = &sptr[sectionLength];

                            module->stringTable = sptr;
                            module->stringTableCount = 0;

                            while ( sptr != endPtr )
                            {
                                if ( *sptr++ == '\0' ) module->stringTableCount++;
                            }
                        }
                        IENG_DBG((" bdomApplyModuleData -> BDOM_SECTION_ID_STRINGS, module->stringTable = 0x%x,  module->stringTableCount = %ld",
									module->stringTable, module->stringTableCount));

                        break;

                    case BDOM_SECTION_ID_PROPERTY:
                    case BDOM_SECTION_ID_EVENTS:
                    case BDOM_SECTION_ID_TRANSACTIONS:
                    case BDOM_SECTION_ID_MODULE_UPDATES:
						IENG_DBG((" bdomApplyModuleData -> sectionId = %d ", sectionId));
                        rc = ERROR;
                        break;

                    default:
                        rc = ERROR;
                        break;
                    }
                    if ( rc != OK )
                    {
                        break;
                    }
                }
            } else {
                bdomSendLackOfMemory( module->context );
                rc = ERROR;
            }

            if ( module->context->loadingCount > 0 )
            {
                module->context->loadingCount--;
            }

            if ( rc == OK )
            {
                UBYTE   pathBuffer[ MAX_URL_LEN + 1 ];
                rc = bdomGetModulePath( module, pathBuffer, MAX_URL_LEN );
                if ( rc == OK && !(module->updateTag))
                {
                    if ( OFSRequestStartMonitoringObject(pathBuffer, &(module->updateTag), IENGINE_EV_QUEUE) == OK )
                    {
                        IENG_DBG(("bdomApplyModuleData -> Set update request: for 0x%x ", pathBuffer ));
                    } else {
                        IENG_DBG(("bdomApplyModuleData -> FAILED TO REGISTER update request: for 0x%x ", pathBuffer ));
                    }
                }
            }

            if ( module->dataObject != 0 )
            {
                IENG_DBG(("bdomApplyModuleData -> calling OFSClose for dataobject = 0x%x ", module->dataObject ));

                OFSClose( module->dataObject );
                module->dataObject = 0;
            }

            module->updatePending = FALSE;

#ifdef BDOM_SUPPORT_DECOMPILE
            if ( rc == OK )
            {
                bdomDecompileModule( module );
            }
#endif
        }
    }

	IENG_DBG(("bdomApplyModuleData -> rc = %d ", rc ));

	IENG_EXIT_DBG((" bdomApplyModuleData "));

    return rc;
}

/**
 * Create a NODE for the requested module/element. If the module does not exist start a load
 * operation.
 *
 * @param   context     A valid context.
 * @param   moduleId    ID of the module for this node.
 * @param   elementId   ID of the element for this node.
 * @param   node        Pointer to storage cell for new node.
 * @param   isattribute Boolean specifying whether the node being created is an attribute node.
 *
 * @return  OK/ERROR/DATANOTREADY
 */
static
STATUS bdomCreateNode( DOM_CONTEXT *context, DOM_ID moduleId, DOM_ID elementId, DOM_NODE **node, BOOLEAN isattribute )
{
    DOM_MODULE *module = NULL;

    STATUS  rc = ERROR;

	IENG_ENTRY_DBG((" bdomCreateNode "));

	rc = bdomCreateModule( context, moduleId, NULL, &module );
    /* If createModule isn't okay either there was an error, or we are doing async load
       and one load has begun - come back later. */
    if ( ( rc == OK ) && ( module != NULL ) )
    {


        /* The module is present, do a check for this element being a
           boundary, if it is, recurse down via the proxy.

           CQ67750 MR: Added the isattribute parameter.  Attribute
           nodes are not present in the element table, and are always
           in the same module as the element to which they belong.
           Hence, we should not check for a boundary element when
           creating attribute nodes.
        */
        if ( isattribute != TRUE )
        {
            UBYTE *ptr = bdomElementTableEntry( module, elementId );
            USHORT type, childModuleId;
            ptr = bdomRead16( ptr, &type );
            if ( type == BOUNDARY_ELEMENT_TYPE )
            {
                ptr = bdomSkip16( ptr );
                ptr = bdomSkip16( ptr );
                ptr = bdomRead16( ptr, &childModuleId );
                return bdomCreateNode( context, childModuleId, (DOM_ID)0, node, isattribute );
            }
        }

        /* Okay, we have data build and attach the node entry */
        *node = BDOM_MALLOC_STRUCT( DOM_NODE );
        if ( *node == NULL )
        {
            rc = ERROR;
        } else {
            (*node)->previous   =   NULL;
            (*node)->next       =   module->nodeList;
            if ( module->nodeList != NULL )
            {
                module->nodeList->previous = (*node);
            }
            module->nodeList = (*node);

            /* Bump instance counter */
            context->countDOM_NODE++;

            (*node)->moduleId   =   moduleId;
            (*node)->elementId  =   elementId;
            (*node)->type       =   DOM_INVALID_NODE;
            (*node)->startmagicnode = START_MAGIC_NODE;
            (*node)->endmagicnode = END_MAGIC_NODE;
            module->refCount++;
        }
    }

	IENG_EXIT_DBG((" bdomCreateNode "));

    return rc;
}

/**
 * Unlink a node from a module and destroy it's memory.
 *
 * @param   module      Module which owns the given node.
 * @param   node        Node pointer
 * @param   simple      If TRUE, the deletion will not attempt to remove a module on 0 refCount.
 *
 * @return  TRUE on success & FALSE on failure
 */
static
BOOLEAN bdomDestroyNode( DOM_MODULE *module, DOM_NODE *node, BOOLEAN simple )
{
    BOOLEAN rc = FALSE;

	IENG_ENTRY_DBG((" bdomDestroyNode "));

    if( ValidateNode(node))
    {
        if ( node!=NULL )
        {
            if ( node->previous != NULL )
            {
                node->previous->next = node->next;
            }
            if ( node->next != NULL )
            {
                node->next->previous = node->previous;
            }
            if ( module->nodeList == node )
            {
                module->nodeList = node->next;
            }

            /* Drop instance counter */
            module->context->countDOM_NODE--;

            if(module->refCount > 0)
            {
                module->refCount--;
            }

            BDOM_FREE( node );
            rc = TRUE;
          }

        if ( (module->refCount == 0) && (simple == FALSE) )
        {
            bdomDestroyModule( module );
        }
    }

	IENG_EXIT_DBG((" bdomDestroyNode "));

    return rc;
}

/**
 * Attempt to identify a node type and store record accordingly.
 * If the node has kids, it's type is assumed as ELEMENT.
 * Otherwise it will be flagged as CDATA or BOUNDARY depending on type.
 * Other node types are set directly elsewhere.
 *
 * @param   node        Node to check type for.
 * @return  OK/ERROR
 */
static
STATUS bdomSetNodeType( DOM_CONTEXT *context, DOM_NODE *node )
{
    STATUS  rc  =   ERROR;

	IENG_ENTRY_DBG((" bdomSetNodeType "));

    if ( node == NULL)
    {
        rc = OK;    /* Do nothing to this node please, it's a marker! */
    } else {
        if ( node != NULL )
        {
            DOM_MODULE *module = NULL;
            rc = bdomGetModule( context, node->moduleId, &module );
            if ( ( rc == OK ) && ( module != NULL ) )
            {
                UBYTE *ptr = bdomElementTableEntry( module, node->elementId );
                USHORT type, parent, lastDescendant;

                ptr = bdomRead16( ptr, &type );
                ptr = bdomRead16( ptr, &parent );
                ptr = bdomRead16( ptr, &lastDescendant );

                if ( type == CDATA_ELEMENT_TYPE )
                {
                    node->type  =   DOM_CHARDATA_NODE;
                } else {
                    if ( type == BOUNDARY_ELEMENT_TYPE )
                    {
                        node->type  =   DOM_INVALID_NODE;
                    } else {
                        if ( parent == bDOMNULL )
                        {
                            node->type  =   DOM_ELEMENT_NODE;   /* The root node, used to be called a DOM_DOCUMENT_NODE */
                        } else {
                            if ( lastDescendant > node->elementId )
                            {
                                node->type  =   DOM_ELEMENT_NODE;
                            } else {
                                node->type  =   DOM_ELEMENT_NODE;   /* Actually a 'leaf' element node */
                            }
                        }
                    }
                }
            }
        }
    }

	IENG_EXIT_DBG((" bdomSetNodeType "));

	return rc;
}

/**
 * Create a named node map structure (empty)
 * @param   context DOM Context which will own this nodemap
 * @param   ptr     Pointer to storage for return.
 *
 * @return  OK/ERROR
 */
static
STATUS bdomCreateNamedNodeMap( DOM_CONTEXT *context, DOM_NAMEDNODEMAP **ptr )
{
    STATUS rc = ERROR;

	IENG_ENTRY_DBG((" bdomCreateNamedNodeMap "));

    *ptr = BDOM_MALLOC_STRUCT( DOM_NAMEDNODEMAP );
    if ( *ptr != NULL )
    {
        (*ptr)->previous = NULL;
        (*ptr)->next     = context->namednodemapList;
        if ( (*ptr)->next != NULL )
        {
            (*ptr)->next->previous = (*ptr);
        }
        context->namednodemapList = (*ptr);

        (*ptr)->length  =   0;
        (*ptr)->startmagicnodemaplist        = START_MAGIC_NODEMAPLIST;
        (*ptr)->endmagicnodemaplist          = END_MAGIC_NODEMAPLIST;

        /* Bump instance counter */
        context->countDOM_NAMEDNODEMAP++;

        rc = OK;
    }

	IENG_EXIT_DBG((" bdomCreateNamedNodeMap "));

    return rc;
}

/**
 * Destroy a named node map structure.
 * @param   context DOM Context which owns this nodemap.
 * @param   ptr     Pointer to named node map to destroy.
 *
 * @return  TRUE on success & FALSE on failure
 */
static
BOOLEAN bdomDestroyNamedNodeMap( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *ptr )
{
    BOOLEAN rc = FALSE;

	IENG_ENTRY_DBG((" bdomDestroyNamedNodeMap "));

    if( ValidateNamedNodeMap(ptr))
    {
        if ( ptr != NULL )
        {

            if ( ptr->previous != NULL )
            {
                ptr->previous->next = ptr->next;
            }
            if ( ptr->next != NULL )
            {
                ptr->next->previous = ptr->previous;
            }
            if ( context->namednodemapList == ptr )
            {
                context->namednodemapList = ptr->next;
            }

            /* Drop instance counter */
            context->countDOM_NAMEDNODEMAP--;

            BDOM_FREE( ptr );
            rc = TRUE;
        }
    }

	IENG_EXIT_DBG((" bdomDestroyNamedNodeMap "));
    return rc;
}

/**
 * Get a raw memory pointer for a given entry in a modules attribute table list.
 *
 * @param   module      DOM Module which owns the list.
 * @param   index       Zero based index of attribute entry to get pointer for.
 *
 * @return  Raw memory pointer or NULL on error.
 */
static
UBYTE   *bdomAttributeTableEntry( DOM_MODULE *module, ULONG table_index )
{
    UBYTE   *rc = NULL;
    if ( module!=NULL )
    {
        rc = &(module->attributeTable[ table_index * SIZEOF_ATTRIBUTE_TABLE_ENTRY ]);
    }
    return rc;
}

/**
 * Get a raw memory pointer for a given entry in a modules element table list.
 *
 * @param   module      DOM Module which owns the list.
 * @param   index       Zero based index of element entry to get pointer for.
 *
 * @return  Raw memory pointer or NULL on error.
 */
static
UBYTE   *bdomElementTableEntry( DOM_MODULE *module, ULONG table_index )
{
    UBYTE   *rc = NULL;
    if ( module!=NULL )
    {
        rc = &(module->elementTable[ table_index * SIZEOF_ELEMENT_TABLE_ENTRY ]);
    }
    return rc;
}

/**
 * Get a raw memory pointer for a given entry in a modules binary data table list.
 */
static
UBYTE   *bdomBinaryDataTableEntry( DOM_MODULE *module, ULONG table_index )
{
    UBYTE *rc = NULL;
    if ( module!= NULL )
    {
        rc = &(module->binaryDataTable[ table_index * SIZEOF_BINARY_TABLE_ENTRY ]);
    }
    return rc;
}

/* ****************************************************************************

  Module Decompiler

**************************************************************************** */

#ifdef BDOM_SUPPORT_DECOMPILE

/**
 * Given a section identifier return a string representation.
 *
 * @param   id      section id
 *
 * @return  A string literal. If the ID is invalid, a descriptive string is also returned.
 */
static
UBYTE *sectionId2Text( USHORT id )
{
    switch (id)
    {
    case BDOM_SECTION_ID_ELEM_TYPES:        return (UBYTE *)"ID_ELEM_TYPES     ";
    case BDOM_SECTION_ID_ELEM_ATTRIBUTES:   return (UBYTE *)"ID_ELEM_ATTRIBUTES";
    case BDOM_SECTION_ID_TYPE_INDEX:        return (UBYTE *)"ID_TYPE_INDEX     ";
    case BDOM_SECTION_ID_ID_INDEX:          return (UBYTE *)"ID_ID_INDEX       ";
    case BDOM_SECTION_ID_MODULES_TREE:      return (UBYTE *)"ID_MODULES_TREE   ";
    case BDOM_SECTION_IDREFS:               return (UBYTE *)"IDREFS            ";
    case BDOM_SECTION_ID_ELEMENT:           return (UBYTE *)"ID_ELEMENT        ";
    case BDOM_SECTION_ID_ATTRIBUTES:        return (UBYTE *)"ID_ATTRIBUTES     ";
    case BDOM_SECTION_ID_STRINGS:           return (UBYTE *)"ID_STRINGS        ";
    case BDOM_SECTION_ID_PROPERTY:          return (UBYTE *)"ID_PROPERTY       ";
    case BDOM_SECTION_ID_EVENTS:            return (UBYTE *)"ID_EVENTS         ";
    case BDOM_SECTION_ID_TRANSACTIONS:      return (UBYTE *)"ID_TRANSACTIONS   ";
    case BDOM_SECTION_ID_MODULE_UPDATES:    return (UBYTE *)"ID_MODULE_UPDATES ";
    case BDOM_SECTION_ID_ATTRIBUTES_EXTENDED: return (UBYTE *)"ID_ATTRIBUTES_EXTENDED";
    case BDOM_SECTION_ID_BINARY_DATA:       return (UBYTE *)"ID_BINARY_DATA";
    case BDOM_SECTION_ID_BINARY_FRAGMENT:   return (UBYTE *)"ID_BINARY_FRAGMENT";
    default:                                return (UBYTE *)"<unknown>         ";
    }
}

/**
 * Walk the element types entries for the given module and display information.
 *
 * @param   module      Module to dump
 *
 * @return  Nothing.
 */
static
void bdomDecompileShowElementTypes( DOM_MODULE *module )
{
    UBYTE   *ptr = module->elementTypesTable;
    if ( ptr == NULL )
    {
        IENG_DBG(("        Warning: Section wasn't read"));
    } else {
        int i;
        IENG_DBG(("\n"));
        for ( i = 0; i < (int)module->elementTypesTableCount; i ++ )
        {
            USHORT  namePtr;
            USHORT  typeIndexPtr;
            USHORT  typeIndexLength;

            ptr = bdomRead16( ptr, &namePtr );
            ptr = bdomRead16( ptr, &typeIndexPtr );
            ptr = bdomRead16( ptr, &typeIndexLength );

            IENG_DBG(("        Name: %20s [ %04X ]    IndexPtr: %04X, Length %04X", &(module->stringTable[ namePtr ]), namePtr, typeIndexPtr, typeIndexLength ));
        }
    }
}

/**
 * Handler to dump an ELEMENT_ATTRIBUTES module section.
 *
 * @param   module      Module to display.
 *
 * @return  Nothing.
 */
static
void bdomDecompileShowElementAttributes( DOM_MODULE *module )
{
    UBYTE   *ptr = module->attributeTypeTable;
    if ( ptr == NULL )
    {
        IENG_DBG(("        Warning: Section wasn't read"));
    } else {
        int i;
        IENG_DBG(("\n"));
        for ( i = 0; i < (int)module->attributeTypeTableCount; i ++ )
        {
            USHORT  idTextPtr;

            ptr = bdomRead16( ptr, &idTextPtr );

            IENG_DBG(("        Name: %20s [ %04X ]", &(module->stringTable[ idTextPtr ]), idTextPtr ));
        }
    }
}

/**
 * Handler to dump a TYPE_INDEX module section.
 *
 * @param   module      Module to display.
 *
 * @return  Nothing.
 */
static
void bdomDecompileShowTypeIndex( DOM_MODULE *module )
{
    UBYTE   *ptr = module->typeIndexTable;
    if ( ptr == NULL )
    {
        IENG_DBG(("        Warning: Section wasn't read"));
    } else {
        int i;
        IENG_DBG(("        "));
        for ( i = 0; i < (int)module->typeIndexTableCount; i ++ )
        {
            USHORT  moduleId;
            USHORT  elementId;

            ptr = bdomRead16( ptr, &moduleId );
            ptr = bdomRead16( ptr, &elementId);

            if ( ( i % 6 ) == 0 )
            {
                IENG_DBG(("\n        "));
            }
            IENG_DBG(("%04X:%04X ", moduleId, elementId ));
        }
        IENG_DBG(("\n"));
    }
}

/**
 * Handler to dump an ID_INDEX module section.
 *
 * @param   module      Module to display.
 *
 * @return  Nothing.
 */
static
void bdomDecompileShowIdIndex( DOM_MODULE *module )
{
    UBYTE   *ptr = module->idIndexTable;
    if ( ptr == NULL )
    {
        IENG_DBG(("        Warning: Section wasn't read"));
    } else {
        int i;
        IENG_DBG(("\n"));
        for ( i = 0; i < (int)module->idIndexTableCount; i ++ )
        {
            USHORT  idTextPtr;
            USHORT  targetModule;
            USHORT  targetElement;

            ptr = bdomRead16( ptr, &idTextPtr );
            ptr = bdomRead16( ptr, &targetModule );
            ptr = bdomRead16( ptr, &targetElement );

            IENG_DBG(("        Name: %20s [ %04X ]  Module: %04X, Element: %04X", &(module->stringTable[ idTextPtr ]), idTextPtr, targetModule, targetElement ));
        }
    }
}

/**
 * Handler to dump a MODULES_TREE module section.
 *
 * @param   module      Module to display.
 *
 * @return  Nothing.
 */
static
void bdomDecompileShowModulesTree( DOM_MODULE *module )
{
    UBYTE   *ptr = module->modulesTreeTable;
    if ( ptr == NULL )
    {
        IENG_DBG(("        Warning: Section wasn't read"));
    } else {
        int i;
        IENG_DBG(("\n"));
        for ( i = 0; i < (int)module->modulesTreeTableCount; i ++ )
        {
            USHORT  parentModuleId;
            USHORT  parentElementId;
            USHORT  firstChildModuleId;
            USHORT  nextSiblingModuleId;
            USHORT  structureVersion;

            ptr = bdomRead16( ptr, &parentModuleId );
            ptr = bdomRead16( ptr, &parentElementId );
            ptr = bdomRead16( ptr, &firstChildModuleId );
            ptr = bdomRead16( ptr, &nextSiblingModuleId );
            ptr = bdomRead16( ptr, &structureVersion );

            IENG_DBG(("        Prnt: %04X:%04X, Child: %04X, Sblng: %04X, V: %04X", parentModuleId, parentElementId, firstChildModuleId,  nextSiblingModuleId, structureVersion ));
        }
    }
}

/**
 * Handler to dump an IDREFS module section.
 *
 * @param   module      Module to display.
 *
 * @return  Nothing.
 */
static
void bdomDecompileShowIdRefs( DOM_MODULE *module )
{
    module = module;
    IENG_DBG(( "bdomDecompileShowIdRefs() not implemented."));
}

/**
 * Handler to dump an ELEMENTS module section.
 *
 * @param   module      Module to display.
 *
 * @return  Nothing.
 */
static
void bdomDecompileElements( DOM_MODULE *module )
{
    UBYTE   *ptr = module->elementTable;
    if ( ptr == NULL )
    {
        IENG_DBG(("        Warning: Section wasn't read"));
    } else {
        int i;
        IENG_DBG(("\n"));
        for ( i = 0; i < (int)module->elementTableCount; i ++ )
        {
            USHORT  elementType;
            USHORT  parentElement;
            USHORT  lastDescendantId;
            USHORT  arg1;
            USHORT  arg2;

            ptr = bdomRead16( ptr, &elementType );
            ptr = bdomRead16( ptr, &parentElement );
            ptr = bdomRead16( ptr, &lastDescendantId );
            ptr = bdomRead16( ptr, &arg1 );
            ptr = bdomRead16( ptr, &arg2 );

            IENG_DBG(("        # %04X, Type: %04X, Prnt: %04X, LstChld: %04X ! ", i, elementType, parentElement, lastDescendantId ));
            switch ( elementType )
            {
            case BOUNDARY_ELEMENT_TYPE:
                IENG_DBG(("Boundary: Child Module Id = 0x0%04X", arg1 ));
                break;
            case CDATA_ELEMENT_TYPE:
                IENG_DBG(("CDATA: text is '%s' [%04X]", &(module->stringTable[arg1]), arg1 ));
                break;
            default:
                IENG_DBG(("ATTRIBUTES: Ptr = %04X, Count = %04X", arg1, arg2 ));
                break;
            }
        }
    }
}

static
void bdomDecompileShowAttributesExtended( DOM_MODULE *module )
{
    UBYTE   *ptr = module->attributeTable;
    if ( ptr == NULL )
    {
        IENG_DBG(("        Warning: Section wasn't read"));
    } else {
        int i;
        IENG_DBG(("\n"));
        IENG_DBG(("Attribute - raw pointer = %08X", (unsigned int)ptr ));
        for ( i = 0; i < (int)module->attributeTableCount; i ++ )
        {
            USHORT  valuePtr;
            USHORT  type;

            ptr = bdomRead16( ptr, &valuePtr );
            ptr = bdomRead16( ptr, &type );

            if ( (type & 0x08000) == 0 )
            {
                IENG_DBG(("        Value: %20s [ %04X ]  TypePtr: %04X", &(module->stringTable[ valuePtr ]), valuePtr, type ));
            } else {
                IENG_DBG(("        Binary Value: TypePtr: %04X  Data Entry: %04X", type, valuePtr ));
            }
        }
    }
}

static
void bdomDecompileShowBinaryData( DOM_MODULE *module )
{
    UBYTE   *ptr = module->binaryDataTable;
    if ( ptr == NULL )
    {
        IENG_DBG(("        Warning: Section wasn't read"));
    } else {
        int i;
        IENG_DBG(("\n"));
        IENG_DBG(("Binary data table - raw pointer = %08X", (unsigned int)ptr ));
        for ( i = 0; i < (int)module->binaryDataTableCount; i ++ )
        {
            UBYTE   encoding;
            ULONG   pointer;

            ptr = bdomRead8( ptr, &encoding );
            ptr = bdomRead24( ptr, &pointer );

            IENG_DBG(("        Encoding: %02X, Pointer: %08X", encoding, pointer ));
        }
    }
}

static
void bdomDecompileShowBinaryFragment( DOM_MODULE *module )
{
    UBYTE   *ptr = module->binaryFragmentTable;
    if ( ptr == NULL )
    {
        IENG_DBG(("        Warning: Section wasn't read"));
    } else {
        int i;

        IENG_DBG(("\n"));
        IENG_DBG(("Binary fragment - raw pointer = %08X", (unsigned int)ptr ));


        for ( i = 0; i < module->binaryFragmentTableSize; i++ )
        {
            if ( ( i & 15 ) == 0 )
            {
                IENG_DBG(("     %08X: ", i ));
            }
            IENG_DBG(("%02X ", ptr[i] ));
        }

        IENG_DBG(("\n"));
    }
}

/**
 * Handler to dump an ATTRIBUTES module section.
 *
 * @param   module      Module to display.
 *
 * @return  Nothing.
 */
static
void bdomDecompileShowAttributes( DOM_MODULE *module )
{
    UBYTE   *ptr = module->attributeTable;
    if ( ptr == NULL )
    {
        IENG_DBG(("        Warning: Section wasn't read"));
    } else {
        int i;
        IENG_DBG(("\n"));
        for ( i = 0; i < (int)module->attributeTableCount; i ++ )
        {
            USHORT  valuePtr;
            USHORT  type;

            ptr = bdomRead16( ptr, &valuePtr );
            ptr = bdomRead16( ptr, &type );

            IENG_DBG(("        Value: %20s [ %04X ]  TypePtr: %04X", &(module->stringTable[ valuePtr ]), valuePtr, type ));
        }
    }
}

/**
 * Handler to dump a STRINGS module section.
 *
 * @param   module      Module to display.
 *
 * @return  Nothing.
 */
static
void bdomDecompileShowStrings( DOM_MODULE *module )
{
    UBYTE   *ptr = module->stringTable;
    UBYTE   *originalPtr = module->stringTable;

    if ( ptr == NULL )
    {
        IENG_DBG(("        Warning: Section wasn't read"));
    } else {
        int i;
        IENG_DBG(("\n"));
        for ( i = 0; i < (int)module->stringTableCount; i ++ )
        {
            IENG_DBG(("        %04X: %s", ptr - originalPtr, ptr ));
            ptr+=strlen( (const char *)ptr );
            ptr++;
        }
    }
}

/**
 * Handler to dump a PROPERTIES module section.
 *
 * @param   module      Module to display.
 *
 * @return  Nothing.
 */
static
void bdomDecompileShowProperties( DOM_MODULE *module )
{
    module = module;
    IENG_DBG(( "bdomDecompileShowProperties() not implemented."));
}

/**
 * Handler to dump an EVENTS module section.
 *
 * @param   module      Module to display.
 *
 * @return  Nothing.
 */
static
void bdomDecompileShowEvents( DOM_MODULE *module )
{
    module = module;
    IENG_DBG(( "bdomDecompileShowEvents() not implemented."));
}

/**
 * Handler to dump a TRANSACTIONS module section.
 *
 * @param   module      Module to display.
 *
 * @return  Nothing.
 */
static
void bdomDecompileShowTransactions( DOM_MODULE *module )
{
    module = module;
    IENG_DBG(( "bdomDecompileShowTransactions() not implemented."));
}

/**
 * Handler to dump a MODULE_UPDATES module section.
 *
 * @param   module      Module to display.
 *
 * @return  Nothing.
 */
static
void bdomDecompileShowModuleUpdates( DOM_MODULE *module )
{
    module = module;
    IENG_DBG(( "bdomDecompileShowModuleUpdates() not implemented."));
}

/**
 * Handler to dump a module section whose type is unknown.
 *
 * @param   module      Module to display.
 *
 * @return  Nothing.
 */
static
void bdomDecompileShowUnknownType( UBYTE *ptr, ULONG length )
{
    ptr = ptr;
    length = length;
    IENG_DBG(( "bdomDecompileShowUnknownType() not implemented."));
}

/**
 * Perform a dump to STDOUT of the given module.
 *
 * @param   module      Module to display.
 * @return  Nothing.
 */
static
void bdomDecompileModule( DOM_MODULE *module )
{
    int i;
    IENG_DBG(("  Module: %04X", module->id ));

    IENG_DBG(("    dataLen:     %d bytes", module->dataLen ));

    IENG_DBG(("    sectionCount:    %d", module->sectionCount ));

    for ( i = 0; i < module->sectionCount; i ++ )
    {
        IENG_DBG(("      Id: %s[ 0x%04X ]\tPtr: 0x%04X    Len: 0x%04X", sectionId2Text( module->sectionId[i] ), module->sectionId[i], module->sectionPtr[i], module->sectionLength[i] ));

        switch ( module->sectionId[ i ] )
        {
        case BDOM_SECTION_ID_ATTRIBUTES_EXTENDED:
            bdomDecompileShowAttributesExtended( module );
            break;
        case BDOM_SECTION_ID_BINARY_DATA:
            bdomDecompileShowBinaryData( module );
            break;
        case BDOM_SECTION_ID_BINARY_FRAGMENT:
            bdomDecompileShowBinaryFragment( module );
            break;
        case BDOM_SECTION_ID_ELEM_TYPES:
            bdomDecompileShowElementTypes( module );
            break;
        case BDOM_SECTION_ID_ELEM_ATTRIBUTES:
            bdomDecompileShowElementAttributes( module );
            break;
        case BDOM_SECTION_ID_TYPE_INDEX:
            bdomDecompileShowTypeIndex( module );
            break;
        case BDOM_SECTION_ID_ID_INDEX:
            bdomDecompileShowIdIndex( module );
            break;
        case BDOM_SECTION_ID_MODULES_TREE:
            bdomDecompileShowModulesTree( module );
            break;
        case BDOM_SECTION_IDREFS:
            bdomDecompileShowIdRefs( module );
            break;
        case BDOM_SECTION_ID_ELEMENT:
            bdomDecompileElements( module );
            break;
        case BDOM_SECTION_ID_ATTRIBUTES:
            bdomDecompileShowAttributes( module );
            break;
        case BDOM_SECTION_ID_STRINGS:
            bdomDecompileShowStrings( module );
            break;
        case BDOM_SECTION_ID_PROPERTY:
            bdomDecompileShowProperties( module );
            break;
        case BDOM_SECTION_ID_EVENTS:
            bdomDecompileShowEvents( module );
            break;
        case BDOM_SECTION_ID_TRANSACTIONS:
            bdomDecompileShowTransactions( module );
            break;
        case BDOM_SECTION_ID_MODULE_UPDATES:
            bdomDecompileShowModuleUpdates( module );
            break;
        default:
            bdomDecompileShowUnknownType( module->data + module->sectionPtr[i],  module->sectionLength[i] );
            break;
        }
    }
}

#endif  /* BDOM_SUPPORT_DECOMPILE */

/* ****************************************************************************

  Node List Construction

**************************************************************************** */

/**
 * Create a new blank nodelist structure.
 * @param       context     DOM Context which will own this nodelist
 * @return      A new empty NODELIST reference or NULL if there is insufficient
 *              heap space.
 */
static
DOM_NODELIST    *bdomCreateNodeList( DOM_CONTEXT *context )
{
    DOM_NODELIST    *rc = NULL;

	IENG_ENTRY_DBG((" bdomCreateNodeList "));

	rc = BDOM_MALLOC_STRUCT( DOM_NODELIST );
    if ( rc != NULL )
    {
        rc->previous = NULL;
        rc->next = context->nodelistList;
        if ( rc->next != NULL )
        {
            rc->next->previous = rc;
        }
        context->nodelistList = rc;

        /* Bump instance counter */
        context->countDOM_NODELIST++;

        rc->length = 0;
        rc->modules = NULL;
        rc->elements = NULL;
        rc->startmagicnodelist = START_MAGIC_NODELIST;
        rc->endmagicnodelist = END_MAGIC_NODELIST;
    }

	IENG_EXIT_DBG((" bdomCreateNodeList "));

    return rc;
}

/**
 * Empty a nodelist structure. Sets the length to zero and removes any current items.
 *
 * @param   list        A Node list reference to empty.
 * @return  Nothing.
 */
static
void    bdomEmptyNodeList( DOM_NODELIST *list )
{
	IENG_ENTRY_DBG((" bdomEmptyNodeList "));

    BDOM_FREE( list->modules );
    BDOM_FREE( list->elements );
    list->length = 0;

	IENG_EXIT_DBG((" bdomEmptyNodeList "));
}

/**
 * Destroy a nodelist structure.
 *
 * @param   context     DOM Context which owns this nodelist
 * @param   list        A node list reference to destroy.
 * @return  TRUE on success & FALSE on failure
 */
static
BOOLEAN    bdomDestroyNodeList( DOM_CONTEXT *context, DOM_NODELIST *list )
{
    BOOLEAN    rc = FALSE;

	IENG_ENTRY_DBG((" bdomDestroyNodeList "));

    if( ValidateNodeList(list))
    {
        if ( list->previous != NULL )
        {
            list->previous->next = list->next;
        }
        if ( list->next != NULL )
        {
            list->next->previous = list->previous;
        }
        if ( context->nodelistList == list )
        {
            context->nodelistList = list->next;
        }
        bdomEmptyNodeList( list );
        /* Drop instance counter */
        context->countDOM_NODELIST--;
        BDOM_FREE( list );

        rc = TRUE;

    }

	IENG_EXIT_DBG((" bdomDestroyNodeList "));

    return rc;
}

/**
 * Add a new entry to a node list.
 *
 * @param   list        Nodelist to add new entry to.
 * @param   moduleId    Identifier of a module which needs to be reference as an item.
 * @param   elementId   Identifier of the specific element in the module for the item reference.
 *
 * @return  OK or ERROR (no memory)
 */
static
STATUS bdomAddToNodeList( DOM_NODELIST *list, DOM_ID moduleId, DOM_ID elementId )
{
    STATUS rc = ERROR;
    DOM_ID *temp;

	IENG_ENTRY_DBG((" bdomAddToNodeList "));

    list->length++;
    temp = BDOM_REALLOC( list->modules, (list->length * sizeof(DOM_ID)) );
    if ( temp == NULL )
    {
        list->length--;
    } else {
        list->modules = temp;
        temp = BDOM_REALLOC( list->elements, (list->length * sizeof(DOM_ID)) );
        if ( temp == NULL )
        {
            list->length--;
        } else {
            list->elements = temp;
            list->modules[ list->length-1 ] = moduleId;
            list->elements[ list->length-1 ] = elementId;
            rc = OK;
        }
    }

	IENG_EXIT_DBG((" bdomAddToNodeList "));

    return rc;
}

/* ****************************************************************************

  String Query

**************************************************************************** */

static
STATUS bdomSetReturnBinary( DOM_MODULE *module, ULONG dataPtr, UBYTE sizeLength, UBYTE *buffer, ULONG *bufferMaxLen )
{
    STATUS rc = ERROR;

	IENG_ENTRY_DBG((" bdomSetReturnBinary "));

    if ( (module!=NULL) && ( sizeLength > 0 ) && ( buffer != NULL ) && ( bufferMaxLen != NULL )  )
    {
        UBYTE   sourceLen8 = 0;
        USHORT  sourceLen16 = 0;
        ULONG sourceLen = 0;
        UBYTE *source = &(module->binaryFragmentTable[ dataPtr ]);

        switch( sizeLength )
        {
        case 1:
            source = bdomRead8( source, &sourceLen8 );
            break;
        case 2:
            source = bdomRead16( source, &sourceLen16 );
            break;
        default:
            return rc;
        }
        sourceLen = (ULONG)sourceLen8 + (ULONG)sourceLen16;
        if ( sourceLen <= *bufferMaxLen )
        {
            *bufferMaxLen = sourceLen;
            memcpy( buffer, source, (int)sourceLen );
            rc = OK;
        }
        else
        {
            /* Return the Required Length,
               So that Next call will result into success. */
            *bufferMaxLen = sourceLen;
            rc = ERR_DOM_STRING_TOO_BIG;
        }
    }

	IENG_EXIT_DBG((" bdomSetReturnBinary "));

	return rc;
}

/**
 * This routine is used to set a string constant into a sized return buffer.
 *
 * @param   source      Original string to copy.
 * @param   dest        Destination for copy.
 * @param   maxlen      Pointer to ULONG which on entry is the maximum length of 'buffer' and on exit, the number of bytes copied.
 *
 * @return  OK/ERROR/STRING_TOO_BIG
 */
static
STATUS bdomSetReturnString( const UBYTE *source, UBYTE *dest, ULONG *maxLen )
{
    STATUS rc = ERROR;

	IENG_ENTRY_DBG((" bdomSetReturnString "));

    if ( source != NULL && dest != NULL && maxLen != NULL )
    {
        ULONG sourceLen = strlen( (const char *)source);

        if ( sourceLen <= *maxLen )
        {
            strcpy( (char *)dest, (const char *)source );
            *maxLen = sourceLen;
            rc = OK;
        }
        else
        {
            /* Return the Required Length,
               So that Next call will result into success. */
            *maxLen = sourceLen;
            rc = ERR_DOM_STRING_TOO_BIG;
        }
    }

	IENG_EXIT_DBG((" bdomSetReturnString "));

    return rc;
}

/**
 * <H1>DOCUMENT ME </H1>
 */
static
STATUS bdomElementTextData( DOM_CONTEXT *context, DOM_NODE *textNode, UBYTE *buffer, ULONG offset, ULONG requiredLength, ULONG bufferMaxLen, ULONG *actualLength )
{
    DOM_MODULE *module = NULL;
    STATUS rc = ERROR;

	IENG_ENTRY_DBG((" bdomElementTextData "));

	rc = bdomGetModule( context, textNode->moduleId, &module );
    if ( ( rc == OK ) && ( module != NULL ) )
    {
        /* Okay, the 'name' is the string pointed to by the name field of
           the element type, indexed by the nodes element type field <phew> */
        UBYTE *ptr = bdomElementTableEntry( module, textNode->elementId );

        USHORT elementType;
        USHORT stringId;
        UBYTE *string;
        bdomRead16( ptr, &elementType );

        rc = ERROR;

        switch (elementType)
        {
        case CDATA_ELEMENT_TYPE:
            ptr = bdomSkip16( ptr );        /* Skip 3 fields, gets us to the text_ptr */
            ptr = bdomSkip16( ptr );
            ptr = bdomSkip16( ptr );
            ptr = bdomRead16( ptr, &stringId );
            string = module->stringTable + stringId;
            break;
        default:
            string = NULL;
            rc = ERR_DOM_INVALID_NODE_TYPE;
            break;
        }

        if ( string )
        {
            ULONG   stringlength = strlen( (const char *)string );

            if ( actualLength != NULL )
            {
                *actualLength   =   stringlength - offset;
            }

            if ( buffer != NULL )
            {
                stringlength-=offset;
                if ( stringlength > 0 )
                {
                    if ( requiredLength == 0 )
                    {
                        requiredLength = stringlength;
                    }
                    if ( requiredLength <= bufferMaxLen )
                    {
                        string+=offset;
                        strncpy( (char *)buffer, (const char *)string, (unsigned int)requiredLength );
                        buffer[ requiredLength ] = '\0';
                        rc = OK;
                    } else {
                        rc = ERR_DOM_STRING_TOO_BIG;
                    }
                } else {
                    *buffer = '\0';
                    rc = OK;
                }
            } else {
                rc = OK;
            }
        }
    }

	IENG_EXIT_DBG((" bdomElementTextData "));

    return rc;
}

/* ****************************************************************************

  The "Locking" internals :

**************************************************************************** */

/**
 * Mark the DOM context as 'locked'. This causes incoming module updates to be
 * queued until the next unlock.
 *
 * @param   context     A valid DOM context to lock.
 * @return  An NDS Core STATUS code.
 */
static
STATUS bdomLock( DOM_CONTEXT *context )
{
    context->bLocked = TRUE;
    return OK;
}

/**
 * Release a DOM context's lock. Any pending module updates can now be applied.
 *
 * @param   context     A valid DOM context to lock.
 * @return  An NDS Core STATUS code.
 */
static
STATUS bdomUnlock( DOM_CONTEXT *context )
{
    context->bLocked = FALSE;
    return OK;
}

/**
 * Check the lock state of a DOM Context.
 *
 * @param   context     A valid DOM context to lock.
 * @return  TRUE if the context is locked.
 */
static
BOOLEAN bdomIsLocked( DOM_CONTEXT *context )
{
    return context->bLocked;
}

/* ****************************************************************************

  "Internal" API : The stuff that's called from iEngine or wherever

**************************************************************************** */

/**
 * This call is invoked by the iEngine when it has received a data file requested
 * by the DOM engine.
 *
 * @param   payload     object payload
 *
 * @return  OK - The data object was for a registered module in a context and has been accepted.<BR>
 *          ERROR - The BDOM engine has no record of having requested the incoming file.
 */
STATUS bdomDataReceived( PL_OFS_OBJECT_ACQUIRED *payload )
{
    STATUS rc = ERROR;
    DOM_MODULE *module = NULL;

	IENG_ENTRY_DBG((" bdomDataReceived "));

    BDOM_START_SECTION();

    IENG_DBG(("bdomDataReceived -> dataReceived: incoming data object is %08X", payload->object_tag ));

    module = bdomFindModuleForDataObject( payload->object_tag );

    if ( module != NULL )
    {

        if ( module->data == NULL )
        {
            /* There is no data for this module, so it must be an initial load
               operation, apply now and send DATA_READY trigger if this is the
               last pending load for the module's context */

            IENG_DBG(("bdomDataReceived -> dataReceived: Target module has no data, applying" ));

            rc = bdomApplyModuleData( module, payload->obj_ptr, payload->object_size );

            if ( ( module->context->loadingCount == 0 ) && ( rc == OK ) )
            {
                bdomSendDomDataReady( module->context );
            }
        } else {
            /* Since there is already a data pointer, this must be a new version
               of the data module. */

            IENG_DBG(("bdomDataReceived -> dataReceived: It's an updated module "));

            if ( bdomIsLocked( module->context ) )
            {
                /* Since the engine is locked by the API, I cannot complete the
                   update now, I'll simply flag the update and APIDomUnlock() can
                   complete the operation later */

                IENG_DBG(("bdomDataReceived -> dataReceived: Engine is locked, deferring update"));

                module->updatePending = TRUE;
                if ( module->context->loadingCount > 0 )
                {
                    module->context->loadingCount--;
                }
                module->dataObject = 0;

                IENG_DBG(("bdomDataReceived -> calling OFSClose on tag = 0x%x ", payload->object_tag));

                OFSClose( payload->object_tag );
                /*if ( module->updateTag != 0 )
                {
                    OFSRequestStopMonitoringObject( module->updateTag );
                    module->updateTag = 0;
                }*/

            } else {
                /* The engine is unlocked, so I can copy the data and send the
                   top level changed message, either DOCUMENT or CONTENT depending
                   on the module Id. */

                IENG_DBG(("bdomDataReceived -> dataReceived: Engine Idle, Applying updated Module"));

                rc = bdomApplyModuleData( module, payload->obj_ptr, payload->object_size );
                if ( ( module == module->context->rootModule ) && ( rc == OK ) )
                {
					IENG_DBG(("bdomDataReceived -> calling bdomSendDomDocumentChanged for DOCUMENT update "));

                    /* The index changed so it's a DOCUMENT update */
                    bdomSendDomDocumentChanged( module->context );
                } else {

					IENG_DBG(("bdomDataReceived -> calling bdomSendDomDocumentChanged for CONTEXT update "));

                    /* A data module changed so it's a CONTEXT update */
                    bdomSendDomContentChanged( module->context );
                }
            }
        }
    } else {

        IENG_DBG(("bdomDataReceived -> dataReceived: Unexpected Module - discarding"));
        IENG_DBG(("bdomDataReceived -> calling OFSClose on tag = 0x%x ", payload->object_tag));

        OFSClose( payload->object_tag );
    }
    BDOM_END_SECTION();

	IENG_EXIT_DBG((" bdomDataReceived "));

    return rc;
}

/**
 * This call is invoked by the iEngine when an object update notification comes in.
 *
 * @param   payload     object payload
 * @return  OK - A suitable event has been sent to the BDOM Client <BR>
 *          ERROR - The BDOM engine has no record of having requested the file anyway.
 */
STATUS bdomDataUpdate( PL_OFS_MONITORED_OBJECT_UPDATED *payload)
{
    DOM_CONTEXT     *context    =   NULL;
    DOM_MODULE      *module     =   NULL;
    DOM_MODULE      *found      =   NULL;

	IENG_ENTRY_DBG((" bdomDataUpdate "));

    BDOM_START_SECTION();

    context = fContextList;
    while ( ( context != NULL ) && ( found == NULL ) )
    {
        module = context->moduleList;
        while ( ( module != NULL ) && ( found == NULL ) )
        {
            if ( module->updateTag == payload->tag )
            {
                found = module;
                break;
            }
            module = module->next;
        }
        context = context->next;
    }

    IENG_DBG(("bdomDataUpdate -> Update Notification"));

    if ( found != NULL )
    {
        /*if ( found->updateTag != 0 )
        {
            OFSRequestStopMonitoringObject(found->updateTag);
            found->updateTag = 0;
        }*/
        if ( found->updatePending == FALSE )
        {
            if ( bdomIsLocked( found->context ) )
            {
                IENG_DBG(("bdomDataUpdate -> update notification whilst locked - flag pending"));
                found->updatePending = TRUE;
            } else {
                IENG_DBG(("bdomDataUpdate -> Request new copy"));
                bdomStartAsyncLoad( found->context, found );
            }
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" bdomDataUpdate "));

    return OK;
}

/**
 * This call is invoked by the iEngine when a data file request from
 * the DOM engine fails.
 *
 * @param   payload     object payload
 *
 * @return  OK - A suitable event has been sent to the BDOM Client <BR>
 *          ERROR - The BDOM engine has no record of having requested the file anyway.
 */
STATUS bdomDataFail( PL_OFS_OBJECT_NOT_ACQUIRED *payload )
{
    STATUS rc = ERROR;
    DOM_MODULE *module = NULL;

	IENG_ENTRY_DBG((" bdomDataFail "));

    BDOM_START_SECTION();

    module = bdomFindModuleForDataObject( payload->object_tag );

    if ( module != NULL )
    {
        IENG_DBG(("bdomDataFail -> dataFail: incoming data object is 0x%x", payload->object_tag ));

        if ( module->context->loadingCount > 0 )
        {
            module->context->loadingCount--;
        }

        IENG_DBG(("bdomDataFail -> calling OFSClose for tobject_tag = 0x%x", payload->object_tag ));

        OFSClose( payload->object_tag );

        module->dataObject = 0;

        if ( module->updateTag != 0 )
        {
            IENG_DBG(("bdomDataFail -> calling OFSRequestStopMonitoringObject for updateTag = 0x%x", module->updateTag ));

            OFSRequestStopMonitoringObject( module->updateTag );
            module->updateTag = 0;
        }

        bdomSendDomDataNotFound( module->context );
        rc = OK;
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" bdomDataFail "));

    return rc;
}

/* ****************************************************************************

  Pending update Handling

**************************************************************************** */

/**
 * This function is called from the engine during an APIUnlock(), it will apply any
 * pending module updates.
 *
 * @param   context     DOM Context to operate on.
 * return   Nothing.
 */
static
void bdomPerformPendingUpdates( DOM_CONTEXT *context )
{
    DOM_MODULE      *module     =   NULL;

	IENG_ENTRY_DBG((" bdomPerformPendingUpdates "));

    module = context->moduleList;
    while ( module != NULL )
    {
        if ( module->updatePending == TRUE )
        {
            IENG_DBG(("bdomPerformPendingUpdates -> pending update, start loading, context = 0x%x, module = 0x%x ",
						module->context, module));

            module->updatePending = FALSE;
            bdomStartAsyncLoad( module->context, module );
        }
        module = module->next;
    }

	IENG_EXIT_DBG((" bdomPerformPendingUpdates "));

}

/* ****************************************************************************

  A P I   r o u t i n e s :   D O M   C o n t e x t   e t c .

**************************************************************************** */

/**
 * Set the lock on this BDOM context against changes to the engines active
 * data space. All queries issued after this lock will return consistant
 * data.
 *
 * @param   context     A DOM Context Pointer.
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid.
 */
STATUS APIDomLock( DOM_CONTEXT *context )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomLock "));

    BDOM_START_SECTION();

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = bdomLock( context );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomLock "));

    return rc;
}

/**
 * Remove the lock on this BDOM context. Any updated modules which are pending
 * will be copied into the engine data space for access. If any active data
 * modules are modified the EV_DOM_CONTENT_CHANGED event will be sent back to
 * the application. Should the index module change and indicate a modification
 * to the overall format of the document, the EV_DOM_DOCUMENT_CHANGED event
 * will be sent.
 *
 * @param   context     A DOM Context Pointer.
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid.
 */
STATUS APIDomUnlock( DOM_CONTEXT *context )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomUnlock "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = bdomUnlock( context );
        bdomPerformPendingUpdates( context );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomUnlock "));

    return rc;
}

/**
 * Check that the given DOM_CONTEXT pointer is still valid.
 *
 * @param   context     Potential DOM_CONTEXT pointer to validate.
 * @param   result      Pointer to BOOLEAN return result. TRUE if the given pointer is valid.
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomValidateContext( DOM_CONTEXT *context, BOOLEAN *result )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomValidateContext "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( result!=NULL )
        {
            *result = bdomVerifyContext( context );
            rc = OK;
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomValidateContext "));

    return rc;
}

/**
 * Creates a new DOM context for accessing compiled XML data.
 *
 * @param   context     Pointer to a DOM context pointer for returning the
 *                      context if created.
 *
 * @return  OK - Operation completed. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNew( DOM_CONTEXT **context )
{
    STATUS rc = ILLEGAL_PARAMETER;
    DOM_CONTEXT *newContext = NULL;

	IENG_ENTRY_DBG((" APIDomNew "));

    BDOM_START_SECTION();

    if ( context!= NULL )
    {
        rc = ERROR;
        newContext = bdomCreateContext();
        if ( newContext != NULL )
        {
            *context = newContext;
            rc = OK;
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNew "));

    return rc;
}

/**
 * Closes a DOM context currently being used to access compiled XML data. This
 * will cause all DOM data that was loaded for this context to be unloaded.
 *
 * @param   context     Pointer to the DOM context to close.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomUnload( DOM_CONTEXT *context )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomUnload "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = ERROR;
        if ( bdomDestroyContext( context ) )
        {
            rc = OK;
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomUnload "));

    return rc;
}

/**
 * Loads the index module of the compiled XML data tree from the specified URL.
 *
 * @param   context     Pointer to the DOM context to use.
 * @param   srcURL      Base URL of the compiled XML data tree.
 *
 * @return  OK - Operation completed. The module information required to complete
 *               this operation has not yet been loaded. Try again after the next
 *               EV_DATA_READY trigger. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomLoad( DOM_CONTEXT *context, const UBYTE *srcURL )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomLoad "));

    BDOM_START_SECTION();

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( srcURL !=NULL )
        {
            rc = bdomCreateModule( context, bDOMNULL, srcURL, NULL );
            if ( rc == ERR_DOM_DATA_NOT_AVAILABLE )
            {
                rc = OK;
            }
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomLoad "));

    return rc;
}

/**
 * Query the loading status of a DOM context. This is used to check that all load
 * requests have completed.
 * <BR>
 * A change in state of this value from DOM_LOAD_STATUS_LOADING to DOM_LOAD_STATUS_COMPLETED
 * will cause the DOM_DATA_READY event to bve sent.
 *
 * @param   context     Pointer to the DOM context to query.
 * @param   status      Pointer to a DOM_LOAD_STATUS field which will on successful
 *                      return be either DOM_LOAD_STATUS_LOADING (operations pending)
 *                      or DOM_LOAD_STATUS_COMPLETE.
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomGetLoadStatus( DOM_CONTEXT *context, DOM_LOAD_STATUS *status )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomGetLoadStatus "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( status !=NULL )
        {
            *status = context->loadingCount > 0 ? DOM_LOAD_STATUS_LOADING : DOM_LOAD_STATUS_COMPLETED;
            rc = OK;
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomGetLoadStatus "));

    return rc;
}

/**
 * Flush this DOM context. Removes any module with a zero reference count. If the
 * module is currently being loaded from the OFS the load is effectively cancelled.
 *
 * @param   context     DOM Context to perform flush operation on.
 * @return  OK - operation complete <BR> ERR_DOM_BAD_CONTEXT, a bad DOM context.
 */
STATUS APIDomFlush( DOM_CONTEXT *context )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomFlush "));

    BDOM_START_SECTION();

	IENG_DBG(("APIDomFlush -> Flush operation initiated "));

    if ( bdomVerifyContext( context ) )
    {
        DOM_MODULE  *module = context->moduleList;
        DOM_MODULE  *next = NULL;

        while ( module != NULL )
        {
            next = module->next;
            if ( module != context->rootModule )    /* leave the Index alone(!) */
            {
                if ( module->refCount == 0 )        /* No references, destroy it */
                {
                    	IENG_DBG(("APIDomFlush -> Destroying module %d for document %s", module->id, module->context->moduleRootName ));

                    if ( module->dataObject != 0 )
                    {
                        	IENG_DBG(("APIDomFlush -> drop load count"));

                        /* This code is now moved to  bdomDestroyModule as it the common place for cleanup.
                        if ( module->context->loadingCount > 0 )
                        {
                             module->context->loadingCount--;
                        }
                        */
                    }
                    bdomDestroyModule( module );
                } else {
                    /* Module has references, but we want to cancel any new loading */
                    if ( module->dataObject != 0 )
                    {
                        IENG_DBG(("APIDomFlush -> calling OFSClose for dataObject = 0x%x", module->dataObject));

                        OFSClose( module->dataObject );
                        module->dataObject = 0;
                        if ( module->context->loadingCount > 0 )
                        {
                            module->context->loadingCount--;
                        }
                    }
                }
            }
            module = next;
        }

        rc = OK;
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomFlush "));

    return rc;
}

/* ****************************************************************************

  A P I   r o u t i n e s :   NODES

**************************************************************************** */

/**
 * Get the node which is the root element within the tree i.e, the document
 * node object.
 *
 * @param   context     A DOM context to query.
 * @param   docElement  Pointer to a node pointer to receive the document element.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomDocumentElement( DOM_CONTEXT *context, DOM_NODE **docElement )
{
    DOM_NODE *newElement = NULL;
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomDocumentElement "));

    BDOM_START_SECTION();

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( docElement!=NULL )
        {
            rc = bdomCreateNode( context, 0, 0, &newElement, FALSE );
            if ( rc == OK )
            {
                *docElement = newElement;
                bdomSetNodeType( context, newElement );
            }
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomDocumentElement "));

    return rc;
}

/**
 * Get the name of a particular node in the document tree.
 * <BR>
 * This function can be executed on ELEMENT, CHARDATA and ATTRIBUTE nodes only.
 *
 * @param   context     DOM context which owns the NODE to query.
 * @param   node        DOM Node to query the name for.
 * @param   buffer      Pointer to buffer in which to store the name string.
 * @param   bufferMaxLen    Pointer to ULONG which on entry is the maximum length of 'buffer' and on exit, the number of bytes copied.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_STRING_TOO_BIG - The resulting string would not fit in the supplied buffer. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNodeName( DOM_CONTEXT *context, DOM_NODE *node, UBYTE *buffer, ULONG *bufferMaxLen )
{
    DOM_MODULE *module = NULL;
    STATUS rc = ILLEGAL_PARAMETER;

	IENG_ENTRY_DBG((" APIDomNodeName "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        if ( ( node != NULL ) && ( buffer != NULL ) && ( bufferMaxLen != NULL ) )
        {
            rc = bdomGetModule( context, node->moduleId, &module );
            if ( rc == OK )
            {
                DOM_NODE_TYPE   type;

                rc = DomNodeType( context, node, &type );

                if ( rc == OK )
                {
                    switch( type )
                    {
                    case DOM_ELEMENT_NODE:
                    case DOM_CHARDATA_NODE:
                        rc = DomElementTagName( context, node, buffer, bufferMaxLen );
                        break;
                    case DOM_ATTRIBUTE_NODE:
                        rc = DomAttributeName( context, node, buffer, bufferMaxLen );
                        break;
                    case DOM_DOCUMENT_NODE:
                    case DOM_INVALID_NODE:
                    default:
						IENG_DBG(("APIDomNodeName -> type = %d, rc = ERR_DOM_INVALID_NODE_TYPE ",type));
                        rc = ERR_DOM_INVALID_NODE_TYPE;
                        break;
                    }
                }
            }
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNodeName "));

    return rc;
}

/**
 * Get the value of a particular leaf-node in the document tree.
 * <BR>
 * This function can be executed on CHARDATA and ATTRIBUTE nodes only.
 *
 * @param   context     DOM context which owns the NODE to query.
 * @param   node        DOM Node to query the value for.
 * @param   buffer      Pointer to buffer in which to store the value string.
 * @param   bufferMaxLen    Pointer to ULONG which on entry is the maximum length of 'buffer' and on exit, the number of bytes copied.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_STRING_TOO_BIG - The resulting string would not fit in the supplied buffer. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNodeValue( DOM_CONTEXT *context, DOM_NODE *node, UBYTE *buffer, ULONG *bufferMaxLen )
{
    DOM_MODULE *module = NULL;
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomNodeValue "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = bdomGetModule( context, node->moduleId, &module );
        if ( rc == OK )
        {
            DOM_NODE_TYPE   type;

            rc = DomNodeType( context, node, &type );

            if ( rc == OK )
            {
                switch( type )
                {
                    case DOM_CHARDATA_NODE:
                        rc = DomTextData( context, node, buffer, bufferMaxLen );
                        break;
                    case DOM_ATTRIBUTE_NODE:
                        rc = DomAttributeValue( context, node, buffer, bufferMaxLen );
                        break;
                    case DOM_ELEMENT_NODE:
                    case DOM_DOCUMENT_NODE:
                    case DOM_INVALID_NODE:
                    default:
						IENG_DBG(("APIDomNodeValue -> type = %d, rc = ERR_DOM_INVALID_NODE_TYPE ",type));
                        rc = ERR_DOM_INVALID_NODE_TYPE;
                        break;
                }
            }
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNodeValue "));

    return rc;
}

/**
 * Query the type of a given node structure.
 *
 * @param   context     A valid DOM_CONTEXT pointer.
 * @param   node        Node to query type for.
 * @param   type        Pointer to return result.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNodeType( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE_TYPE *type )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomNodeType "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomNodeType( context, node, type );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNodeType "));

    return rc;
}

/**
 * Gets the parent of a particular Node within the document tree. If no parent
 * exists for the Node the returned reference will be NULL.
 * <BR>
 * This function can be executed on ELEMENT and CHARDATA nodes only.
 * According to the JDOM specification ATTRIBUTE nodes do not have a parent.
 *
 * @param   context     DOM Context which owns the node to query from.
 * @param   node        The original node to find the parent for.
 * @param   parent      A pointer to a DOM_NODE pointer which will on success return
 *                      the parent DOM_NODE.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNodeParent( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **parent )
{
    DOM_MODULE *module = NULL;
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomNodeParent "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = bdomGetModule( context, node->moduleId, &module );
        if ( ( rc == OK ) && ( module != NULL ) )
        {
            DOM_NODE_TYPE   type;
            rc = DomNodeType( context, node, &type );
            if ( rc == OK )
            {
                switch( type )
                {
                case DOM_CHARDATA_NODE:
                case DOM_ELEMENT_NODE:
                    {
                        UBYTE *ptr = bdomElementTableEntry( module, node->elementId );
                        USHORT parentId;
                        ptr = bdomSkip16( ptr );
                        bdomRead16( ptr, &parentId );
                        if ( parentId != bDOMNULL )
                        {
                            rc = bdomCreateNode( context, node->moduleId, (DOM_ID)parentId, parent, FALSE );
                            if ( rc == OK )
                            {
                                bdomSetNodeType( context, *parent );
                            }
                        } else {
                            *parent = NULL;
                            rc = OK;
                        }
                    }
                    break;
                case DOM_ATTRIBUTE_NODE:
                case DOM_DOCUMENT_NODE:
                case DOM_INVALID_NODE:
                default:
					IENG_DBG(("APIDomNodeParent -> type = %d, rc = ERR_DOM_INVALID_NODE_TYPE ",type));
                    rc = ERR_DOM_INVALID_NODE_TYPE;
                    break;
                }
            }
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNodeParent "));

    return rc;
}

/**
 * Gets the first child of a particular Node within the document tree. If no such
 * child exists for the Node the operation will complete and the returned node
 * reference will be NULL.
 * <BR>
 * This function can be executed on ELEMENT nodes only.
 *
 * @param   context     DOM Context which owns the node to query from.
 * @param   node        The original node to find the first child for.
 * @param   child       A pointer to a DOM_NODE pointer which will on success return
 *                      the first child DOM_NODE.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNodeFirstChild( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **child )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomNodeFirstChild "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomNodeFirstChild( context, node, child );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNodeFirstChild "));

    return rc;
}

/**
 * Gets the last child of a particular Node within the document tree. If no such
 * child exists for the Node the operation will complete and the returned node
 * reference will be NULL.
 * <BR>
 * This function can be executed on ELEMENT nodes only.
 *
 * @param   context     DOM Context which owns the node to query from.
 * @param   node        The original node to find the last child for.
 * @param   child       A pointer to a DOM_NODE pointer which will on success return
 *                      the last child DOM_NODE.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNodeLastChild( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **child )
{
    DOM_MODULE *module = NULL;
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomNodeLastChild "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = bdomGetModule( context, node->moduleId, &module );
        if ( ( rc == OK ) && ( module!= NULL ) )
        {
            DOM_NODE_TYPE   type;
            rc = DomNodeType( context, node, &type );
            if ( rc == OK )
            {
                switch( type )
                {
                case DOM_ELEMENT_NODE:
                    {
                        BOOLEAN hasKids = FALSE;
                        rc = DomNodeHasChildren( context, node, &hasKids );
                        if ( rc == OK )
                        {
                            if ( hasKids == FALSE )
                            {
                                *child = NULL;
                            } else {
                                DOM_NODELIST *kids = NULL;
                                rc = DomNodeChildren( context, node, &kids );
                                if ( rc == OK )
                                {
                                    ULONG length = 0;
                                    rc = DomNodeListLength( context, kids, &length );
                                    if ( rc == OK )
                                    {
                                        rc = DomNodeListItem( context, kids, length-1, child );
                                    } else {
                                        *child = NULL;
                                    }
                                    DomReleaseNodeList( context, kids );
                                }
                            }
                        }
                    }
                    break;
                case DOM_DOCUMENT_NODE:
                case DOM_CHARDATA_NODE:
                case DOM_ATTRIBUTE_NODE:
					IENG_DBG(("APIDomNodeLastChild -> type = %d, rc = ERR_DOM_INVALID_NODE_TYPE ",type));
					rc = ERR_DOM_INVALID_NODE_TYPE;
                    break;
                case DOM_INVALID_NODE:
                default:
                    break;
                }
            }
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNodeLastChild "));

    return rc;
}

/**
 * Gets the previous sibling of a particular Node within the document tree. If none
 * exists for the Node the operation will complete and the returned node
 * reference will be NULL.
 * <BR>
 * This function can currently be attempted on all node types.
 *
 * @param   context     DOM Context which owns the node to query from.
 * @param   node        The original node to start from.
 * @param   sibling     A pointer to a DOM_NODE pointer which will on success return
 *                      the sibling DOM_NODE.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNodePrevSibling( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **sibling )
{
    DOM_MODULE  *module;
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomNodePrevSibling "));

    BDOM_START_SECTION();

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( (node!=NULL)&&(sibling!=NULL) )
        {
            rc = bdomGetModule( context, node->moduleId, &module );
            if ( ( rc == OK ) && ( module!=NULL ) )
            {
                /* Got my own module, now get the parent */

                DOM_ID  currentElement = node->elementId;
                DOM_ID  firstChild;

                DOM_NODE    *parentNode;

                /* Get parent node Id */

                UBYTE *ptr = bdomElementTableEntry( module, node->elementId );
                USHORT parentId;
                ptr = bdomSkip16( ptr );
                bdomRead16( ptr, &parentId );

                if ( parentId != bDOMNULL )     /* I must have a parent to have any siblings */
                {
                    /* create parent node */

                    rc = bdomCreateNode( context, node->moduleId, (DOM_ID)parentId, &parentNode, FALSE );

                    if ( rc == OK )
                    {
                        /* Get first child */
                        USHORT lastDescendantId;
                        ptr = bdomElementTableEntry( module, parentNode->elementId );
                        ptr = bdomSkip16( ptr );
                        ptr = bdomSkip16( ptr );
                        bdomRead16( ptr, &lastDescendantId );
                        if ( lastDescendantId > parentNode->elementId )
                        {
                            DOM_NODE *tempNode;

                            /* The parent actually has children! */
                            firstChild = (DOM_ID)(parentNode->elementId + 1);

                            /* Okay, I have my elementID, my parents, and my first siblings,
                               So, keep decrementing my ID until I find a node with the same parent
                               or go below my first sibling. If a parent-match is found, that's my
                               sibling, otherwise I have none. */

                            *sibling = NULL;

                            currentElement--;
                            while ( currentElement >= firstChild )
                            {
                                rc = bdomCreateNode( context, node->moduleId, currentElement, &tempNode, FALSE );
                                if ( rc == OK )
                                {
                                    USHORT checkId;
                                    ptr = bdomElementTableEntry( module, tempNode->elementId );
                                    ptr = bdomSkip16( ptr );
                                    bdomRead16( ptr, &checkId);
                                    if ( checkId == parentId )
                                    {
                                        *sibling = tempNode;
                                        break;
                                    } else {
                                        DomReleaseNode( context, tempNode );
                                    }
                                }
                                currentElement--;
                            }

                        } else {
                            /* The parent has no children! I can't possibly be a sibling anyway :-( */
                            rc = ERROR;
                        }
                        DomReleaseNode( context, parentNode );
                    }
                } else {
                    /* No parent, no siblings */
                    *sibling = NULL;
                }
            }
        }
    }
    if ( ( rc == OK ) && ( sibling != NULL ) )
    {
        bdomSetNodeType( context, *sibling );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNodePrevSibling "));

    return rc;
}

/**
 * Gets the next sibling of a particular Node within the document tree. If none
 * exists for the Node the operation will complete and the returned node
 * reference will be NULL.
 * <BR>
 * This function can currently be attempted on all node types.
 *
 * @param   context     DOM Context which owns the node to query from.
 * @param   node        The original node to start from.
 * @param   sibling     A pointer to a DOM_NODE pointer which will on success return
 *                      the sibling DOM_NODE.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNodeNextSibling( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **sibling )
{
/*
  No Parent, no sibling. RETURN.
  Get the current LastDescendant Id, add 1
  if ( lastDescendantId+1 ) <= ( parent.lastDescendantId ) return it
  return null;
*/
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomNodeNextSibling "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomNodeNextSibling( context, node, sibling );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNodeNextSibling "));

    return rc;
}

/**
 * Determines whether a given Node within the tree has any children.
 * <BR>
 * This function can only be applied to ELEMENT nodes. Any other valid node type
 * will return FALSE.
 *
 * @param   context     A DOM context which owns the node to query.
 * @param   node        A DOM node to query.
 * @param   bHasChildren    Pointer to a return result. TRUE if the node has children.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNodeHasChildren( DOM_CONTEXT *context, DOM_NODE *node, BOOLEAN *bHasChildren )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomNodeHasChildren "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomNodeHasChildren( context, node, bHasChildren );
    }
    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNodeHasChildren "));

    return rc;
}

/**
 * Free a DOM_NODE object reference which is no longer required.
 *
 * @param   context     DOM Context which owns the object to release.
 * @param   node        DOM Node to release.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomReleaseNode( DOM_CONTEXT *context, DOM_NODE *node )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomReleaseNode "));

    BDOM_START_SECTION();

    /* Validate the Node & the context */
    if(ValidateNode(node))
    {
        if ( bdomVerifyContext( context ) )
        {
            rc = DomReleaseNode( context, node );
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomReleaseNode "));

    return rc;
}

/**
 * Get the children of a particular node in the document tree. If there are no
 * children an empty node list will be returned.
 * <BR>
 * This function can only be applied to ELEMENT nodes with any meaning. All other
 * valid node types will return an empty list since they cannot have children.
 *
 * @param   context     DOM Context which owns the node to query from.
 * @param   node        The original node to find the children for.
 * @param   children    A pointer to a nodelist pointer which will on success interate
 *                      all the children of the original node.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNodeChildren( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODELIST **children )
{
    STATUS rc = ILLEGAL_PARAMETER;

	IENG_ENTRY_DBG((" APIDomNodeChildren "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomNodeChildren( context, node, children );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNodeChildren "));

    return rc;
}

/**
 * Generate a named node map which contains a list of all (if any) attributes associated with
 * an element node.
 * <BR>
 * This function can only be applied to ELEMENT nodes.
 * Any other valid node type will return NULL. (JDOM specification)
 *
 * @param   context     A valid dom context pointer.
 * @param   node        An element node to query attributes for.
 * @param   attributes  Pointer to return result which will receive a named-node-map.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNodeAttributes( DOM_CONTEXT *context, DOM_NODE *node, DOM_NAMEDNODEMAP **attributes )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomNodeAttributes "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomNodeAttributes( context, node, attributes );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNodeAttributes "));

    return rc;
}

/* ****************************************************************************

  A P I   r o u t i n e s :   MISC QUERY

**************************************************************************** */

/**
 * Gets a single node element within the document tree whose ID matches a given ID
 * string. If no match is found then OK is returned but the node reference is NULL.
 *
 * @param   context     A DOM context pointer.
 * @param   tagId       String representing the ID to search for.
 * @param   node        Pointer to return result.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomGetElementByID( DOM_CONTEXT *context, const UBYTE *tagId, DOM_NODE **node )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomGetElementByID "));

    BDOM_START_SECTION();

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( (tagId != NULL) && (node != NULL) )
        {
            rc = ERROR;
            if ( context->rootModule != NULL )
            {
                UBYTE   *ptr        =   context->rootModule->idIndexTable;
                ULONG   count       =   context->rootModule->idIndexTableCount;
                ULONG   i           =   0;
                USHORT  stringId    =   0;
                USHORT  targetModule=   0;
                USHORT  targetElement=  0;
                for ( i = 0; i < count; i ++ )
                {
                    UBYTE   *stringPtr;
                    ptr = bdomRead16( ptr, &stringId );
                    ptr = bdomRead16( ptr, &targetModule );
                    ptr = bdomRead16( ptr, &targetElement );
                    stringPtr   =   &(context->rootModule->stringTable[ stringId ]);
                    if (!strcmp( (char *)stringPtr, (const char *)tagId ) )
                    {
                        break;
                    }
                }

                if ( i != count )
                {
                    /* Found record at offset 'i' */
                    rc = bdomCreateNode( context, targetModule, targetElement, node, FALSE );
                    if ( rc == OK )
                    {
                        rc = bdomSetNodeType( context, *node );
                    }
                } else {
                    /* ID Entry not present */
                    *node = NULL;
                    rc = OK;
                }
            }
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomGetElementByID "));

    return rc;
}

/**
 * Gets a NodeList of all elements with a given tag name in the order in which they are
 * encountered in a pre-order traversal of the Document Tree( from the index ). If no such
 * elements can be found then an empty node list is returned.
 *
 * @param   context     A valid DOM context.
 * @param   tagName     A string representing the Tag name to look up.
 * @param   nodeList    Pointer to the returned nodelist result.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomGetElementsByTagName( DOM_CONTEXT *context, const UBYTE *tagName, DOM_NODELIST **nodeList )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomGetElementsByTagName "));

    BDOM_START_SECTION();

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( (tagName != NULL) && (nodeList != NULL) )
        {
            rc = ERROR;
            if ( context->rootModule != NULL )
            {
                *nodeList = bdomCreateNodeList( context );
                if ( *nodeList != NULL )
                {
                    /* Well, we should have all we need to scan now */
                    UBYTE   *ptr        =   context->rootModule->elementTypesTable;
                    ULONG   count       =   context->rootModule->elementTypesTableCount;
                    ULONG   i           =   0;
                    USHORT  stringId    =   0;
                    USHORT  indexPtr    =   0;
                    USHORT  indexLen    =   0;
                    for ( i = 0; i < count; i ++ )
                    {
                        UBYTE   *stringPtr;
                        ptr = bdomRead16( ptr, &stringId );
                        ptr = bdomRead16( ptr, &indexPtr );
                        ptr = bdomRead16( ptr, &indexLen );
                        stringPtr   =   &(context->rootModule->stringTable[ stringId ]);
                        if (!strcmp( (char *)stringPtr, (const char *)tagName ) )
                        {
                            break;
                        }
                    }

                    if ( i != count )
                    {
                        USHORT  moduleId, elementId;
                        /* Found tag name in element types structure
                        indexPtr and IndexLen are now valid */

                        ptr     =   &(context->rootModule->typeIndexTable[ indexPtr * SIZEOF_TYPE_INDEX_TABLE_ENTRY ]);

                        /* From PTR we have indexLEN entries which I now need to put into a nodelist */

                        for ( i = 0; i < indexLen; i ++ )
                        {
                            ptr = bdomRead16( ptr, &moduleId );
                            ptr = bdomRead16( ptr, &elementId );
                            rc = bdomAddToNodeList( *nodeList, moduleId, elementId );
                            if ( rc != OK ) break;
                        }

                    }
                }
                if ( rc != OK )
                {
                    bdomEmptyNodeList( *nodeList );
                    rc = OK;
                }
            }
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomGetElementsByTagName "));

    return rc;
}

/* ****************************************************************************

  A P I   r o u t i n e s :   Element Specific Query

**************************************************************************** */

/**
 * Get the tag name string for an element node. This method is the same as APIDomNodeName()
 * except it will fail for any node which is not an ELEMENT.
 * <BR>
 * This function should only be applied to ELEMENT nodes. If it is applied to a
 * CHARDATA node then a default string (preceeded by a hash'#' character) is returned,
 * just like Internet Explorer.
 *
 * @param   context         DOM context which owns the NODE to query.
 * @param   elementNode     DOM Node to query the name for.
 * @param   buffer          Pointer to buffer in which to store the name string.
 * @param   bufferMaxLen    Pointer to ULONG which on entry is the maximum length of 'buffer' and on exit, the number of bytes copied.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_STRING_TOO_BIG - The resulting string would not fit in the supplied buffer. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomElementTagName( DOM_CONTEXT *context, DOM_NODE *elementNode, UBYTE *buffer, ULONG *bufferMaxLen )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomElementTagName "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomElementTagName( context, elementNode, buffer, bufferMaxLen );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomElementTagName "));

    return rc;
}

/**
 * Retrieve an attribute node by name from a given element.
 * <BR>
 * This function can only be applied to ELEMENT nodes.
 *
 * @param   context         A DOM Context pointer.
 * @param   elementNode     Element reference which owns the attribute.
 * @param   attributeName   Name of attribute to search for.
 * @param   attributeNode   Pointer to return result.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomElementAttributeNode( DOM_CONTEXT *context, DOM_NODE *elementNode, UBYTE *attributeName, DOM_NODE **attributeNode )
{
    DOM_NAMEDNODEMAP    *nodeMap;
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomElementAttributeNode "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomNodeAttributes( context, elementNode, &nodeMap );
        if ( rc == OK )
        {
            rc = DomNamedNodeMapNamedItem( context, nodeMap, attributeName, attributeNode );
            DomReleaseNamedNodeMap( context, nodeMap );
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomElementAttributeNode "));

    return rc;
}

/**
 * Retrieve an attribute value by name for a particular element node within the tree.
 * <BR>
 * This function can only be applied to ELEMENT nodes.
 *
 * @param   context         A DOM context.
 * @param   elementNode     An element node reference which owns the attribute.
 * @param   attributeName   String representing the attribute name to query.
 * @param   buffer          Pointer to return result.
 * @param   bufferMaxLen    Pointer to ULONG which on entry is the maximum length of 'buffer' and on exit, the number of bytes copied.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_STRING_TOO_BIG - The resulting string would not fit in the supplied buffer. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomElementAttribute( DOM_CONTEXT *context, DOM_NODE *elementNode, UBYTE *attributeName, UBYTE *buffer, ULONG *bufferMaxLen )
{
    DOM_NODE    *node = NULL;
    DOM_NAMEDNODEMAP    *nodeMap;
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomElementAttribute "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomNodeAttributes( context, elementNode, &nodeMap );
        if ( rc == OK )
        {
            rc = DomNamedNodeMapNamedItem( context, nodeMap, attributeName, &node );
            if ( rc == OK )
            {
                rc = DomAttributeValue( context, node, buffer, bufferMaxLen );
                DomReleaseNode( context, node );
            }
            DomReleaseNamedNodeMap( context, nodeMap );
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomElementAttribute "));

    return rc;
}

/**
 * This functions is <B>NOT IMPLEMENTED YET</B>, it isn't even in the C API Specification.
 * @return  ILLEGAL_FEATURE - This API has not been implemented yet.
 */
STATUS APIDomElementGetElementsByTagName( DOM_CONTEXT *context, DOM_NODE *elementNode, const UBYTE *tagName, DOM_NODELIST **nodeList )
{
    context = context;
    elementNode = elementNode;
    tagName = tagName;
    nodeList = nodeList;
    return  ILLEGAL_FEATURE;
}

/* ****************************************************************************

  A P I   r o u t i n e s :   Attribute Query

**************************************************************************** */

/**
 * Get the name of a particular attribute Node in the tree.
 * <BR>
 * This function can only be applied to ATTRIBUTE nodes.
 *
 * @param   context         A DOM Context to operate on.
 * @param   attributeNode   An attribute node reference.
 * @param   buffer          Buffer for returned string.
 * @param   bufferMaxLen    Pointer to ULONG which on entry is the maximum length of 'buffer' and on exit, the number of bytes copied.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_STRING_TOO_BIG - The resulting string would not fit in the supplied buffer. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomAttributeName( DOM_CONTEXT *context, DOM_NODE *attributeNode, UBYTE *buffer, ULONG *bufferMaxLen )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomAttributeName "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomAttributeName( context, attributeNode, buffer, bufferMaxLen );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomAttributeName "));

    return rc;
}

/**
 * Get the value of a particular attribute Node in the tree.
 * <BR>
 * This function can only be applied to ATTRIBUTE nodes.
 *
 * @param   context         A DOM Context to operate on.
 * @param   attributeNode   An attribute node reference.
 * @param   buffer          Buffer for returned string.
 * @param   bufferMaxLen    Pointer to ULONG which on entry is the maximum length of 'buffer' and on exit, the number of bytes copied.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_STRING_TOO_BIG - The resulting string would not fit in the supplied buffer. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomAttributeValue( DOM_CONTEXT *context, DOM_NODE *attributeNode, UBYTE *buffer, ULONG *bufferMaxLen )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomAttributeValue "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomAttributeValue( context, attributeNode, buffer, bufferMaxLen );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomAttributeValue "));

	return rc;
}

/* ****************************************************************************

  A P I   r o u t i n e s :   Text Element Query

**************************************************************************** */

/**
 * Gets the text associated with a particular Text Node within the document tree.
 * <BR>
 * This function can only be applied to CHARDATA nodes.
 *
 * @param   context     Pointer to DOM context.
 * @param   textNode    Pointer to a dom text node.
 * @param   buffer      Destination buffer for text.
 * @param   bufferMaxLen    Pointer to ULONG which on entry is the maximum length of 'buffer' and on exit, the number of bytes copied.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_STRING_TOO_BIG - The resulting string would not fit in the supplied buffer. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomTextData( DOM_CONTEXT *context, DOM_NODE *textNode, UBYTE *buffer, ULONG *bufferMaxLen )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomTextData "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomTextData( context, textNode, buffer, bufferMaxLen );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomTextData "));

    return rc;
}

/**
 * Gets the length of text associated with a particular Text Node within the document tree.
 * <BR>
 * This function can only be applied to CHARDATA nodes.
 *
 * @param   context     Pointer to DOM context.
 * @param   textNode    Pointer to a dom text node.
 * @param   length      Pointer to return result.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_STRING_TOO_BIG - The resulting string would not fit in the supplied buffer. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomTextLength( DOM_CONTEXT *context, DOM_NODE *textNode, ULONG *length )
{
    DOM_NODE_TYPE   type;
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomTextLength "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomNodeType( context, textNode, &type );
        if ( rc == OK )
        {
            if ( type == DOM_CHARDATA_NODE )
            {
                rc = bdomElementTextData( context, textNode, NULL, 0, 0, 0, length );
            } else {
                rc = ERR_DOM_INVALID_NODE_TYPE;
            }
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomTextLength "));

    return rc;
}

/**
 * Gets a substring of the text associated with a text node within the document tree.
 * <BR>
 * This function can only be applied to CHARDATA nodes.
 *
 * @param   context         A DOM context pointer.
 * @param   textNode        A valid Node reference for a text object.
 * @param   offset          Offset of first character within name text.
 * @param   length          Number of characters in the substring to get.
 * @param   buffer          Buffer pointer for return result. The app programmer is
 *                          responsible for ensuring this buffer is large enough for
 *                          a string of 'length' characters.
 * @param   bufferMaxLen    Pointer to ULONG which on entry is the maximum length of 'buffer' and on exit, the number of bytes copied.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_STRING_TOO_BIG - The resulting string would not fit in the supplied buffer. <BR>
 *          ERR_DOM_INVALID_NODE_TYPE - The given source node cannot have this operation applied. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomTextDataSubstr( DOM_CONTEXT *context, DOM_NODE *textNode, ULONG offset, ULONG length, UBYTE *buffer, ULONG *bufferMaxLen )
{
    DOM_NODE_TYPE   type;
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomTextDataSubstr "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomNodeType( context, textNode, &type );
        if ( rc == OK )
        {
            if ( type == DOM_CHARDATA_NODE )
            {
                if ( length < *bufferMaxLen )
                {
                    ULONG actualLength = 0;
                    rc = bdomElementTextData( context, textNode, buffer, offset, length, length, &actualLength );
                    *bufferMaxLen = actualLength;
                } else {
                    rc = ERR_DOM_STRING_TOO_BIG;
                }
            } else {
                rc = ERR_DOM_INVALID_NODE_TYPE;
            }
        }
    }
    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomTextDataSubstr "));

    return rc;
}

/* ****************************************************************************

  A P I   r o u t i n e s :   NODELISTs

**************************************************************************** */

/**
 * Get the number of items present in the given node list.
 *
 * @param   context     Owner of the DOM NODELIST to query.
 * @param   nodeList    The nodelist structure to query.
 * @param   length      Pointer to return result.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed.
 */
STATUS APIDomNodeListLength( DOM_CONTEXT *context, DOM_NODELIST *nodeList, ULONG *length )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomNodeListLength "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomNodeListLength( context, nodeList, length );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNodeListLength "));

    return rc;
}

/**
 * Get the DOM_NODE at a specific index within the node list.
 *
 * @param   context     DOM Context which owns the node to query from.
 * @param   nodeList    The nodelist which holds the NODE required.
 * @param   index       Index into the nodelist of the required node object.
 * @param   item        Pointer to return result.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNodeListItem( DOM_CONTEXT *context, DOM_NODELIST *nodeList, ULONG list_index, DOM_NODE **item )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomNodeListItem "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomNodeListItem( context, nodeList, list_index, item );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNodeListItem "));

    return rc;
}

/**
 * Free a DOM_NODELIST object reference which is no longer required.
 *
 * @param   context     DOM Context which owns the object to release.
 * @param   nodeList    DOM NodeList to release.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed.
 */
STATUS APIDomReleaseNodeList( DOM_CONTEXT *context, DOM_NODELIST *nodeList )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomReleaseNodeList "));

    BDOM_START_SECTION();

    /* Validate the NamedList & the context */
    if(ValidateNodeList(nodeList))
    {
        if ( bdomVerifyContext( context ) )
        {
            rc = DomReleaseNodeList( context, nodeList );
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomReleaseNodeList "));

	return rc;
}

/* ****************************************************************************

  A P I   r o u t i n e s :   NAMED NODE MAPS

**************************************************************************** */

/**
 * Returns the number of items in a named node map.
 *
 * @param   context     Pointer to a dom context.
 * @param   nodeMap     Pointer to a named node map to query.
 * @param   length      Pointer to return result.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNamedNodeMapLength( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *nodeMap, ULONG *length )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomNamedNodeMapLength "));

    BDOM_START_SECTION();
    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( (nodeMap!=NULL) && (length!=NULL) )
        {
            *length = (ULONG)nodeMap->length;
            rc = OK;
        }
    }
    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNamedNodeMapLength "));

    return rc;
}

/**
 * Get an indexed entry from a named node map.
 *
 * @param   context     A DOM Context Pointer.
 * @param   nodeMap     Pointer to a valid node map.
 * @param   index       Offset of index to grab.
 * @param   item        Pointer to return result.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNamedNodeMapItem( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *nodeMap, ULONG item_index, DOM_NODE **item )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomNamedNodeMapItem "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomNamedNodeMapItem( context, nodeMap, item_index, item );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNamedNodeMapItem "));

    return rc;
}

/**
 * Get an attribute node from a named node map by name rather than by index. If the attribute
 * name is not recognized an empty object is returned.
 *
 * @param   context         A DOM Context pointer.
 * @param   nodeMap         Node map to query.
 * @param   name            Attribute name to search for.
 * @param   item            Pointer to return result.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERR_DOM_DATA_NOT_AVAILABLE - The module information required to complete
 *                                       this operation has not yet been loaded. Try again
 *                                       after the next EV_DATA_READY trigger. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomNamedNodeMapNamedItem( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *nodeMap, const UBYTE *name, DOM_NODE **item )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomNamedNodeMapNamedItem "));

    BDOM_START_SECTION();

    if ( bdomVerifyContext( context ) )
    {
        rc = DomNamedNodeMapNamedItem( context, nodeMap, name, item );
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomNamedNodeMapNamedItem "));

	return rc;
}

/**
 * Release a named node map object back to the engine.
 *
 * @param   context     A DOM context pointer.
 * @param   namedNodeMap    Object reference to release.
 *
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid. <BR>
 *          ILLEGAL_PARAMETER - A bad input parameter (probably a NULL) was passed. <BR>
 *          ERROR - An unknown error.
 */
STATUS APIDomReleaseNamedNodeMap( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *namedNodeMap )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" APIDomReleaseNamedNodeMap "));

    BDOM_START_SECTION();

    /* Validate the NamedNodeMap & the context */
    if(ValidateNamedNodeMap(namedNodeMap))
    {
        if ( bdomVerifyContext( context ) )
        {
            rc = DomReleaseNamedNodeMap( context, namedNodeMap );
        }
    }

    BDOM_END_SECTION();

	IENG_EXIT_DBG((" APIDomReleaseNamedNodeMap "));

    return rc;
}

/* ****************************************************************************

  A P I   r o u t i n e s :   LISTENERS

**************************************************************************** */

/**
 * <B>FUTURE EXTENSION</B>
 * @return  ILLEGAL_FEATURE - This API has not been implemented yet.
 */
STATUS APIDomNewEventListener( DOM_CONTEXT *context, void (*sendClientDOMEvent)(DOM_EVENT_LISTENER *, DOM_HANDLE), DOM_HANDLE clientHandle, DOM_EVENT_LISTENER **listener )
{
    context = context;
    sendClientDOMEvent = sendClientDOMEvent;
    clientHandle = clientHandle;
    listener = listener;
    return ILLEGAL_FEATURE;
}

/**
 * <B>FUTURE EXTENSION</B>
 * @return  ILLEGAL_FEATURE - This API has not been implemented yet.
 */
STATUS APIDomAddEventListener( DOM_CONTEXT *context, DOM_EVENT_LISTENER *listener, DOM_NODE *node, DOM_EVENT_TYPE eventType )
{
    context = context;
    listener = listener;
    node = node;
    eventType = eventType;
    return ILLEGAL_FEATURE;
}

/**
 * <B>FUTURE EXTENSION</B>
 * @return  ILLEGAL_FEATURE - This API has not been implemented yet.
 */
STATUS APIDomRemoveEventListener( DOM_CONTEXT *context, DOM_EVENT_LISTENER *listener )
{
    context = context;
    listener = listener;
    return ILLEGAL_FEATURE;
}

/**
 * <B>FUTURE EXTENSION</B>
 * @return  ILLEGAL_FEATURE - This API has not been implemented yet.
 */
STATUS APIDomReleaseEventListener( DOM_CONTEXT *context, DOM_EVENT_LISTENER *listener )
{
    context = context;
    listener = listener;
    return ILLEGAL_FEATURE;
}

/* ****************************************************************************

  A P I   r o u t i n e s :   UnOffical / Development

**************************************************************************** */

/**
 * Query the memory useage of a DOM Context.
 *
 * @param   context         A DOM Context Pointer. If NULL then all active
 *                          context's are used to calculate a combined useage.
 * @param   memInternals    Pointer to return result. Gets the amount of memory
 *                          used within this context for internal structures.
 * @param   memModules      Pointer to return result. Gets the amount of memory
 *                          used to store BDOM document modules.
 * @return  OK - Operation completed. <BR>
 *          ERR_DOM_BAD_CONTEXT - The given Dom context pointer was not valid.
 */
STATUS APIDomMemoryUsage( DOM_CONTEXT *context, ULONG *memInternals, ULONG *memModules )
{
    STATUS  rc = ERR_DOM_BAD_CONTEXT;
    BDOM_START_SECTION();

    rc = DomMemoryUsage( context, memInternals, memModules );

    BDOM_END_SECTION();
    return rc;
}

static STATUS DomNodeType( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE_TYPE *type )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" DomNodeType "));

    if ( bdomVerifyContext( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( (node!=NULL)&&(type!=NULL) )
        {
            rc = ERROR;
            if ( type != NULL )
            {
                *type = (DOM_NODE_TYPE)node->type;
                rc = OK;
            }
        }
    }

	IENG_EXIT_DBG((" DomNodeType "));

    return rc;
}

static STATUS DomNodeFirstChild( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **child )
{
    DOM_MODULE *module = NULL;
    STATUS rc;

	IENG_ENTRY_DBG((" DomNodeFirstChild "));

    rc = bdomGetModule( context, node->moduleId, &module );
    if ( ( rc == OK ) && ( module!=NULL ) )
    {
        DOM_NODE_TYPE   type;
        rc = DomNodeType( context, node, &type );
        if ( rc == OK )
        {
            switch( type )
            {
            case DOM_ELEMENT_NODE:
                {
                    UBYTE *ptr = bdomElementTableEntry( module, node->elementId );
                    USHORT lastDescendantId;
                    ptr = bdomSkip16( ptr );
                    ptr = bdomSkip16( ptr );
                    bdomRead16( ptr, &lastDescendantId );
                    /* If I have children then the first child is my index+1 */
                    if ( lastDescendantId > node->elementId )
                    {
                        rc = bdomCreateNode( context, node->moduleId, (DOM_ID)(node->elementId + 1), child, FALSE );
                        if ( rc == OK )
                        {
                            bdomSetNodeType( context, *child );
                        }
                    } else {
                        *child = NULL;
                        rc = OK;
                    }
                }
                break;
            case DOM_DOCUMENT_NODE:
            case DOM_CHARDATA_NODE:
            case DOM_ATTRIBUTE_NODE:
            case DOM_INVALID_NODE:
            default:
				IENG_DBG(("DomNodeFirstChild -> type = %d, rc = ERR_DOM_INVALID_NODE_TYPE ",type));
                rc = ERR_DOM_INVALID_NODE_TYPE;
                break;
            }
        }
    }

	IENG_EXIT_DBG((" DomNodeFirstChild "));

    return rc;
}

static STATUS DomNodeNextSibling( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **sibling )
{
    DOM_MODULE  *module;
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" DomNodeNextSibling "));

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( (node!=NULL) && (sibling!=NULL) )
        {
            rc = bdomGetModule( context, node->moduleId, &module );
            if ( rc == OK )
            {
                UBYTE *ptr = bdomElementTableEntry( module, node->elementId );
                DOM_ID  myLastDescendant;
                USHORT parentId;
                USHORT parentLastDescendant;
                ptr = bdomSkip16( ptr );
                ptr = bdomRead16( ptr, &parentId );
                bdomRead16( ptr, &myLastDescendant );
                myLastDescendant++;

                *sibling = NULL;        /* Assume no next sibling */

                if ( parentId != bDOMNULL )
                {
                    ptr = bdomElementTableEntry( module, parentId );
                    ptr = bdomSkip16( ptr );
                    ptr = bdomSkip16( ptr );
                    bdomRead16( ptr, &parentLastDescendant );
                    if ( myLastDescendant <= parentLastDescendant )
                    {
                        rc = bdomCreateNode( context, node->moduleId, myLastDescendant, sibling, FALSE );
                    }
                }
            }
        }
    }

    if ( ( rc == OK ) && ( sibling != NULL ) )
    {
        bdomSetNodeType( context, *sibling );
    }

	IENG_EXIT_DBG((" DomNodeNextSibling "));

    return rc;
}

static STATUS DomNodeHasChildren( DOM_CONTEXT *context, DOM_NODE *node, BOOLEAN *bHasChildren )
{
    DOM_MODULE *module = NULL;
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" DomNodeHasChildren "));

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( (node!=NULL) && (bHasChildren!=NULL) )
        {
            rc = bdomGetModule( context, node->moduleId, &module );
            if ( ( rc == OK ) && ( module!=NULL ) )
            {
                DOM_NODE_TYPE   type;
                rc = DomNodeType( context, node, &type );
                if ( rc == OK )
                {
                    switch( type )
                    {
                    case DOM_ELEMENT_NODE:
                        {
                            UBYTE *ptr = bdomElementTableEntry( module, node->elementId );
                            USHORT lastDescendantId;
                            ptr = bdomSkip16( ptr );
                            ptr = bdomSkip16( ptr );
                            bdomRead16( ptr, &lastDescendantId );
                            if ( lastDescendantId > node->elementId )
                            {
                                *bHasChildren = TRUE;
                            } else {
                                *bHasChildren = FALSE;
                            }
                        }
                        break;
                    case DOM_CHARDATA_NODE:
                    case DOM_ATTRIBUTE_NODE:
                    case DOM_INVALID_NODE:
                        *bHasChildren = FALSE;
                        rc = OK;
                        break;
                    case DOM_DOCUMENT_NODE:
                    default:
						IENG_DBG(("DomNodeHasChildren -> type = %d, rc = ERR_DOM_INVALID_NODE_TYPE ",type));
                        rc = ERR_DOM_INVALID_NODE_TYPE;
                        break;
                    }
                }
            }
        }
    }

	IENG_EXIT_DBG((" DomNodeHasChildren "));

    return rc;
}

static STATUS DomNodeChildren( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODELIST **children )
{
    STATUS rc = ILLEGAL_PARAMETER;
    DOM_NODELIST *list;
    BOOLEAN bKids = FALSE;

	IENG_ENTRY_DBG((" DomNodeChildren "));

    list = bdomCreateNodeList( context );

    if ( (node!=NULL) && (children!=NULL) )
    {
        rc = DomNodeHasChildren( context, node, &bKids );
        if ( ( rc == OK ) && ( bKids == TRUE ) )
        {
            DOM_NODE *child = NULL;
            rc = DomNodeFirstChild( context, node, &child );
            if ( ( rc == OK ) && ( child != NULL ) )
            {
                rc = bdomAddToNodeList( list, child->moduleId, child->elementId );
                if ( rc == OK )
                {
                    do
                    {
                        DOM_NODE *next = NULL;
                        rc = DomNodeNextSibling( context, child, &next );
                        DomReleaseNode( context, child );

                        if ( (rc == OK) && (next != NULL) )
                        {
                            rc = bdomAddToNodeList( list, next->moduleId, next->elementId );
                        }
                        child = next;
                    } while ( (rc == OK) && (child != NULL) );
                    DomReleaseNode( context, child );
                }
            }
        }

        if ( rc == OK )
        {
            *children = list;
        } else {
            bdomDestroyNodeList( context, list );
            *children = &bdomEmptyDOM_NODELIST;
            rc = OK;
        }
    }

	IENG_EXIT_DBG((" DomNodeChildren "));

    return rc;
}

static STATUS DomNodeAttributes( DOM_CONTEXT *context, DOM_NODE *node, DOM_NAMEDNODEMAP **attributes )
{
    DOM_MODULE *module = NULL;
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" DomNodeAttributes "));

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( (node!=NULL) && (attributes!=NULL) )
        {
            rc = bdomGetModule( context, node->moduleId, &module );
            if ( ( rc == OK ) && ( module!=NULL ) )
            {
                DOM_NODE_TYPE   type;

                *attributes = &bdomEmptyDOM_NAMEDNODEMAP;
                rc = DomNodeType( context, node, &type );

                if ( rc == OK )
                {
                    switch( type )
                    {
                    case DOM_ELEMENT_NODE:
                        rc = bdomCreateNamedNodeMap( context, attributes );
                        if ( rc == OK )
                        {
                            if ( *attributes == NULL )
                            {
                                rc = ERROR;
                            } else {
                                /* Fill in the named node map structure */
                                UBYTE *ptr = bdomElementTableEntry( module, node->elementId );
                                ptr = bdomSkip16( ptr );                                /* skip element type */
                                (*attributes)->moduleId = node->moduleId;               /* store parent element module id */
                                (*attributes)->elementId = node->elementId;             /* store owner element */
                                ptr = bdomSkip16( ptr );                                /* Skip parent element */
                                ptr = bdomSkip16( ptr );                                /* Skip last descendant Id */
                                ptr = bdomRead16( ptr, &((*attributes)->attributesPtr) );   /* store attributes pointer */
                                ptr = bdomRead16( ptr, &((*attributes)->length) );      /* number of attributes */
                                rc = OK;
                            }
                        }
                        break;
                    case DOM_CHARDATA_NODE:
                    case DOM_ATTRIBUTE_NODE:
                    case DOM_DOCUMENT_NODE:
                    case DOM_INVALID_NODE:
                    default:
						IENG_DBG(("DomNodeAttributes -> type = %d, rc = ERR_DOM_INVALID_NODE_TYPE ",type));
                        rc = ERR_DOM_INVALID_NODE_TYPE;
                        break;
                    }
                }
            }
        }
    }

	IENG_EXIT_DBG((" DomNodeAttributes "));

    return rc;
}

static STATUS DomElementTagName( DOM_CONTEXT *context, DOM_NODE *elementNode, UBYTE *buffer, ULONG *bufferMaxLen )
{
    DOM_NODE_TYPE   type;
    DOM_MODULE *module = NULL;
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" DomElementTagName "));

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( (elementNode != NULL) && (buffer != NULL) && ( bufferMaxLen != NULL ) )
        {
            rc = bdomGetModule( context, elementNode->moduleId, &module );

            if ( ( rc == OK ) && ( module!= NULL ) )
            {
                rc = DomNodeType( context, elementNode, &type );
                if ( rc == OK )
                {
                    if ( ( type == DOM_ELEMENT_NODE ) || ( type == DOM_CHARDATA_NODE ) )
                    {
                        /* Okay, the 'name' is the string pointed to by the name field of
                           the element type, indexed by the nodes element type field <phew> */
                        UBYTE *ptr = bdomElementTableEntry( module, elementNode->elementId );
                        USHORT elementType;
                        USHORT stringId;
                        UBYTE *string;
                        bdomRead16( ptr, &elementType );

                        rc = ERROR;

                        switch (elementType)
                        {
                        case CDATA_ELEMENT_TYPE:
                            string = (UBYTE *)"#cdata-section";
                            break;
                        case BOUNDARY_ELEMENT_TYPE:
                            string = (UBYTE *)"#boundary-element";
                            break;
                        default:
                            ptr = &(context->rootModule->elementTypesTable[ elementType * SIZEOF_ELEMENT_TYPE_TABLE_ENTRY ]);
                            bdomRead16( ptr, &stringId );
                            string = context->rootModule->stringTable + stringId;
                            break;
                        }

                        rc = bdomSetReturnString( string, buffer, bufferMaxLen );
                    } else {
						IENG_DBG(("DomElementTagName -> rc = ERR_DOM_INVALID_NODE_TYPE "));
                        rc = ERR_DOM_INVALID_NODE_TYPE;
                    }
                }
            }
        }
    }

	IENG_EXIT_DBG((" DomElementTagName "));

    return rc;
}

static STATUS DomAttributeName( DOM_CONTEXT *context, DOM_NODE *attributeNode, UBYTE *buffer, ULONG *bufferMaxLen )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" DomAttributeName "));

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( attributeNode != NULL && buffer != NULL && ( bufferMaxLen != NULL ) )
        {
            if ( attributeNode->type == DOM_ATTRIBUTE_NODE )
            {
                DOM_MODULE *module = NULL;
                rc = bdomGetModule( context, attributeNode->moduleId, &module );
                if ( ( rc == OK ) && ( module!=NULL ) )
                {
                    ULONG attributeOffset = attributeNode->namedNodeMapOffset;
                    UBYTE   *ptr = bdomAttributeTableEntry( module, attributeOffset );
                    USHORT  attributeType;

                    ptr = bdomSkip16( ptr );
                    ptr = bdomRead16( ptr, &attributeType );

                    if ( module->attributeTableIsExtended == TRUE )
                    {
                        attributeType&=0x07FFF;
                    }

                    ptr = &(context->rootModule->attributeTypeTable[ attributeType * SIZEOF_ATTRIBUTE_TYPE_TABLE_ENTRY ]);
                    ptr = bdomRead16( ptr, &attributeType );
                    ptr = &(context->rootModule->stringTable[ attributeType ] );

                    rc = bdomSetReturnString( ptr, buffer, bufferMaxLen );
                } else {
					IENG_DBG(("DomAttributeName -> rc = ERR_DOM_INVALID_NODE_TYPE "));
                    rc = ERR_DOM_DATA_NOT_AVAILABLE;
                }
            } else {
                rc = ERR_DOM_INVALID_NODE_TYPE;
            }
        }
    }

	IENG_EXIT_DBG((" DomAttributeName "));

    return rc;
}

static STATUS DomAttributeValue( DOM_CONTEXT *context, DOM_NODE *attributeNode, UBYTE *buffer, ULONG *bufferMaxLen )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" DomAttributeValue "));

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( (attributeNode != NULL) && (buffer != NULL) && ( bufferMaxLen != NULL) )
        {
            if ( attributeNode->type == DOM_ATTRIBUTE_NODE )
            {
                DOM_MODULE *module = NULL;
                rc = bdomGetModule( context, attributeNode->moduleId, &module );
                if ( ( rc == OK ) && ( module != NULL ) )
                {
                    ULONG attributeOffset = attributeNode->namedNodeMapOffset;
                    UBYTE   *ptr = bdomAttributeTableEntry( module, attributeOffset );
                    USHORT  attributeValuePtr;
                    USHORT  temp;
                    ptr = bdomRead16( ptr, &attributeValuePtr );

                    ptr = bdomRead16( ptr, &temp );
                    if ( temp & 0x08000 )
                    {
                        /* Is binary */
                        UBYTE   encoding;
                        ULONG   dataPtr;

                        ptr = bdomBinaryDataTableEntry( module, attributeValuePtr );
                        ptr = bdomRead8( ptr, &encoding );
                        ptr = bdomRead24( ptr, &dataPtr );
                        switch( encoding )
                        {
                        case 1:
                            rc = bdomSetReturnBinary( module, dataPtr, 1, buffer, bufferMaxLen );
                            break;
                        case 2:
                            rc = bdomSetReturnBinary( module, dataPtr, 2, buffer, bufferMaxLen );
                            break;
                        default:
							IENG_DBG(("DomAttributeValue -> rc = ERR_DOM_UNKNOWN_BINARY_ENCODING "));
                            rc = ERR_DOM_UNKNOWN_BINARY_ENCODING;
                            break;
                        }
                    } else {
                        /* is utf8 */
                        ptr = &(module->stringTable[ attributeValuePtr ] );
                        rc = bdomSetReturnString( ptr, buffer, bufferMaxLen );
                    }
                } else {
                    rc = ERR_DOM_DATA_NOT_AVAILABLE;
                }
            } else {
                rc = ERR_DOM_INVALID_NODE_TYPE;
            }
        }
    }

	IENG_EXIT_DBG((" DomAttributeValue "));

    return rc;
}

static STATUS DomTextData( DOM_CONTEXT *context, DOM_NODE *textNode, UBYTE *buffer, ULONG *bufferMaxLen )
{
    DOM_NODE_TYPE   type;
    STATUS rc;

	IENG_ENTRY_DBG((" DomTextData "));

    rc = DomNodeType( context, textNode, &type );
    if ( rc == OK )
    {
        if ( type == DOM_CHARDATA_NODE )
        {
            ULONG actualLength = 0;
            rc = bdomElementTextData( context, textNode, buffer, 0, 0, *bufferMaxLen, &actualLength );
            if ( rc == OK )
            {
                *bufferMaxLen = actualLength;
            }
        } else {
			IENG_DBG(("DomTextData -> rc = ERR_DOM_INVALID_NODE_TYPE "));
            rc = ERR_DOM_INVALID_NODE_TYPE;
        }
    }

	IENG_EXIT_DBG((" DomTextData "));

    return rc;
}

static STATUS DomNodeListLength( DOM_CONTEXT *context, DOM_NODELIST *nodeList, ULONG *length )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" DomNodeListLength "));

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( (nodeList!=NULL) && (length!=NULL) )
        {
            *length = nodeList->length;
            rc = OK;
        }
    }

	IENG_EXIT_DBG((" DomNodeListLength "));

    return rc;
}

static STATUS DomNodeListItem( DOM_CONTEXT *context, DOM_NODELIST *nodeList, ULONG list_index, DOM_NODE **item )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" DomNodeListItem "));

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( nodeList!=NULL )
        {
            rc = ERROR;
            if ( list_index < nodeList->length )
            {
                DOM_NODE *node = NULL;
                rc = bdomCreateNode( context, nodeList->modules[list_index], nodeList->elements[list_index], &node, FALSE );
                if ( rc == OK )
                {
                    bdomSetNodeType( context, node );
                    *item = node;
                }
            } else {
                *item = NULL;
                rc = OK;
            }
        }
    }

	IENG_EXIT_DBG((" DomNodeListItem "));
    return rc;
}

static STATUS DomReleaseNodeList( DOM_CONTEXT *context, DOM_NODELIST *nodeList )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" DomReleaseNodeList "));

    if ( bdomVerifyContext( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        /* ULive00257798 */
        if ( (context->countDOM_NODELIST > 0) && (nodeList!=NULL) )
        {
            if(bdomDestroyNodeList( context, nodeList ))
            {
                rc = OK;
            }
        }
    }

	IENG_EXIT_DBG((" DomReleaseNodeList "));

    return rc;
}

static STATUS DomNamedNodeMapItem( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *nodeMap, ULONG item_index, DOM_NODE **item )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" DomNamedNodeMapItem "));

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( (item != NULL) && (nodeMap != NULL) )
        {
            rc = ERROR;
            if ( item_index < nodeMap->length )
            {
                /* we are creating an attribute node, so tell
                 * bdomCreateNode not to look in the element table */
                rc = bdomCreateNode( context, nodeMap->moduleId, (DOM_ID)(nodeMap->attributesPtr + item_index), item, TRUE );
                if ( rc == OK )
                {
                    (*item)->type = DOM_ATTRIBUTE_NODE;
                    (*item)->namedNodeMap = nodeMap;
                    (*item)->namedNodeMapOffset = item_index + nodeMap->attributesPtr;
                }
            } else {
                /* Index out of range, return empty node */
                *item = NULL;
                rc = OK;
            }
        }
    }

	IENG_EXIT_DBG((" DomNamedNodeMapItem "));

    return rc;
}

static STATUS DomNamedNodeMapNamedItem( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *nodeMap, const UBYTE *name, DOM_NODE **item )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" DomNamedNodeMapNamedItem "));

    if ( bdomVerifyContextNotStalled( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( (nodeMap!= NULL) && (name != NULL) && (item != NULL) )
        {
            DOM_MODULE *module = NULL;
            rc = bdomGetModule( context, nodeMap->moduleId, &module );
            if ( ( rc == OK ) && ( module!=NULL ) )
            {
                /* Iterate through from nodeMap->attributesPtr to nodeMap->attributesPtr+length */
                ULONG offset, current, last;

                offset = nodeMap->attributesPtr;
                current = 0;
                last = nodeMap->length;

                *item = NULL;

                for ( current = 0; current < last; current ++ )
                {
                    ULONG attributeOffset = offset + current;
                    UBYTE   *ptr = bdomAttributeTableEntry( module, attributeOffset );
                    USHORT  attributeType;
                    ptr = bdomSkip16( ptr );
                    ptr = bdomRead16( ptr, &attributeType );

                    if ( module->attributeTableIsExtended == TRUE )
                    {
                        attributeType&=0x07FFF;
                    }
                    ptr = &(context->rootModule->attributeTypeTable[ attributeType * SIZEOF_ATTRIBUTE_TYPE_TABLE_ENTRY ]);
                    ptr = bdomRead16( ptr, &attributeType );
                    ptr = &(context->rootModule->stringTable[ attributeType ] );

                    if ( strcmp( (char *)ptr, (const char *)name ) == 0 )
                    {
                        rc = DomNamedNodeMapItem( context, nodeMap, current, item );
                        break;
                    }
                }
            } else {
                rc = ERR_DOM_DATA_NOT_AVAILABLE;
            }
        }
    }

	IENG_EXIT_DBG((" DomNamedNodeMapNamedItem "));

    return rc;
}

static STATUS DomReleaseNamedNodeMap( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *namedNodeMap )
{
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" DomReleaseNamedNodeMap "));

    if ( bdomVerifyContext( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        if ( namedNodeMap != NULL )
        {
            rc = ERROR;
            if(bdomDestroyNamedNodeMap( context, namedNodeMap ))
            {
                rc = OK;
            }
        }
    }

	IENG_EXIT_DBG((" DomReleaseNamedNodeMap "));

    return rc;
}

static STATUS DomMemoryUsage( DOM_CONTEXT *context, ULONG *memInternals, ULONG *memModules )
{
    STATUS  rc = ERR_DOM_BAD_CONTEXT;
    ULONG   internal = 0;
    ULONG   module   = 0;

	IENG_ENTRY_DBG((" DomMemoryUsage "));

    if ( context == NULL )
    {
        context = fContextList;
            while ( context != NULL )
        {
            ULONG   tInternal, tModule;
            DomMemoryUsage( context, &tInternal, &tModule );
            internal+=tInternal;
            module+=tModule;
            context = context->next;
        }
    } else {
        if ( bdomVerifyContext( context ) )
        {
            DOM_MODULE *pmodule = NULL;
            DOM_NODE *pnode = NULL;
            DOM_NODELIST *plist = NULL;
            DOM_NAMEDNODEMAP *pmap = NULL;

            /* CONTEXT Size */
            internal+=sizeof(DOM_CONTEXT);
            if ( context->moduleRootName != NULL )
            {
                internal+=strlen( (const char *)context->moduleRootName );
                internal++;
            }

            pmap = context->namednodemapList;
            while ( pmap!=NULL )
            {
                internal+=sizeof(DOM_NAMEDNODEMAP);
                pmap = pmap->next;
            }

            plist = context->nodelistList;
            while (plist!=NULL)
            {
                internal+=sizeof(DOM_NODELIST);
                internal+= ( sizeof(DOM_ID) * 2 * plist->length );
                plist = plist->next;
            }

            /* For each module */
            pmodule = context->moduleList;
            while ( pmodule != NULL )
            {
                internal+=sizeof( DOM_MODULE );
                if ( pmodule->data != NULL )
                {
                    module+=pmodule->dataLen;
                }
                pnode = pmodule->nodeList;
                while ( pnode != NULL )
                {
                    internal+=sizeof( DOM_NODE );
                    pnode = pnode->next;
                }
                pmodule = pmodule->next;
            }
            /* Got sizes */
            rc = OK;
        }
    }
    if ( rc == OK )
    {
        if ( memInternals != NULL )
        {
            *memInternals = internal;
        }
        if ( memModules != NULL )
        {
            *memModules = module;
        }
    }

	IENG_EXIT_DBG((" DomMemoryUsage "));

    return rc;
}

static STATUS DomReleaseNode( DOM_CONTEXT *context, DOM_NODE *node )
{
    DOM_MODULE *module = NULL;
    STATUS rc = ERR_DOM_BAD_CONTEXT;

	IENG_ENTRY_DBG((" DomReleaseNode "));

    if ( bdomVerifyContext( context ) )
    {
        rc = ILLEGAL_PARAMETER;
        /* CQ#ULive00257798 */
        if ( (context->countDOM_NODE > 0) && (node!=NULL) )
        {
            rc = ERROR;
            module = bdomFindModuleById( context, node->moduleId );
            if ( module != NULL )
            {
                if(bdomDestroyNode( module, node, FALSE ))
                {
                    rc = OK;
                }
            } else {
                /* Could be bad! A node which can't have a module */
            }
        }
    }

	IENG_EXIT_DBG((" pDomReleaseNodeush "));

    return rc;
}

/*
*    Check for the Magic Numbers in Node Structure to validate it.
*/
static BOOLEAN ValidateNode( DOM_NODE *node )
{
    BOOLEAN  rcstat = FALSE;

    if( node != NULL )
    {
        if( ( START_MAGIC_NODE == node->startmagicnode ) ||
            ( END_MAGIC_NODE == node->endmagicnode ) )
        {
            rcstat = TRUE;
        }
    }
    return rcstat;
}

/*
*    Check for the Magic Numbers for NodeList Structure to validate it.
*/
static BOOLEAN ValidateNodeList ( DOM_NODELIST *nodelist )
{
    BOOLEAN  rcstat = FALSE;

    if( nodelist != NULL )
    {
        if( ( START_MAGIC_NODELIST == nodelist->startmagicnodelist ) ||
            ( END_MAGIC_NODELIST == nodelist->endmagicnodelist ) )
        {
            rcstat = TRUE;
        }
    }
    return rcstat;
}

/*
*    Check for the Magic Numbers for NamedNodeMap Structure to validate it.
*/
static BOOLEAN ValidateNamedNodeMap ( DOM_NAMEDNODEMAP *namedNodeMap )
{
    BOOLEAN  rcstat = FALSE;

    if( namedNodeMap != NULL )
    {
        if( ( START_MAGIC_NODEMAPLIST == namedNodeMap->startmagicnodemaplist ) ||
            (END_MAGIC_NODEMAPLIST == namedNodeMap->endmagicnodemaplist ) )
        {
            rcstat = TRUE;
        }
    }
    return rcstat;
}

/*
*    Check for the Magic Numbers for Module Structure to validate it.
*/
static BOOLEAN ValidateModule( DOM_MODULE *module )
{
    BOOLEAN  rcstat = FALSE;

    if( module != NULL )
    {
        if( ( START_MAGIC_MODULELIST == module->startmagicmodule ) ||
            ( END_MAGIC_MODULELIST == module->endmagicmodule ) )
        {
            rcstat = TRUE;
        }
    }
    return rcstat;
}
/* ****************************************************************************

  E N D   O F   I M P L E M E N T A T I O N

  What follows is a list of exported functions with default
  error/not-implemented return codes.

  This is used to stub out the bDom engine.

**************************************************************************** */

#else       /* BDOM_SUPPORTED */

STATUS bdomDataReceived( PL_OFS_OBJECT_ACQUIRED *payload )
{
    return ERROR;
}

STATUS bdomDataUpdate( PL_OFS_MONITORED_OBJECT_UPDATED *payload)
{
    return ERROR;
}

STATUS bdomDataFail( PL_OFS_OBJECT_NOT_ACQUIRED *payload )
{
    return ERROR;
}

STATUS APIDomLock( DOM_CONTEXT *context )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomUnlock( DOM_CONTEXT *context )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomValidateContext( DOM_CONTEXT *context, BOOLEAN *result )
{
    return ERROR;
}

STATUS APIDomNew( DOM_CONTEXT **context )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomUnload( DOM_CONTEXT *context )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomLoad( DOM_CONTEXT *context, const UBYTE *srcURL )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomGetLoadStatus( DOM_CONTEXT *context, DOM_LOAD_STATUS *status )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomFlush( DOM_CONTEXT *context )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomDocumentElement( DOM_CONTEXT *context, DOM_NODE **docElement )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNodeName( DOM_CONTEXT *context, DOM_NODE *node, UBYTE *buffer, ULONG *bufferMaxLen )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNodeValue( DOM_CONTEXT *context, DOM_NODE *node, UBYTE *buffer, ULONG *bufferMaxLen )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNodeType( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE_TYPE *type )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNodeParent( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **parent )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNodeFirstChild( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **child )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNodeLastChild( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **child )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNodePrevSibling( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **sibling )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNodeNextSibling( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **sibling )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNodeHasChildren( DOM_CONTEXT *context, DOM_NODE *node, BOOLEAN *bHasChildren )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomReleaseNode( DOM_CONTEXT *context, DOM_NODE *node )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNodeChildren( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODELIST **children )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNodeAttributes( DOM_CONTEXT *context, DOM_NODE *node, DOM_NAMEDNODEMAP **attributes )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomGetElementByID( DOM_CONTEXT *context, const UBYTE *tagId, DOM_NODE **node )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomGetElementsByTagName( DOM_CONTEXT *context, const UBYTE *tagName, DOM_NODELIST **nodeList )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomElementTagName( DOM_CONTEXT *context, DOM_NODE *elementNode, UBYTE *buffer, ULONG *bufferMaxLen )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomElementAttributeNode( DOM_CONTEXT *context, DOM_NODE *elementNode, UBYTE *attributeName, DOM_NODE **attributeNode )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomElementAttribute( DOM_CONTEXT *context, DOM_NODE *elementNode, UBYTE *attributeName, UBYTE *buffer, ULONG *bufferMaxLen )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomElementGetElementsByTagName( DOM_CONTEXT *context, DOM_NODE *elementNode, const UBYTE *tagName, DOM_NODELIST **nodeList )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomAttributeName( DOM_CONTEXT *context, DOM_NODE *attributeNode, UBYTE *buffer, ULONG *bufferMaxLen )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomAttributeValue( DOM_CONTEXT *context, DOM_NODE *attributeNode, UBYTE *buffer, ULONG *bufferMaxLen )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomTextData( DOM_CONTEXT *context, DOM_NODE *textNode, UBYTE *buffer, ULONG *bufferMaxLen )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomTextLength( DOM_CONTEXT *context, DOM_NODE *textNode, ULONG *length )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomTextDataSubstr( DOM_CONTEXT *context, DOM_NODE *textNode, ULONG offset, ULONG length, UBYTE *buffer, ULONG *bufferMaxLen )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNodeListLength( DOM_CONTEXT *context, DOM_NODELIST *nodeList, ULONG *length )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNodeListItem( DOM_CONTEXT *context, DOM_NODELIST *nodeList, ULONG list_index, DOM_NODE **item )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomReleaseNodeList( DOM_CONTEXT *context, DOM_NODELIST *nodeList )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNamedNodeMapLength( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *nodeMap, ULONG *length )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNamedNodeMapItem( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *nodeMap, ULONG index, DOM_NODE **item )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNamedNodeMapNamedItem( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *nodeMap, const UBYTE *name, DOM_NODE **item )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomReleaseNamedNodeMap( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *namedNodeMap )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomNewEventListener( DOM_CONTEXT *context, void (*sendClientDOMEvent)(DOM_EVENT_LISTENER *, DOM_HANDLE), DOM_HANDLE clientHandle, DOM_EVENT_LISTENER **listener )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomAddEventListener( DOM_CONTEXT *context, DOM_EVENT_LISTENER *listener, DOM_NODE *node, DOM_EVENT_TYPE eventType )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomRemoveEventListener( DOM_CONTEXT *context, DOM_EVENT_LISTENER *listener )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomReleaseEventListener( DOM_CONTEXT *context, DOM_EVENT_LISTENER *listener )
{
    return ILLEGAL_FEATURE;
}

STATUS APIDomMemoryUsage( DOM_CONTEXT *context, ULONG *memInternals, ULONG *memModules )
{
    return ILLEGAL_FEATURE;
}

#endif      /* BDOM_SUPPORTED */

/* ****************************************************************************

  E N D   O F   S O U R C E

**************************************************************************** */
