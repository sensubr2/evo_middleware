/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 
  Tests sunny day scenarios of OBC.

  Views are only created at the beginning of the testings.

  
	Assumptions:
	1. Views will always succeed to create.
	2. There are no more than two levels of inheritence (including default view)
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <conio.h> /* for getch */
#include <assert.h>
#include <memory.h>
#include <string.h>
#include <stdlib.h>
#include <search.h>

/* project include files */
#include "observed_container.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MAX_PHASES				(10)
#define MAX_ITR_PER_VIEW		(5)
#define MAX_TEST_OBC_OBJECTS	(100)

typedef struct _TEST_DATA
{
	int		mod_number;
	int		sort_direction;
} TEST_DATA;

typedef enum _PROFILE
{
	PRFSTD = 1, PRFMIN, PRFMAX
} PROFILE;

typedef struct _TEST_OBJECT
{
	int					n;
	OBC_OBJECT_HANDLE	handle;
	XBOOL				is_obj_slot_used;
} TEST_OBJECT;

typedef struct _TEST_OBJECT_LARGE_ARRAY
{
	TEST_OBJECT	objects[MAX_TEST_OBC_OBJECTS];
} TEST_OBJECT_LARGE_ARRAY;

typedef struct _TEST_ITERATOR
{
	OBC_READ_ITERATOR	iterator;
	int					phase_created;

	/* allow us to use this object in array without further wrapping */
	XBOOL				is_slot_used; 
} TEST_ITERATOR;

typedef struct _TEST_VIEW
{
	/* known at compile time */
	int					filter_data; /* only numbers that %filter_number==0 qualify*/
	int					sort_dir; /* 1 for normal sort, -1 for reversed */
	int					is_updated;
	PROFILE				profile;
	int					view_id;		/* must be unique */
	int					parent_view_id; /* view_id of the parent. 0 means default */
	XBOOL				begin_enabled;

	/* known at run time */
	OBC_VIEW			view;
	int					phase_enabled; /* the phase at which the view was last enabled*/
	TEST_ITERATOR		iterators[MAX_ITR_PER_VIEW];
	int					parent_filter_data; /* default to 1 */
} TEST_VIEW;

typedef enum _TEST_PHASE_ACTION
{
	TEST_PHASE_ACTION_ADD_OBJECTS = 1, 
	TEST_PHASE_ACTION_REM_OBJECTS, 
	TEST_PHASE_ACTION_UPD_ADD_050
} TEST_PHASE_ACTION;


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int	current_phase = 0;

static OBC	obc; /* 'the' obc object (the tests are performed on single object) */

TEST_OBJECT_LARGE_ARRAY	real_objects;
TEST_OBJECT_LARGE_ARRAY	phase_history[MAX_PHASES];

TEST_VIEW	views[] = 
/*	filter	sort	is				view	parent	begin
	data	dir		updated	profile	id		view	enabled*/
{{	4,		1,		1,		PRFSTD,	1,		0,		XTRUE},
{	3,		-1,		1,		PRFSTD,	2,		0,		XTRUE},
{	5,		1,		1,		PRFSTD,	3,		2,		XTRUE}
};

int num_views = sizeof(views) / sizeof(TEST_VIEW);

/* another definition section */
typedef struct _TEST_PHASE
{
	TEST_PHASE_ACTION	action;
	int					number;

	int					num_to_reable;
	/* list of views that should be enabled.(which implies disabling 
	and enabling it if it is enabled) */
	int					to_reable[sizeof(views) / sizeof(TEST_VIEW)]; 
} TEST_PHASE;
/* end of other definition section */


TEST_PHASE	phases[] = {
	{ TEST_PHASE_ACTION_ADD_OBJECTS, 4,	0},			/* add objects between 1-50 where they divide by 4*/
	{ TEST_PHASE_ACTION_REM_OBJECTS, 8, 0},			/* remove objects between 1-50 where they divide by 8*/
	{ TEST_PHASE_ACTION_ADD_OBJECTS, 3, 2, {1,2}},  /* add objects between 1-50 where they divide by 3*/
	{ TEST_PHASE_ACTION_UPD_ADD_050, 12,0}			/* add 50 to all objects when they devide by 12 */
};

int num_phases = sizeof(phases) / sizeof(TEST_PHASE);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
TEST_VIEW *GetTestViewById(int id);

XBOOL FilterFunction(_in_ OBC_OBJECT obj, _in_ void *data);

int CompWrap(const void*, const void*);

int	CompareFunction(_in_ OBC_OBJECT obj1, _in_ OBC_OBJECT obj2);

OBC_VIEW GetObcViewById(int view_id);

void NextPhase();

void CopyToHistory();

XBOOL FindElement(
					_in_	int				number_to_find, 
					_out_	TEST_OBJECT		*p_obj );


TEST_OBJECT* AddElement(
					_in_ int				number, 
					_in_ OBC_OBJECT_HANDLE	obc_handle);

void HandlePhaseAction();

void ReableTestViewsByPhase();

void ReleaseTestViewIterators(TEST_VIEW *p_test_view);

void AddIterator(TEST_VIEW *p_test_view);

void TestIterators(TEST_VIEW *p_test_view);

void CheckViews();

void EvaluateIterator(
					_in_	TEST_VIEW		*p_test_view, 
					_in_	TEST_ITERATOR	*p_itr, 
					_out_	TEST_OBJECT		obj[], 
					_out_	int				*size);
			
void CompareIterator(
					_in_	TEST_VIEW		*p_test_view, 
					_in_	TEST_ITERATOR	*p_itr, 
					_in_	TEST_OBJECT		obj[], 
					_in_	int				test_itr_size);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

XBOOL FilterFunction(
					_in_ OBC_OBJECT obj,
					_in_ void *data)
{
	TEST_OBJECT *p_test_object = (TEST_OBJECT*) obj;
	TEST_DATA	*p_data = (TEST_DATA*)data;
	return ((p_test_object->n % p_data->mod_number) == 0);
}

int	CompareFunction(
					_in_ OBC_OBJECT obj1,
					_in_ OBC_OBJECT obj2)
{
	return (((TEST_OBJECT*)obj1)->n - ((TEST_OBJECT*)obj2)->n);
}


OBC_VIEW GetObcViewById(int view_id)
{
	if(view_id == 0)
		return XNULL;
	return GetTestViewById(view_id)->view;
}


static void InitializeViews();

int main()
{
	int i;

	for(i=0;i<MAX_TEST_OBC_OBJECTS;i++)
	{
		real_objects.objects[i].is_obj_slot_used = XFALSE;
	}

	OBC_Create(MAX_TEST_OBC_OBJECTS, &obc);
	InitializeViews();


	for (i=0;i<num_phases;i++)
	{
		NextPhase();
	}


}

void InitializeRuntimeView(TEST_VIEW *p_view)
{
	int i;
	assert(p_view->view_id != 0);
	p_view->view = (void*)0xffffffff;
	p_view->phase_enabled = -1;
	for(i=0;i<MAX_ITR_PER_VIEW;i++)
			p_view->iterators[i].is_slot_used = XFALSE;
	if(p_view->parent_view_id != 0)
	{
		p_view->parent_filter_data = GetTestViewById(p_view->parent_view_id)->filter_data;
	}
	else
	{
		p_view->parent_filter_data = 1;
	}
}

void InitializeViews()
{
	int i;
	TEST_DATA	data;
	XSTATUS		stat;
	
	for (i = 0; i<num_views;i++)
	{
		InitializeRuntimeView(&views[i]);

		stat = OBC_CreateView(	obc,
								(views[i].profile == PRFSTD) ? MAX_TEST_OBC_OBJECTS : 1, 
								1, /* num dynamic iterators - for children */
								MAX_ITR_PER_VIEW,
								GetObcViewById(views[i].parent_view_id),
								FilterFunction,
								CompareFunction,
								0,
								0,
								0,
								sizeof(TEST_DATA), 
								&(views[i].view));
		assert(0==stat);

		data.mod_number =		views[i].filter_data;
		data.sort_direction =	views[i].sort_dir;

		OBC_View_SetData(views[i].view, (void*)&data);

		if(views[i].begin_enabled == XTRUE)
		{
			stat = OBC_View_Enable(views[i].view);
			assert(stat == 0);
			views[i].phase_enabled = current_phase;
		}
	}
}

void NextPhase()
{
	HandlePhaseAction();
	ReableTestViewsByPhase();
	CheckViews();
	current_phase++;
}

void ReableTestViewsByPhase()
{
	int i;
	XSTATUS stat;
	
	TEST_VIEW *p_test_view;
	TEST_VIEW *p_parent_view;
	for (i=0;i<phases[current_phase].num_to_reable;i++)
	{
		p_test_view = GetTestViewById(phases[current_phase].to_reable[i]);
		p_parent_view = GetTestViewById(p_test_view->parent_view_id);
		
		if (p_test_view->phase_enabled != -1) /* view is now enabled */
		{
			ReleaseTestViewIterators(p_test_view);
			stat = OBC_View_Disable(p_test_view->view);
			assert(stat==0);
		}

		assert(p_parent_view==0 || (p_parent_view->phase_enabled != -1));

		stat = OBC_View_Enable(p_test_view->view);
		assert(stat==0);
		p_test_view->phase_enabled = current_phase;
		
	}
}

void ReleaseTestViewIterators(TEST_VIEW *p_test_view)
{
	XSTATUS stat;
	int i;
	for(i=0;i<MAX_ITR_PER_VIEW; i++)
	{
		if (p_test_view->iterators[i].is_slot_used) {
			stat = OBC_View_ReleaseIterator(p_test_view->iterators[i].iterator);
			assert(stat==0);
			p_test_view->iterators[i].is_slot_used = XFALSE;
		}
	}
}

void CheckViews()
{
	int i;

	for (i=0;i<num_views;i++)
	{
		AddIterator(&views[i]);
		TestIterators(&views[i]);
	}
}


void AddIterator(TEST_VIEW *p_test_view)
{
	int i;
	XSTATUS stat;
	for(i=0;i<MAX_ITR_PER_VIEW;i++)
	{
		if(p_test_view->iterators[i].is_slot_used == XFALSE)
			break;
	}
	
	assert(i<MAX_ITR_PER_VIEW); /* did not run out of iterators */
	
	stat = OBC_View_GetIterator(obc, p_test_view->view, E_OBC_ITERATOR_TYPE_SNAPSHOT, &p_test_view->iterators[i].iterator);
	assert(stat == X_OK);
	p_test_view->iterators[i].is_slot_used = XTRUE;
	p_test_view->iterators[i].phase_created = current_phase;
}

void TestIterators(TEST_VIEW *p_test_view)
{
	int i;
	TEST_OBJECT objects[MAX_TEST_OBC_OBJECTS];
	int itr_size = 0;

	for(i=0;i<MAX_ITR_PER_VIEW;i++)
	{
		if(p_test_view->iterators[i].is_slot_used == XTRUE)
		{
			EvaluateIterator(p_test_view, &p_test_view->iterators[i], objects, &itr_size);
			CompareIterator(p_test_view, &p_test_view->iterators[i], objects, itr_size);
		}
	}
}

void EvaluateIterator(
					_in_	TEST_VIEW		*p_test_view, 
					_in_	TEST_ITERATOR	*p_itr, 
					_out_	TEST_OBJECT		objects[], 
					_out_	int				*size)
{
	int i;
	int phase = -1;
	int n;
	*size = 0;

	if(p_test_view->is_updated == XTRUE)
	{
		phase = max(p_test_view->phase_enabled, p_itr->phase_created);
	}
	else
	{
		phase = p_test_view->phase_enabled;
	}

	for(i=0;i<MAX_TEST_OBC_OBJECTS;i++)
	{
		if (phase_history[phase].objects[i].is_obj_slot_used == XTRUE) 
		{
			n = phase_history[phase].objects[i].n;
			if(0 ==(n%p_test_view->filter_data) && 0 == (n % p_test_view->parent_filter_data))
			{
				objects[*size] = phase_history[phase].objects[i];
				(*size)++;
			}
		}
	}
	qsort(objects, 
		*size, 
		sizeof(TEST_OBJECT),
		CompWrap);
	if (p_test_view->profile == PRFMIN) 
	{
		*size = 1;
	}
	else if (p_test_view->profile == PRFMAX) 
	{
		objects[0] = objects[*size - 1];
		*size = 1;
	}

}
			
void CompareIterator(
					_in_	TEST_VIEW		*p_test_view, 
					_in_	TEST_ITERATOR	*p_itr, 
					_in_	TEST_OBJECT		objects[], 
					_in_	int				test_itr_size)
{
	OBC_READ_ITERATOR	itr = p_itr->iterator; /* convenience */
	int					itr_size;
	OBC_OBJECT_HANDLE	handle;
	int					num_out;
	XBOOL				is_valid;
	int					i = 0;
	XSTATUS				stat;
	TEST_OBJECT			*p_test_object;

	OBC_Iterator_GetSize(itr, &itr_size);
	assert(test_itr_size == itr_size);

	stat = OBC_Iterator_GetNext(itr, 1, &handle, &num_out, &is_valid);
	assert(stat==0);

	while(num_out != OBC_ITERATOR_NO_MORE_ELEMENTS)
	{
		stat = OBC_RetrieveObject(obc, handle, &p_test_object);

		assert(stat==0);

		if (itr_size>1) { /* TBD: remove after MIN / MAX are implemented */
			assert((p_test_object->handle == handle) && 
					(p_test_object->n == objects[i].n) && 
					(objects[i].handle == handle));
		}
		OBC_Iterator_GetNext(itr, 1, &handle, &num_out, &is_valid);
		i++;
	}


}


void HandlePhaseAction()
{
	int					i;
	TEST_PHASE			*p_phase = &(phases[current_phase]);
	TEST_OBJECT			obj;
	TEST_OBJECT			*p_obj;
	XSTATUS				stat;


	switch(p_phase->action) {
	case TEST_PHASE_ACTION_ADD_OBJECTS:
		for(i=1;i<=50;i++)
		{
			if(i%p_phase->number==0 && FindElement(i, &obj) == XFALSE)
			{
				p_obj = AddElement(i, OBC_ILLEGAL_HANDLE);
				stat = OBC_AddItem(obc, (OBC_OBJECT)p_obj, &(p_obj->handle) );
				assert(0==stat);
			}
		}
		break;
	case TEST_PHASE_ACTION_REM_OBJECTS:
		for(i=0;i<MAX_TEST_OBC_OBJECTS;i++)
		{
			if(real_objects.objects[i].is_obj_slot_used == XTRUE &&
				real_objects.objects[i].n % p_phase->number == 0)
			{
				OBC_RemoveItem(obc, real_objects.objects[i].handle);
				real_objects.objects[i].is_obj_slot_used = XFALSE;
			}
		}
		break;
	case TEST_PHASE_ACTION_UPD_ADD_050:
		OBC_BeginUpdateSession(obc);
		for(i=0;i<MAX_TEST_OBC_OBJECTS;i++)
		{
			if(	real_objects.objects[i].is_obj_slot_used == XTRUE &&
				real_objects.objects[i].n%p_phase->number == 0)
			{
				real_objects.objects[i].n+=50;
				stat = OBC_UpdateObject(obc, real_objects.objects[i].handle, E_OBC_UPDATE_TYPE_ITEM_PROPERTY);
				assert(stat==0);
			}
		}
		OBC_EndUpdateSession(obc);
		break;
	default:
		assert(0);
	}

	CopyToHistory();
}


TEST_VIEW *GetTestViewById(int id)
{
	int i;
	TEST_VIEW *ret = 0;

	for (i=0;i<num_views;i++)
	{
		if(views[i].view_id == id)
		{
			ret = &views[i];
			break;
		}
	}
	return ret;		
}

void CopyToHistory()
{
	memcpy(&phase_history[current_phase], &real_objects, sizeof(phase_history[current_phase]));
}


XBOOL FindElement(
					_in_	int				number_to_find, 
					_out_	TEST_OBJECT		*p_obj )
{
	int i;
	XBOOL ret = XFALSE;


	for (i=0;i<MAX_TEST_OBC_OBJECTS;i++)
	{
		if(	real_objects.objects[i].is_obj_slot_used == XTRUE &&
			real_objects.objects[i].n == number_to_find)
		{
			p_obj = &real_objects.objects[i];
			ret = XTRUE;
			break;
		}
	}
	return ret;
}

TEST_OBJECT* AddElement(
					_in_ int				number, 
					_in_ OBC_OBJECT_HANDLE	obc_handle)
{
	int i;
	for(i=0;i<MAX_TEST_OBC_OBJECTS; i++)
	{
		if(real_objects.objects[i].is_obj_slot_used == XFALSE)
		{
			real_objects.objects[i].n = number;
			real_objects.objects[i].handle = obc_handle;
			real_objects.objects[i].is_obj_slot_used = XTRUE;
			break;
		}
	}
	assert(i<MAX_TEST_OBC_OBJECTS);
	return &real_objects.objects[i];
}

int CompWrap(const void* v1, const void* v2)
{
	return CompareFunction((OBC_OBJECT)v1, (OBC_OBJECT)v2);
}