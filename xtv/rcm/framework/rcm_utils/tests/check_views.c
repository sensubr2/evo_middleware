

/*****************************************************************************/
/* Make sure that obc has a large enough buffer for caching the actions 
and messages (size of 100 should do) */
/*****************************************************************************/


/* include files */
#include "observed_container.h"

#include <stdio.h>
#include <assert.h>

#define run(A)	assert((A) == 0)
#define MAX_TEST_OBJ	(50)

typedef struct _VIEW_DATA{
	char	*name;
	int		generator;
	int		direction;
}VIEW_DATA;

typedef struct _VIEW_METADATA{
	VIEW_DATA			data;
	int					capacity;
	OBC_VIEW_TYPE		type;
	OBC_VIEW_PROFILE	profile;
	int					parent_idx;
	OBC_VIEW			view_ref;
}VIEW_METADATA;

static VIEW_METADATA views[] = 
{
	{{"2 ascending", 2, 1}, MAX_TEST_OBJ, E_OBC_VIEW_TYPE_DYNAMIC, E_OBC_VIEW_PROFILE_STANDARD, -1},
	{{"3 ascending", 3, 1}, MAX_TEST_OBJ, E_OBC_VIEW_TYPE_DYNAMIC, E_OBC_VIEW_PROFILE_STANDARD, -1},
	{{"3.2 not sorted", 2, -1}, MAX_TEST_OBJ, E_OBC_VIEW_TYPE_DYNAMIC, E_OBC_VIEW_PROFILE_LEAST_N, 1},
	{{"2.5 top 3", 5, -1}, 3, E_OBC_VIEW_TYPE_DYNAMIC, E_OBC_VIEW_PROFILE_LEAST_N, 0}
};
static int views_num = 4;

typedef struct _TEST_OBJECT{
	int					value;
	OBC_OBJECT_HANDLE	key;
}TEST_OBJECT;

void TestListener(
	_in_ OBC_LISTENER_MESSAGE	*p_message,
	_in_ void					*p_data);

void PassiveListener(
	_in_ OBC_LISTENER_MESSAGE	*p_message,
	_in_ void					*p_data);

void ActiveListener(
	_in_ OBC_LISTENER_MESSAGE	*p_message,
	_in_ void					*p_data);

void PrintView(_in_ OBC_VIEW view, _in_ char *description);

/* test functions */
typedef void (*testFunc)(void);

void test_update(void);
void test_remove(void);
void test_add_after_remove(void);

void base_container_test(void);
void base_container_removal_test(void);

void print_objects(void);

static testFunc	testers[] = {test_update, 
							 test_remove, 
							 test_add_after_remove, 
							 test_update, 
							 test_remove, 
							 XNULL};

static TEST_OBJECT objects[MAX_TEST_OBJ];

static OBC obc;

static int view_enabled = 0;

// init the tested objects
void init_objects(void);

// init the obc, builds the views inserts a few of the objects and resgister listeners
void init_obc(void);

// filter function
XBOOL mod_filter(OBC_OBJECT obj, void *data);

// comparator
int int_cmp(const OBC_OBJECT obj1, const OBC_OBJECT obj2, void *p_data);

void PrintAllViews(void)
{
	int i;
	for(i = 0 ; i < views_num ; ++i)
	{
		PrintView(views[i].view_ref, views[i].data.name);
	}
	printf("\n\n\n\n");
}

int main()
{
	int i;

	init_objects();

	init_obc();

	print_objects();

	PrintAllViews();

	i = 0;

	while(testers[i])
	{
		testers[i]();
		++i;
	}

	printf ("\n\n********** END *************\n");

	getchar();

	return 0;
}

void init_objects(void)
{
	int i;

	for(i = 0 ; i < MAX_TEST_OBJ ; ++i)
	{
		objects[i].value = i;
	}
}

void init_obc(void)
{
	int i;
	OBC_LISTENER_HANDLE	handle;
	OBC_VIEW			parent_ref;
	
	OBC_Init();
	
	run(OBC_Create(MAX_TEST_OBJ, &obc));

	for(i = 0 ; i < views_num ; ++i)
	{
		run(OBC_CreateView(views[i].capacity, 1, mod_filter, int_cmp, 
			views[i].type, views[i].profile, sizeof(VIEW_DATA), 1, &views[i].view_ref));
		parent_ref = XNULL;
		
		if(views[i].parent_idx >= 0)
		{
			parent_ref = views[views[i].parent_idx].view_ref;
		}
		
		run(
			OBC_View_Enable(views[i].view_ref, obc, parent_ref, &views[i].data)
			);
	}

	for (i = 0 ; i < (MAX_TEST_OBJ - 10); ++i)
	{
		run(OBC_AddItem(obc, &objects[i], &objects[i].key));
		run(OBC_CompleteActions());
	}

	// add passive listeners to views
	for(i = 0 ; i < views_num ; ++i)
	{
		run(OBC_View_AddListener(
			obc, views[i].view_ref, PassiveListener, views[i].data.name, &handle));
	}

	// add more elements
	for (i = (MAX_TEST_OBJ - 10) ; i < (MAX_TEST_OBJ - 1); ++i)
	{
		run(OBC_AddItem(obc, &objects[i], &objects[i].key));
		run(OBC_CompleteActions());
	}

	// add active listener to the default
	run(OBC_View_AddListener(obc, NULL, ActiveListener, "default", &handle));

	// add last element
	run(OBC_AddItem(obc, &objects[MAX_TEST_OBJ-1], &objects[MAX_TEST_OBJ-1].key));
	run(OBC_CompleteActions());
}

void TestListener(
				  _in_ OBC_LISTENER_MESSAGE	*p_message,
				  _in_ void					*p_data)
{
	char	*str;
	char	*view_name;
	char	handle_valid = 0;

	switch(p_message->event)
	{
	case E_OBC_LISTENER_EVENT_VIEW_ENABLED:
		str = "view enabled";
		break;
	case E_OBC_LISTENER_EVENT_VIEW_DISABLED:
		str = "view disabled";
		break;
	case E_OBC_LISTENER_EVENT_ITEM_ADDED:
		str = "item added";
		handle_valid = 1;
		break;
	case E_OBC_LISTENER_EVENT_ITEM_REMOVED:
		str = "item removed";
		handle_valid = 1;
		break;
	case E_OBC_LISTENER_EVENT_SORTING_CHANGE:
		str = "view sorting changed";
		break;
	case E_OBC_LISTENER_EVENT_ITEM_ADDED_SUPPRESSED:
		str = "item added suppressed";
		handle_valid = 1;
		break;
	case E_OBC_LISTENER_EVENT_ITEM_REMOVED_SUPPRESSED:
		str = "item removed suppressed";
		handle_valid = 1;
		break;
	case E_OBC_LISTENER_EVENT_SORTING_CHANGE_SUPPRESSED:
		str = "view sorting changed suppressed";
		break;
	case E_OBC_LISTENER_EVENT_PARENT_DIRTY:
		str = "view's parent is dirty";
		break;
	default:
		str = "unknown event";
	}

	if(p_data)
	{
		view_name = (char *)p_data;
	}

	printf("view %s message: %s", view_name, str);

	if(handle_valid)
	{
		printf(" with handle 0x%x\n", p_message->payload.handle);
	}
	else
	{
		printf("\n");
	}
}

void PrintView(_in_ OBC_VIEW view, _in_ char *description)
{
	XSTATUS				stat = 0;
	OBC_READ_ITERATOR	itr;
	OBC_OBJECT_HANDLE	current_handle;
	OBC_OBJECT			obj;
	int					num_returned;
	XBOOL				valid;
	
	printf("*********** %s ***********\n", description);

	stat = OBC_View_GetIterator(obc, view, &itr);
	assert(stat == 0);

	do
	{
		stat = OBC_Iterator_GetNext(
			itr, 1, &current_handle, &num_returned, &valid);
		assert(stat == 0);

		if(num_returned > 0)
		{
			stat = OBC_RetrieveObject(current_handle, &obj);
			assert(stat == 0);

			printf("handle: 0x%x\t", current_handle);
			printf("value: %d\n", ((TEST_OBJECT *)obj)->value);
		}
	} while(num_returned > 0);

	printf("******************************\n");

	stat = OBC_View_ReleaseIterator(itr);
	assert(stat == 0);
}

void PassiveListener(
	_in_ OBC_LISTENER_MESSAGE	*p_message,
	_in_ void					*p_data)
{
	TestListener(p_message, p_data);
}

void ActiveListener(
	_in_ OBC_LISTENER_MESSAGE	*p_message,
	_in_ void					*p_data)
{
	TEST_OBJECT	*obj;

	TestListener(p_message, p_data);

	if(p_message->event == E_OBC_LISTENER_EVENT_ITEM_ADDED)
	{
		// retreive the element
		run(OBC_RetrieveObject(p_message->payload.handle, &obj));
		// add 1 to the item
		++(obj->value);
		// update the OBC
		run(OBC_UpdateObject(p_message->payload.handle));
		run(OBC_CompleteActions());
	}
}

XBOOL mod_filter(OBC_OBJECT obj, void *data)
{
	TEST_OBJECT *p_tested = (TEST_OBJECT *)obj;
	VIEW_DATA *p_vdata = (VIEW_DATA *)data;

	return (((p_tested->value)%(p_vdata->generator)) == 0);
}

// comparator
int int_cmp(const OBC_OBJECT obj1, const OBC_OBJECT obj2, void *data)
{
	TEST_OBJECT *p_ltested = (TEST_OBJECT *)obj1;
	TEST_OBJECT *p_rtested = (TEST_OBJECT *)obj2;
	VIEW_DATA *p_vdata = (VIEW_DATA *)data;

	return (p_vdata->direction)*(p_ltested->value - p_rtested->value);
}

void test_update(void)
{
	int i;
	for (i = 0 ; i < (MAX_TEST_OBJ - 10); ++i)
	{
		objects[i].value = (100 * i) + 1;
		run(OBC_UpdateObject(objects[i].key));
		run(OBC_CompleteActions());
	}
	PrintAllViews();
}

void test_remove(void)
{
	int i;
	for (i = 0 ; i < (MAX_TEST_OBJ - 10); ++i)
	{
		run(OBC_RemoveItem(objects[i].key));
		run(OBC_CompleteActions());
	}
	PrintAllViews();
}

void test_add_after_remove(void)
{
	int i;

	for (i = 0 ; i < (MAX_TEST_OBJ - 10); ++i)
	{
		objects[i].value = (200 * i) + 1;
		run(OBC_AddItem(obc, &objects[i], &objects[i].key));
		run(OBC_CompleteActions());
	}
	PrintAllViews();
}

void print_objects(void)
{
	int i;

	printf("********** OBJECTS ************\n");
	
	for(i = 0 ; i < MAX_TEST_OBJ ; ++i)
	{
		printf("%d\t\t%d\n", i, objects[i]);
	}

	printf("*******************************\n");
}