#ifndef BDOMAPI_HEADER_INCLUDED
#define BDOMAPI_HEADER_INCLUDED

#include "bdomdefs.h"

/* Y&Y additions to bDOM */
#include "mem_definitions.h"
typedef void *bdom_memory_handle;

/*	maximum des size - should be parameterized	*/
#define DEFAULT_MAXDESSIZE 500
#define DEFAULT_NUM_OF_DOCS 5
#define DEFAULT_NUM_OF_MODS 30
#define DEFAULT_NUM_OF_NODES 100

#ifndef BDOM_INIT_SETUP_STRUCT
#define BDOM_INIT_SETUP_STRUCT
typedef struct bDOM_initSetupStruct {
	int param;
	int value;
} bDOM_initSetupStruct;
#endif

#define bDOM_PARAM_MAXDESSIZE 300
#define bDOM_PARAM_NUM_OF_DOCS 301
#define bDOM_PARAM_NUM_OF_MODS 302
#define bDOM_PARAM_NUM_OF_NODES 303

/*	function return messages	*/
#define DOM_STATUS_OK 0
#define DOM_ERROR -1
#define DOM_DATA_NOT_AVAILABLE -2
#define DOM_DATA_ACCESS_ERROR -3
#define DOM_NOT_ENOUGH_MEMORY -4

/*	DOM Node types - bDOM currently uses 1..3		*/
#define UNKNOWN_NODE_TYPE 0
#define ELEMENT_DOM 1
#define ATTRIBUTE_DOM 2
#define TEXT_DOM 3
#define CDATA_SECTION_DOM 4
#define ENTITY_REFERENCE_DOM 5
#define ENTITY_DOM 6
#define PROCESSING_INSTRUCTION_DOM 7
#define COMMENT_DOM 8
#define DOCUMENT_DOM 9
#define DOCUMENT_TYPE_DOM 10
#define DOCUMENT_FRAGMENT_DOM 11
#define NOTATION 12

/*	event types		*/
#define DOMEVENT_SUBTREEMODIFIED bDOMEVENT_SUBTREEMODIFIED
#define DOMEVENT_NODEINSERTED bDOMEVENT_NODEINSERTED
#define DOMEVENT_NODEREMOVED bDOMEVENT_NODEREMOVED
#define DOMEVENT_ATTRMODIFIED bDOMEVENT_ATTRMODIFIED
#define DOMEVENT_CDATAMODIFIED bDOMEVENT_CDATAMODIFIED
#define DOMEVENT_SUBTREEINSERTED bDOMEVENT_SUBTREEINSERTED
#define DOMEVENT_SUBTREEREMOVED bDOMEVENT_SUBTREEREMOVED

/* bDOM_open updateable options	*/
#define DOM_STATIC      0
#define DOM_UPDATEABLE  1
#define DOM_ROOTVERSIONUPDATE	2

/* bDOM full update options	*/
#define DOM_FULL_UPDATE_NO_REOPEN   0
#define DOM_FULL_UPDATE_REOPEN      1
#define DOM_FULL_UPDATE_OVERWRITE   2 /* bring new version into same buffers */

/* bDOM full update policies	*/
#define DOM_UPDATE_POLICY_NONE		0
#define DOM_UPDATE_POLICY_SWAP		1

/* bDOM_open options	*/
#define LOAD_DOC_ENTIRE  1
#define LOAD_DOC_ROOT    2
#define LOAD_DOC_INDEX   3

/*	OPENTV message	*/
#define BDOM_DOCUMENT_LOADED 200
#define BDOM_DOCUMENT_UPDATED 201
#define BDOM_DATA_LOADED 202
#define BDOM_DOCUMENT_FAILED 203
#define BDOM_DATA_FAILED 204
#define BDOM_DES_WAITING 205
#define BDOM_DOCUMENT_CLOSED 206
#define BDOM_DOCUMENT_ABORTED 207
#define BDOM_FULL_UPDATE_FAILED 210
#define BDOM_DOCUMENT_CLOSED_FOR_FULL_UPDATE 211
#define BDOM_FULL_UPDATE_PENDING 212


typedef void DOMContext;
typedef struct bDOMref DOMNode;
typedef struct bDOMNodeList DOMNodeList;
typedef struct bDOMNodeList DOMNamedNodeMap;

#define CAPTURING_PHASE 1
#define AT_TARGET 2
#define BUBBLING_PHASE 3

typedef struct DOMEvent {
	DOMContext *context;
    /*USHORT type;*/ unsigned short type;
	DOMNode *target;
	DOMNode *currentNode;
	int eventPhase;
	int bubbles;
	int cancelable;
	int stopped;
} DOMEvent;

/*	return values to determine if event should continue propagation */
#define EVENT_CONTINUE 10
#define EVENT_STOP_PROPAGATION 11

typedef void (EventHandler)(DOMEvent *);
typedef int (FullUpdateHandler)(DOMContext *);

/* Callback function for native clients */
/* Added for multi client support in native code */
typedef void (*bDOM_callback) (DOMContext *bdom, int message, void *user_info);

/*		prototypes		*/

/*	bdom specific functions		*/
int bDOM_init(/*USHORT*/unsigned short doccount);

/* YM@NDS : Add support for native & multi client */
#ifdef OPENTV
#ifdef NATIVE
DOMContext *bDOM_open(char sourceLocator[],
					  bdom_memory_handle memHandle,
					  char *name,
					  int updatable,
					  int fulldoc,
					  bDOM_callback app_callback,
					  void *user_info);
#elif defined OCODE_BRIDGE_BDOM
DOMContext *bDOM_open(char sourceLocator[],
					  bdom_memory_handle memHandle,
					  char *name,
					  int updatable,
					  int fulldoc);
#elif defined OCODE
DOMContext *bDOM_open(char *name,int updatable,int fulldoc);
#else
#error No code exists for this configuration
#endif
#else
#error No code exists for this configuration
#endif

int bDOM_close(DOMContext *bdom);
int bDOM_freeContext(DOMContext *bdom);
int bDOM_minimize(DOMContext *bdom);    /* closes all unwatched modules */
int bDOM_moduleReceived(DOMContext *bdom,char *name,/*ULONG*/unsigned long dataSize,UBYTE *pData,bDOMversion version);
void bDOM_transactionStart(DOMContext *bdom,int modcount);
int bDOM_copyNode(DOMNode *copy,DOMNode *orig);
int bDOM_cmpNodes(DOMContext *bdom,DOMNode *node1,DOMNode *node2);
int bDOM_isValidNode(DOMContext *bdom,DOMNode *node);
int bDOM_isNodeAvailable(DOMContext *bdom,DOMNode *node);
int bDOM_isDocumentAvailable(DOMContext *bdom);
DOMContext *bDOM_getDocument(char *name);
int bDOM_setFullUpdateHandler(DOMContext *bdom,FullUpdateHandler *handler);
int bDOM_lockDocument(DOMContext *bdom);
int bDOM_unlockDocument(DOMContext *bdom);
int bDOM_setUpdatePolicy(DOMContext *bdom,int policy);
void bDOM_dumpDocs(void);

/*	attribute functions		*/
/*
 This #ifndef OCODE_BRIDGE_BDOM was deisgned to enable ocode
 apps that use the bridge, to be able to preallocated memory
 for the values, and pass a pointer to it, instead of
 receiving a pointer in to the module -
 due to address space problems.
*/
#ifndef OCODE_BRIDGE_BDOM
int DOM_attributeValue(DOMContext *bdom,DOMNode *attr,char **val);
int DOM_attributeName(DOMContext *bdom,DOMNode *attr,char **val);
#else
int DOM_attributeValue(DOMContext *bdom,DOMNode *attr,char *val, unsigned short maxStrSize);
int DOM_attributeName(DOMContext *bdom,DOMNode *attr,char *val, unsigned short maxStrSize);
#endif

/*	document functions		*/
int DOM_documentElement(DOMContext *bdom,DOMNode *el);
int DOM_getElementsByTagName(DOMContext *bdom,DOMNode *el,char *name,DOMNodeList *nl);
int DOM_getElementByID(DOMContext *bdom,char *idnum,DOMNode *el);

#ifndef OCODE_BRIDGE_BDOM
char *DOM_documentName(DOMContext *bdom);
#else
void DOM_documentName(DOMContext *bdom, char * name, unsigned short maxStrSize);
#endif
/*	element functions		*/
/*
 This #ifndef OCODE_BRIDGE_BDOM was deisgned to enable ocode
 apps that use the bridge, to be able to preallocated memory
 for the values, and pass a pointer to it, instead of
 receiving a pointer in to the module -
 due to address space problems.
*/
#ifndef OCODE_BRIDGE_BDOM
int DOM_elementTagName(DOMContext *bdom,DOMNode *el,char **name);
int DOM_elementAttribute(DOMContext *bdom,DOMNode *el,char *name,char **val);
#else
int DOM_elementTagName(DOMContext *bdom,DOMNode *el,char *name, unsigned short maxStrSize);
int DOM_elementAttribute(DOMContext *bdom,DOMNode *el,char *name, char *val, unsigned short maxStrSize);
#endif
int DOM_elementAttributeNode(DOMContext *bdom,DOMNode *el,char *name,DOMNode *attr);

/*	node functions		*/
/*
 This #ifndef OCODE_BRIDGE_BDOM was deisgned to enable ocode
 apps that use the bridge, to be able to preallocated memory
 for the values, and pass a pointer to it, instead of
 receiving a pointer in to the module -
 due to address space problems.
*/
#ifndef OCODE_BRIDGE_BDOM
int DOM_nodeName(DOMContext *bdom,DOMNode *node,char **name);
int DOM_nodeValue(DOMContext *bdom,DOMNode *node,char **val);
#else
int DOM_nodeName(DOMContext *bdom,DOMNode *node,char *name, unsigned short maxStrSize);
int DOM_nodeValue(DOMContext *bdom,DOMNode *node,char *val, unsigned short maxStrSize);
#endif

int DOM_nodeType(DOMContext *bdom,DOMNode *node);
int DOM_nodeParent(DOMContext *bdom,DOMNode *el,DOMNode *parent);
int DOM_nodeChildren(DOMContext *bdom,DOMNode *el,DOMNodeList *nl);
int DOM_nodeFirstChild(DOMContext *bdom,DOMNode *el,DOMNode *child);
int DOM_nodeLastChild(DOMContext *bdom,DOMNode *el,DOMNode *child);
int DOM_nodeNextSibling(DOMContext *bdom,DOMNode *el,DOMNode *sibling);
int DOM_nodePrevSibling(DOMContext *bdom,DOMNode *el,DOMNode *sibling);
int DOM_nodeAttributes(DOMContext *bdom,DOMNode *el,DOMNamedNodeMap *nnm);
int DOM_nodeHasChildren(DOMContext *bdom,DOMNode *el);

/*	nodelist functions		*/
int DOM_nodeListLength(DOMContext *bdom,DOMNodeList *nl);
int DOM_nodeListItem(DOMContext *bdom,DOMNodeList *nl,bDOMid num,DOMNode *node);
int DOM_namedNodeMapLength(DOMContext *bdom,DOMNamedNodeMap *nnm);
int DOM_namedNodeMapItem(DOMContext *bdom,DOMNamedNodeMap *nnm,bDOMid num,DOMNode *node);
int DOM_namedNodeMapNamedItem(DOMContext *bdom,DOMNamedNodeMap *nnm,char *name,DOMNode *node);

/*	textnode functions		*/
/*
 This #ifndef OCODE_BRIDGE_BDOM was deisgned to enable ocode
 apps that use the bridge, to be able to preallocated memory
 for the values, and pass a pointer to it, instead of
 receiving a pointer in to the module -
 due to address space problems.
*/
#ifndef OCODE_BRIDGE_BDOM
int DOM_cDATAText(DOMContext *bdom,DOMNode *el,char **val);
#else
int DOM_cDATAText(DOMContext *bdom,DOMNode *el,char *val, unsigned short maxStrSize);
#endif
int DOM_cDATATextLength(DOMContext *bdom,DOMNode *el);

/*	event functions		*/
int DOM_addListener(DOMContext *bdom,DOMNode *el,bDOMid type,void *func,int capture);
int DOM_removeListener(DOMContext *bdom,DOMNode *el,bDOMid type,void *func,int capture);
void DOM_stopPropagation(DOMEvent *event);
int DOM_addWatch(DOMContext *bdom,DOMNode *el);
int DOM_removeWatch(DOMContext *bdom,DOMNode *el);

int DOM_locked(DOMContext *bdom);




/*
* Function; bDOM_addMemory
* Description: Add memory to bDOM(an initialized memory area and strategy,
* or a non-initialized memory area without strategy, in case default strategy is used)
* Parameters: 	[in]  heap - pointer to beginning of heap
*		[in]  size - size of allocated memory area beginning at 'heap'.
*		       relevant only if pStrategy is NULL
*		[in]  pStrategy - memory handlers. If NULL, default memory strategy
*		       is used
*		[out] outMemContext - the memory context created.
* Return value: DOM_STATUS_OK - memory added
*	          DOM_ERROR - memory not added
* Notifications: synchronous
*/
int bDOM_addMemory(void* heap, unsigned long size, mem_handling_strategy *pStrategy, bdom_memory_handle* outMemContext);


/*
* Function: bDOM_removeMemory
* Description: Release existing memory.
* Precondition: All documents opened with this memory are closed and related notifications arrived.
* Parameters: [in]	memory - handle to memory context
* Return value: void
* Notifications: synchronous
*/
void bDOM_removeMemory(bdom_memory_handle memory);

/*
 * Function: bDOM_getMemoryHandle
 * Description: get memory handle, specificaly created in the native bridge
 * Parameters: [in] grpName - specifies the memory handle. must be one of the groups defined in the
 * native bridge
 * Return value: memory handle
 * Notifications: synchronous
 */
#ifdef OCODE_BRIDGE_BDOM
bdom_memory_handle bDOM_getMemoryHandle(char *grpName);
#endif

#endif
