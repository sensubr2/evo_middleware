/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: A container for storing pointers and for maintaining views on them.
  The main strength of this component is that it supports maintenance of views
  on the container that are always sorted and filtered by specified sort and
  filter functions.
  This obligates users of the containers to change the
  properties of the stored objects in a controlled manner. Before any change is
  performed, the container must be notified that a batch of changes is about to be
  made, then for each object that is changed a notification is sent. Only after
  all updates have been admitted, the container will be notified that the batch
  session is concluded.
  View updates must take place in an Update Session. Between BeginUpdate and
  EndUpdate views might be in an inconsistent state. Dynamic iteration over
  the view in this state is considered misuse by the programmer, but is not
  prohibited by the OBC.
  The container also supports handles that are not-immediately-reusable
  (i.e. it doesn't use the index as handles), but they do support random
  access. This is done for preventing race conditions in which a handle
  was released but is still used in a message that was sent between threads.

  The OBC is built in tree like model, where each view has a parent view
  (which can be a default view that is the base container itself) and zero
  or more child views. On update, each view calls its decsendants to update
  themselves and so on. If a view is disabled than the update will skip
  its sub-tree.

  Views consistency
  Views are considered inconsistent if one of the following requirements is
  not met:
	1.	A view can not contain an object o1 such that if it were (re-)built,
	the view would exclude o1.
	2.	All of the objects in the view have passed the view's filter function.
	This is the responsibility of the programmer if he supplies a building
	function. It is enforced by the default building function.
	3.	Objects are ordered by the view's comparator function, if such one
	was supplied. This means that if Object o1 is retrieved before Object o2
	during forward iteration than the result of Comparator(o1, o2) is less
	than or equal to zero.
	4.	Views cannot contain objects that were excluded by their parent view.
	It is the responsibility of the programmer that writes the building
	function to exclude objects that were excluded from the parent view.
	This cannot be enforced by OBC (without invalidating the supplied
	building algorithm). This can be achieved by iterating over the parent
	view objects instead of the OBC objects when building a view.
	5.	Disabled views are considered inconsistent.

  Activation Modes
	The system can support several OBCs to be opened at a given time. However,
	this may cause some confusion when trying to activate simultaneously more 
	than one OBC. The OBC supports two activation modes:
	Single OBC Access when only the OBC which is designated as the active can be 
	activated, and a Multiple OBC Accesses where all OBCs can be activated.

  OBC Item Handles and OBCs
	Each OBC can identify handles it issued. Therefore when refering to an 
	existing item (on update or delete) there is no need to provide the OBC
	the operation is made in.
	
  Actions Series
	The OBC supports execution of a set of actions at once. This is done by 
	seperate call for making the action (add / remove / update) and seperate 
	call to complete the action and literally execute it. However, the complete
	actions call can affect more than one OBC. In cases two or more OBC were 
	ordered to take an action, but didn't complete the action yet, the first 
	call to complete the action will execute actions in all OBCs.

\*****************************************************************************/


#ifndef _OBSERVED_CONTAINER_H_
#define _OBSERVED_CONTAINER_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* An illegal handle to an object in the OBC */
#define OBC_ILLEGAL_HANDLE (0)
/* A constant denoting an illegal object in the OBC */
#define OBC_ILLEGAL_OBJECT ((void*)XNULL)

/* The deafult view over the entire OBC */
#define OBC_DEFAULT_VIEW ((void*)XNULL)
/* Illegal value to denote iteration has no more elements */
#define OBC_ITERATOR_NO_MORE_ELEMENTS (0)
/* payload (for filter, building algorithm and update functions) maximal size
in chars - the standard payload for PSC notifications */
/* TODO: Change to sizeof (XNOTIFY_PAYLOAD) */
#define GLOBAL_DATA_BUFFER_SIZE (sizeof(RCM_RESOURCE_USES_ASSIGNMENT))

/* Observed Container definitions */
typedef void* OBC;
typedef void* OBC_VIEW;
typedef void* OBC_OBJECT;
typedef void* OBC_READ_ITERATOR;
typedef XULONG OBC_OBJECT_HANDLE;

/* View callbackes */

/* Returns XTRUE if obj passes filter, XFLASE otherwise
Data paremeter is payload that previously set by calling OBC_View_SetData.
See OBC_CreateView() */
typedef XBOOL (*OBC_FILTER)(
							_in_ OBC_OBJECT obj,
							_in_ void *data);

/* Compare between two objects. Returns a negative number if obj1 < obj2,
zero if obj1 == obj2 otherwise returns a postive number.
See OBC_CreateView() */
typedef int	  (*OBC_COMPARE)(
							 _in_ const OBC_OBJECT	obj1,
							 _in_ const OBC_OBJECT	obj2,
							 _in_ void*				p_data);


/* types of views */
typedef enum _OBC_VIEW_TYPE{
	/* dummy */
	E_OBC_VIEW_TYPE_UNDEF = 0,
	/* a view which is not updated */
	E_OBC_VIEW_TYPE_SNAPSHOT,
	/* a view which recieves updates */
	E_OBC_VIEW_TYPE_DYNAMIC,
	/* dummy */
	E_OBC_VIEW_TYPE_LAST
} OBC_VIEW_TYPE;

/* profiles of views */
typedef enum _OBC_VIEW_PROFILE{
	/* dummy */
	E_OBC_VIEW_PROFILE_UNDEF = 0,
	/* view which is defined by filter and optionally by sort */
	E_OBC_VIEW_PROFILE_STANDARD,
	/* a view contains the least N items */
	E_OBC_VIEW_PROFILE_LEAST_N,
	/* a view containing only one item - this view must be snapshot */
	E_OBC_VIEW_PROFILE_SINGLE_ITEM,
	/* dummy */
	E_OBC_VIEW_PROFILE_LAST
} OBC_VIEW_PROFILE;

/*****************************************************************************\
	\Filtered Iterator Definitions
\*****************************************************************************/

/* Definition of filtered iterator filter. The filter recieves an OBC object,
the view's data and specific data provided upon creation and decides whether
the object passes the filter */
typedef XBOOL (*ITERATOR_FILTER)(
	_in_	OBC_OBJECT	obj,
	_in_	void		*p_view_data,
	_in_	void		*p_specific_data);

/* DEBUG */
#define MAX_OBJECT_STRING_LENGTH	(20)

typedef void (*OBJ_PRINTER)(
	_in_	OBC_OBJECT	obj,
	_out_	char		*p_str);

/*****************************************************************************\
\OBC Views Listeners
\*****************************************************************************/
typedef enum _OBC_LISTENER_EVENT{
	/* dummy */
	E_OBC_LISTENER_EVENT_UNDEF = 0,
	/* view is enabled */
	E_OBC_LISTENER_EVENT_VIEW_ENABLED,
	/* view is disabled */
	E_OBC_LISTENER_EVENT_VIEW_DISABLED,
	/* item added to view */
	E_OBC_LISTENER_EVENT_ITEM_ADDED,
	/* item removed from view */
	E_OBC_LISTENER_EVENT_ITEM_REMOVED,
	/* view sorting changed */
	E_OBC_LISTENER_EVENT_SORTING_CHANGE,
	/* Events for suppressed events. These events reflect the events above, 
	but denote that the view is snapshot therefore the event is not really
	executed. After the first suppressed event the view is dirty and no further
	suppressed events are generated */
	E_OBC_LISTENER_EVENT_ITEM_ADDED_SUPPRESSED,
	E_OBC_LISTENER_EVENT_ITEM_REMOVED_SUPPRESSED,
	E_OBC_LISTENER_EVENT_SORTING_CHANGE_SUPPRESSED,
	/* event mentions that parent view is dirty */
	E_OBC_LISTENER_EVENT_PARENT_DIRTY,
	/* view is cleaned (since OBC was cleaned) */
	E_OBC_LISTENER_EVENT_CLEANED,
	/* dummy */
	E_OBC_LISTENER_EVENT_LAST
}OBC_LISTENER_EVENT;

typedef struct _OBC_LISTENER_MESSAGE{
	OBC_LISTENER_EVENT	event;
	union {
		OBC_OBJECT_HANDLE	handle;
	}payload;
}OBC_LISTENER_MESSAGE;

/* OBC Listener prototype */
typedef void (*OBC_VIEW_LISTENER)(
	_in_ OBC_LISTENER_MESSAGE	*p_message,
	_in_ void					*p_data);

/* OBC Listeners reference */
typedef XULONG OBC_LISTENER_HANDLE;

#define OBC_LISTENER_ILLEGAL_HANDLE	(0)


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_Init(void);
/*!<
	\Description: Initializes the OBC component. Must be called before any 
	other operation.
	\Parameters:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_Create(
					_in_	int		max_items,
					_out_	OBC		*p_obc);
/*!<
  \Description: Create an observed container. Creation of a continer must be
  done at boot time.
  \Parameters:
      \- max_items : the maximum number of items that can be stored in the
	  container. This must be a positive number.
      \- p_obc : the returned container
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_Clean(_in_ OBC obc);
/*!<
	\Description: Cleans the obc.
	\Parameters:
		\- obc:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_AddItem(
					_in_	OBC					obc,
					_in_	OBC_OBJECT			obj,
					_out_	OBC_OBJECT_HANDLE	*p_handle);
/*!<
  \Description: Add an item to a container. A handle is returned for the new item.
  All views are updated as result.
  \Parameters:
      \- obc : the container
      \- obj : the object to insert
      \- handle : handle to the item to be used from now on.
  \Returns: X_OK if added, X_ERROR if failed (e.g. because max items exceeded).
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_RemoveItem(_in_ OBC_OBJECT_HANDLE handle);
/*!<
  \Description: remove an item from the container. All views will be updated
  accordingly.
  \Parameters:
      \- handle : the handle identifying the object to remove.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_UpdateObject(_in_ OBC_OBJECT_HANDLE	handle);
/*!<
	\Description: notify OBC that an object was updated.
	\Parameters:
		\- handle : handle to the object
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_CompleteActions(void);
/*!<
	\Description: instructs the OBC that a set of add/remove/update is 
	finished. This call comlplete actions in all OBCs that were not flushed 
	yet.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_RetrieveObject(
					_in_	OBC_OBJECT_HANDLE	handle,
					_out_	OBC_OBJECT			*p_object);
/*!<
  \Description: retreive an object from a handle
  \Parameters:
      \- handle : handle to the object
      \- p_object : the object itself. OBC_ILLEGAL_OBJECT will be returned if
	  the handle is not valid
  \Returns: X_OK or X_ERROR (e.g. if the handle is not valid).
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_LocateHandle(
					_in_	OBC					obc,
	_in_	OBC_FILTER			filter,
					_in_	void				*data,
					_out_	OBC_OBJECT_HANDLE	*p_handle);
/*!<
  \Description: In case you forgot your handle, you may use this function to
  locate it by providing a predicate function and a data that supports the
  predicate. First match is returned.
  \Parameters:
	  \- obc : the container
      \- pred : a function that upon receiving an object and the data provided
	  by the caller, returns TRUE for a match and FALSE for no match.
      \- data : data to be passed to the predicate
      \- p_handle : returned handle
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_CreateView(
							   _in_		int						max_items,
							   _in_		int						max_iterators,
							   _in_		OBC_FILTER				filterFunc,
							   _in_		OBC_COMPARE				compFunc,
							   _in_		OBC_VIEW_TYPE			type,
							   _in_		OBC_VIEW_PROFILE		profile,
							   _in_		int						data_size,
							   _in_		XBOOL					can_disable,
							   _out_	OBC_VIEW				*p_view);
/*!<
  \Description: create a view on a container. A view is a sorted data structure
  that points to some of the objects in the main container (according to the
  filter), and allows iteration over these objects.
  A view can be created over the base container, so obc needs to be the base
  contianer. A view can also be created over other view, in such case the
  parent_view parameter must be valid. If both parameters are valid the base
  container is defined by obc and the parent view by parent_view.
  \Parameters:
      \- max_items : maximum number of objects in the view. Adding objects to 
	  the main container will fail if the view 'explodes' as result of the add
	  operation. This will also be checked for views with auto_update off.
      \- max__iterators : maximum number of iterators that may be opened 
	  concurrently on the view.
      \- filterFunc : a filter function, see prototype. If XNULL then default
	  function is used.
      \- compFunc : The comparator used when sorting the view. 
	  If XNULL the view will not be sorted.
	  \- type : the type of the view as defined in OBC_VIEW_TYPE enum.
	  \- profile : the profile of the view as defined in OBC_VIEW_PROFILE enum.
      \- data_size : Size in Bytes of payload data used by view functions.
	  \- can_disable : if False once the view is enabled it cannot be disabled.
      \- p_view : returned handle to the view.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*****************************************************************************\
  \OBC ITERATOR Library: Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_Iterator_GetNext(
	_in_	OBC_READ_ITERATOR	itr,
	_in_	int					num_next,
	_out_	OBC_OBJECT_HANDLE	*p_handles,
	_out_	int					*p_num_returned,
	_out_	XBOOL				*p_is_dirty);
/*!<
  \Description: Get the next num_next objects, and advances the iterator to 
  point at the handle right after the last handle returned.
  \Parameters:
      \- itr : iterator for which to get next jobs
      \- num_next : number of object handles to return
      \- p_handles : array of handles in the size of num_next.
	  Buffer will be filled with 'p_num_returned' handles (between 0 and
	  num_next)
      \- p_num_returned : number of handles returned (less than or equal to
	  num_next). In case that iterator is already at list end
	  OBC_ITERATOR_NO_MORE_ELEMENTS will be returned. This is not considered an
	  error.
	  \- p_is_valid : indicate whether the iterator is valid. An iterator only
	  becomes invalid if it is dynamic and the sorting of the view has changed.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_Iterator_HasNext(
	_in_	OBC_READ_ITERATOR	itr,
	_out_	XBOOL				*p_has_next);
/*!<
	\Description: Tells whether the iterator can be moved forward.
	\Parameters:
		\- p_itr		:
		\- p_has_next	:
	\Returns: X_OK on success, X_ERROR on error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_Iterator_GetPrev(
	_in_	OBC_READ_ITERATOR	itr,
	_in_	int					num_next,
	_out_	OBC_OBJECT_HANDLE	*p_handles,
	_out_	int					*p_num_returned,
	_out_	XBOOL				*p_is_dirty);
/*!<
  \Description: same as OBC_IteratorGetNext, but in the oposite direction.
  \Parameters: see OBC_IteratorGetNext
  \Returns: see OBC_IteratorGetNext
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_Iterator_HasPrev(
	_in_	OBC_READ_ITERATOR	itr,
	_out_	XBOOL				*p_has_prev);
/*!<
	\Description: Tells whether the iterator can be moved backwards.
	\Parameters:
		\- p_itr		:
		\- p_has_prev	:
	\Returns: X_OK on success, X_ERROR on error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_Iterator_GetSize(
					_in_	OBC_READ_ITERATOR	itr,
					_out_	int					*p_size);
/*!<
  \Description: Returns the number of elements this iterator currently
  iterates over.
  \Parameters:
      \- itr : Given iterator
      \- p_size : Number of elements currently in collection underlying given
	  iterator.
  \Returns: X_OK or X_ERROR. Possible errors:
							- Invalid iterator.
\*===========================================================================*/

/*****************************************************************************\
  \OBC VIEW Library: Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_View_GetIterator(
	_in_	OBC					obc,
	_in_	OBC_VIEW			view,
	_out_	OBC_READ_ITERATOR	*p_itr);
/*!<
  \Description: get an iterator on the view.
  There are two types of iterators - dynamic and snapshot.
  A snapshot iterator allows iteration over the objects in the view, 'as if'
  nothing changed in the view from the moment the iterator is created.
  A dynamic iterator does not freeze the view, and takes changes into
  consideration. Iterator validity:
	1.	Snapshot iterators are always valid.
	2.	Iteration of an inconsistent view is invalid.
	3.	The default view that represents the base container provides
	only dynamic iterators.
	4.	Iterators are always within the view's range.
	Forward and backward iteration is always allowed, though there might not
	be any elements to iterate over.
	5.  When an iterator is not at the list boundaries, a call to
	OBC_Iterator_GetNext followed by a call to OBC_Iterator_GetPrev returns
	the same object. The same holds for the dual case (a call to
	OBC_Iterator_GetPrev followed by a call to OBC_Iterator_GetNext).
  \Parameters:
	  \- obc : The Observed Container underlying the iterated view.
      \- view : view on which the iterator should be created
	  \- type : dynamic or snapshot (see above)
      \- p_itr : pointer to the new iterator
  \Returns: X_OK or X_ERROR (e.g. in case maximum number of iterators of that 
  type for this view has exceeded).
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_View_GetFilteredIterator(
									 _in_	OBC					obc,
									 _in_	OBC_VIEW			view,
									 _in_	void				*p_data,
									 _in_	ITERATOR_FILTER		filter,
									 _out_	OBC_READ_ITERATOR	*p_itr);
/*!<
	\Description: opens an iterator over the specified view. A filtered 
	iterator is provided with a filter and returns only objects that pass the 
	filter. The general behavior of filtered iterators is identical to 
	the normal ones. A filtered iterator cannot tell whether it has prev/next
	items or the number of items it iterates over. It is considered an error 
	to call these functions for filtered iterator.
	\Parameters:
		\- obc : The Observed Container underlying the iterated view.
		\- view : view on which the iterator should be created
		\- p_data : data that transfered to the filter in each filtering call.
		\- filter : the filter function.
		\- p_itr : pointer to the new iterator.
	\Returns: X_OK or X_ERROR (e.g. in case maximum number of iterators of that 
	type for this view has exceeded).
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_View_ReleaseIterator(
					_in_	OBC_READ_ITERATOR	itr);
/*!<
  \Description: release an existing iterator. It is considered an error to
  release an iterator that has already been released.
  \Parameters:
      \- itr : iterator to release
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_View_Enable(
								 _in_	OBC_VIEW	view,
	_in_	OBC			obc,
	_in_	OBC_VIEW	parent_view,
	_in_	void		*p_data);
/*!<
  \Description: Enables the view. This call is responsible for building
  the view. Default View is always enbaled.
  NOTE: although this action causes notifying listeners, there is no need to 
  explicitley CompleteActions().
  \Parameters:
      \- view : the view to enable.
	  \- obc : the OBC the view is linked to.
	  \- parent_view : an opened view to be this view's parent, may be the
	  default view.
	  \- p_data : the view's data. Copied by value. The copied size is as 
	  declared
  \Returns: X_OK or X_ERROR. Possible errors:
				-	Not all parameters are initialized, missing functions.
				-	Null parameters.
				-   Enabling default view.
				-	No parent view is specified.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_View_Disable(_in_	OBC_VIEW	view);
/*!<
  \Description: Disable a view. This also sets the parent of this view to none.
  NOTE: although this action causes notifying listeners, there is no need to 
  explicitley CompleteActions().
  \Parameters:
      \- view : the view to disable
  \Returns: X_OK or X_ERROR.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_View_AddListener(
	_in_	OBC					obc,
	_in_	OBC_VIEW			view,
	_in_	OBC_VIEW_LISTENER	listener,
	_in_	void				*p_data,
	_out_   OBC_LISTENER_HANDLE	*p_handle);
/*!<
\Description: Register given listener to this view.
\Parameters:
	\- obc
	\- view :
	\- listener:
	\- p_data : a pointer which will be passed at each invocation of the 
	listener.
	\- p_handle : handle of the listener for later reference.
\Returns: X_OK or X_ERROR.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_View_RemoveListener(
	_in_	OBC					obc,
	_in_   OBC_LISTENER_HANDLE	handle);
/*!<
\Description: Un register the given listener
\Parameters:
\- handle : handle of the listener.
\Returns: X_OK or X_ERROR.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_PrintView(
							  _in_	OBC				obc,
							  _in_	OBC_VIEW		view,
							  _in_	OBJ_PRINTER		printer);
/*!<
\Description: Prints objects in view
\Parameters: 
\- obc : this obc
\- view : view to print
\- printer : Function that prints a single object
\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_View_GetSize(
								 _in_	OBC				obc,
								 _in_	OBC_VIEW		view,
								 _out_	int				*p_size);
/*!<
\Description: Returns the size of the view, i.e. the number of items 
currently in the view.
\Parameters: 
\- obc : 
\- view : 
\- p_size : 
	\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_View_SetData(
								 _in_	OBC_VIEW	view,
								 _in_	void		*p_data);

/*!<
\Description: sets the private data for the view
\Parameters:
\- view : the view to set the data
\- p_data : the private data to set for the view
\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_View_SetParent(
								   _in_ OBC_VIEW view,
								   _in_ OBC_VIEW parent_view);

/*!<
\Description: sets the parent for the passed view
\Parameters:
\- view : view to set the parent
\- parent_view : the parent view
\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS OBC_Term(void);
/*!<
	\Description: Terminates all OBCs.
	\Parameters: 
		\- void : 
\Returns: 
\*===========================================================================*/

#endif /* _OBSERVED_CONTAINER_H_ */
