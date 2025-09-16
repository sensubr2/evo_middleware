/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details:

\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

#include <stdlib.h>
#include <string.h>
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif

/* project include files */
#include "observed_container.h"
#include "array_list.h"
#include "xdebug_ng.h"
#include "rcm_common.h"

XDEBUG_DEFINE_FILE("obc.c", RCM)

/*===========================================================================*/
/* General definitions and forward declarations */
#define MAX(A, B)	( ((A) > (B)) ? (A) : (B) )
#define MIN(A, B)	( ((A) < (B)) ? (A) : (B) )

/********************************************/
/* View Definitions */
#ifdef FEATURE_ENABLE_16_TUNERS
#define OBC_VIEWS_MAX_NUM                          (120) /* Increased the size from 76 to 120 because tuner instance got increased to 16 */
#else
#define OBC_VIEWS_MAX_NUM	    		(76) // 55
#endif
#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
#ifdef XTVSER_FEATURE_USE_TMPFS
#define OBC_VIEWS_MAX_ELEM      (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE * 70)
#else
#define OBC_VIEWS_MAX_ELEM      (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE * 10)
#endif /*XTVSER_FEATURE_USE_TMPFS*/
#else /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */
#define OBC_VIEWS_MAX_ELEM                      (10000)
#endif  /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

#define OBC_VIEW_MAX_CHILD_VIEWS	        (2)
// Arbitrary numbers should be well considered
/********************************************/

/* Forward declaration of OBC view */
typedef struct _INDICES_VIEW INDICES_VIEW;
/*===========================================================================*/

typedef XSTATUS (*ITR_GET_ELEMENT) (void *, OBC_OBJECT_HANDLE *);

/*****************************************************************************\
\OBC Indices and their buffers
\*****************************************************************************/

typedef XUSHORT	OBC_INDEX;

typedef struct _OBC_INDICES_BUFFER{
	OBC_INDEX*	indicesBuffer;
	int			capacity;
	int			size;
} OBC_INDICES_BUFFER;

#define IBUF_ILLEGAL_INDEX	(-1)

/*****************************************************************************\
\OBC Iterators
\*****************************************************************************/

/* Internal iterators are special iterators, which know the internal structure
of the OBC component. The iterators are divided into read iterators and
write Iterators. The read iterators return one item at a once. The iterators
the API promises are a wrapping around the internal iterators. There are two
kinds of read iterators: for indices buffers and for ArrayList. The reason
is that they fly over different data structures. */

/********************************************/
/* Definition of internal iterators types */
typedef enum _OBC_INTERNAL_ITERATOR{
	E_OBC_INTERNAL_ITERATOR_UNDEF = 0,
	/* Iterator over views */
	E_OBC_INTERNAL_ITERATOR_INDICES_BUFFER,
	/* Iterator over the base container */
	E_OBC_INTERNAL_ITERATOR_ARRAY_LIST,
	E_OBC_INTERNAL_ITERATOR_LAST
} OBC_INTERNAL_ITERATOR;
/********************************************/

/********************************************/
/* Indices iterator */
/* ================ */

/* Definitions */
#ifdef FEATURE_ENABLE_16_TUNERS
#define OBC_MAX_IBUF_ITERATORS                       (200)  /* Increased the size from 120 to 200 since the tuner instance got increased to 16 */
#define OBC_MAX_IBUF_ITR_BUFFERS                     (120)  /* Increased the size from 70 to 120 since the tuner instance got increased to 16 */
#else
#define OBC_MAX_IBUF_ITERATORS      (120) // increased the size from 90 to 120 because of tuners got increased from 2 to 8
#define OBC_MAX_IBUF_ITR_BUFFERS    (70) // // increased the size from 50 to 70 because of tuners got increased from 2 to 8
#endif
/* Indices Buffer flags */
typedef enum _INDICES_BUFFER_ITERATOR_FLAGS{
	F_INDICES_BUFFER_ITERATOR_FLAGS_NONE		= 0,
	F_INDICES_BUFFER_ITERATOR_FLAGS_USED		= 0x1,
	F_INDICES_BUFFER_ITERATOR_FLAGS_DIRTY	= 0x2
} INDICES_BUFFER_ITERATOR_FLAGS;

/* Flags checking Macros */
#define INDICES_BUFFER_ITERATOR_IS_FREE(flags) \
	( ((flags)&F_INDICES_BUFFER_ITERATOR_FLAGS_USED) == 0 )

typedef struct _AL_CONTAINER AL_CONTAINER;

/* Indices Buffer Iterator */
typedef struct _OBC_INDICES_BUFFER_ITERATOR{
	/* This iterator's underlying indices buffer
	(underneath the OBC_VIEW facade) */
	OBC_INDICES_BUFFER	*p_indices;
	/* This iterator's underlying array list */
	AL_CONTAINER		*p_baseContainer;
	/* The index of the current object iterator is pointing at.
	This variable range is [-1, p_indices->capacity] */
	int					current;
	/* Iterator flags */
	XUSHORT				flags;
} OBC_INDICES_BUFFER_ITERATOR;

/* Globals */
/* Global cache for dynamic iterators */
static OBC_INDICES_BUFFER_ITERATOR	global_ibuf_itr_pool[OBC_MAX_IBUF_ITERATORS];
static int							global_ibuf_itr_pool_entry = 0;

/* Global cache for snapshot iterators OBC_INDICES_BUFFERs */
static OBC_INDICES_BUFFER	snpItrsIndxBuf[OBC_MAX_IBUF_ITR_BUFFERS];
static int					snpItrsIndxBufOffset = 0;

/********************************************/
/* OBC iterator */
/* ============ */

/* Definitions */
//the number of wrappers is the number of (eitan - How was this calculated / decided?)
#define OBC_TOTAL_ITERATORS_NUM	(70)

/* Wrapping around the internal iterators */
typedef struct _OBC_GENERAL_READ_ITERATOR{
	OBC_INTERNAL_ITERATOR	type;
	union{
		OBC_INDICES_BUFFER_ITERATOR	*p_indicesIterator;
		AL_ITERATOR					*p_AL_Iterator;
		/* dummy field for reference to iterator of unknown type */
		void						*p_itr;
	} internalIterator;
	ARRAY_LIST_HANDLE		self_handle;
	ITERATOR_FILTER			filter;
	void					*p_filter_data;
	void					*p_view_data;
} OBC_GENERAL_READ_ITERATOR;
/********************************************/

/********************************************/
/* Globals: Iterators' wrappers list */
static ARRAY_LIST	itrWrappersAL;
AL_PRE_INIT_MACRO(OBC_GENERAL_READ_ITERATOR,
				  OBC_TOTAL_ITERATORS_NUM,
				  itrWrpBuf)

/* Check Availability Macro */
#define ITR_WRPS_CHECK_AVAILABILTY \
	(itrWrappersAL.capacity > itrWrappersAL.size)


/********************************************/
/* Definitions */
#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
#ifdef XTVSER_FEATURE_USE_TMPFS
#define OBC_MAX_OBJECTS                  (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE * 5)

#define OBC_CONTAINERS_TOTAL_OBJECTS     (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE * 5)
#else
#define OBC_MAX_OBJECTS                 (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE * 2)
#define OBC_CONTAINERS_TOTAL_OBJECTS	(XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE * 10)
#endif /*XTVSER_FEATURE_USE_TMPFS*/
#else  /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */
#ifdef FEATURE_ENABLE_16_TUNERS
	#define OBC_MAX_OBJECTS                 (3400)
#else
	#define OBC_MAX_OBJECTS                 (2500)
#endif
	#define OBC_CONTAINERS_TOTAL_OBJECTS	(10000)
#endif  /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

#define OBC_CONTAINERS_MAX_NUM			(RCM_MAX_OBCS) /* only jobs OBC */
//#define OBC_CONTAINER_MAX_CHILD_VIEWS	(10)
#define OBC_CONTAINER_MAX_CHILD_VIEWS	(15)  /* Changed to 15 as some times child views were hitting 10 */ 
#define OBC_MAX_LISTENERS				(20)
#define IVIEW_MAX_LISTENERS				(2)
// values are arbitrary and should be well considered

typedef enum _IVIEW_UPDATE_TYPE{
	/* dummy */
	E_IVIEW_UPDATE_TYPE_UNDEF = 0,
	/* update that item was added to parent */
	E_IVIEW_UPDATE_TYPE_ITEM_ADDED,
	/* update that item was removed from parent */
	E_IVIEW_UPDATE_TYPE_ITEM_REMOVED,
	/* update that a property of an item was changed */
	E_IVIEW_UPDATE_TYPE_PROPERTY_CHANGED,
	/* update that the parent view became dirty */
	E_IVIEW_UPDATE_TYPE_PARENT_DIRTY,
	/* call views to clean themsleves */
	E_IVIEW_UPDATE_TYPE_CLEAN,
	/* dummy */
	E_IVIEW_UPDATE_TYPE_LAST
} IVIEW_UPDATE_TYPE;

/********************************************/

/*****************************************************************************\
\OBC Listeners
\*****************************************************************************/
typedef struct _OBC_LISTENER_DATA{
	OBC_VIEW_LISTENER	listener;
	void				*p_data;
	INDICES_VIEW		*p_iview;
}OBC_LISTENER_DATA;

static ARRAY_LIST	obc_listeners_AL;
AL_PRE_INIT_MACRO(OBC_LISTENER_DATA, OBC_MAX_LISTENERS, listeners_buf)

/*****************************************************************************\
\Listeners Messages Buffer Types & Definitions
\*****************************************************************************/
/* The listeners messages buffer is a buffer which collects the notifications
to the listeners and process them in CompleteActions().*/
#define LISTENERS_BUF_MAX_MESSAGES	(20)

typedef struct _LISTENER_BUF_MESSAGE{
	OBC_LISTENER_DATA		*p_listener_data;
	OBC_LISTENER_MESSAGE	message;
} LISTENER_BUF_MESSAGE;

/* A struct of a cyclic messages buffer */
typedef struct _MESSAGES_BUFFER{
	/* the buffer of the messages */
	LISTENER_BUF_MESSAGE	messages[LISTENERS_BUF_MAX_MESSAGES];
	/* the first index of unprocessed message.
	If negative the buffer is empty */
	int						first_index;
	/* the next free index to insert in, always valid index */
	int						next_free;
	/* indicator if the buffer is processed for recursive reference */
	XBOOL					is_processed;
}MESSAGES_BUFFER;

/*****************************************************************************\
\OBC basic actions buffer Types & Definitions
\*****************************************************************************/
/* The actions buffer is a buffer which holds the basic actions performed on
the observed container, i.e. adding, removing and updating items.
Views are updated about these actions only when calling CompleteActions().*/
#define ACTIONS_BUF_MAX_ITEMS	(2)

typedef struct _ACTION_BUF_ITEM{
	INDICES_VIEW		**p_views;
	int					views_num;
	IVIEW_UPDATE_TYPE	type;
	OBC_OBJECT_HANDLE	handle;
	OBC_OBJECT			obj;
} ACTION_BUF_ITEM;

/* A struct of a cyclic messages buffer */
typedef struct _ACTIONS_BUFFER{
	/* the buffer of the messages */
	ACTION_BUF_ITEM			actions[ACTIONS_BUF_MAX_ITEMS];
	/* the first index of unprocessed message.
	If negative the buffer is empty */
	int						first_index;
	/* the next free index to insert in, always valid index */
	int						next_free;
	/* indicator if the buffer is processed for recursive reference */
	XBOOL					is_processed;
}ACTIONS_BUFFER;

/*****************************************************************************\
\ArrayList based Containers
\*****************************************************************************/

/********************************************/
/* Definition of OBC Container as implemented
using an ArrayList */
struct _AL_CONTAINER{
	ARRAY_LIST			al;
	INDICES_VIEW		*childViews[OBC_CONTAINER_MAX_CHILD_VIEWS];
	int					childrenNum;
	OBC_LISTENER_DATA	*listeners_list[IVIEW_MAX_LISTENERS];
	int					listeners_num;
	MESSAGES_BUFFER		messages_buffer;
	ACTIONS_BUFFER		actions_buffer;
};
/********************************************/

/********************************************/
/* Globals */

// place for container objects:
static AL_CONTAINER	containersBuffer[OBC_CONTAINERS_MAX_NUM];
// entry point to next container items:
static int			containersBufferOffset = 0;

// place for the items in containers:
AL_PRE_INIT_MACRO(OBC_OBJECT, OBC_MAX_OBJECTS, itemsBuffer)
// entry point to next item:
static int			itemsBufferOffset = 0;

#define ALIGNMENT_MASK	(0x7)
/* Memory chunk that can store the data used views' functions */
static char			globalDataBuffer [OBC_VIEWS_MAX_NUM * GLOBAL_DATA_BUFFER_SIZE];
/* Offset from beginning of globalDataBuffer start from which new data can
be written. Assumes views are not deleted */
static int			dataBufferOffset = 0;

/* Check Availability Macros */

/* Check if there's empty slot for new AL_CONTAINER */
#define AL_CONTAINER_CHECK_AVAILABILTY	\
	(containersBufferOffset < OBC_CONTAINERS_MAX_NUM)
/* Check if there's enough room for AL_CONTAINER's items */
#define AL_CONTAINER_CHECK_ROOM(amount) \
	((amount) <= OBC_CONTAINERS_TOTAL_OBJECTS - itemsBufferOffset)
#define AL_CONTAINER_IS_IN_UPDATE_SESSION(p_al) \
	((p_al)->in_update_session == XTRUE)
/********************************************/

/*****************************************************************************\
\Indices Buffers - VIEWS
\*****************************************************************************/

/********************************************/
/* OBC VIEW flags */
typedef enum _F_OBC_VIEW_FLAGS{
	F_OBC_VIEW_FLAGS_NONE			= 0,
	F_OBC_VIEW_FLAGS_ENABLED		= 0x1,
	F_OBC_VIEW_FLAGS_DATA_VALID		= 0x2,
	F_OBC_VIEW_FLAGS_PARENT_SET		= 0x4,
	F_OBC_VIEW_FLAGS_DIRTY			= 0x8,
	F_OBC_VIEW_FLAGS_CAN_DISABLE	= 0x10
} F_OBC_VIEW_FLAGS;
typedef XULONG OBC_VIEW_FLAGS;
/********************************************/

/********************************************/
/* OBC VIEW DEFINITION */
struct _INDICES_VIEW{
	/* Buffer of objects' indices */
	OBC_INDICES_BUFFER			internalBuffer;
	/* Reference to the obc of this view, only
	as accessor to the container */
	AL_CONTAINER				*p_baseContainer;
	/* Pointer to the ancestor view, XNULL if there isn't */
	INDICES_VIEW				*p_parentView;
	/* Child Views */
	INDICES_VIEW				*childViews[OBC_VIEW_MAX_CHILD_VIEWS];
	int							childViewsNum;
	/* pointer to the global iterators collection */
	OBC_INDICES_BUFFER_ITERATOR	*iterators_list;
	int							iterators_num;
	/* All these functions get OBC_OBJECTS, but since
	view holds indices they need to be wrapped */
	OBC_FILTER					filterFunc;
	/* Pointer to allocated data buffer. May not be nullified */
	void						*p_data_buffer;
	int							data_size;
	OBC_COMPARE					compareFunc;
	OBC_VIEW_TYPE				type;
	OBC_VIEW_PROFILE			profile;
	/* View's flags */
	OBC_VIEW_FLAGS				flags;
	/* view's listeners */
	OBC_LISTENER_DATA			*listeners_list[IVIEW_MAX_LISTENERS];
	int							listeners_num;
};

/* View's flags checking Macros */
#define VIEW_CHECK_ENABLED(view)		\
	( (((view)->flags) & F_OBC_VIEW_FLAGS_ENABLED) != 0 )

/********************************************/

/********************************************/
/* Globals */

/* All views buffers */
static OBC_INDEX	viewsTotalBuffer[OBC_VIEWS_MAX_ELEM];
static int			viewsTotalBufferOffset = 0;

/* Macro for free spot */
#define VIEWS_TOTAL_FREE_SPOT (&viewsTotalBuffer[viewsTotalBufferOffset])

/* Views placeholders */
static INDICES_VIEW	viewsBuffer[OBC_VIEWS_MAX_NUM];
static int			viewsBufferOffset = 0;

/* Global variables for compare and filter functions wrappers  */

/* needed fields for compare wrapper:
	1. Base Container reference to translate OBC_INDEX into OBC_OBJECT.
	2. Original compare function of the view. */
static INDICES_VIEW	*compareWrapperData;

/* Check Availability Macros */

/* Check for empty slot for a view object */
#define CHECK_VIEWS_AVAILABILTY	(viewsBufferOffset < OBC_VIEWS_MAX_NUM)
/* Check if there's enough room in the indices total buffer */
#define CHECK_INDICES_AVAILABILTY(amount) \
	( (amount) <= OBC_VIEWS_MAX_ELEM - viewsTotalBufferOffset )

/********************************************/

/* Comparator typedef */
typedef int (*compare)( const void *, const void *);

static XBOOL initFlag = XFALSE;

/* global pointer to the original filter function used when filtering items
of parent view */
static OBC_FILTER original_filter = XNULL;

/* Next 2 lines is only for warning removal 'unused variable'*/
char *p_rcm_un_used_var = 0;
XULONG rcm_un_used_var = 0;
/*****************************************************************************\
\Forward Declaration and Prototypes of Private Functions
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC AL_CONTAINER* OBC_GetOBCbyItemHandle(_in_ OBC_OBJECT_HANDLE handle);
/*===========================================================================*/

PRVFUNC AL_CONTAINER * allocateContainer(_in_ int max_items);

PRVFUNC void startDynItr(_in_ OBC_INDICES_BUFFER_ITERATOR *p_itr);

PRVFUNC XBOOL defaultFilterFunc(
	_in_	OBC_OBJECT	obj,
	_in_	void*		data);

PRVFUNC OBC_GENERAL_READ_ITERATOR* getIteratorWrapping(void);

PRVFUNC void releaseIteratorWrapping(_in_ OBC_GENERAL_READ_ITERATOR	*p_itr);

/* Returns a dynamic iterator over the base container.
   Returns: X_OK or X_ERROR. Possible errors:
		-	Null parameters.
		-	Too many opened iterators */
PRVFUNC XSTATUS OBC_GetIterator(
					_in_	OBC					obc,
					_out_	OBC_READ_ITERATOR	*p_itr);

/* Releases the given iterator over the base container.
Returns: X_OK or X_ERROR. */
PRVFUNC XSTATUS OBC_ReleaseIterator(
					_in_	OBC_READ_ITERATOR	itr);

/*===========================================================================*/
PRVFUNC	void OBC_FixDataAlignment(void);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	OBC_INDEX OBC_Handle2Index(_in_	OBC_OBJECT_HANDLE	handle);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	void OBC_NotifyListeners(
	_in_ AL_CONTAINER			*p_cont,
	_in_ OBC_LISTENER_DATA		**p_list,
	_in_ int					list_size,
	_in_ OBC_LISTENER_MESSAGE	*p_message);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	void OBC_NotifyListenersImmediate(
	_in_ OBC_LISTENER_DATA		**p_list,
	_in_ int					list_size,
	_in_ OBC_LISTENER_MESSAGE	*p_message);
/*===========================================================================*/

/*****************************************************************************\
\Read Iterators functions
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC	XSTATUS READ_ITR_Init(_in_ OBC_GENERAL_READ_ITERATOR *p_itr);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS READ_ITR_GetAL(
	_in_	OBC_GENERAL_READ_ITERATOR	*p_itr,
	_out_	ARRAY_LIST					**p_al_addr);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS READ_ITR_GetElement(
	_in_	OBC_GENERAL_READ_ITERATOR	*p_itr,
	_in_	int							direction,
	_out_	OBC_OBJECT_HANDLE			*p_handle,
	_out_	OBC_OBJECT					*p_obj,
	_out_   XBOOL						*p_is_dirty);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XBOOL READ_ITR_OrigianlFilterWrapper(
	_in_ OBC_OBJECT	obj,
	_in_ void		*p_view_data,
	_in_ void		*p_specific_data);
/*===========================================================================*/

/*****************************************************************************\
	\Indices View's General functions
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_Create(
	_in_ INDICES_VIEW		**p_view_addr,
	_in_ int				view_size,
	_in_ int				num_iterators,
	_in_ XBOOL				independent_itrs);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_Clean(_in_out_ INDICES_VIEW *p_view);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_Init(
	_in_out_	INDICES_VIEW *p_view,
	_in_		AL_CONTAINER *p_cont);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_AddToParent(_in_ INDICES_VIEW	*p_view);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_RemoveFromParent(_in_ INDICES_VIEW *p_view);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_OpenParentFilteredIterator(
	_in_		INDICES_VIEW				*p_view,
	_in_out_	OBC_INDICES_BUFFER_ITERATOR	*p_indicesIterator,
	_out_		OBC_GENERAL_READ_ITERATOR	*p_read_itr);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_CloseParentIterator(
	_in_	OBC_GENERAL_READ_ITERATOR	*p_read_itr);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_GetViewData(
	_in_	INDICES_VIEW	*p_view,
	_out_	void			**p_data);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_FindInParentNextItem(
	_in_	INDICES_VIEW		*p_view,
	_in_	OBC_OBJECT			*p_item,
	_out_	OBC_OBJECT_HANDLE	*p_handle,
	_out_	OBC_OBJECT			*p_obj);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_UpdateAllChildViews(
	_in_ INDICES_VIEW		**p_views,
	_in_ int				views_num,
	_in_ IVIEW_UPDATE_TYPE	type,
	_in_ OBC_OBJECT			obj,
	_in_ OBC_OBJECT_HANDLE	handle);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_CacheUpdate(
	_in_ ACTIONS_BUFFER		*p_actions_buf,
	_in_ INDICES_VIEW		**p_views,
	_in_ int				views_num,
	_in_ IVIEW_UPDATE_TYPE	type,
	_in_ OBC_OBJECT			obj,
	_in_ OBC_OBJECT_HANDLE	handle);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_Update(
	_in_ INDICES_VIEW		*p_view,
	_in_ IVIEW_UPDATE_TYPE	type,
	_in_ OBC_OBJECT			obj,
	_in_ OBC_OBJECT_HANDLE	handle);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_DirtyView(
	_in_ INDICES_VIEW *p_view);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_GetIterator(
	_in_	INDICES_VIEW  *p_view,
	_out_	OBC_INDICES_BUFFER_ITERATOR	**p_itr_addr);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_ReleaseIterator(
	_in_ OBC_INDICES_BUFFER_ITERATOR *p_itr);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_DirtyIterators(
	_in_ INDICES_VIEW *p_view);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_RemoveItemFromIterators(
	_in_ INDICES_VIEW		*p_view,
	_in_ OBC_OBJECT_HANDLE	handle,
	_in_ int				position);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_AddItem(
	_in_ INDICES_VIEW		*p_view,
	_in_ OBC_OBJECT_HANDLE	handle,
	_in_ OBC_OBJECT			obj,
	_in_ int				position);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_RemoveItem(
	_in_ INDICES_VIEW		*p_view,
	_in_ OBC_OBJECT_HANDLE	handle,
	_in_ int				position,
	_in_ XBOOL				include_snapshots);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_UpdateItemAdded(
	_in_out_	INDICES_VIEW		*p_view,
	_in_		OBC_OBJECT			obj,
	_in_		OBC_OBJECT_HANDLE	handle);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_UpdateItemRemoved(
	_in_out_	INDICES_VIEW		*p_view,
	_in_		OBC_OBJECT_HANDLE	handle);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_UpdateItemProperty(
	_in_out_	INDICES_VIEW		*p_view,
	_in_		OBC_OBJECT			obj,
	_in_		OBC_OBJECT_HANDLE	handle);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_HandleUpdatePropertyInSorted(
	_in_ INDICES_VIEW		*p_view,
	_in_ OBC_OBJECT_HANDLE	handle,
	_in_ OBC_OBJECT			obj,
	_in_ int				current_position);
/*===========================================================================*/

/*****************************************************************************\
\Indices View's Building and update Functions by profiles
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_Standard_Build(_in_out_ INDICES_VIEW *p_view);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_LeastN_Build(_in_out_ INDICES_VIEW *p_view);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_LeastN_Complement(_in_out_ INDICES_VIEW *p_view);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_Single_Build(_in_out_ INDICES_VIEW *p_view);
/*===========================================================================*/

/*****************************************************************************\
\Compare and Filter Wrappers
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC	int compareFuncWrapper(const void * elem1, const void * elem2);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS index2object(
	_in_	INDICES_VIEW	*p_view,
	_in_	OBC_INDEX		array_index,
	_out_	OBC_OBJECT		*p_obj);
/*===========================================================================*/

/*****************************************************************************\
\Set of functions to deal with Indices Buffers' Iterators.
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_Create(
	_out_	OBC_INDICES_BUFFER_ITERATOR	*p_itr,
	_in_	OBC_INDICES_BUFFER			*p_ibuf);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_Start(
	_out_	OBC_INDICES_BUFFER_ITERATOR	*p_itr,
	_in_	OBC_INDICES_BUFFER			*p_ibuf,
	_in_	AL_CONTAINER				*p_cont);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_Clean(_in_ OBC_INDICES_BUFFER_ITERATOR	*p_itr);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_End(_in_ OBC_INDICES_BUFFER_ITERATOR *p_itr);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XBOOL IBUF_ITR_IsFree(_in_ OBC_INDICES_BUFFER_ITERATOR *p_itr);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_SetDirty(_in_ OBC_INDICES_BUFFER_ITERATOR *p_itr);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_ItemRemoved(
	_in_ OBC_INDICES_BUFFER_ITERATOR	*p_itr,
	_in_ int							array_index);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_RemoveItemFromBuffer(
	_in_ OBC_INDICES_BUFFER_ITERATOR	*p_itr,
	_in_ OBC_INDEX						array_index);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_GetPrev(
	_in_	OBC_INDICES_BUFFER_ITERATOR	*p_itr,
	_out_	OBC_OBJECT_HANDLE			*p_handle);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC int IBUF_ITR_NumPrev(_in_ OBC_INDICES_BUFFER_ITERATOR *p_itr);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_GetNext(
	_in_	OBC_INDICES_BUFFER_ITERATOR	*p_itr,
	_out_	OBC_OBJECT_HANDLE			*p_handle);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC int IBUF_ITR_NumNext(_in_ OBC_INDICES_BUFFER_ITERATOR *p_itr);
/*===========================================================================*/

/*****************************************************************************\
\Set of auxilliary functions to deal with Indices Buffers (IBUF).
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_Create(
	_out_	OBC_INDICES_BUFFER	*p_ibuf,
	_in_	int					size);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_Clean(_in_out_ OBC_INDICES_BUFFER *p_ibuf);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_Copy(
	_out_	OBC_INDICES_BUFFER *p_trg,
	_in_	OBC_INDICES_BUFFER *p_src);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_AddItem(
	_in_ OBC_INDICES_BUFFER	*p_ibuf,
	_in_ OBC_INDEX			item,
	_in_ int				array_index);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_RemoveItem(
	_in_ OBC_INDICES_BUFFER	*p_ibuf,
	_in_ int				array_index);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC int IBUF_FindItem(
	_in_	OBC_INDICES_BUFFER	*p_ibuf,
	_in_	OBC_INDEX			item);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC int IBUF_FindItemInSorted(
	_in_	OBC_INDICES_BUFFER	*p_ibuf,
	_in_	OBC_INDEX			item,
	_in_	INDICES_VIEW		*p_compareWrapper,
	_out_	XBOOL				*p_found);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_Sort(
	_in_	OBC_INDICES_BUFFER	*p_ibuf,
	_in_	INDICES_VIEW		*p_compareWrapper);
/*===========================================================================*/

/* Algorithm for a binary search on an array that returns the
  index in which the new element (key) is to be inserted. Precondition -
  The array is already sorted.
  \Parameters:
      \- key : The new element to insert to the array.
      \- base : Pointer to the beginning of the array.
      \- num : Number of items in the array.
      \- width : size of each entry in the array
      \- compareFunc : Comparator used to compare between items.
      \- found : denote whether item is already stored in the array.
  \Returns: The index in which the new element should be placed. */
PRVFUNC int bin_search(
			   const void	*key,
			   const void	*base,
			   size_t	num,
			   size_t	width,
			   compare	compareFunc,
			   XBOOL	*found
			   );

/*===========================================================================*/
/* Messages buffer functions */
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS MESSAGES_BUFFER_Init(_out_ MESSAGES_BUFFER *p_msg_buf);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS MESSAGES_BUFFER_AddMessage(
	_in_out_	MESSAGES_BUFFER			*p_msg_buf,
	_in_		OBC_LISTENER_DATA		*p_listener_data,
	_in_		OBC_LISTENER_MESSAGE	*p_message);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS MESSAGES_BUFFER_Process(_in_out_ MESSAGES_BUFFER *p_msg_buf);
/*===========================================================================*/

/*===========================================================================*/
/* Actions buffer functions */
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC void ACTIONS_BUFFER_Init(_out_ ACTIONS_BUFFER *p_action_buf);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS ACTIONS_BUFFER_AddAction(
	_in_out_	ACTIONS_BUFFER			*p_action_buf,
	_in_		INDICES_VIEW			**p_views,
	_in_		int						views_num,
	_in_		IVIEW_UPDATE_TYPE		type,
	_in_		OBC_OBJECT				obj,
	_in_		OBC_OBJECT_HANDLE		handle);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS ACTIONS_BUFFER_Process(_in_out_ ACTIONS_BUFFER *p_action_buf);
/*===========================================================================*/

/*****************************************************************************\
\Implementation of Public Functions
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_Init(void)
{
	XDEBUG_DEFINE_FUNC(OBC_Init)
	XSTATUS stat = X_OK;

	/* validate OBC is not already initialized */
	if (initFlag == XTRUE)
	{
		XDEBUG_ASSERT_ZERO("OBC already initialized");
		XERR_RAISE(stat, X_ERROR);
	}

	initFlag = XTRUE;

	/* init of iterators wrappers AL */
	AL_INIT_MACRO(
		itrWrappersAL,
		OBC_GENERAL_READ_ITERATOR,
		OBC_TOTAL_ITERATORS_NUM,
		itrWrpBuf);

	/* init of listeners buffers */
	AL_INIT_MACRO(obc_listeners_AL, OBC_LISTENER_DATA,
		OBC_MAX_LISTENERS, listeners_buf);

	OBC_FixDataAlignment();

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS OBC_Term(void)
{
	initFlag = XFALSE;
	global_ibuf_itr_pool_entry = 0;
	snpItrsIndxBufOffset = 0;
	containersBufferOffset = 0;
	itemsBufferOffset = 0;
	dataBufferOffset = 0;
	viewsTotalBufferOffset = 0;
	viewsBufferOffset = 0;

	/* Next 2 lineã is only for warning removal 'unused variable'*/
	RCM_ARGSUSED_PVOID(p_rcm_un_used_var);
	RCM_ARGSUSED_INT(rcm_un_used_var);

	return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS OBC_Create(
						   _in_		int		max_items,
						   _out_	OBC		*p_obc
						   )
{
	XDEBUG_DEFINE_FUNC(OBC_Create)

	XSTATUS stat = X_OK;

	/* An observed container of size 0 is illegal (and has no merit) */
	XERR_AB(max_items > 0);

	*p_obc = allocateContainer(max_items);
	XERR_AB(p_obc != XNULL);

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		*p_obc = XNULL;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS OBC_Clean(_in_ OBC obc)
{
	XDEBUG_DEFINE_FUNC(OBC_Clean)

	XSTATUS					stat = X_OK;
	AL_CONTAINER			*p_cont;
	OBC_LISTENER_MESSAGE	message;
	AL_ITERATOR				*p_itr = XNULL;
	ARRAY_LIST_HANDLE		handle;

	XDEBUG_ASSERT(obc);

	p_cont = (AL_CONTAINER *)obc;

	/* open iterator and clean the ArrayList */
	stat = AL_GetIterator(&p_cont->al, &p_itr);
	XERR_AB(stat == X_OK && p_itr);

	do{
		stat = AL_Iterator_GetNext(p_itr, &handle);
		XERR_OK_AB(stat);

		if(handle != AL_ILLEGAL_HANDLE)
		{
			stat = AL_RemoveElem(&p_cont->al, handle);
			XERR_OK_AB(stat);
		}
	}while(handle != AL_ILLEGAL_HANDLE);

	/* send messages to listeners */
	message.event = E_OBC_LISTENER_EVENT_CLEANED;
	OBC_NotifyListenersImmediate(p_cont->listeners_list, p_cont->listeners_num, &message);

	/* call all child views to clean */
	stat = IVIEW_UpdateAllChildViews(
		p_cont->childViews, p_cont->childrenNum,
		E_IVIEW_UPDATE_TYPE_CLEAN, XNULL, OBC_ILLEGAL_HANDLE);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	/* close opened iterator */
	if(p_itr)
	{
		stat = AL_CloseIterator(p_itr);
		XDEBUG_ASSERT(stat == X_OK);
	}

	return stat;
}


PUBFUNC XSTATUS OBC_AddItem(
							_in_	OBC					obc,
							_in_	OBC_OBJECT			obj,
							_out_	OBC_OBJECT_HANDLE	*p_handle
							)
{
	XDEBUG_DEFINE_FUNC(OBC_AddItem)

	XSTATUS					stat = X_OK;
	AL_CONTAINER			*p_cont;
	OBC_LISTENER_MESSAGE	message;

	p_cont = (AL_CONTAINER *)obc;

	stat = AL_AddElem(&(p_cont->al), &obj, p_handle);
	XERR_OK_AB(stat);

	/* send messages to listeners */
	message.payload.handle = *p_handle;
	message.event = E_OBC_LISTENER_EVENT_ITEM_ADDED;
	OBC_NotifyListeners(p_cont,
		p_cont->listeners_list, p_cont->listeners_num, &message);

	stat = IVIEW_CacheUpdate(
		&(p_cont->actions_buffer),
		p_cont->childViews,
		p_cont->childrenNum,
		E_IVIEW_UPDATE_TYPE_ITEM_ADDED,
		obj,
		*p_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_handle = OBC_ILLEGAL_HANDLE;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS OBC_RemoveItem(_in_ OBC_OBJECT_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC(OBC_RemoveItem)

	XSTATUS					stat = X_OK;
	AL_CONTAINER			*p_cont;
	OBC_LISTENER_MESSAGE	message;

	p_cont = OBC_GetOBCbyItemHandle(handle);

	if(!p_cont)
	{
		XDEBUG_ASSERT_ZERO("unknown handle");
		XERR_RAISE(stat, X_ERROR);
	}

	stat = AL_RemoveElem(&(p_cont->al), handle );
	XERR_OK_AB(stat);

	/* send messages to listeners */
	message.payload.handle = handle;
	message.event = E_OBC_LISTENER_EVENT_ITEM_REMOVED;
	OBC_NotifyListeners(p_cont,
		p_cont->listeners_list, p_cont->listeners_num, &message);

	stat = IVIEW_CacheUpdate(
		&(p_cont->actions_buffer),
		p_cont->childViews,
		p_cont->childrenNum,
		E_IVIEW_UPDATE_TYPE_ITEM_REMOVED,
		XNULL,
		handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS OBC_RetrieveObject(
	_in_	OBC_OBJECT_HANDLE	handle,
	_out_	OBC_OBJECT			*p_object)
{
	XDEBUG_DEFINE_FUNC(OBC_RetrieveObject)

	XSTATUS		stat = X_OK;
	void		*p_AL_elem;
	AL_CONTAINER	*p_cont = XNULL;

	XDEBUG_ASSERT(p_object);

	p_cont = OBC_GetOBCbyItemHandle(handle);

	if(!p_cont)
	{
		XDEBUG_LOW_REPORT_0(0u, "unknown handle");
		XERR_RAISE(stat, X_ERROR);
	}

	/** After this call, p_AL_elem will be pointed to a memory
	chunk holding the address of the true job. */
	stat = AL_GET_ELEM( &p_cont->al, handle, &p_AL_elem);
	XERR_OK_GO(stat);

	*p_object = *(OBC_OBJECT*)p_AL_elem;

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_object = XNULL;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS OBC_LocateHandle(
								 _in_	OBC					obc,
	_in_	OBC_FILTER			filter,
								 _in_	void				*data,
	_out_	OBC_OBJECT_HANDLE	*p_handle)
{
	XDEBUG_DEFINE_FUNC(OBC_LocateHandle)

	XSTATUS stat = X_OK;
	ARRAY_LIST	*p_al;

	/* Safe init */
	*p_handle = OBC_ILLEGAL_HANDLE;

	p_al = &((AL_CONTAINER *)obc)->al;

	stat = AL_GetHandleByElem(p_al, filter, data, p_handle);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS OBC_CreateView(
	_in_	int					max_items,
	_in_	int					max_iterators,
	_in_	OBC_FILTER			filterFunc,
	_in_	OBC_COMPARE			compareFunc,
	_in_	OBC_VIEW_TYPE		type,
	_in_	OBC_VIEW_PROFILE	profile,
	_in_	int					data_size,
	_in_	XBOOL				can_disable,
	_out_	OBC_VIEW			*p_view)
{
	XDEBUG_DEFINE_FUNC(OBC_CreateView)

	XSTATUS			stat = X_OK;
	INDICES_VIEW	*p_newView = XNULL;
	XBOOL			independent_itr = XFALSE;

	/* ensuring null values */
	XDEBUG_ASSERT(p_view);

	/* return value init */
	*p_view = XNULL;

	switch(type)
	{
	case E_OBC_VIEW_TYPE_SNAPSHOT:
		independent_itr = XFALSE;
		break;
	case E_OBC_VIEW_TYPE_DYNAMIC:
		independent_itr = XTRUE;
		break;
	default:
		XDEBUG_ASSERT_ZERO("not supposed to happen");
	}

	/* ensuring that if this is single item view it must be snapshot */
	XERR_AB(profile != E_OBC_VIEW_PROFILE_SINGLE_ITEM ||
		type == E_OBC_VIEW_TYPE_SNAPSHOT);

	/* create the view */
	stat = IVIEW_Create(&p_newView, max_items, max_iterators, independent_itr);
	XERR_AB(stat == X_OK && p_newView);

	/* Init values */
	p_newView->childViewsNum = 0;
	p_newView->type = type;
	p_newView->profile = profile;
	p_newView->listeners_num = 0;
	p_newView->p_parentView = XNULL;

	/* init flags */
	p_newView->flags = F_OBC_VIEW_FLAGS_NONE;
	if(can_disable)
	{
		p_newView->flags |= F_OBC_VIEW_FLAGS_CAN_DISABLE;
	}

	/* Set view functions */
	p_newView->filterFunc = (filterFunc == XNULL) ?
		defaultFilterFunc : filterFunc;
	p_newView->compareFunc = (compareFunc == XNULL) ?
		XNULL : compareFunc;

	/* Set view data */
	p_newView->p_data_buffer = globalDataBuffer + dataBufferOffset;
	XERR_AB( (void *)(p_newView->p_data_buffer) < (void *)(globalDataBuffer +
		(OBC_VIEWS_MAX_NUM * GLOBAL_DATA_BUFFER_SIZE) * sizeof(char)) );

	memset (p_newView->p_data_buffer, 0, data_size);
	p_newView->data_size = data_size;

	dataBufferOffset += data_size;
	OBC_FixDataAlignment();

	*p_view = p_newView;

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_view = XNULL;
	}

	return stat;
}


PUBFUNC XSTATUS OBC_View_GetIterator(
					_in_	OBC					obc,
					_in_	OBC_VIEW			view,
					_out_	OBC_READ_ITERATOR	*p_itr)
{
	XDEBUG_DEFINE_FUNC(OBC_View_GetIterator)

	XSTATUS stat = X_OK;

	INDICES_VIEW	*p_view;
	OBC_INDICES_BUFFER_ITERATOR	*p_idxItr;
	OBC_GENERAL_READ_ITERATOR	*p_itrWrp;

	if (view == OBC_DEFAULT_VIEW)
	{
		stat = OBC_GetIterator(obc, p_itr);
		XERR_OK_AB(stat);
	}
	else
	{
		XERR_AB(ITR_WRPS_CHECK_AVAILABILTY);

		p_view = (INDICES_VIEW*)view; /* Cast view */

		stat = IVIEW_GetIterator(p_view, &p_idxItr);
		XERR_OK_AB(stat);

		if(!p_idxItr)
		{
			XERR_RAISE(stat, X_ERROR);
		}

		p_itrWrp = getIteratorWrapping();
		p_itrWrp->type = E_OBC_INTERNAL_ITERATOR_INDICES_BUFFER;
		p_itrWrp->internalIterator.p_indicesIterator = p_idxItr;

		*p_itr = (OBC_READ_ITERATOR *)p_itrWrp;
	} /* else - indices iterator required */

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_itr = XNULL;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS OBC_View_GetFilteredIterator(
	_in_	OBC					obc,
	_in_	OBC_VIEW			view,
	_in_	void				*p_data,
	_in_	ITERATOR_FILTER		filter,
	_out_	OBC_READ_ITERATOR	*p_itr)
{
	XDEBUG_DEFINE_FUNC(OBC_View_GetFilteredIterator)

	XSTATUS						stat = X_OK;
	OBC_GENERAL_READ_ITERATOR	*p_filtered_itr;
	INDICES_VIEW				*p_view = (INDICES_VIEW*)view;

	stat = OBC_View_GetIterator(obc, view, p_itr);
	XERR_OK_AB(stat);

	p_filtered_itr = (OBC_GENERAL_READ_ITERATOR *)*p_itr;

	/* ensuring validity */
	XDEBUG_ASSERT(filter);

	p_filtered_itr->filter = filter;
	p_filtered_itr->p_filter_data = p_data;

	/* setting the iterator's view data */
	if(p_view)
	{
		p_filtered_itr->p_view_data = p_view->p_data_buffer;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}


PUBFUNC XSTATUS OBC_View_ReleaseIterator(
	_in_	OBC_READ_ITERATOR	itr)
{
	XDEBUG_DEFINE_FUNC(OBC_View_ReleaseIterator)

	XSTATUS stat = X_OK;
	OBC_GENERAL_READ_ITERATOR	*p_itr;

	/* ensuring null values */
	XERR_AB(itr != XNULL);

	p_itr = (OBC_GENERAL_READ_ITERATOR *)itr;
	/* Check that iterator is really a view iterator and that it wasn't
	already freed */
	switch(p_itr->type)
	{
	case E_OBC_INTERNAL_ITERATOR_INDICES_BUFFER:
		stat = IVIEW_ReleaseIterator(
			p_itr->internalIterator.p_indicesIterator);
		XERR_OK_AB(stat);

		releaseIteratorWrapping(p_itr);
		break;

	case E_OBC_INTERNAL_ITERATOR_ARRAY_LIST:
		stat = OBC_ReleaseIterator(p_itr);
		XERR_OK_AB(stat);

		break;
	default:
		XDEBUG_ASSERT_ZERO("unknown iterator");
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

PUBFUNC XSTATUS OBC_Iterator_GetNext(
	_in_	OBC_READ_ITERATOR	itr,
	_in_	int					num_next,
	_out_	OBC_OBJECT_HANDLE	*p_handles,
	_out_	int					*p_num_returned,
	_out_	XBOOL				*p_is_dirty)
{
	XDEBUG_DEFINE_FUNC(OBC_Iterator_GetNext)

	XSTATUS						stat = X_OK;
	OBC_GENERAL_READ_ITERATOR	*p_read_itr = (OBC_GENERAL_READ_ITERATOR *)itr;
	OBC_OBJECT_HANDLE			current_handle;

	XERR_AB(itr != XNULL && num_next > 0);

	*p_num_returned = 0;

	do
	{
		stat = READ_ITR_GetElement(
			p_read_itr, 1 /* positive for next */, &current_handle,
			XNULL /* object not required */, p_is_dirty);
		XERR_OK_AB(stat);

		if(current_handle != OBC_ILLEGAL_HANDLE)
		{
			XDEBUG_ASSERT(*p_num_returned < num_next);
			p_handles[*p_num_returned] = current_handle;
			++(*p_num_returned);
		}
	}
	while(current_handle != OBC_ILLEGAL_HANDLE && *p_num_returned < num_next);

	/* Check if iteration succeeded, i.e. any elements returned */
	if (*p_num_returned == 0)
	{
		*p_num_returned = OBC_ITERATOR_NO_MORE_ELEMENTS;
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_num_returned = 0;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS OBC_Iterator_HasNext(
	_in_	OBC_READ_ITERATOR	itr,
	_out_	XBOOL				*p_has_next)
{
	XDEBUG_DEFINE_FUNC(OBC_Iterator_HasNext)

	XSTATUS						stat = X_OK;
	OBC_GENERAL_READ_ITERATOR	*p_read_itr = (OBC_GENERAL_READ_ITERATOR *)itr;

	/* return value init */
	*p_has_next = XFALSE;

	if(p_read_itr->filter)
	{
		XDEBUG_ASSERT_ZERO("not implemented for filtered iterator");
		XERR_RAISE(stat, X_ERROR);
	}

	switch(p_read_itr->type)
	{
	case E_OBC_INTERNAL_ITERATOR_ARRAY_LIST:
		stat = AL_Iterator_HasNext(
			p_read_itr->internalIterator.p_AL_Iterator, p_has_next);
		XERR_OK_AB(stat);
		break;
	case E_OBC_INTERNAL_ITERATOR_INDICES_BUFFER:
		if(IBUF_ITR_NumNext(p_read_itr->internalIterator.p_indicesIterator))
		{
			*p_has_next = XTRUE;
		}
		break;
	default:
		XDEBUG_ASSERT_ZERO("unknown type");
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_has_next = XFALSE;
	}

	return stat;
}

PUBFUNC XSTATUS OBC_Iterator_GetPrev(
	_in_	OBC_READ_ITERATOR	itr,
	_in_	int					num_next,
	_out_	OBC_OBJECT_HANDLE	*p_handles,
	_out_	int					*p_num_returned,
	_out_	XBOOL				*p_is_dirty)
{
	XDEBUG_DEFINE_FUNC(OBC_Iterator_GetPrev)

	XSTATUS						stat = X_OK;
	OBC_GENERAL_READ_ITERATOR	*p_read_itr = (OBC_GENERAL_READ_ITERATOR *)itr;
	OBC_OBJECT_HANDLE			current_handle;

	XERR_AB(itr != XNULL && num_next > 0);

	*p_num_returned = 0;

	do
	{
		stat = READ_ITR_GetElement(
			p_read_itr, -1 /* negative for prev */, &current_handle,
			XNULL /* object is not required */, p_is_dirty);
		XERR_OK_AB(stat);

		if(current_handle != OBC_ILLEGAL_HANDLE)
		{
			p_handles[*p_num_returned] = current_handle;
			++(*p_num_returned);
		}
	}
	while(current_handle != OBC_ILLEGAL_HANDLE && *p_num_returned < num_next);

	/* Check if iteration succeeded, i.e. any elements returned */
	if (*p_num_returned == 0)
	{
		*p_num_returned = OBC_ITERATOR_NO_MORE_ELEMENTS;
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_num_returned = 0;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS OBC_Iterator_HasPrev(
	_in_	OBC_READ_ITERATOR	itr,
	_out_	XBOOL			*p_has_prev)
{
	XDEBUG_DEFINE_FUNC(OBC_Iterator_HasPrev)

	XSTATUS						stat = X_OK;
	OBC_GENERAL_READ_ITERATOR	*p_read_itr = (OBC_GENERAL_READ_ITERATOR *)itr;

	/* return value init */
	*p_has_prev = XFALSE;

	if(p_read_itr->filter)
	{
		XDEBUG_ASSERT_ZERO("not implemented for filtered iterator");
		XERR_RAISE(stat, X_ERROR);
	}

	switch(p_read_itr->type)
	{
	case E_OBC_INTERNAL_ITERATOR_ARRAY_LIST:
		stat = AL_Iterator_HasPrev(
			p_read_itr->internalIterator.p_AL_Iterator, p_has_prev);
		XERR_OK_AB(stat);
		break;
	case E_OBC_INTERNAL_ITERATOR_INDICES_BUFFER:
		if(IBUF_ITR_NumPrev(p_read_itr->internalIterator.p_indicesIterator))
		{
			*p_has_prev = XTRUE;
		}
		break;
	default:
		XDEBUG_ASSERT_ZERO("unknown type");
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_has_prev = XFALSE;
	}

	return stat;
}

PUBFUNC XSTATUS OBC_Iterator_GetSize(
					_in_	OBC_READ_ITERATOR	itr,
					_out_	int					*p_size)
{
	XDEBUG_DEFINE_FUNC(OBC_Iterator_GetSize)

	XSTATUS stat = X_OK;

	OBC_GENERAL_READ_ITERATOR	*p_readItr;

	/* Safe init */
	*p_size = 0;

	/* Check parameter validity */
	if(itr == XNULL)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	/* Cast iterator */
	p_readItr = (OBC_GENERAL_READ_ITERATOR *)itr;

	if(p_readItr->type == E_OBC_INTERNAL_ITERATOR_INDICES_BUFFER)
	{
		*p_size = p_readItr->internalIterator.p_indicesIterator->p_indices->size;
	}
	else
	{
		stat = AL_GetSize(p_readItr->internalIterator.p_AL_Iterator->p_al, p_size);
		XERR_OK_GO(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS OBC_UpdateObject(_in_ OBC_OBJECT_HANDLE	handle)
{
	XDEBUG_DEFINE_FUNC(OBC_UpdateObject)

	XSTATUS		stat = X_OK;
	OBC_OBJECT	obj;

	/* Pointer to the actual structure the obc represents */
	AL_CONTAINER	*p_cont = XNULL;

	stat = OBC_RetrieveObject(handle, &obj);
	XERR_OK_AB(stat);

	p_cont = OBC_GetOBCbyItemHandle(handle);

	/* double check */
	XDEBUG_ASSERT(p_cont);

	/* update child views */
	stat = IVIEW_CacheUpdate(
		&(p_cont->actions_buffer),
		p_cont->childViews,
		p_cont->childrenNum,
		E_IVIEW_UPDATE_TYPE_PROPERTY_CHANGED,
		obj,
		handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS OBC_CompleteActions(void)
{
	XDEBUG_DEFINE_FUNC(OBC_CompleteActions)

	XSTATUS stat = X_ERROR;
	AL_CONTAINER	*p_cont;
	int				i;

	for(i = 0 ; i < containersBufferOffset ; ++i)
	{
		p_cont = &containersBuffer[i];

	/* Process actions cache (update views) */
	stat = ACTIONS_BUFFER_Process (&(p_cont->actions_buffer));
	XERR_OK_AB(stat);

	/* call to process the messages buffer */
	stat = MESSAGES_BUFFER_Process(&p_cont->messages_buffer);
	XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

PUBFUNC XSTATUS OBC_View_SetData(
								 _in_	OBC_VIEW	view,
								 _in_	void		*p_data)
{
	XDEBUG_DEFINE_FUNC(OBC_View_SetData)

	XSTATUS stat = X_OK;

	INDICES_VIEW	*p_view;
	/* If view is null it is an error */
	XERR_AB(view != XNULL);

	p_view = (INDICES_VIEW*)view; /* Cast to indices view */
	/* Check that view is disabled - otherwise it is considered an error */
	XERR_AB(VIEW_CHECK_ENABLED(p_view) != XTRUE);

	/* If data given is null - reset user data. */
	if (p_data == XNULL)
	{
		/* mark that data is invalid */
		(p_view->flags) &= ~F_OBC_VIEW_FLAGS_DATA_VALID;
	}
	else
	{
		/* Copy given data and mark that data is valid */
		memcpy (p_view->p_data_buffer, p_data, p_view->data_size);
		(p_view->flags) |= F_OBC_VIEW_FLAGS_DATA_VALID;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS OBC_View_SetParent(
								   _in_ OBC_VIEW view,
								   _in_ OBC_VIEW parent_view)
{
	XDEBUG_DEFINE_FUNC(OBC_View_SetParent)

	XSTATUS			stat = X_OK;
	INDICES_VIEW	*p_view;

	XERR_AB(view != XNULL);

	/* Cast to indices view */
	p_view = (INDICES_VIEW*)view;

	(p_view->flags) |= F_OBC_VIEW_FLAGS_PARENT_SET;

	p_view->p_parentView = (INDICES_VIEW*)parent_view;

	XDEBUG_EXIT_POINT;

	return stat;
}

PUBFUNC XSTATUS OBC_View_Enable(
	_in_	OBC_VIEW	view,
	_in_	OBC			obc,
	_in_	OBC_VIEW	parent_view,
	_in_	void		*p_data)
{
	XDEBUG_DEFINE_FUNC(OBC_View_Enable)

	/* This is actually IVIEW_Enable function */

	XSTATUS					stat = X_OK;
	INDICES_VIEW			*p_view;
	OBC_LISTENER_MESSAGE	message;

	/* Check parameters validity */
	XDEBUG_ASSERT(view && obc);

	/* Cast to indices view */
	p_view = (INDICES_VIEW*)view;
	/* Check that view is not already enabled */
	XERR_AB(VIEW_CHECK_ENABLED(p_view) == XFALSE);

	/* set data and parent */
	stat = OBC_View_SetData(view, p_data);
	XERR_OK_AB(stat);
	stat = OBC_View_SetParent(view, parent_view);
	XERR_OK_AB(stat);

	/* init the view */
	stat = IVIEW_Init(p_view, obc);
	XERR_OK_AB(stat);

	/* Link the view to its parent - this will fail if no parent is declared*/
	stat = IVIEW_AddToParent(p_view);
	XERR_OK_AB(stat);

	/* Denote view as enabled */
	p_view->flags |= F_OBC_VIEW_FLAGS_ENABLED;

	/* Build view */
	switch(p_view->profile)
	{
	case E_OBC_VIEW_PROFILE_STANDARD:
		stat = IVIEW_Standard_Build(p_view);
		XERR_OK_AB(stat);
		break;
	case E_OBC_VIEW_PROFILE_LEAST_N:
		stat = IVIEW_LeastN_Build(p_view);
		XERR_OK_AB(stat);
		break;
	case E_OBC_VIEW_PROFILE_SINGLE_ITEM:
		stat = IVIEW_Single_Build(p_view);
		XERR_OK_AB(stat);
		break;
	default:
		XDEBUG_ASSERT_ZERO("not supposed to happen");
	}

	/* send message to listeners */
	message.event = E_OBC_LISTENER_EVENT_VIEW_ENABLED;
	OBC_NotifyListenersImmediate(
		p_view->listeners_list, p_view->listeners_num, &message);

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		/* unset enabled flag */
		(p_view->flags) &= ~F_OBC_VIEW_FLAGS_ENABLED;
	}

	return stat;
}

PUBFUNC XSTATUS OBC_View_Disable(_in_	OBC_VIEW	view)
{
	XDEBUG_DEFINE_FUNC(OBC_View_Disable)

	XSTATUS			stat = X_OK;
	INDICES_VIEW	*p_view;
	/* general index */
	int				i;
	/* dummy */
	OBC_LISTENER_MESSAGE message;

	/* Check parameters validity */
	XERR_AB(view != XNULL);

	p_view = (INDICES_VIEW*)view; /* Cast to indices view */

	/* check if this view can be disabled */
	XERR_AB(p_view->flags & F_OBC_VIEW_FLAGS_CAN_DISABLE);

	/* Check that view is not already disabled */
	XERR_AB(VIEW_CHECK_ENABLED(p_view) == XTRUE);

	/* check there are no child views */
	XERR_AB(p_view->childViewsNum == 0);

	/* ensuring all iterators are closed */
	for(i = 0 ; i < p_view->iterators_num ; i++)
	{
		if(!IBUF_ITR_IsFree(&p_view->iterators_list[i]))
		{
			XDEBUG_ASSERT_ZERO("trying to disable view with opened iterator");
			XERR_RAISE(stat, X_ERROR);
		}
	}

	/* remove the view from its parent - this will fail if no parent is
	declared */
	stat = IVIEW_RemoveFromParent(p_view);
	XERR_OK_AB(stat);

	/* Denote no parent is defined for this view */
	(p_view->flags) &= ~F_OBC_VIEW_FLAGS_PARENT_SET;

	/* Denote view as disabled */
	(p_view->flags) &= ~F_OBC_VIEW_FLAGS_ENABLED;

	/* send message to listeners */
	message.event = E_OBC_LISTENER_EVENT_VIEW_DISABLED;
	OBC_NotifyListenersImmediate(
		p_view->listeners_list, p_view->listeners_num, &message);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS OBC_View_AddListener(
	_in_	OBC					obc,
	_in_	OBC_VIEW			view,
	_in_	OBC_VIEW_LISTENER	listener,
	_in_	void				*p_data,
	_out_   OBC_LISTENER_HANDLE	*p_handle)
{
	XDEBUG_DEFINE_FUNC(OBC_View_AddListener)

	XSTATUS				stat = X_OK;
	INDICES_VIEW		*p_view;
	AL_CONTAINER		*p_cont;
	XBOOL				list_full;
	OBC_LISTENER_DATA	listener_data;
	OBC_LISTENER_DATA	**p_listeners_list;
	int					*p_listeners_num;

	/* Cast to indices view */
	p_view = (INDICES_VIEW*)view;

	/* Cast the OBC to AL_CONTAINER */
	p_cont = (AL_CONTAINER *)obc;

	if(p_view == XNULL)
	{
		p_listeners_list	= p_cont->listeners_list;
		p_listeners_num		= &p_cont->listeners_num;
	}
	else
	{
		p_listeners_list	= p_view->listeners_list;
		p_listeners_num		= &p_view->listeners_num;
	}

	/* ensuring there's enough room for this listener */
	XERR_AB(*p_listeners_num < IVIEW_MAX_LISTENERS);

	stat = AL_IsFull(&obc_listeners_AL, &list_full);
	XERR_OK_AB(stat);

	XERR_AB(!list_full);

	/* prepare the listener data object */
	listener_data.listener	= listener;
	listener_data.p_data	= p_data;
	listener_data.p_iview	= p_view;

	/* inserting the new listener to the main list */
	stat = AL_AddElem(&obc_listeners_AL, &listener_data, p_handle);
	XERR_OK_AB(stat);

	/* register the listener's pointer with the view */
	stat = AL_GET_ELEM(
		&obc_listeners_AL, *p_handle, &p_listeners_list[*p_listeners_num]);
	XERR_OK_AB(stat);
	++(*p_listeners_num);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS OBC_View_RemoveListener(
	_in_	OBC					obc,
	_in_   OBC_LISTENER_HANDLE	handle)
{
	XDEBUG_DEFINE_FUNC(OBC_View_RemoveListener)

	XSTATUS				stat = X_OK;
	OBC_LISTENER_DATA	*p_listener_data;
	/* general index */
	int					i;
	/* listeners list variables */
	AL_CONTAINER		*p_cont;
	OBC_LISTENER_DATA	**p_listeners_list;
	int					*p_listeners_num;

	/* Cast the OBC to AL_CONTAINER */
	p_cont = (AL_CONTAINER *)obc;

	/* get the listener data */
	stat = AL_GET_ELEM(&obc_listeners_AL, handle, &p_listener_data);
	XERR_AB(stat == X_OK && p_listener_data != XNULL);

	if(p_listener_data->p_iview == XNULL)
	{
		p_listeners_list	= p_cont->listeners_list;
		p_listeners_num		= &p_cont->listeners_num;
	}
	else
	{
		p_listeners_list	= p_listener_data->p_iview->listeners_list;
		p_listeners_num		= &p_listener_data->p_iview->listeners_num;
	}

	/* remove the listener from the view's list */
	for(i = 0 ; i < *p_listeners_num ; ++i)
	{
		if(p_listeners_list[i] == p_listener_data)
		{
			break;
		}
	}

	XERR_AB(i < *p_listeners_num);

	/* reduce the number of callbacks registered for this view and swap the
	callback at place i with the last callback */
	--(*p_listeners_num);
	p_listeners_list[i] = p_listeners_list[*p_listeners_num];

	/* remove the callback from the main list */
	stat = AL_RemoveElem(&obc_listeners_AL, handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

#ifdef DEAD_CODE

PUBFUNC XSTATUS OBC_PrintView(
							  _in_	OBC				obc,
							  _in_	OBC_VIEW		view,
							  _in_	OBJ_PRINTER		printer)
{

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

	XDEBUG_DEFINE_FUNC(OBC_PrintView)

	XSTATUS stat;
	OBC_READ_ITERATOR	itr;
	OBC_OBJECT_HANDLE	handle;
	OBC_OBJECT			obj;
	int					num_returned;
	XBOOL				iterator_acquired = XFALSE;
	XBOOL				is_valid;

	XDEBUG_HIGH_REPORT_1(0u, "view = 0x%x", view);

	stat = OBC_View_GetIterator(obc, view, &itr);
	XERR_AB(stat == X_OK);

	iterator_acquired = XTRUE;

	while (1)
	{
		stat = OBC_Iterator_GetNext(itr, 1, &handle, &num_returned, &is_valid);
		XERR_GO(stat == X_OK);
		if (num_returned == OBC_ITERATOR_NO_MORE_ELEMENTS)
		{
			break;
		}
		stat = OBC_RetrieveObject(handle, &obj); XERR_GO(stat == X_OK);
		//printer(obj);
	}

	OBC_View_ReleaseIterator(itr);

	return stat;

	XDEBUG_EXIT_POINT;
	if(iterator_acquired)
	{
		OBC_View_ReleaseIterator(itr);
	}
	return stat;

#endif
return X_OK;
}

#endif

PUBFUNC XSTATUS OBC_View_GetSize(
								_in_	OBC				obc,
								_in_	OBC_VIEW		view,
								_out_	int				*p_size)
{
	XDEBUG_DEFINE_FUNC(OBC_View_GetSize)

	XSTATUS stat = X_OK;

	INDICES_VIEW	*p_view = (INDICES_VIEW*)view; /* Cast view */
	AL_CONTAINER    *p_cont = (AL_CONTAINER*)obc;

	if (view == OBC_DEFAULT_VIEW)
	{
		stat = AL_GetSize (&(p_cont->al), p_size);
		XERR_OK_AB(stat);
	}
	else
	{
		/* Check that view is enabled - otherwise it is considered an error */
		if (VIEW_CHECK_ENABLED(p_view) == XFALSE)
		{
			XERR_RAISE(stat, X_ERROR);
		}
		*p_size = p_view->internalBuffer.size;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*****************************************************************************\
\Implementation of Private Functions
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC AL_CONTAINER* OBC_GetOBCbyItemHandle(_in_ OBC_OBJECT_HANDLE handle)
/*!<
	\Description: Tells by given handle from which OBC this object is taken.
	\Parameters:
		\- handle:
	\Returns: XNULL on error.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(OBC_GetOBCbyItemHandle)

	XSTATUS			stat = X_OK;
	int				i;
	AL_CONTAINER	*p_cont = XNULL;
	XBOOL			al_answer;

	if(handle != AL_ILLEGAL_HANDLE)
	{
		for(i = 0 ; i < containersBufferOffset ; ++i)
		{
			p_cont = &containersBuffer[i];

			stat = AL_IsYourHandle(&p_cont->al, handle, &al_answer);
			XERR_OK_AB(stat);

			if(al_answer)
			{
				return p_cont;
			}
		}
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_cont = XNULL;
	}

	return p_cont;
}


PRVFUNC AL_CONTAINER * allocateContainer(_in_ int max_items)
{
	XDEBUG_DEFINE_FUNC(allocateContainer)

	XSTATUS			stat = X_OK;
	void			*headers_buffer;
	void			*objects_buffer;
	AL_CONTAINER	*p_cont = XNULL;

	/* Creation is not started unless there is place for max_items
	in itemsBuffer and there is empty place for the container. */
	if (!AL_CONTAINER_CHECK_AVAILABILTY || !AL_CONTAINER_CHECK_ROOM(max_items))
	{
		XDEBUG_ASSERT_ZERO("space problems");
		XERR_RAISE(stat, X_ERROR);
	}

	/* Pointing buffer to the entry point in items buffer */
	headers_buffer = ((XUCHAR *)headers_itemsBuffer) +
		(itemsBufferOffset*(sizeof(headers_itemsBuffer[0])));
	objects_buffer = ((XUCHAR *)objects_itemsBuffer) +
		(itemsBufferOffset*(sizeof(objects_itemsBuffer[0])));

	/* Moving the entry point to new position */
	itemsBufferOffset += max_items;

	/* Init of the container */
	p_cont = &containersBuffer[containersBufferOffset];
	/* Init of the ArrayList */
	AL_INIT_MACRO(p_cont->al, OBC_OBJECT, max_items, buffer);
	/* Init of views */
	p_cont->childrenNum = 0;
	/* init listeners list */
	p_cont->listeners_num = 0;

	/* init the listeners messages buffer of the container */
	stat = MESSAGES_BUFFER_Init(&p_cont->messages_buffer);
	XERR_OK_AB(stat);

	/* Init the container's actions buffer */
	ACTIONS_BUFFER_Init (&(p_cont->actions_buffer));

	/* Updating the containers buffer holders number */
	containersBufferOffset ++;

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		p_cont = XNULL;
	}

	return p_cont;
}

PRVFUNC XBOOL defaultFilterFunc(
	_in_ OBC_OBJECT	obj,
	_in_ void*		data)
{
	/* XDEBUG_DEFINE_FUNC(defaultFilterFunc) */
	/* The next two lines are in order to remove warning: unused parameter `obj'
		the funciton was not removed since it is required as part of creating a view */

	p_rcm_un_used_var = (char*)obj;
	p_rcm_un_used_var = (char*)data;

	return XTRUE;
}

PRVFUNC OBC_GENERAL_READ_ITERATOR* getIteratorWrapping(void){

	XDEBUG_DEFINE_FUNC(getIteratorWrapping)

	XSTATUS						stat = X_OK;
	ARRAY_LIST_HANDLE			handle;
	OBC_GENERAL_READ_ITERATOR	dummy, *p_itr;

	stat = AL_AddElem(&itrWrappersAL, &dummy, &handle);
	XERR_OK_AB(stat);

	stat = AL_GET_ELEM(&itrWrappersAL, handle, &p_itr);
	XERR_OK_AB(stat);

	/* Auto reference for deletion */
	p_itr->self_handle = handle;
	/* init of iterator fields */
    stat = READ_ITR_Init(p_itr);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	if (stat != X_OK)
	{
		p_itr = XNULL;
	}
	return p_itr;
}

PRVFUNC void releaseIteratorWrapping(
									 _in_ OBC_GENERAL_READ_ITERATOR	*p_itr
									 )
{
	/* XDEBUG_DEFINE_FUNC(releaseIteratorWrapping)*/

	if (p_itr != XNULL) {
		AL_RemoveElem(&itrWrappersAL, p_itr->self_handle);
	}
}

PRVFUNC void startDynItr(
						 _in_	OBC_INDICES_BUFFER_ITERATOR	*p_itr
						 )
{
	/* XDEBUG_DEFINE_FUNC(startDynItr) */

	p_itr->current = 0;
	/* turn off dirty bit */
	p_itr->flags &= ~F_INDICES_BUFFER_ITERATOR_FLAGS_DIRTY;
}

PRVFUNC XSTATUS OBC_GetIterator(
								_in_	OBC					obc,
								_out_	OBC_READ_ITERATOR	*p_itr)
{
	XDEBUG_DEFINE_FUNC(OBC_GetIterator)

	XSTATUS						stat = X_OK;
	AL_ITERATOR					*p_AL_itr;
	OBC_GENERAL_READ_ITERATOR	*p_readItr;
	ARRAY_LIST					*p_list;

	if (obc == XNULL || ! ITR_WRPS_CHECK_AVAILABILTY){
		XERR_RAISE(stat, X_ERROR);
	}

	p_list = &((AL_CONTAINER *)obc)->al;

	stat = AL_GetIterator(p_list, &p_AL_itr);
	XERR_OK_GO(stat);

	p_readItr = getIteratorWrapping();

	p_readItr->type = E_OBC_INTERNAL_ITERATOR_ARRAY_LIST;
	p_readItr->internalIterator.p_AL_Iterator = p_AL_itr;

	*p_itr = (OBC_READ_ITERATOR)p_readItr;

	XDEBUG_EXIT_POINT;
	if (stat != X_OK)
	{
		*p_itr = XNULL;
	}
	return stat;
}

PRVFUNC XSTATUS OBC_ReleaseIterator(
									_in_	OBC_READ_ITERATOR	itr)
{
	XDEBUG_DEFINE_FUNC(OBC_ReleaseIterator)

	XSTATUS stat = X_OK;
	AL_ITERATOR	*p_AL_itr;

	if (itr == XNULL ||
		((OBC_GENERAL_READ_ITERATOR *)itr)->type != E_OBC_INTERNAL_ITERATOR_ARRAY_LIST)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	p_AL_itr = ((OBC_GENERAL_READ_ITERATOR *)itr)->internalIterator.p_AL_Iterator;

	stat = AL_CloseIterator(p_AL_itr);
	XERR_OK_GO(stat);

	releaseIteratorWrapping((OBC_GENERAL_READ_ITERATOR *)itr);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC	void OBC_FixDataAlignment(void)
/*!<
	\Description: ensures that the entry point of the views data buffer is
	aligned for a mod 8 address
	\Parameters:
	\Returns:
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(OBC_FixDataAlignment)

#ifdef ENABLE_LP64_SUPPORT
	uintptr_t alignment_fix = (uintptr_t)globalDataBuffer + dataBufferOffset;
#else
	unsigned int alignment_fix = (unsigned int)globalDataBuffer + dataBufferOffset;
#endif
	/* check if the address is not aligned */
	alignment_fix &= ALIGNMENT_MASK;
	if(alignment_fix != 0)
	{
		/* if the fix is not 0 then the entry point need to be changed */
		/* set it for its 8 complementary. Tow's complement of the mask */
		alignment_fix = (~alignment_fix&ALIGNMENT_MASK) + 1;
		dataBufferOffset += alignment_fix;
	}
	/* Check correctness */
#ifdef ENABLE_LP64_SUPPORT
	XDEBUG_ASSERT( (((uintptr_t)globalDataBuffer + dataBufferOffset) % 8) == 0);
#else
	XDEBUG_ASSERT( (((unsigned int)globalDataBuffer + dataBufferOffset) % 8) == 0);
#endif
}

/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	OBC_INDEX OBC_Handle2Index(_in_	OBC_OBJECT_HANDLE	handle)
/*!<
	\Description: returns the index for this handle
	\Parameters:
		\- handle
\Returns:
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(OBC_Handle2Index) */

	return (OBC_INDEX)(handle & 0xffff);
}

/*===========================================================================*/
PRVFUNC	void OBC_NotifyListeners(
	_in_ AL_CONTAINER			*p_cont,
	_in_ OBC_LISTENER_DATA		**p_list,
	_in_ int					list_size,
	_in_ OBC_LISTENER_MESSAGE	*p_message)
/*!<
	\Description: buffers the messages to all registered listeners in the obc's
	messages buffer.
	\Parameters:
		\- p_cont		: The container to send the message to. Relevant for
		the messages buffer.
		\- p_list
		\- list_size
		\- p_message
	\Returns:
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(OBC_NotifyListeners)

	int		i;
	XSTATUS stat = X_OK;

	for(i = 0 ; i < list_size ; ++i)
	{
		stat = MESSAGES_BUFFER_AddMessage(&p_cont->messages_buffer,
			p_list[i], p_message);
		/* since this is a void returning function using
		assert instead of XERR_AB */
		XDEBUG_ASSERT(stat == X_OK);
	}

	USE_STAT(stat) /* avoid warning in non-debug version */

	return;

}

/*===========================================================================*/
PRVFUNC	void OBC_NotifyListenersImmediate(
	_in_ OBC_LISTENER_DATA		**p_list,
	_in_ int					list_size,
	_in_ OBC_LISTENER_MESSAGE	*p_message)
/*!<
	\Description: sends immediatly the messages to all registered listeners.
	\Parameters:
		\- p_cont		: meaningless, only to give the same API as previous.
		\- p_list
		\- list_size
		\- p_message
	\Returns:
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(OBC_NotifyListenersImmediate) */

	int		i;

	for(i = 0 ; i < list_size ; ++i)
	{
		p_list[i]->listener(p_message, p_list[i]->p_data);
	}
}


/*****************************************************************************\
\Indices View's Functions. Bodies.
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_Init(
	_in_out_	INDICES_VIEW *p_view,
	_in_		AL_CONTAINER *p_cont)
/*!<
	\Description: initiate the view.
	\Parameters:
		\- p_view
		\- p_cont: the container the view refers to.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_Init)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_view && p_cont);

	p_view->internalBuffer.size = 0;
	p_view->p_baseContainer = p_cont;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_AddToParent(_in_ INDICES_VIEW	*p_view)
/*!<
	\Description: adds the given view to its declared parent.
	\Parameters:
		\- p_view
	\Returns:
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_AddToParent)

	XSTATUS			stat = X_OK;
	int				max_children;
	int				*p_children_num;
	INDICES_VIEW	**p_children;

	/* ensuring parent is set for this view */
	XERR_AB(p_view->flags & F_OBC_VIEW_FLAGS_PARENT_SET);

	/* if parent view is not default */
	if(p_view->p_parentView)
	{
		/* ensuring parent is enabled */
		XERR_AB(p_view->p_parentView->flags & F_OBC_VIEW_FLAGS_ENABLED);

		max_children	= OBC_VIEW_MAX_CHILD_VIEWS;
		p_children		= p_view->p_parentView->childViews;
		p_children_num	= &p_view->p_parentView->childViewsNum;
	}
	/* else the parent is the base container */
	else
	{
		max_children	= OBC_CONTAINER_MAX_CHILD_VIEWS;
		p_children		= p_view->p_baseContainer->childViews;
		p_children_num	= &p_view->p_baseContainer->childrenNum;
	}

	/* ensuring parent has room for the new child */
	XERR_AB(*p_children_num < max_children);

	/* register the new child */
	p_children[*p_children_num] = p_view;

	/* increment number of children */
	++(*p_children_num);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_RemoveFromParent(_in_ INDICES_VIEW *p_view)
/*!<
	\Description: Removes this view from its declared parent.
	\Parameters:
		\- p_view
	\Returns:
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_RemoveFromParent)

	XSTATUS			stat = X_OK;
	int				*p_children_num;
	INDICES_VIEW	**p_children;
	/* general index */
	int				i;

	/* ensuring parent is set for this view */
	XERR_AB(p_view->flags & F_OBC_VIEW_FLAGS_PARENT_SET);

	/* if parent view is not default */
	if(p_view->p_parentView)
	{
		p_children		= p_view->p_parentView->childViews;
		p_children_num	= &p_view->p_parentView->childViewsNum;
		p_view->p_parentView	= XNULL;
	}
	/* else the parent is the base container */
	else
	{
		p_children		= p_view->p_baseContainer->childViews;
		p_children_num	= &p_view->p_baseContainer->childrenNum;
	}

	for(i = 0 ; i < *p_children_num ; ++i)
	{
		if(p_children[i] == p_view)
		{
			break;
		}
	}

	/* ensuring the view was found */
	XERR_AB(i < *p_children_num);

	/* decrement the number of children */
	--(*p_children_num);

	/* swap the removed view with the view in place *p_children_num */
	p_children[i] = p_children[*p_children_num];

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_OpenParentFilteredIterator(
	_in_	INDICES_VIEW				*p_view,
	_out_	OBC_INDICES_BUFFER_ITERATOR	*p_indicesIterator,
	_out_	OBC_GENERAL_READ_ITERATOR	*p_read_itr)
/*!<
	\Description: opens iterator over the parent view. If the parent is IVIEW
	then the given indicesBufferIterator is initiated, else AL_Iterator is
	opened from the base container.
	\Parameters:
		\- p_view
		\- p_indicesIterator
		\- p_read_itr
\Returns: X_OK or X_ERROR. error if parent is default and no iterators
available.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_OpenParentFilteredIterator)

	XSTATUS		stat = X_OK;
	ARRAY_LIST	*p_list;
	AL_ITERATOR	*p_AL_itr;
	void		*p_view_data;

	/* init the iterator wrapper */
	stat = READ_ITR_Init(p_read_itr);
	XERR_OK_AB(stat);

	/* if the parent is the default view */
	if(p_view->p_parentView == XNULL)
	{
		p_list = &(p_view->p_baseContainer->al);

		/* get iterator from the base container */
		stat = AL_GetIterator(p_list, &p_AL_itr);
		XERR_OK_AB(stat);

		/* wrap the iterator with the given wrapper */
		p_read_itr->internalIterator.p_AL_Iterator = p_AL_itr;
		p_read_itr->type = E_OBC_INTERNAL_ITERATOR_ARRAY_LIST;

	}
	else
	{
		p_indicesIterator->p_baseContainer = p_view->p_baseContainer;
		p_indicesIterator->p_indices = &(p_view->p_parentView->internalBuffer);
		startDynItr(p_indicesIterator);

		/* wrap the iterator with the given wrapper */
		p_read_itr->internalIterator.p_indicesIterator = p_indicesIterator;
		p_read_itr->type = E_OBC_INTERNAL_ITERATOR_INDICES_BUFFER;

	}

	/* setting the filtering properties of the iterator */
	stat = IVIEW_GetViewData(p_view, &p_view_data);
	XERR_OK_AB(stat);

	original_filter = p_view->filterFunc;
	p_read_itr->filter = READ_ITR_OrigianlFilterWrapper;
	p_read_itr->p_view_data = p_view_data;

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_CloseParentIterator(
	_in_	OBC_GENERAL_READ_ITERATOR	*p_read_itr)
/*!<
	\Description: Closes the given iterator that was opened by
	IVIEW_OpenParentFilteredIterator. If this is AL iterator then it is closed, else
	do nothing.
	\Parameters:
		\- p_read_itr
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_CloseParentIterator)

	XSTATUS stat = X_OK;

	if(p_read_itr->type == E_OBC_INTERNAL_ITERATOR_ARRAY_LIST)
	{
		/* close the iterator */
		stat = AL_CloseIterator(p_read_itr->internalIterator.p_AL_Iterator);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS READ_ITR_Init(_in_ OBC_GENERAL_READ_ITERATOR *p_itr)
/*!<
	\Description: init of read iterator fields.
	\Parameters:
		\- p_itr:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(READ_ITR_Init)

	XDEBUG_ASSERT(p_itr);

	p_itr->filter = XNULL;
	p_itr->p_filter_data = XNULL;
	p_itr->p_view_data = XNULL;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC	XSTATUS READ_ITR_GetAL(
	_in_	OBC_GENERAL_READ_ITERATOR	*p_itr,
	_out_	ARRAY_LIST					**p_al_addr)
/*!<
	\Description: returns the underlying AL beyond this read iterator.
	\Parameters:
		\- p_itr
		\- p_al_addr
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(READ_ITR_GetAL)

	XSTATUS stat = X_OK;

	switch(p_itr->type)
	{
	case E_OBC_INTERNAL_ITERATOR_ARRAY_LIST:
		*p_al_addr = p_itr->internalIterator.p_AL_Iterator->p_al;
		break;
	case E_OBC_INTERNAL_ITERATOR_INDICES_BUFFER:
		*p_al_addr = &(p_itr->internalIterator.p_indicesIterator->
			p_baseContainer->al);
		break;
	default:
		XDEBUG_ASSERT_ZERO("not supposed to happen");
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS READ_ITR_GetElement(
	_in_	OBC_GENERAL_READ_ITERATOR	*p_itr,
	_in_	int							direction,
	_out_	OBC_OBJECT_HANDLE			*p_handle,
	_out_	OBC_OBJECT					*p_obj,
	_out_   XBOOL						*p_is_dirty)
/*!<
	\Description: extracts element from the iterator according to the given
	direction. If the iterator is a filtered one the a filtered elememt is
	returned.
	\Parameters:
		\- p_itr
		\- direction: if > 0 the next if < 0 the previous.
		\- p_handle: Ignored if XNULL.
		\- p_obj: the element. Ignored if XNULL.
		\- p_is_dirty: Ignord if XNULL.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(READ_ITR_GetElement)

	XSTATUS stat = X_OK;
	/* pointer to AL iterator function */
    ITR_GET_ELEMENT    ITR_GetElem = XNULL;
	/* pointer to object to filter */
	OBC_OBJECT_HANDLE	current_handle = OBC_ILLEGAL_HANDLE;
	OBC_OBJECT			current_obj = XNULL;
	void				*p_AL_elem;

	/* pointer to AL under the given iterator */
	ARRAY_LIST	*p_al;
	/* flags */
	XBOOL filter_result;
	XBOOL keep_to_next = XTRUE;

	/* return value init */
	if(p_is_dirty)
	{
		*p_is_dirty = XFALSE;
	}


	switch(p_itr->type)
	{
	case E_OBC_INTERNAL_ITERATOR_ARRAY_LIST:
		if(direction > 0)
		{
            ITR_GetElem = (ITR_GET_ELEMENT)AL_Iterator_GetNext;
		}
		else if (direction < 0)
		{
            ITR_GetElem = (ITR_GET_ELEMENT)AL_Iterator_GetPrev;
		}
		else
		{
			/* if direction is illegal */
			XDEBUG_ASSERT_ZERO("illegal direction");
			XERR_RAISE(stat, X_ERROR);
		}
		break;
	case E_OBC_INTERNAL_ITERATOR_INDICES_BUFFER:
		if(direction > 0)
		{
            ITR_GetElem = (ITR_GET_ELEMENT)IBUF_ITR_GetNext;
		}
		else if (direction < 0)
		{
            ITR_GetElem = (ITR_GET_ELEMENT)IBUF_ITR_GetPrev;
		}
		else
		{
			/* if direction is illegal */
			XDEBUG_ASSERT_ZERO("illegal direction");
			XERR_RAISE(stat, X_ERROR);
		}

		if(p_is_dirty && (
			p_itr->internalIterator.p_indicesIterator->flags &
			F_INDICES_BUFFER_ITERATOR_FLAGS_DIRTY))
		{
			*p_is_dirty = XTRUE;
		}
		break;
	default:
		XDEBUG_ASSERT_ZERO("unknown iterator");
	}

	/* get the AL under the given iterator */
	stat = READ_ITR_GetAL(p_itr, &p_al);
	XERR_OK_AB(stat);

	/* keep_to_next init to true and keeps true only if iterator is filtered
	and current object didn't pass the filter */
	while(keep_to_next)
	{
		/* iteration variables init */
		current_obj = XNULL;
		p_AL_elem = XNULL;

		stat = ITR_GetElem(p_itr->internalIterator.p_itr, &current_handle);
		XERR_OK_AB(stat);

		/* set to stop the search for next element */
		keep_to_next = XFALSE;

        /* if iterator limit is not reached yet */
		if(current_handle != OBC_ILLEGAL_HANDLE)
		{
			stat = AL_GET_ELEM(p_al, current_handle, &p_AL_elem);
			/* READ_ITR in OBC has only valid handles. No expired handles are
			expected */
			XERR_AB(stat == X_OK && p_AL_elem);

			current_obj = *((OBC_OBJECT *)p_AL_elem);

			/* If this is a filtered iterator, filter it. */
			if(p_itr->filter)
			{
				filter_result = p_itr->filter(
					current_obj, p_itr->p_view_data, p_itr->p_filter_data);

				/* keep to next if filter_result is XFALSE */
				keep_to_next = CAST2BOOL(filter_result == XFALSE);

			}/* endif filtered iterator */
		}/* endif valid object handle */
	}/* loop until object is found or iterator is expired */

	/* set result values */
	if(p_obj)
	{
		*p_obj = current_obj;
	}

	if(p_handle)
	{
		*p_handle = current_handle;
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		if(p_obj)
		{
			*p_obj = XNULL;
		}

		if(p_handle)
		{
			*p_handle = OBC_ILLEGAL_HANDLE;
		}
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC	XBOOL READ_ITR_OrigianlFilterWrapper(
	_in_ OBC_OBJECT	obj,
	_in_ void		*p_view_data,
	_in_ void		*p_specific_data)
/*!<
	\Description: Since a view filter recieves only one data field, while
	iterator filter recieves additional field, there is a need to wrap the
	original filter.
	\Parameters:
		\- obj:
		\- p_view_data:
		\- p_specific_data:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(READ_ITR_OrigianlFilterWrapper) */

	/* Next line is only for warning removal */
	p_rcm_un_used_var = (char*)p_specific_data;

	if(original_filter)
	{
		return original_filter(obj, p_view_data);
	}

	/* if there is no filter all objects accepted */
	return XTRUE;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_Create(
							 _in_ INDICES_VIEW		**p_view_addr,
							 _in_ int				view_size,
							 _in_ int				num_iterators,
							 _in_ XBOOL				independent_itrs)
/*!<
	\Description: Creates a new IVIEW with given parameters.
	\Parameters:
		\- p_view_addr: The allocates view address or XNULL if error.
		\- view_size: view's capacity.
		\- num_iterators: number of opened iterators over the IVIEW.
		\- independent_itrs: whether the iterators need their own IBUF, in
		dynamic views for example.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_Create)

	XSTATUS				stat = X_OK;
	INDICES_VIEW		*p_view = XNULL;
	int					view_items_req = view_size;
	int					ibuf_itr_buf_req = 0;
	OBC_INDICES_BUFFER	*p_ibuf;
	int					i;

	/* ensuring nulls */
	XDEBUG_ASSERT(p_view_addr);

	/* return value init */
	*p_view_addr = XNULL;

	/* ensuring memory limitations */

	if(independent_itrs)
	{
		view_items_req += (num_iterators * view_size);
		ibuf_itr_buf_req = num_iterators;
	}

	if(viewsBufferOffset + 1 >= OBC_VIEWS_MAX_NUM) {
	XDEBUG_ASSERT_ZERO("here");
	XERR_RAISE(stat, X_ERROR);
	}
	if	(global_ibuf_itr_pool_entry + num_iterators >= OBC_MAX_IBUF_ITERATORS)
	{
	XDEBUG_ASSERT_ZERO("here");
	XERR_RAISE(stat, X_ERROR);
	}
	if	(snpItrsIndxBufOffset + ibuf_itr_buf_req >= OBC_MAX_IBUF_ITR_BUFFERS)
	{
	XDEBUG_ASSERT_ZERO("here");
	XERR_RAISE(stat, X_ERROR);
	}
	if	(view_items_req + viewsTotalBufferOffset >= OBC_VIEWS_MAX_ELEM)
	{
	XDEBUG_ASSERT_ZERO("here");
	XERR_RAISE(stat, X_ERROR);
	}
	if( (viewsBufferOffset + 1 >= OBC_VIEWS_MAX_NUM) ||
		(global_ibuf_itr_pool_entry + num_iterators >= OBC_MAX_IBUF_ITERATORS) ||
		(snpItrsIndxBufOffset + ibuf_itr_buf_req >= OBC_MAX_IBUF_ITR_BUFFERS) ||
		(view_items_req + viewsTotalBufferOffset >= OBC_VIEWS_MAX_ELEM) )
	{
		XDEBUG_ASSERT_ZERO("not enough memory");
		XERR_RAISE(stat, X_ERROR);
	}

	/* Allocating the next empty slot and increment the counter */
	p_view = &viewsBuffer[viewsBufferOffset];
	++ viewsBufferOffset;

	/* Allocating the place for indices */
	stat = IBUF_Create(&p_view->internalBuffer, view_size);
	XERR_OK_AB(stat);

	/* allocating IBUF_ITR */
	p_view->iterators_list = &global_ibuf_itr_pool[global_ibuf_itr_pool_entry];
	p_view->iterators_num = num_iterators;
	global_ibuf_itr_pool_entry += num_iterators;

	p_ibuf = &p_view->internalBuffer;

	for(i = 0 ; i < num_iterators ; ++i)
	{
		if(independent_itrs)
		{
			/* allocating new IBUF */
			XDEBUG_ASSERT(snpItrsIndxBufOffset < OBC_MAX_IBUF_ITR_BUFFERS);
			p_ibuf = &snpItrsIndxBuf[snpItrsIndxBufOffset];
			++snpItrsIndxBufOffset;

			stat = IBUF_Create(p_ibuf, view_size);
			XERR_OK_AB(stat);
		}

		/* init of iterator */
		stat = IBUF_ITR_Create(&p_view->iterators_list[i], p_ibuf);
		XERR_OK_AB(stat);
	}

	*p_view_addr = p_view;

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_Clean(_in_ INDICES_VIEW *p_view)
/*!<
	\Description: Calls the IVIEW to clean itself and its descendants.
	\Parameters:
		\- p_view:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_Clean)

	XSTATUS					stat = X_OK;
	OBC_LISTENER_MESSAGE	message;
	int						i;

	stat = IBUF_Clean(&p_view->internalBuffer);
	XERR_OK_AB(stat);

	for(i = 0 ; i < p_view->iterators_num ; ++i)
	{
		if(!IBUF_ITR_IsFree(&p_view->iterators_list[i]))
		{
			stat = IBUF_ITR_Clean(&p_view->iterators_list[i]);
			XERR_OK_AB(stat);
		}
	}

	/* send messages to listeners */
	message.event = E_OBC_LISTENER_EVENT_CLEANED;
	OBC_NotifyListenersImmediate(p_view->listeners_list, p_view->listeners_num, &message);

	stat = IVIEW_UpdateAllChildViews(
		p_view->childViews, p_view->childViewsNum, E_IVIEW_UPDATE_TYPE_CLEAN,
		XNULL, OBC_ILLEGAL_HANDLE);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_UpdateAllChildViews(
	_in_ INDICES_VIEW		**p_views,
	_in_ int				views_num,
	_in_ IVIEW_UPDATE_TYPE	type,
	_in_ OBC_OBJECT			obj,
	_in_ OBC_OBJECT_HANDLE	handle)
/*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_UpdateAllChildViews)

	XSTATUS	stat = X_OK;
	/* general index */
	int		i;

	for(i = 0 ; i < views_num ; i++)
	{
		stat = IVIEW_Update(p_views[i], type, obj, handle);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_Update(
	_in_ INDICES_VIEW		*p_view,
	_in_ IVIEW_UPDATE_TYPE	type,
	_in_ OBC_OBJECT		obj,
	_in_ OBC_OBJECT_HANDLE	handle)
/*!<
  \Description: Updates the given view.
  \Parameters:
      \- p_view :
      \- type :
      \- obj :
      \- handle :
  \Returns:
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_Update)

	XSTATUS					stat = X_OK;
	OBC_LISTENER_MESSAGE	message;

	switch(type)
	{
	case E_IVIEW_UPDATE_TYPE_ITEM_ADDED:
		/* handle update only if this is not a dirty snapshot */
		if(p_view->type != E_OBC_VIEW_TYPE_SNAPSHOT ||
			!(p_view->flags & F_OBC_VIEW_FLAGS_DIRTY))
		{
			stat = IVIEW_UpdateItemAdded(p_view, obj, handle);
			XERR_OK_AB(stat);
		}
		break;
	case E_IVIEW_UPDATE_TYPE_PROPERTY_CHANGED:
		/* handle update only if this is not a dirty snapshot */
		if(p_view->type != E_OBC_VIEW_TYPE_SNAPSHOT ||
			!(p_view->flags & F_OBC_VIEW_FLAGS_DIRTY))
		{
			stat = IVIEW_UpdateItemProperty(p_view, obj, handle);
			XERR_OK_AB(stat);
		}
		break;
	case E_IVIEW_UPDATE_TYPE_ITEM_REMOVED:
		/* handle update anyway */
		stat = IVIEW_UpdateItemRemoved(p_view, handle);
		XERR_OK_AB(stat);
		break;
	case E_IVIEW_UPDATE_TYPE_PARENT_DIRTY:
		XERR_AB(p_view->type == E_OBC_VIEW_TYPE_SNAPSHOT);
		/* don't handle update if view is dirty snapshot */
		if(!(p_view->flags & F_OBC_VIEW_FLAGS_DIRTY))
		{
			stat = IVIEW_DirtyView(p_view);
			XERR_OK_AB(stat);

			message.event = E_OBC_LISTENER_EVENT_PARENT_DIRTY;

			/* notify all listeners */
			OBC_NotifyListeners(p_view->p_baseContainer,
				p_view->listeners_list, p_view->listeners_num, &message);
		}
		break;
	case E_IVIEW_UPDATE_TYPE_CLEAN:
		stat = IVIEW_Clean(p_view);
		XERR_OK_AB(stat);
		break;
	default:
		XDEBUG_ASSERT_ZERO("unknown");
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS IVIEW_CacheUpdate(
	_in_ ACTIONS_BUFFER		*p_actions_buf,
	_in_ INDICES_VIEW		**p_views,
	_in_ int				views_num,
	_in_ IVIEW_UPDATE_TYPE	type,
	_in_ OBC_OBJECT			obj,
	_in_ OBC_OBJECT_HANDLE	handle)
/*!<
  \Description: Cache a view update. View updates are performed only after
				a call to OBC_CompleteActions()
  \Parameters:
      \- p_actions_buf : Actions buffer
      \- p_views : Views to update
      \- views_num : Number of views to update
      \- type : Type of update
      \- obj : Updated object
      \- handle : Handle to updated object
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_CacheUpdate)
	XSTATUS stat = X_OK;

	stat = ACTIONS_BUFFER_AddAction (p_actions_buf, p_views, views_num, type,
		obj, handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_DirtyView(_in_ INDICES_VIEW *p_view)
/*!<
  \Description: Marks this view as dirty and rolls the update down to all
  descendants.
  \Parameters:
      \- p_view :
  \Returns:
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_DirtyView)

	XSTATUS	stat = X_OK;

	XERR_AB(p_view->type == E_OBC_VIEW_TYPE_SNAPSHOT);

	if(!(p_view->flags & F_OBC_VIEW_FLAGS_DIRTY))
	{
		p_view->flags |= F_OBC_VIEW_FLAGS_DIRTY;

		stat = IVIEW_UpdateAllChildViews(
			p_view->childViews, p_view->childViewsNum,
			E_IVIEW_UPDATE_TYPE_PARENT_DIRTY, XNULL, OBC_ILLEGAL_HANDLE);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_GetIterator(
	_in_	INDICES_VIEW				*p_view,
	_out_	OBC_INDICES_BUFFER_ITERATOR	**p_itr_addr)
/*!<
	\Description: Returns one of this IVIEW's iterators if available.
	\Parameters:
		\- p_view :
		\- p_itr_addr:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_GetIterator)

	XSTATUS	stat = X_OK;
	int		i;

	XDEBUG_ASSERT(p_view && p_itr_addr);

	/* return value init */
	*p_itr_addr = XNULL;

	if(!(p_view->flags & F_OBC_VIEW_FLAGS_ENABLED))
	{
		XDEBUG_ASSERT_ZERO("view not enabled");
		XERR_RAISE(stat, X_ERROR);
	}

	for(i = 0 ; i < p_view->iterators_num ; ++i)
	{
		if(IBUF_ITR_IsFree(&p_view->iterators_list[i]))
		{
			stat = IBUF_ITR_Start(&p_view->iterators_list[i],
				&p_view->internalBuffer, p_view->p_baseContainer);
			XERR_OK_AB(stat);

			*p_itr_addr = &p_view->iterators_list[i];

			break;
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_ReleaseIterator(
	_in_ OBC_INDICES_BUFFER_ITERATOR *p_itr)
/*!<
	\Description: Releases already allocated iterator.
	\Parameters:
		\- p_itr :
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_GetIterator)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_itr);

	stat = IBUF_ITR_End(p_itr);

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_DirtyIterators(_in_ INDICES_VIEW *p_view)
/*!<
  \Description: Marks all iterators as dirty
  \Parameters:
      \- p_view :
  \Returns:
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_DirtyIterators)

	XSTATUS	stat = X_OK;
	/* general index */
	int		i;

	/* ensuring view is dynamic */
	XDEBUG_ASSERT(p_view->type == E_OBC_VIEW_TYPE_DYNAMIC);

	/* dirty all iterators */
	for(i = 0 ; i < p_view->iterators_num ; i++)
	{
		/* update only used iterators */
		if(!IBUF_ITR_IsFree(&p_view->iterators_list[i]))
	{
			stat = IBUF_ITR_SetDirty(&p_view->iterators_list[i]);
			XERR_OK_AB(stat);
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_RemoveItemFromIterators(
	_in_ INDICES_VIEW		*p_view,
	_in_ OBC_OBJECT_HANDLE	handle,
	_in_ int				position)
/*!<
	\Description: removes the given handle from iterators and use the index
	from the internal buffer for dynamic iterators.
	\Parameters:
		\- p_view
		\- handle
		\- position
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_RemoveItemFromIterators)

	XSTATUS		stat = X_OK;
	/* general index */
	int			i;
	OBC_INDEX	array_index;

	/* extract the array_index of the item */
	array_index = OBC_Handle2Index(handle);

	/* if type is snapshot all iterators use same IBUF */
	if(p_view->type == E_OBC_VIEW_TYPE_SNAPSHOT)
	{
		for(i = 0 ; i < p_view->iterators_num ; ++i)
		{
			/* update all used iterators */
			if(!IBUF_ITR_IsFree(&p_view->iterators_list[i]))
		{
			stat = IBUF_ITR_ItemRemoved(
					&p_view->iterators_list[i], position);
			XERR_OK_AB(stat);
		}
	}
	}/* endif snapshot view */
	else if(p_view->type == E_OBC_VIEW_TYPE_DYNAMIC)
	{
		for(i = 0 ; i < p_view->iterators_num ; ++i)
	{
			/* update all used iterators */
			if(!IBUF_ITR_IsFree(&p_view->iterators_list[i]))
		{
			stat = IBUF_ITR_RemoveItemFromBuffer(
					&p_view->iterators_list[i], array_index);
			XERR_OK_AB(stat);
		}
	}
	}/* endif dynamic view */
	else
	{
		XDEBUG_ASSERT_ZERO("unknown view type");
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_GetViewData(
								  _in_	INDICES_VIEW	*p_view,
								  _out_	void			**p_data)
/*!<
	\Description: returns pointer to the view private data or null if the
	data is not valid.
	\Parameters:
		\- p_view
		\- p_data
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(IVIEW_GetViewData) */

	XSTATUS stat = X_OK;

	*p_data = XNULL;

	if(p_view->flags & F_OBC_VIEW_FLAGS_DATA_VALID)
	{
		*p_data = p_view->p_data_buffer;
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_RemoveItem(
	_in_ INDICES_VIEW		*p_view,
	_in_ OBC_OBJECT_HANDLE	handle,
	_in_ int				position,
	_in_ XBOOL				include_snapshots)
/*!<
	\Description: Removes the given index from the view and all iterators
	attached. Also updates child views.
	\Parameters:
		\- p_view
		\- handle
		\- position : position of item in the internal buffer.
		\- include_snapshots : whether to handle the removal to snapshot view
		as well.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_RemoveItem)

	XSTATUS					stat = X_OK;
	OBC_LISTENER_MESSAGE	message;

	/* init of the payload */
	message.payload.handle = handle;

	if(p_view->type == E_OBC_VIEW_TYPE_SNAPSHOT && !include_snapshots)
	{
		stat = IVIEW_DirtyView(p_view);
		XERR_OK_AB(stat);

		/* notify all listeners */
		message.event = E_OBC_LISTENER_EVENT_ITEM_REMOVED_SUPPRESSED;

		OBC_NotifyListeners(p_view->p_baseContainer,
			p_view->listeners_list, p_view->listeners_num, &message);
	}
	else
	{
		/* remove index from the internal buffer */
		stat = IBUF_RemoveItem(&(p_view->internalBuffer), position);
		XERR_OK_AB(stat);

		/* remove index from snapshot iterators */
		stat = IVIEW_RemoveItemFromIterators(p_view, handle, position);
		XERR_OK_AB(stat);

		/* notify all listeners */
		message.event = E_OBC_LISTENER_EVENT_ITEM_REMOVED;

		OBC_NotifyListeners(p_view->p_baseContainer,
			p_view->listeners_list, p_view->listeners_num, &message);

		/* notify all child views */
		stat = IVIEW_UpdateAllChildViews(
			p_view->childViews, p_view->childViewsNum,
			E_IVIEW_UPDATE_TYPE_ITEM_REMOVED, XNULL, handle);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_AddItem(
	_in_ INDICES_VIEW		*p_view,
	_in_ OBC_OBJECT_HANDLE	handle,
	_in_ OBC_OBJECT			obj,
	_in_ int				position)
/*!<
	\Description: Adds the given handle to the view in the specified position.
	Also updates child views and dirty iterators.
	\Parameters:
		\- p_view
		\- handle
		\- obj		: for update message.
		\- position : position of item in the internal buffer.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_AddItem)

	XSTATUS					stat = X_OK;
	OBC_OBJECT_HANDLE		removed_handle;
	OBC_LISTENER_MESSAGE	message;

	/* validating position info */
	XERR_AB(position >= 0);

	/* init of the payload */
	message.payload.handle = handle;

	switch(p_view->type)
	{
	case E_OBC_VIEW_TYPE_SNAPSHOT:
		if(!(p_view->flags & F_OBC_VIEW_FLAGS_DIRTY))
		{
			/* Dirty the view only if this is not a LeastN view or this is an
			effective addition to a LeastN view */
			if(p_view->profile != E_OBC_VIEW_PROFILE_LEAST_N ||
				position <= p_view->internalBuffer.capacity)
			{
				stat = IVIEW_DirtyView(p_view);
				XERR_OK_AB(stat);

				/* notify all listeners */
				message.event = E_OBC_LISTENER_EVENT_ITEM_ADDED_SUPPRESSED;
				OBC_NotifyListeners(p_view->p_baseContainer,
					p_view->listeners_list, p_view->listeners_num, &message);
			}
		}
		break;
	case E_OBC_VIEW_TYPE_DYNAMIC:
		if(p_view->profile == E_OBC_VIEW_PROFILE_STANDARD)
		{
			/* ensuring there's enough room in the view's buffer */
			XERR_AB(p_view->internalBuffer.size <=
				p_view->internalBuffer.capacity);
		}
		else if(p_view->profile == E_OBC_VIEW_PROFILE_LEAST_N)
		{
			/* if this is an ineffective addition */
			if(position >= p_view->internalBuffer.capacity)
			{
				/* do nothing */
				return stat;
			}
			/* if a removal required (view is full), remove last item */
			if(p_view->internalBuffer.capacity == p_view->internalBuffer.size)
			{
				/* get the item's handle from the view's original AL */
				stat = AL_Index2Handle(
					&(p_view->p_baseContainer->al),
					p_view->internalBuffer.indicesBuffer[
						p_view->internalBuffer.size - 1],
					&removed_handle);
				XERR_OK_AB(stat);

                stat = IVIEW_RemoveItem(
					p_view, removed_handle,
					p_view->internalBuffer.size - 1, XTRUE);
				XERR_OK_AB(stat);
			}
		}
		else
		{
			XDEBUG_ASSERT_ZERO("unknown profile");
		}
		/* common code for LeastN and Std */

		/* add item to internal buffer */
		stat = IBUF_AddItem(&(p_view->internalBuffer),
			OBC_Handle2Index(handle),position);
		XERR_OK_AB(stat);

		/* dirty all opened iterators */
		stat = IVIEW_DirtyIterators(p_view);
		XERR_OK_AB(stat);

		/* notify all listeners */
		message.event = E_OBC_LISTENER_EVENT_ITEM_ADDED;
		OBC_NotifyListeners(p_view->p_baseContainer,
			p_view->listeners_list, p_view->listeners_num, &message);

		/* notify all child views of the addition */
		stat = IVIEW_UpdateAllChildViews(
			p_view->childViews, p_view->childViewsNum,
			E_IVIEW_UPDATE_TYPE_ITEM_ADDED, obj, handle);
		XERR_OK_AB(stat);

		break;

	case E_OBC_VIEW_TYPE_UNDEF:
		XDEBUG_ASSERT_ZERO("OBC_VIEW_TYPE_UNDEF");
		break;

	case E_OBC_VIEW_TYPE_LAST:
		XDEBUG_ASSERT_ZERO("E_OBC_VIEW_TYPE_LAST");
		break;

	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_Standard_Build(_in_out_ INDICES_VIEW *p_view)
/*!<
	\Description: builds the internal buffer of standard view.
	\Parameters:
		\- p_view
\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_Standard_Build)

	XSTATUS						stat = X_OK;
	OBC_INDICES_BUFFER_ITERATOR	ibuf_itr;
	OBC_GENERAL_READ_ITERATOR	itr;
	OBC_OBJECT_HANDLE			current_handle;
	OBC_OBJECT					current_obj;

	/* open iterator over the parent view */
	stat = IVIEW_OpenParentFilteredIterator(p_view, &ibuf_itr, &itr);
	XERR_OK_AB(stat);

	do
	{
		stat = READ_ITR_GetElement(
			&itr, 1 /* direction */, &current_handle, &current_obj,
			XNULL /* dirty not required */);
		XERR_OK_AB(stat);

		/* if item found current_obj is not null */
		if(current_obj != XNULL)
		{
			/* ensuring there's enough place in the buffer */
			XERR_AB(p_view->internalBuffer.size <
				p_view->internalBuffer.capacity);

			/* add the index at the end of the buffer */
			IBUF_AddItem(&(p_view->internalBuffer),
				OBC_Handle2Index(current_handle),
				IBUF_ILLEGAL_INDEX);
			XERR_OK_AB(stat);
		}
	}
	while(current_obj != XNULL);

	/* if the view is sorted, sort it */
	if (p_view->compareFunc != XNULL)
	{
		stat = IBUF_Sort(&(p_view->internalBuffer), p_view);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	IVIEW_CloseParentIterator(&itr);

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_Single_Build(_in_out_ INDICES_VIEW *p_view)
/*!<
\Description: builds the internal buffer of standard view.
\Parameters:
\- p_view
\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_Single_Build)

	XSTATUS						stat = X_OK;
	OBC_INDICES_BUFFER_ITERATOR	ibuf_itr;
	OBC_GENERAL_READ_ITERATOR	itr;
	OBC_OBJECT_HANDLE			current_handle;
	OBC_OBJECT					current_obj;

	/* ensuring opening conditions */
	XERR_AB(p_view->internalBuffer.size == 0);
	XERR_AB(p_view->internalBuffer.capacity == 1);

	/* open iterator over the parent view */
	stat = IVIEW_OpenParentFilteredIterator(p_view, &ibuf_itr, &itr);
	XERR_OK_AB(stat);

	stat = READ_ITR_GetElement(
		&itr, 1 /* direction */, &current_handle, &current_obj,
		XNULL /* dirty not required */);
	XERR_OK_AB(stat);

	/* if item found current_obj is not null */
	if(current_obj != XNULL)
	{
		/* add the index at the end of the buffer */
		IBUF_AddItem(&(p_view->internalBuffer),
			OBC_Handle2Index(current_handle),
			IBUF_ILLEGAL_INDEX);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	IVIEW_CloseParentIterator(&itr);

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_UpdateItemAdded(
	_in_out_	INDICES_VIEW		*p_view,
	_in_		OBC_OBJECT			obj,
	_in_		OBC_OBJECT_HANDLE	handle)
/*!<
	\Description: updates the view that item was added to the parent view.
	\Parameters:
		\- p_view
		\- obj
		\- handle
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_UpdateItemAdded)

	XSTATUS stat = X_OK;
	void	*p_data;
	int		position;
	XBOOL	found;

	/* retrieve view's data for filtering */
	stat = IVIEW_GetViewData(p_view, &p_data);
	XERR_OK_AB(stat);

	/* first check if pass the filter, else ignore */
	if(p_view->filterFunc(obj, p_data))
	{
		/* if the view is sorted find the entry point */
		if(p_view->compareFunc != XNULL)
		{
			position = IBUF_FindItemInSorted(
				&(p_view->internalBuffer),	/* ibuf */
				OBC_Handle2Index(handle),	/* index */
				p_view,						/* compare wrapper */
				&found);					/* is found boolean */
			XERR_OK_AB(stat);
		}
		else
		{
			position = p_view->internalBuffer.size;
		}
		stat = IVIEW_AddItem(p_view, handle, obj, position);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_UpdateItemRemoved(
	_in_out_	INDICES_VIEW		*p_view,
	_in_		OBC_OBJECT_HANDLE	handle)
/*!<
	\Description: remove item from view and iterators. Lookup of the item is
	linear since the consistency is not guranteed.
	\Parameters:
		\- p_view
		\- handle
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_UpdateItemRemoved)

	XSTATUS		stat = X_OK;
	int			position;
	OBC_INDEX	array_index;

	/* extract the array_index */
	array_index = OBC_Handle2Index(handle);

	/* find item in the internal buffer */
	position = IBUF_FindItem(&(p_view->internalBuffer), array_index);

	if(position >= 0)
	{
		/* remove item from view, notify child views and update iterators,
		this action is handled also if this is a snapshot view */
		stat = IVIEW_RemoveItem(p_view, handle, position, XTRUE);
		XERR_OK_AB(stat);

		/* if this is a LeastN view need to find a new item */
		if(p_view->profile == E_OBC_VIEW_PROFILE_LEAST_N)
		{
			stat = IVIEW_LeastN_Complement(p_view);
			XERR_OK_AB(stat);
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_UpdateItemProperty(
	_in_out_	INDICES_VIEW		*p_view,
	_in_		OBC_OBJECT			obj,
	_in_		OBC_OBJECT_HANDLE	handle)
/*!<
	\Description: check the view's consistency after this proprty change
	\Parameters:
		\- p_view
		\- obj
		\- handle
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_UpdateItemProperty)

	XSTATUS		stat = X_OK;
	/* view's data for filtering */
	void		*p_data;
	/* positions before and after the update */
	int			old_position;
	int			new_position;
	/* is found flag */
	XBOOL		found;
	OBC_INDEX	array_index;

	/* extract array_index */
	array_index = OBC_Handle2Index(handle);

	/* extract view's data */
	stat = IVIEW_GetViewData(p_view, &p_data);
	XERR_OK_AB(stat);

	/* find the current position in the view. Lookup must be linear since
	the sorting may not apply */
	old_position = IBUF_FindItem(&(p_view->internalBuffer), array_index);

	/* if item is in the view */
	if(old_position >= 0)
	{
		/* if item pass the filter it should be handled only if the view
		is sorted */
		if(p_view->filterFunc(obj, p_data))
		{
			/* handle the update only if the view is sorted */
			if(p_view->compareFunc != XNULL)
			{
				stat = IVIEW_HandleUpdatePropertyInSorted(
					p_view, handle, obj, old_position);
				XERR_OK_AB(stat);
			}
			else
			{
				/* roll the update to descendants */
				stat = IVIEW_UpdateAllChildViews(
					p_view->childViews, p_view->childViewsNum,
					E_IVIEW_UPDATE_TYPE_PROPERTY_CHANGED, obj, handle);
				XERR_OK_AB(stat);
			}

		}
		/* if the view didn't pass the filter it should be removed from the
		view or dirty it */
		else
		{
			/* remove item from view, notify child views and update iterators,
			this action is not handled if this is a snapshot view */
			stat = IVIEW_RemoveItem(p_view, handle, old_position, XFALSE);
			XERR_OK_AB(stat);

			/* if this is a LeastN view need to find a new item */
			if(p_view->profile == E_OBC_VIEW_PROFILE_LEAST_N)
			{
				stat = IVIEW_LeastN_Complement(p_view);
				XERR_OK_AB(stat);
			}
		}
	} /* endif: item found in view */
    /* if the item is not currently in the view, handle update only when
	this is not	a single item view and the item passes the filter */
	else if(p_view->profile != E_OBC_VIEW_PROFILE_SINGLE_ITEM &&
			p_view->filterFunc(obj, p_data))
	{
		/* find entry point for new item, this is done even if the view is
		snapshot since in LeastN views effective addition need to be detected */
		new_position = p_view->internalBuffer.size;

		if(p_view->compareFunc != XNULL)
		{
			new_position = IBUF_FindItemInSorted(
				&p_view->internalBuffer,	/* p_ibuf */
				array_index,						/* item */
				p_view,						/* p_compareWrapper */
				&found						/* p_found */);
			/* new position must be valid and item must not be found */
			XERR_AB(new_position >= 0);
			XERR_AB(!found);
		}

		/* add item to view in entry point */
		stat = IVIEW_AddItem(p_view, handle, obj, new_position);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_HandleUpdatePropertyInSorted(
	_in_ INDICES_VIEW		*p_view,
	_in_ OBC_OBJECT_HANDLE	handle,
	_in_ OBC_OBJECT			obj,
	_in_ int				current_position)
/*!<
	\Description: Handles update of item in a sorted view.
	\Parameters:
		\- p_view
		\- handle
		\- obj:
		\- current_position:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_HandleUpdatePropertyInSorted)

	XSTATUS					stat = X_OK;
	/* view's data for entry point */
	void					*p_data;
	int						new_position;
	/* is found flag */
	XBOOL					found;
	OBC_INDEX				array_index;
	/* variables for next item in LeastN case */
	OBC_OBJECT				last_obj;
	OBC_OBJECT				next_obj;
	OBC_OBJECT_HANDLE		next_handle;
	XBOOL					item_replaced = XFALSE;
	OBC_LISTENER_MESSAGE	message;

	/* extract array_index */
	array_index = OBC_Handle2Index(handle);

	/* extract view's data */
	stat = IVIEW_GetViewData(p_view, &p_data);
	XERR_OK_AB(stat);

	/* remove item from internal buffer */
	stat = IBUF_RemoveItem(&p_view->internalBuffer, current_position);
	XERR_OK_AB(stat);

	/* find new entry point */
	new_position = IBUF_FindItemInSorted(
		&p_view->internalBuffer,	/* p_ibuf */
		array_index,						/* item */
		p_view,						/* p_compareWrapper */
		&found						/* p_found */);
	/* new position must be valid and item must not be found */
	XDEBUG_ASSERT(new_position >= 0);
	XDEBUG_ASSERT(!found);

	if(p_view->profile == E_OBC_VIEW_PROFILE_LEAST_N &&
		new_position == p_view->internalBuffer.capacity - 1)
	{
		last_obj = XNULL;

		if(p_view->internalBuffer.size > 0)
		{
			/* take the object at new_position-1 place */
			/* new_position = capacity - 1 = size */
			stat = index2object(
				p_view,
				p_view->internalBuffer.indicesBuffer[new_position-1],
				&last_obj);
			XERR_OK_AB(stat);
		}

		/* find its next item */
		stat = IVIEW_FindInParentNextItem(
			p_view, last_obj, &next_handle, &next_obj);
		XERR_OK_AB(stat);

		/* if another item is supposed to enter the view */
		if(next_handle != handle)
		{
			/* insert the updated item in the last position and
			then replace it */
			stat = IBUF_AddItem(&p_view->internalBuffer, array_index, new_position);
			XERR_OK_AB(stat);

			/* remove the updated item and insert the new one */
			stat = IVIEW_RemoveItem(
				p_view, handle, new_position, XFALSE);
			XERR_OK_AB(stat);

			stat = IVIEW_AddItem(
				p_view, next_handle, next_obj, new_position);
			XERR_OK_AB(stat);

			item_replaced = XTRUE;
		}
	}

	if(!item_replaced)
	{
		if(current_position != new_position)
		{
			if (p_view->type == E_OBC_VIEW_TYPE_SNAPSHOT)
			{
				/* restore the insertion point */
				new_position = current_position;

				/* prepare message to listeners */
				message.event = E_OBC_LISTENER_EVENT_SORTING_CHANGE_SUPPRESSED;

				stat = IVIEW_DirtyView(p_view);
				XERR_OK_AB(stat);
			}
			else
			{
				/* prepare message to listeners */
				message.event = E_OBC_LISTENER_EVENT_SORTING_CHANGE;

				/* Dirty the Iterators */
				stat = IVIEW_DirtyIterators(p_view);
				XERR_OK_AB(stat);
			}

			/* send message to listeners */
			OBC_NotifyListeners(p_view->p_baseContainer,
				p_view->listeners_list, p_view->listeners_num, &message);
		}

		/* insert the item in its position, this is done as restoration or
		as insertion in new position */
		stat = IBUF_AddItem(&p_view->internalBuffer, array_index, new_position);
		XERR_OK_AB(stat);

		/* roll the update to descendants. If this is a snapshot view and this
		function dirty it and, therefore, all its descendants, all descendants
		will ignore the notification */
		stat = IVIEW_UpdateAllChildViews(
			p_view->childViews, p_view->childViewsNum,
			E_IVIEW_UPDATE_TYPE_PROPERTY_CHANGED, obj, handle);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_LeastN_Build(_in_out_ INDICES_VIEW *p_view)
/*!<
	\Description: builds the internal buffer of top N view.
	\Parameters:
		\- p_view
\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_LeastN_Build)

	XSTATUS						stat = X_OK;
	OBC_INDICES_BUFFER_ITERATOR	ibuf_itr;
	OBC_GENERAL_READ_ITERATOR	itr;
	OBC_OBJECT_HANDLE			current_handle;
	OBC_OBJECT					current_obj;
	OBC_INDEX					current_index;
	int							position;
	XBOOL						found;

	/* open iterator over the parent view */
	stat = IVIEW_OpenParentFilteredIterator(p_view, &ibuf_itr, &itr);
	XERR_OK_AB(stat);

	do
	{
		/* get the next element from the iterator that pass the filter */
		stat = READ_ITR_GetElement(
			&itr, 1 /* direction */, &current_handle, &current_obj,
			XNULL /* dirty not required */);
		XERR_OK_AB(stat);

		/* if item found current_obj is not null */
		if(current_obj != XNULL)
		{
			current_index = OBC_Handle2Index(current_handle);

			/* find the needed position of the item in the view */
			position = IBUF_FindItemInSorted(
				&(p_view->internalBuffer), current_index, p_view, &found);
			XERR_AB(position >= 0 && found == XFALSE);

			/* add the index in place, if other item need to get out it will.
			if the item is not in the top N then position is the size of the
			buffer so it won't be inserted */
			IBUF_AddItem(&(p_view->internalBuffer),
				OBC_Handle2Index(current_handle),
				position);
			XERR_OK_AB(stat);
		}
	}
	while(current_obj != XNULL);

	XDEBUG_EXIT_POINT;

	IVIEW_CloseParentIterator(&itr);

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_LeastN_Complement(_in_out_ INDICES_VIEW *p_view)
/*!<
	\Description: search for the next item in the parent of this view if this
	view has capacity-1 objects.
	\Parameters:
		\- p_view
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_LeastN_Complement)

	XSTATUS				stat = X_OK;
	OBC_OBJECT			last_object = XNULL;
	OBC_OBJECT			new_object = XNULL;
	OBC_OBJECT_HANDLE	new_handle;

	/* check if this view is not dirty and there's only one object missing */
	if(p_view->internalBuffer.size == p_view->internalBuffer.capacity-1 &&
		!(p_view->flags & F_OBC_VIEW_FLAGS_DIRTY))
	{
		if(p_view->internalBuffer.size > 0)
		{
			stat = index2object(p_view,
				p_view->internalBuffer.indicesBuffer[
					p_view->internalBuffer.size-1],
				&last_object);
			XERR_OK_AB(stat);
		}

		stat = IVIEW_FindInParentNextItem(
			p_view, last_object, &new_handle, &new_object);
		XERR_OK_AB(stat);

		if(new_handle != OBC_ILLEGAL_HANDLE)
		{
			switch(p_view->type)
			{
			case E_OBC_VIEW_TYPE_SNAPSHOT:
				stat = IVIEW_DirtyView(p_view);
				XERR_OK_AB(stat);
				break;
			case E_OBC_VIEW_TYPE_DYNAMIC:
				stat = IVIEW_AddItem(p_view, new_handle, new_object,
					p_view->internalBuffer.size);
				XERR_OK_AB(stat);
				break;
			default:
				XDEBUG_ASSERT_ZERO("unknown type");
			}
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS IVIEW_FindInParentNextItem(
	_in_	INDICES_VIEW		*p_view,
	_in_	OBC_OBJECT			*item,
	_out_	OBC_OBJECT_HANDLE	*p_handle,
	_out_	OBC_OBJECT			*p_obj)
/*!<
	\Description: Finds the item in the parent view that is the minimal of all
	items that are bigger than the given object. If item is null the minimal
	of the parent is returned.
	\Parameters:
		\- p_view
		\- item
		\- p_handle
		\- p_obj
\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IVIEW_FindInParentNextItem)

	XSTATUS						stat = X_OK;
	OBC_INDICES_BUFFER_ITERATOR	indicesIterator;
	OBC_GENERAL_READ_ITERATOR	read_itr;
	OBC_OBJECT_HANDLE			current_handle;
	OBC_OBJECT					current_obj;
	void						*p_data;

	/* init */
	*p_handle = OBC_ILLEGAL_HANDLE;
	*p_obj = XNULL;

	/* open iterator over the parent */
	stat = IVIEW_OpenParentFilteredIterator(
		p_view, &indicesIterator, &read_itr);
	XERR_OK_AB(stat);

	stat = IVIEW_GetViewData(p_view, &p_data);
	XERR_OK_AB(stat);

	do
	{
		/* get next item from the iterator that pass the filter */
		stat = READ_ITR_GetElement(
			&read_itr, 1 /* direction */, &current_handle, &current_obj,
			XNULL /* dirty not required */);
		XERR_OK_AB(stat);

		if(current_obj != XNULL)
		{
			/* check if current is bigger than the anchor */
			if(item == XNULL ||
				p_view->compareFunc(item, current_obj, p_data) < 0)
			{
				/* if this is the first candidate, or it is smaller
				than current candidate - insert it */
                if(*p_obj == XNULL ||
					p_view->compareFunc(current_obj, *p_obj, p_data) < 0)
				{
					*p_handle = current_handle;
					*p_obj = current_obj;
				}
			}
		}
	}
	while(current_obj != XNULL);

	XDEBUG_EXIT_POINT;

	/* cleanup */
	IVIEW_CloseParentIterator(&read_itr);

	if(stat != X_OK)
	{
		*p_handle = OBC_ILLEGAL_HANDLE;
		*p_obj = XNULL;
	}

	return stat;
}

/*****************************************************************************\
\Filter and Sort functions wrappers. Bodies.
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC	int compareFuncWrapper(const void * elem1, const void * elem2)
/*!<
	\Description: Recieves two OBC_INDEX items and compare them using the
	compare function of the view in compareWrapperData.
	\Parameters:
		\- elem1
		\- elem1
	\Returns: the result from the true comparator.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(compareFuncWrapper)

	XSTATUS			stat = X_OK;
	const OBC_INDEX	*ind1, *ind2;
	OBC_OBJECT		obj1, obj2;
	void*			p_data;

	ind1 = (const OBC_INDEX *)elem1;
	ind2 = (const OBC_INDEX *)elem2;

	stat = index2object(compareWrapperData, *ind1, &obj1);
	XERR_OK_AB(stat);
	stat = index2object(compareWrapperData, *ind2, &obj2);
	XERR_OK_AB(stat);

	stat = IVIEW_GetViewData(compareWrapperData, &p_data);
	XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		return 0;
	}

	return compareWrapperData->compareFunc(obj1, obj2, p_data);
}

/*===========================================================================*/
PRVFUNC XSTATUS index2object(
							 _in_	INDICES_VIEW	*p_view,
							 _in_	OBC_INDEX		array_index,
							 _out_	OBC_OBJECT		*p_obj)
/*!<
	\Description: Translate the given OBC_INDEX into object.
	\Parameters:
		\- p_view : the view in the context of the request.
		\- array_index	: the array_index to translate.
		\- p_obj	: address of a pointer to set on the object.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(index2object)

	XSTATUS				stat = X_OK;
	ARRAY_LIST_HANDLE	handle;

	stat = AL_Index2Handle(
		&(p_view->p_baseContainer->al),
		array_index,
		&handle);
	XERR_OK_AB(stat);

	stat = OBC_RetrieveObject(handle, p_obj);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		*p_obj = XNULL;
	}

	return stat;
}

/*****************************************************************************\
\Set of functions to deal with Indices Buffers' Iterators. Bodies.
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_Create(
	_out_	OBC_INDICES_BUFFER_ITERATOR	*p_itr,
	_in_	OBC_INDICES_BUFFER			*p_ibuf)
/*!<
	\Description: Creates an IBUF_ITR.
	\Parameters:
	\- p_itr : the iterator.
		\- p_ibuf: the index of the removed item.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IBUF_ITR_Create)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_itr && p_ibuf);

	p_itr->p_indices = p_ibuf;
	p_itr->flags = F_INDICES_BUFFER_ITERATOR_FLAGS_NONE;
	p_itr->p_baseContainer = XNULL;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_Start(
	_out_	OBC_INDICES_BUFFER_ITERATOR *p_itr,
	_in_	OBC_INDICES_BUFFER			*p_ibuf,
	_in_	AL_CONTAINER				*p_base_container)
/*!<
	\Description: Prepare the iterator for use. The iterator will be defined
	over the given IBUF. If the iterator's inner IBUF is the same as the given
	one nothing happens (snapshot view). If the IBUF differs, the iterator
	copies the contents into its inner IBUF. It also sets the base container
	to be the given one.
	\Parameters:
		\- p_itr :
		\- p_ibuf:
		\- p_base_container:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IBUF_ITR_Start)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_itr && p_ibuf && p_base_container);

	/* check that iterator is free */
	if(!IBUF_ITR_IsFree(p_itr))
	{
		XDEBUG_ASSERT_ZERO("itrerator already used");
		XERR_RAISE(stat, X_ERROR);
	}

	/* copy the ibuf if needed */
	if(p_itr->p_indices != p_ibuf)
	{
		stat = IBUF_Copy(p_itr->p_indices, p_ibuf);
		XERR_OK_AB(stat);
	}

	p_itr->flags = F_INDICES_BUFFER_ITERATOR_FLAGS_USED;
	/* init of iterator in position 0 */
	p_itr->current = 0;
	/* setting base container */
	p_itr->p_baseContainer = p_base_container;

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_End(_in_ OBC_INDICES_BUFFER_ITERATOR *p_itr)
/*!<
	\Description: Closes the already opened iterator.
	\Parameters:
		\- p_itr :
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IBUF_ITR_End)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_itr);

	/* check that iterator is used */
	if(IBUF_ITR_IsFree(p_itr))
	{
		XDEBUG_ASSERT_ZERO("itrerator is free");
		XERR_RAISE(stat, X_ERROR);
	}

	p_itr->flags = F_INDICES_BUFFER_ITERATOR_FLAGS_NONE;

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_Clean(_in_ OBC_INDICES_BUFFER_ITERATOR *p_itr)
/*!<
	\Description: Cleans the IBUF under the given iterator and sets the
	iterator accordingly
	\Parameters:
		\- p_itr :
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IBUF_ITR_Clean)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_itr);

	if(IBUF_ITR_IsFree(p_itr))
	{
		XDEBUG_ASSERT_ZERO("not activated iterator");
		XERR_RAISE(stat, X_ERROR);
	}

	stat = IBUF_Clean(p_itr->p_indices);
	XERR_OK_AB(stat);

	/* reset iterator positioning */
	p_itr->current = 0;
	/* toggle off dirty mode */
	p_itr->flags &= ~F_INDICES_BUFFER_ITERATOR_FLAGS_DIRTY;

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XBOOL IBUF_ITR_IsFree(_in_ OBC_INDICES_BUFFER_ITERATOR *p_itr)
/*!<
	\Description: Tells whether given iterator is free or not.
	\Parameters:
		\- p_itr :
	\Returns: XTRUE or XFALSE.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IBUF_ITR_IsFree)

	XDEBUG_ASSERT(p_itr);

	return ((p_itr->flags & F_INDICES_BUFFER_ITERATOR_FLAGS_USED)
		? XFALSE : XTRUE);
}

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_SetDirty(_in_ OBC_INDICES_BUFFER_ITERATOR *p_itr)
/*!<
	\Description: Marks the iterator as dirty.
	\Parameters:
		\- p_itr : the iterator.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IBUF_ITR_SetDirty)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_itr);
	XDEBUG_ASSERT(!IBUF_ITR_IsFree(p_itr));

	(p_itr->flags) |= F_INDICES_BUFFER_ITERATOR_FLAGS_DIRTY;

	return stat;
}


/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_ItemRemoved(
	_in_ OBC_INDICES_BUFFER_ITERATOR	*p_itr,
	_in_ int							array_index)
/*!<
	\Description: notifies that the item in the given array_index from the
	underlying IBUF is removed. This function places the iterator in place.
	\Parameters:
		\- p_itr : the iterator.
		\- array_index : the array_index of the removed item.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(IBUF_ITR_ItemRemoved) */

	XSTATUS stat = X_OK;

	if(p_itr->current > array_index)
	{
		--(p_itr->current);
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_RemoveItemFromBuffer(
	_in_ OBC_INDICES_BUFFER_ITERATOR	*p_itr,
	_in_ OBC_INDEX						array_index)
/*!<
	\Description: removes the array_index from the underlying buffer of the iterator
	and notifies the iterator.
	\Parameters:
		\- p_itr : the iterator.
		\- array_index : the array_index to be removed.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IBUF_ITR_RemoveItemFromBuffer)

	XSTATUS stat = X_OK;
	int		position;

	position = IBUF_FindItem(p_itr->p_indices, array_index);
	XERR_OK_AB(stat);

	if(position >= 0)
	{
		/* remove the item from the IBUF */
		stat = IBUF_RemoveItem(p_itr->p_indices, position);
		XERR_OK_AB(stat);

		/* notify the iterator */
		stat = IBUF_ITR_ItemRemoved(p_itr, position);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_GetPrev(
	_in_	OBC_INDICES_BUFFER_ITERATOR	*p_itr,
	_out_	OBC_OBJECT_HANDLE			*p_handle)
/*!<
	\Description: returns the previous item if exists and moves one step
	backwards.
	\Parameters:
		\- p_itr :
		\- p_handle :
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IBUF_ITR_GetPrev)

	XSTATUS		stat = X_OK;
	OBC_INDEX	array_index;

	*p_handle = OBC_ILLEGAL_HANDLE;

	if(p_itr->current > 0)
	{
		--(p_itr->current);
		array_index = p_itr->p_indices->indicesBuffer[p_itr->current];

		stat = AL_Index2Handle(&p_itr->p_baseContainer->al, array_index, p_handle);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_handle = OBC_ILLEGAL_HANDLE;
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC int IBUF_ITR_NumPrev(_in_ OBC_INDICES_BUFFER_ITERATOR *p_itr)
/*!<
	\Description: returns the number of items precede this itertor.
	\Parameters:
		\- p_itr :
	\Returns:
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(IBUF_ITR_NumPrev) */

	return p_itr->current;
}

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_ITR_GetNext(
	_in_	OBC_INDICES_BUFFER_ITERATOR	*p_itr,
	_out_	OBC_OBJECT_HANDLE			*p_handle)
/*!<
	\Description: returns the next item if exists and moves one step
	forward.
	\Parameters:
		\- p_itr :
		\- p_handle :
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IBUF_ITR_GetNext)

	XSTATUS		stat = X_OK;
	OBC_INDEX	array_index;

	*p_handle = OBC_ILLEGAL_HANDLE;

	if(p_itr->current < p_itr->p_indices->size)
	{
		array_index = p_itr->p_indices->indicesBuffer[p_itr->current];

		stat = AL_Index2Handle(&p_itr->p_baseContainer->al, array_index, p_handle);
		XERR_OK_AB(stat);

		++(p_itr->current);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_handle = OBC_ILLEGAL_HANDLE;
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC int IBUF_ITR_NumNext(_in_ OBC_INDICES_BUFFER_ITERATOR *p_itr)
/*!<
	\Description: returns the number of items follow this itertor.
	\Parameters:
		\- p_itr :
	\Returns:
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(IBUF_ITR_NumNext) */

	return p_itr->p_indices->size - p_itr->current;
}

/*****************************************************************************\
\Set of functions to deal with Indices Buffers. Bodies.
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_Create(
	_out_	OBC_INDICES_BUFFER	*p_ibuf,
	_in_	int					size)
/*!<
	\Description: Constructs an IBUF with given size.
	\Parameters:
		\- p_ibuf	: IBUF object.
		\- size		:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IBUF_Create)

	XSTATUS stat = X_OK;

	/* ensuring null values */
	XDEBUG_ASSERT(p_ibuf);

	/* ensuring enough place in the total buffer */
	if(viewsTotalBufferOffset + size >= OBC_VIEWS_MAX_ELEM)
	{
		XDEBUG_ASSERT_ZERO("not enough memory for IBUF");
		XERR_RAISE(stat, X_ERROR);
	}

	/* setting memory pointer */
	p_ibuf->indicesBuffer = &viewsTotalBuffer[viewsTotalBufferOffset];
	/* fields init */
	p_ibuf->capacity = size;
	p_ibuf->size = 0;

	viewsTotalBufferOffset += size;

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_Clean(_in_out_ OBC_INDICES_BUFFER *p_ibuf)
/*!<
	\Description: Empties the IBUF.
	\Parameters:
		\- p_ibuf	: IBUF object.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IBUF_Clean)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_ibuf);

	p_ibuf->size = 0;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_Copy(
	_out_	OBC_INDICES_BUFFER *p_trg,
	_in_	OBC_INDICES_BUFFER *p_src)
/*!<
	\Description: Copies the content of src IBUF into trg. Copy only if IBUF
	dimensions are same.
	\Parameters:
		\- p_trg:
		\- p_src:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IBUF_Copy)

	XSTATUS stat = X_OK;

	/* ensuring null values */
	XDEBUG_ASSERT(p_trg && p_src);
	XDEBUG_ASSERT(p_trg->indicesBuffer && p_src->indicesBuffer);

	if(p_trg->capacity != p_src->capacity)
	{
		XDEBUG_ASSERT_ZERO("dimensions not match");
		XERR_RAISE(stat, X_ERROR);
	}

	/* if IBUFs are same skip the copy (not error) */
	if(p_trg != p_src)
	{
		/* copying the IBUF contents */
		memcpy(p_trg->indicesBuffer, p_src->indicesBuffer,
			sizeof(OBC_INDEX)*(p_src->size));
		p_trg->size = p_src->size;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_AddItem(
							 _in_ OBC_INDICES_BUFFER	*p_ibuf,
							 _in_ OBC_INDEX				item,
							 _in_ int					array_index)
/*!<
	\Description: Adds item to internal buffer in the specifid array_index. All
	items in array_index >= of the given array_index are copied to the next cell. The last
	item in the buffer is removed if the buffer is full.
	\Parameters:
		\- p_ibuf	: IBUF object.
		\- item		: OBC_INDEX.
		\- array_index	: the desired entry point, if negative or illegal at the
		end of the buffer if not full.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IBUF_AddItem)

	XSTATUS stat = X_OK;
	/* general array_index */
	int		i;

	XERR_AB(array_index <= p_ibuf->size);

	if((array_index < 0) || (array_index == IBUF_ILLEGAL_INDEX))
	{
		array_index = p_ibuf->size;
	}

	/* insert item only if its array_index is in the buffer's limits */
	if(array_index < p_ibuf->capacity)
	{
		/* go from size to array_index and copy item in i palce to i-1 */
		for(i = p_ibuf->size ; i > array_index ; --i)
		{
			/* if the buffer is full don't copy the last item */
			if(i < p_ibuf->capacity)
			{
				p_ibuf->indicesBuffer[i] = p_ibuf->indicesBuffer[i-1];
			}
		}

		/* here i == array_index */
		p_ibuf->indicesBuffer[array_index] = item;

		/* update buffer size */
		p_ibuf->size = MIN(p_ibuf->capacity, p_ibuf->size + 1);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_RemoveItem(
								_in_ OBC_INDICES_BUFFER	*p_ibuf,
								_in_ int				array_index)
/*!<
	\Description: removes the item in the given array_index and defragment the
	buffer.
	\Parameters:
		\- p_ibuf	: IBUF object.
		\- array_index	: the array_index to remove.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IBUF_RemoveItem)

	XSTATUS stat = X_OK;
	/* general array_index */
	int		i;

	/* ensuring buffer limits */
	XERR_AB(array_index >= 0 && array_index < p_ibuf->size);

	for(i = array_index ; i < p_ibuf->size - 1 ; ++i)
	{
		p_ibuf->indicesBuffer[i] = p_ibuf->indicesBuffer[i+1];
	}

	/* updating buffer size */
	--(p_ibuf->size);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC int IBUF_FindItem(
						  _in_	OBC_INDICES_BUFFER	*p_ibuf,
						  _in_	OBC_INDEX			item)
/*!<
	\Description: returns the index of the item if found or IBUF_ILLEGAL_INDEX
	if not.
	\Parameters:
		\- p_ibuf	: IBUF object.
		\- item		: the item to find.
	\Returns:
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(IBUF_FindItem) */
	/* general index */
	int i;

	for(i = 0 ; i < p_ibuf->size ; ++i)
	{
		if(p_ibuf->indicesBuffer[i] == item)
		{
			return i;
		}
	}

	return IBUF_ILLEGAL_INDEX;
}

/*===========================================================================*/
PRVFUNC int IBUF_FindItemInSorted(
								  _in_	OBC_INDICES_BUFFER	*p_ibuf,
								  _in_	OBC_INDEX			item,
								  _in_	INDICES_VIEW		*p_compareWrapper,
								  _out_ XBOOL				*p_found)

/*!<
	\Description: returns the index of the item if found. The entry point if
	not.
	\Parameters:
		\- p_ibuf			: IBUF object.
		\- item				: the item to find.
		\- p_compareWrapper	: the wrapper for the compare function.
		\- p_found			: XTRUE if item found. Otherwise, XFALSE.
	\Returns:
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(IBUF_FindItemInSorted) */

	compareWrapperData = p_compareWrapper;

	return bin_search(
		&item					/* key */,
		p_ibuf->indicesBuffer	/* data start */,
		p_ibuf->size			/* num of data entries */,
		sizeof(OBC_INDEX)		/* size of entry */,
		compareFuncWrapper		/* comparing function */,
		p_found					/* boolean flag if found */);
}

/*===========================================================================*/
PRVFUNC XSTATUS IBUF_Sort(
					  _in_	OBC_INDICES_BUFFER	*p_ibuf,
					  _in_	INDICES_VIEW		*p_compareWrapper)
/*!<
	\Description: Sorts the given IBUF using the given sorting data by qsort.
	\Parameters:
		\- p_ibuf			: IBUF object.
		\- p_compareWrapper	: the wrapper for the compare function.
	\Returns: future use, always X_OK.
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(IBUF_FindItemInSorted) */

	compareWrapperData = p_compareWrapper;

	qsort(
		p_ibuf->indicesBuffer	/* data start */,
		p_ibuf->size			/* num entries */,
		sizeof(OBC_INDEX)		/* entry size */,
		compareFuncWrapper		/* comparator */);

	return X_OK;
}

PRVFUNC void shrinkRange(
				 const void	*key,
				 const void	*base,
				 size_t		width,
				 compare		compareFunc,
				 int			*p_from,
				 int			*p_to
				 )
{
	/* XDEBUG_DEFINE_FUNC(shrinkRange) */

	int array_index, result;
	const char *c = base;

	array_index = (*p_from + *p_to)/2;

	result = compareFunc(c + (array_index*width), key);

	if(result < 0){
		*p_from = array_index + 1;
	}
	else if(result > 0){
		*p_to = array_index - 1;
	}
	else{
		*p_from = *p_to = array_index;
	}
}

PRVFUNC int bin_search(
			   const void	*key,
			   const void	*base,
			   size_t		num,
			   size_t		width,
			   compare		compareFunc,
			   XBOOL		*found
			   )
{
	/* XDEBUG_DEFINE_FUNC(bin_search) */

	int from = 0, to = (int)num - 1;
	const char *c = base;
	int comparison;

	*found = XFALSE;

	if (to < from)
	{
		/* No object in the collection */
		/* Do nothing */
	}
	else
	{
		while (to > from)
		{
			shrinkRange(key, base, width, compareFunc, &from, &to);
		}
		comparison = compareFunc(c + (from*width), key);
		if (comparison == 0)
		{
			*found = XTRUE;
			comparison = compareFunc(c + (from*width), key);
		}
		else if (comparison < 0)
		{
			/* Object is to be put to the right of the object on index "from" */
			from++;
		}
	}

	return from;
}

/*===========================================================================*/
PRVFUNC XSTATUS MESSAGES_BUFFER_Init(_out_ MESSAGES_BUFFER *p_msg_buf)
/*!<
	\Description: Initializes the buffer.
	\Parameters:
		\- p_msg_buf		: the messages buffer.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(MESSAGES_BUFFER_Init) */

	/* mark the buffer as empty */
	p_msg_buf->first_index	= -1;
	/* init entry point */
	p_msg_buf->next_free	= 0;
	/* mark that the buffer is not processed */
	p_msg_buf->is_processed = XFALSE;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS MESSAGES_BUFFER_AddMessage(
	_in_out_	MESSAGES_BUFFER			*p_msg_buf,
	_in_		OBC_LISTENER_DATA		*p_listener_data,
	_in_		OBC_LISTENER_MESSAGE	*p_message)
/*!<
	\Description: Adds a message to the given buffer. This function adds the
	new message in the next cyclic buffer slot. If the slot is already active
	an error value is returned and the message is not added.
	\Parameters:
		\- p_msg_buf		: the messages buffer.
		\- p_listener_data	: listener data to send message to.
		\- p_message		: the message to send. The message is copied to the
		buffer by value.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(MESSAGES_BUFFER_AddMessage)

	XSTATUS stat = X_OK;

	/* if the buffer is empty insert in the first index */
	if(p_msg_buf->first_index < 0)
	{
		p_msg_buf->first_index = 0;
	}
	else if (p_msg_buf->first_index == p_msg_buf->next_free)
	{
		/* the buffer is full */
		XERR_RAISE(stat, X_ERROR);
	}

    /* set the listener data of the messgae */
	p_msg_buf->messages[p_msg_buf->next_free].p_listener_data = p_listener_data;
	/* copy the message */
	memcpy(&(p_msg_buf->messages[p_msg_buf->next_free].message), p_message,
		sizeof(OBC_LISTENER_MESSAGE));

	++(p_msg_buf->next_free);
	if(p_msg_buf->next_free == LISTENERS_BUF_MAX_MESSAGES)
	{
		p_msg_buf->next_free = 0;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS MESSAGES_BUFFER_Process(_in_out_ MESSAGES_BUFFER *p_msg_buf)
/*!<
	\Description: sends all the messages in the buffer by the insertion order.
	\Parameters:
		\- p_msg_buf		: the messages buffer.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(MESSAGES_BUFFER_Process)

	XSTATUS					stat = X_OK;
	OBC_LISTENER_DATA		*p_listener_data;
	OBC_LISTENER_MESSAGE	*p_message;

	if(p_msg_buf->is_processed)
	{
		/* buffer is already processed, somewhere up the stack, return OK */
		return stat;
	}

	/* mark that the buffer is processed */
	p_msg_buf->is_processed = XTRUE;

	while(p_msg_buf->first_index >= 0 &&
		p_msg_buf->first_index != p_msg_buf->next_free)
	{
		/* assignment of current data and message for convenience */
		p_listener_data =
			p_msg_buf->messages[p_msg_buf->first_index].p_listener_data;
		p_message =
			&p_msg_buf->messages[p_msg_buf->first_index].message;

		/* sending the message */
		p_listener_data->listener(p_message, p_listener_data->p_data);

		++(p_msg_buf->first_index);
		if(p_msg_buf->first_index == LISTENERS_BUF_MAX_MESSAGES)
		{
			p_msg_buf->first_index = 0;
		}
	}

	/* init the buffer */
	stat = MESSAGES_BUFFER_Init(p_msg_buf);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void ACTIONS_BUFFER_Init(_out_ ACTIONS_BUFFER *p_action_buf)
/*!<
  \Description: Initialize actions buffer
  \Parameters:
      \- p_action_buf : Actions buffer to initialize
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	/* XDEBUG_DEFINE_FUNC(ACTIONS_BUFFER_Init) */

	/* mark the buffer as empty */
	p_action_buf->first_index = -1;

	/* init entry point */
	p_action_buf->next_free	= 0;

	/* mark that the buffer is not processed */
	p_action_buf->is_processed = XFALSE;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ACTIONS_BUFFER_AddAction(
	_in_out_	ACTIONS_BUFFER			*p_action_buf,
	_in_		INDICES_VIEW			**p_views,
	_in_		int						views_num,
	_in_		IVIEW_UPDATE_TYPE		type,
	_in_		OBC_OBJECT				obj,
	_in_		OBC_OBJECT_HANDLE		handle)
/*!<
  \Description: Add an action to the actions buffer
  \Parameters:
      \- p_action_buf : Actions buffer
      \- p_views : views to be updated with the action
      \- views_num : Number of views to be updated
      \- type : Type of view update
      \- obj : Updated object
      \- handle : Handle to updated object
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ACTIONS_BUFFER_AddAction)

	XSTATUS stat = X_OK;

	/* if the buffer is empty insert in the first index */
	if(p_action_buf->first_index < 0)
	{
		p_action_buf->first_index = 0;
	}
	else if (p_action_buf->first_index == p_action_buf->next_free)
	{
		/* the buffer is full */
		XERR_RAISE(stat, X_ERROR);
	}

	/* Set the action information */
	p_action_buf->actions[p_action_buf->next_free].p_views = p_views;
	p_action_buf->actions[p_action_buf->next_free].views_num = views_num;
	p_action_buf->actions[p_action_buf->next_free].type = type;
	p_action_buf->actions[p_action_buf->next_free].handle = handle;
	p_action_buf->actions[p_action_buf->next_free].obj = obj;

	++(p_action_buf->next_free);
	if(p_action_buf->next_free == ACTIONS_BUF_MAX_ITEMS)
	{
		p_action_buf->next_free = 0;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ACTIONS_BUFFER_Process(_in_out_ ACTIONS_BUFFER *p_action_buf)
/*!<
  \Description: Process actions from buffer.
				Updates views with the cached actions.
				Should not cause a recursive call - It is assumed that
				actions on views do not affect the base container.
  \Parameters:
      \- p_action_buf : Actions buffer
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ACTIONS_BUFFER_Process)

	XSTATUS					stat = X_OK;

	/* Buffer should not processed up in the stack -
	Updating views should not have any effect on the base container */
	XDEBUG_ASSERT(p_action_buf->is_processed == XFALSE);

	/* mark that the buffer is processed */
	p_action_buf->is_processed = XTRUE;

	while(p_action_buf->first_index >= 0 &&
		p_action_buf->first_index != p_action_buf->next_free)
	{
		/* Update all views */
		stat = IVIEW_UpdateAllChildViews(
			p_action_buf->actions[p_action_buf->first_index].p_views,
			p_action_buf->actions[p_action_buf->first_index].views_num,
			p_action_buf->actions[p_action_buf->first_index].type,
			p_action_buf->actions[p_action_buf->first_index].obj,
			p_action_buf->actions[p_action_buf->first_index].handle);
		XERR_OK_AB(stat);

		++(p_action_buf->first_index);
		if(p_action_buf->first_index == ACTIONS_BUF_MAX_ITEMS)
		{
			p_action_buf->first_index = 0;
		}
	}

	/* init the buffer */
	ACTIONS_BUFFER_Init(p_action_buf);

	XDEBUG_EXIT_POINT;
	return stat;
}
