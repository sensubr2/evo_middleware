/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 *
 *  rg/pkg/dslhome/cwmp_params.c *
 *
 * This file is Jungo's confidential and proprietary property.
 * This file may not be copied,
 * distributed or otherwise used in any way without
 * the express prior approval of Jungo Ltd.
 * For information contact info@jungo.com
 *
 *
 */

#include "cwmp_session.h"
#include "cwmp_params.h"
#include "cwmp_soap_encoder.h"
#include "cwmp_soap_strings.h"
#include <misc_funcs.h>

#include "mt_cwmp_params.h"

#include "dcf.h" /* for transactional DCF */
#include "alloc.h"
#include "tr069_rpa.h"

typedef struct cwmp_param_handler_node_t_tag {
	struct cwmp_param_handler_node_t_tag *next;
	struct cwmp_param_handler_node_t_tag *son;
	struct cwmp_param_handler_t *param_handler;
} cwmp_param_handler_node_t;

/* The following struct is used to keep notified values until acked by ACS */
typedef struct cwmp_param_str_value_list_t_tag {
	struct cwmp_param_str_value_list_t_tag *next;
	char *name;
	char *str_value; /* string representation, suitable for saving in rg_conf */
} cwmp_param_str_value_list_t;

struct cwmp_param_tag {
	cwmp_param_handler_node_t *handlers;
	cwmp_params_cb_t *cb;
	void *context;
	cwmp_param_str_value_list_t *sent;
};

typedef enum {
	CWMP_ITER_NEXT_LEVEL = 1, /* visit only direct sons */
	CWMP_ITER_TOP_DOWN = 2,
	CWMP_ITER_BOTTOM_UP = 3,
	CWMP_ITER_TOP_DOWN_NO_MULTI_INSTANCE = 4, /* dont visit multi-instance
						   * children or their children */
} cwmp_param_iter_mode_t;

static num2str_t access_list_entities_list[] = {
	{ CWMP_ACCESS_SUBSCRIBER, "Subscriber" },
};
static lookup_t access_list_entities = {.table = access_list_entities_list, .len = ARRAY_SIZE(access_list_entities_list)};

/* NDS_CODE
   param-list optimization:
   array that holds all the simple params under a multi-instance object */
#define CWMP_MAX_SIMPLE_PARAMS_IN_MULTI_INST_OBJ	30
typedef struct _cwmp_param_simple_param_handler_arr_t {
	cwmp_param_handler_t* handlers[CWMP_MAX_SIMPLE_PARAMS_IN_MULTI_INST_OBJ];
	int n_handlers;
} cwmp_param_simple_param_handler_arr_t;

/* Parameter tree iterator function. Return non-zero value will terminate the
 * iteration. */
typedef int (*cwmp_param_handler_iter_func_t)(cwmp_param_handler_node_t *node,
	u32 indexes[MAX_CWMP_INDEXES], int n_indexes, void *context);

/* A struct that holds context items - mainly out parameters for GPV variants */
typedef struct {
    cwmp_param_t *t;
    xml_t **parameter_list; 
    char *xml_tag;
    cwmp_error_t *err;
    cwmp_soap_buffer *csb;
    u32 num_params;
} add_parameter_value_iter_context_t;

static int get_parameter_value(cwmp_param_handler_node_t *node, u32 indexes[MAX_CWMP_INDEXES], int n_indexes, void *ctx);
static void cwmp_params_get_parameter_value_ctx(char *parameter_name, add_parameter_value_iter_context_t *ctx);
static char *cwmp_any2str(cwmp_param_type_t type, cwmp_param_value_t value);
static void cwmp_any_free(cwmp_param_type_t type, cwmp_param_value_t value);



#define NODE_NAME(node) ((node)->param_handler->name)

/* place holder that contains '%d]">' */
#define GPV_RESP_LIST_SIZE_PLACEHOLDER "GPV-LIST-SIZE"
#define GPV_RESP_OPEN "<cwmp:GetParameterValuesResponse><ParameterList SOAP-ENC:arrayType=\"cwmp:ParameterValueStruct[" GPV_RESP_LIST_SIZE_PLACEHOLDER ">\n"
#define GPV_RESP_CLOSE "</ParameterList></cwmp:GetParameterValuesResponse>"

cwmp_base64_t *cwmp_base64_alloc(u8 *buf, int len)
{
	u8* buf2;
	/* NDS Change start, to delete memdup_e */
	buf2 = (u8*)malloc_e(len);
	memcpy(buf2, buf, len);
	/* NDS Change end, to delete memdup_e */
	return cwmp_base64_alloc_no_dup(buf2, len);
}

cwmp_base64_t *cwmp_base64_alloc_no_dup(u8 *buf, int len)
{
	cwmp_base64_t *b64 = zalloc_e(sizeof(cwmp_base64_t));

	b64->buf = buf;
	b64->len = len;

	return b64;
}

void cwmp_base64_free(cwmp_base64_t *b64)
{
	PANOS_VFree(b64->buf);
	PANOS_VFree(b64);
}

static void param_str_value_list_add(
	cwmp_param_str_value_list_t **param_str_value_list, char *name,
	char *str_value)
{
	cwmp_param_str_value_list_t *tmp =
	zalloc_e(sizeof(cwmp_param_str_value_list_t));

	tmp->name = strdup_e(name);
	tmp->str_value = strdup_null(str_value);

	tmp->next = *param_str_value_list;
	*param_str_value_list = tmp;
}

static void param_str_value_list_delete(
	cwmp_param_str_value_list_t **param_str_value)
{
	cwmp_param_str_value_list_t *tmp = *param_str_value;

	PANOS_VFree(tmp->name);
	PANOS_VFree(tmp->str_value);
	*param_str_value = tmp->next;
	PANOS_VFree(tmp);
}

cwmp_param_t *cwmp_params_open(cwmp_params_cb_t *cb, void *context)
{
	cwmp_param_t *t = zalloc_e(sizeof(cwmp_param_t));	
	t->cb = cb;
	t->context = context;
	return t;
}

void cwmp_params_close(cwmp_param_t *t)
{
	while (t->sent)
	param_str_value_list_delete(&t->sent);
	PANOS_VFree(t);
}

void cwmp_set_datetime_unknown(xml_t **xml, char *path)
{
	xml_set_str(xml, path, CWMP_UNKNOWN_TIME);
}

/* Return 1 if parameter is of simple type, 0 if is object type */
static int is_simple_object_type(cwmp_param_handler_t *handler)
{
	return handler->type != CWMP_PARAM_TYPE_OBJECT &&
	handler->type != CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT;
}

/* Return 1 if parameter exists, 0 otherwise */
static int is_exists(cwmp_param_handler_t *handler,
	u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err)
{
	if (handler->type == CWMP_PARAM_TYPE_OBJECT)
	return handler->u.object_cb.is_exists(handler, indexes, err);

	if (handler->type == CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT)
	{
	return handler->u.multi_instance_object_cb.is_exists(handler, indexes,
		err);
	}

	return 1; /* Simple type are always visible */
}

/* Get value, whose type is type, from xml node. type must be a simple type. */
static cwmp_param_value_t cwmp_any_get_xml(xml_t **xml, cwmp_param_type_t type,
	cwmp_error_t *err)
{
	cwmp_param_value_t retval;
	int xml_err = 0;

	switch (type)
	{
	case CWMP_PARAM_TYPE_STRING:
	case CWMP_PARAM_TYPE_HEXBINARY:
	retval.string = strdup_n(xml_get_str_full(xml, "", &xml_err));
	break;
	case CWMP_PARAM_TYPE_INT:
	retval.int32 = xml_get_int_full(xml, "", &xml_err);
	break;
	case CWMP_PARAM_TYPE_UNSIGNED_INT:
	case CWMP_PARAM_TYPE_UNSIGNED_INT_P:
	retval.uint32 = xml_get_u32_full(xml, "", &xml_err);
	break;
	case CWMP_PARAM_TYPE_BOOLEAN:
	retval.boolean = xml_get_bool_full(xml, "", &xml_err);
	break;
	case CWMP_PARAM_TYPE_DATETIME:
		if (!strcmp(xml_get_str_full(xml, "", &xml_err), CWMP_UNKNOWN_TIME_VALUE))
		retval.date = 0;
	else
		retval.date = xml_get_datetime_full(xml, "", &xml_err);
	break;
	case CWMP_PARAM_TYPE_BASE64:
	{
		int len;
		u8 *buf = xml_get_base64_full(xml, "", &len, &xml_err);

		retval.base64 = cwmp_base64_alloc_no_dup(buf, len);
	}
	break;
	case CWMP_PARAM_TYPE_OBJECT:
	case CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT:
	/* not reached */
	break;
	case CWMP_PARAM_TYPE_UNDEF:
	break;
	}

	if (xml_err)
	err->code = CWMP_ERR_INVALID_PARM_TYPE;

	return retval;
}

/* Store value, whose type is type, in xml node. type must be a simple type. */
static void cwmp_any_set_xml(cwmp_param_type_t type, cwmp_param_value_t value,
	xml_t **xml)
{
	switch (type)
	{
	case CWMP_PARAM_TYPE_STRING:
	xml_set_str(xml, "", value.string);
	xml_set_attrib(xml, NULL, XML_TYPE, XML_TYPE_STRING);
	break;
	case CWMP_PARAM_TYPE_HEXBINARY:
	xml_set_str(xml, "", value.string);
	xml_set_attrib(xml, NULL, XML_TYPE, XML_TYPE_HEXBINARY);
	break;
	case CWMP_PARAM_TYPE_INT:
	xml_set_int(xml, "", value.int32);
	xml_set_attrib(xml, NULL, XML_TYPE, XML_TYPE_INT);
	break;
	case CWMP_PARAM_TYPE_UNSIGNED_INT:
	case CWMP_PARAM_TYPE_UNSIGNED_INT_P:
	xml_set_u32(xml, "", value.uint32);
	xml_set_attrib(xml, NULL, XML_TYPE, XML_TYPE_UNSIGNED_INT);
	break;
	case CWMP_PARAM_TYPE_BOOLEAN:
	xml_set_bool(xml, "", value.boolean);
	xml_set_attrib(xml, NULL, XML_TYPE, XML_TYPE_BOOLEAN);
	break;
	case CWMP_PARAM_TYPE_DATETIME:
	if (value.date)
		xml_set_datetime(xml, "", value.date);
	else
		xml_set_str(xml, "", CWMP_UNKNOWN_TIME_VALUE);
	xml_set_attrib(xml, NULL, XML_TYPE, XML_TYPE_DATETIME);
	break;
	case CWMP_PARAM_TYPE_BASE64:
	if (value.base64)
	{
		xml_set_base64(xml, "", value.base64->buf, value.base64->len);
		xml_set_attrib(xml, NULL, XML_TYPE, XML_TYPE_BASE64);
	}
	break;
	case CWMP_PARAM_TYPE_OBJECT:
	case CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT:
	/* not reached */
	break;
	case CWMP_PARAM_TYPE_UNDEF:
	break;
	}
}

/* Free, if needed, the value whose type is type */
static void cwmp_any_free(cwmp_param_type_t type, cwmp_param_value_t value)
{
	switch (type)
	{
	case CWMP_PARAM_TYPE_STRING:
	case CWMP_PARAM_TYPE_HEXBINARY:
	PANOS_VFree(value.string);
	break;
	case CWMP_PARAM_TYPE_INT:
	case CWMP_PARAM_TYPE_UNSIGNED_INT:
	case CWMP_PARAM_TYPE_UNSIGNED_INT_P:
	case CWMP_PARAM_TYPE_BOOLEAN:
	case CWMP_PARAM_TYPE_DATETIME:
	/* Free not needed */
	break;
	case CWMP_PARAM_TYPE_BASE64:
	if (value.base64)
		cwmp_base64_free(value.base64);
	break;
	case CWMP_PARAM_TYPE_OBJECT:
	case CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT:
	/* not reached */
	break;
	case CWMP_PARAM_TYPE_UNDEF:
	break;
	}
}

/* Return string representation of value (suitable for saving in rg_conf).
 * type must be a simple type. Returned value must be freed by the caller.
 */
static char *cwmp_any2str(cwmp_param_type_t type, cwmp_param_value_t value)
{
	switch (type)
	{
	case CWMP_PARAM_TYPE_STRING:
	case CWMP_PARAM_TYPE_HEXBINARY:
	return strdup_null(value.string);
	case CWMP_PARAM_TYPE_INT:
	case CWMP_PARAM_TYPE_UNSIGNED_INT:
	case CWMP_PARAM_TYPE_UNSIGNED_INT_P:
	case CWMP_PARAM_TYPE_BOOLEAN:
	case CWMP_PARAM_TYPE_DATETIME:
	return strdup_e(str_itoa(value.int32));
	case CWMP_PARAM_TYPE_BASE64:
	if (value.base64)
	{
		int b64_len = base64_enc_sz(value.base64->len);
		char *b64 = malloc_e(b64_len);

		base64_enc((char *)value.base64->buf, value.base64->len, b64,
		b64_len);
		return b64;
	}
	return NULL;
	case CWMP_PARAM_TYPE_OBJECT:
	case CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT:
	/* not reached */
	break;
	case CWMP_PARAM_TYPE_UNDEF:
	break;
	}
	return NULL;
}

static void cwmp_set_notified_value(cwmp_param_t *t,
	cwmp_param_handler_t *handler, char *name, cwmp_param_value_t value)
{
	if (!(handler->flags & CWMP_FLAG_CONST_PARAM))
	{
	char *str_value = cwmp_any2str(handler->type, value);

	t->cb->set_notified_value(t->context, name, str_value, 0);
	PANOS_VFree(str_value);
}
}

/* Return 1 if son is a son of param */
static int is_param_son(char *param, char *son)
{
	return !str_cmpsub(son, param) &&
	/* Verify that param ends with '.'. This is needed to avoid returning 1
	 * for param="Manufacturer" and son="ManufacturerOUI". */
	param[strlen(param)-1] == '.';
}

/* Create instance name from name by inserting the indexes in the correct
 * position. The caller should free the returned value. */
char *cwmp_param_instance_name(char *name,
	u32 indexes[MAX_CWMP_INDEXES], int n_indexes)
{
	char *instance_name = NULL;

	/* XXX: should be changed if MAX_CWMP_INDEXES is changed */
#if MAX_CWMP_INDEXES != 4
#error modify cwmp_param_instance_name to match MAX_CWMP_INDEXES!!!
#endif
	str_printf(&instance_name, name, indexes[0], indexes[1], indexes[2],
	indexes[3]);

	return instance_name;
}

/* Search handler whose normalized param name is param_name */
static cwmp_param_handler_node_t **param_handler_search_normalized(
	cwmp_param_handler_node_t **handlers, char *param_name)
{
	if (!*handlers)
        {
            rg_error(LNOTICE, "returning NULL %s", param_name);    
            return NULL;
        }

	if (!strcmp(param_name, NODE_NAME(*handlers)) || !*param_name){
            return handlers;
        }

	if (is_param_son(NODE_NAME(*handlers), param_name))
        {
            return param_handler_search_normalized(&(*handlers)->son, param_name);
        }
	return param_handler_search_normalized(&(*handlers)->next, param_name);
}

/* Iterate over sons of object node, call func for each of them. The callback
 * function receives as its argument an updated indexes array, with the
 * correct entry filled with current index. Return the first non-zero value
 * returned from func, 0 otherwise. */
static int cwmp_param_handler_iter(cwmp_param_handler_node_t *node,
	cwmp_param_iter_mode_t mode, u32 indexes[MAX_CWMP_INDEXES], int n_indexes,
	cwmp_param_handler_iter_func_t func, void *context)
{
	cwmp_param_handler_t *handler;
	cwmp_param_handler_node_t *son;
	cwmp_error_t err = {};
	int ret;
	u32 idx = 0;

	if (!node)
	return 0;
	handler = node->param_handler;

	if ((mode == CWMP_ITER_TOP_DOWN_NO_MULTI_INSTANCE &&
	handler->type == CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT) ||
	!is_exists(handler, indexes, &err))
	{
	cwmp_error_clear(&err);
	return 0;
	}

	if (mode == CWMP_ITER_TOP_DOWN &&
	(ret = func(node, indexes, n_indexes, context)))
		{
		return ret;
		}

	/* Handle sons */
	son = node->son;
	if (handler->type == CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT)
	{
	while ((idx =
	    handler->u.multi_instance_object_cb.get_next_index(handler,
	    indexes, idx)))
	{
		indexes[n_indexes] = idx;
		/* node->son must be an object handler whose name ends with "%d." */
		if (mode == CWMP_ITER_NEXT_LEVEL)
		{
		if (!is_exists(son->param_handler, indexes, &err))
		{
			cwmp_error_clear(&err);
			continue;
		}
		ret = func(son, indexes, n_indexes+1, context);
		}
		else
		{
		ret = cwmp_param_handler_iter(son, mode, indexes, n_indexes+1,
			func, context);
		}
		if (ret)
		return ret;
	}
	}
	else
	{
	for (; son; son=son->next)
	{
		if (mode == CWMP_ITER_NEXT_LEVEL)
		{
		if (!is_exists(son->param_handler, indexes, &err))
		{
			cwmp_error_clear(&err);
			continue;
		}
		ret = func(son, indexes, n_indexes, context);
		}
		else
		{
		ret = cwmp_param_handler_iter(son, mode, indexes, n_indexes,
			func, context);
		}
		if (ret)
		return ret;
	}
	}

	if (mode == CWMP_ITER_BOTTOM_UP &&
	(ret = func(node, indexes, n_indexes, context)))
		{
		return ret;
		}

	return 0;
}

static void param_handler_add(cwmp_param_handler_node_t **handlers,
	cwmp_param_handler_node_t *node)
{
	cwmp_param_handler_node_t *old_handler;

	if (!*handlers)
	{
         *handlers = node;
	 return;
	}

	if (is_param_son(NODE_NAME(*handlers), NODE_NAME(node)))
	{
	   param_handler_add(&(*handlers)->son, node);
	   return;
	}

	if (strcmp(NODE_NAME(node), NODE_NAME(*handlers)) > 0)
	{
           param_handler_add(&(*handlers)->next, node);
           return;
	}

	/* Add new node before current handler */
	old_handler = *handlers;
	*handlers = node;
	/* Move next nodes which should be under the new node */
	if (is_param_son(NODE_NAME(node), NODE_NAME(old_handler)))
	{
	cwmp_param_handler_node_t **p_old_handler = &node->son;

	node->son = old_handler;

	do
	{
		p_old_handler = &(*p_old_handler)->next;
	} while (*p_old_handler &&
		is_param_son(NODE_NAME(node), NODE_NAME(*p_old_handler)));

	old_handler = *p_old_handler;
	*p_old_handler = NULL;
	}

	node->next = old_handler;
}

static cwmp_param_handler_node_t *param_handler_remove(
	cwmp_param_handler_node_t **handlers, cwmp_param_handler_node_t **p_node)
{
	cwmp_param_handler_node_t *node = *p_node, **son;

	/* Add nodes next list to the end of its sons */
	for (son=&node->son; *son; son=&(*son)->next);
	*son = node->next;

	/* Move all sons up */
	*p_node = node->son;

	return node;
}

/* Register the provided array of parameter handlers. Last array element
 * should have NULL name field. */

void cwmp_params_register(cwmp_param_t *t, cwmp_param_handler_t *handlers)
{
	if (!handlers)
        {
		return;
        }
	for ( ;handlers->name; handlers++)
	{
            cwmp_param_handler_node_t *node =
		zalloc_e(sizeof(cwmp_param_handler_node_t));

	node->param_handler = handlers;
	param_handler_add(&t->handlers, node);
	}
}

/* Unregister the provided array of parameter handlers. */
void cwmp_params_unregister(cwmp_param_t *t, cwmp_param_handler_t *handlers)
{
	cwmp_param_handler_node_t *toRemove=NULL;
	for ( ;handlers->name; handlers++)
	{
		toRemove=param_handler_remove(&t->handlers,param_handler_search_normalized(&t->handlers, handlers->name));
		PANOS_VFree(toRemove);
	}
}

/* Scan parameter name, replace each index with '%u' and store the index in
 * indexes array. Return the normalized string, which should be freed by the
 * caller, and the number of indexes found. */
static char *param_name_normalize(char *parameter_name,
	u32 indexes[MAX_CWMP_INDEXES], int *n_indexes)
{
	/* Make room for the %d strings */
	char *parameter_name_normalized = zalloc_e(str_len(parameter_name) + MAX_CWMP_INDEXES + 1);
	char *p = parameter_name_normalized;

	*n_indexes = 0;
	int tmpIndex = 1;
	if (!parameter_name)
	return parameter_name_normalized;

	/* Loop over all path segments */
	while (*parameter_name)
	{
		char *tmp;

		/* Copy first segment char (should be '.') */
		*p++ = *parameter_name++;

		if (!*parameter_name)
			break;

		/* check if next segment has only numbers */
		for (tmp=parameter_name; isdigit(*tmp); tmp++);
		if (*tmp != '.' && *tmp)
		{
			/* Non-index segment - copy it */
			while (*parameter_name && *parameter_name != '.')
				*p++ = *parameter_name++;
			continue;
		}

		/* Index found */
		tmpIndex = strtoul(parameter_name, NULL, 10);
		if ((*n_indexes >= MAX_CWMP_INDEXES)/*||(tmpIndex==0)*/ )
		{
			if (tmpIndex == 0)
				rg_error(LNOTICE, "cwmp_params: Invalid index found");
			else
				rg_error(LNOTICE, "cwmp_params: too many indexes found");
			PANOS_VFree(parameter_name_normalized);
			return NULL;
		}

		indexes[*n_indexes] = tmpIndex;
		(*n_indexes)++;

		p[0] = '%';
		p[1] = 'u';
		p += 2;
		parameter_name = tmp;
	}

	return parameter_name_normalized;
}

/* Search handler whose param name is param_name. If found, set indexes and
 * n_indexes, otherwise sets err. */
static cwmp_param_handler_node_t **param_handler_search(
	cwmp_param_handler_node_t **handlers, char *param_name,
	u32 indexes[MAX_CWMP_INDEXES], int *n_indexes, cwmp_error_t *err)
{
	cwmp_param_handler_node_t **ret;
	char *parameter_name_normalized, *p;

	memset(indexes,0,sizeof(u32)*MAX_CWMP_INDEXES);

	if (str_isempty(param_name))
	param_name = "";
	parameter_name_normalized = param_name_normalize(param_name, indexes,
	n_indexes);
	if (!parameter_name_normalized)
	{
	cwmp_error_set(err, CWMP_ERR_INVALID_PARM_NAME,
		"Parameter has too many indexes or invalid index value");
	return NULL;
	}

	/* Verify that all nodes from root to specified parameter's are valid */
	ret = handlers;
	p = parameter_name_normalized;
	while (1)
	{
	char tmp = 0;

	p = strchr(p, '.');
	if (p)
	{
		tmp = p[1];
		p[1] = 0;
	}

	ret = param_handler_search_normalized(ret, parameter_name_normalized);
	if (!ret)
	{
            rg_error(LNOTICE, "node not found, param: %s", parameter_name_normalized);
		err->code = CWMP_ERR_INVALID_PARM_NAME;
		break;
	}

	/* Verify that the specified parameter exists */
	if (!is_exists((*ret)->param_handler, indexes, err))
	{
		if (!err->code)
		{
		cwmp_error_set(err, CWMP_ERR_INVALID_PARM_NAME,
			"This parameter is not defined on current instance");
		}
		break;
	}

	if (!p)
		break;
	p[1] = tmp;
	p++;
	}

	PANOS_VFree(parameter_name_normalized);

	if (err->code)
	return NULL;

	return ret;
}

/* NDS_CODE
   param-list optimization:
   for a multi-instance object, iterator callback that builds an array of all simple params under it */
static int add_simple_parameter_iter_cb(cwmp_param_handler_node_t *node,
	u32 indexes[MAX_CWMP_INDEXES], int n_indexes, void *context)
{
	int i;
	cwmp_param_simple_param_handler_arr_t* simple_param_handlers = (cwmp_param_simple_param_handler_arr_t*)context;

	PANOS_DECLARE_FUNCTION("add_simple_parameter_iter_cb");

	if (is_simple_object_type(node->param_handler))
	{
		for (i = 0; i<simple_param_handlers->n_handlers; i++)
		{
			if (simple_param_handlers->handlers[i]==node->param_handler)
			{
				return 0;
			}
		}

		PANOS_LOG_ASSERT(simple_param_handlers->n_handlers<CWMP_MAX_SIMPLE_PARAMS_IN_MULTI_INST_OBJ);

		simple_param_handlers->handlers[simple_param_handlers->n_handlers] = node->param_handler;
		simple_param_handlers->n_handlers++;
	}
	return 0;
}

/* Get value of parameter defined in node and encode it in parameter_list.
 * May return error in err. */
static int get_parameter_value(cwmp_param_handler_node_t *node, u32 indexes[MAX_CWMP_INDEXES], int n_indexes,
			       void *ctx)

{
    add_parameter_value_iter_context_t *iter_ctx = (add_parameter_value_iter_context_t*)ctx;
    cwmp_param_value_t value;
    char *name = NULL;
    xml_t **param_value_struct;
    xml_t *dummyNode = NULL;
    xml_t **parameter_list = iter_ctx->parameter_list;
    cwmp_param_handler_t *handler = node->param_handler;
    cwmp_param_simple_param_handler_arr_t simple_param_handlers = { .n_handlers = 0 };
    static int skipIndexVerification = 0;
    int skipIndexVerificationEnabled = 0;

    value.int32 = 0;

    if (!is_simple_object_type(handler))
    {
	if (!is_exists(handler, indexes, iter_ctx->err))
	    goto Exit;
	    
	if (handler->type == CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT)
	{
	    if (cwmp_param_handler_iter(node, CWMP_ITER_TOP_DOWN, indexes,
					n_indexes, add_simple_parameter_iter_cb, &simple_param_handlers))
	    {
		cwmp_error_set(iter_ctx->err, CWMP_ERR_INTERNAL_ERROR, "failed to retrieve param value");
		goto Exit;
	    }
	    if(!skipIndexVerification)
	    {
		/* parameters under instanced objects are discovered dynamically,
		   therefore there is no point in verifying their indexes */
		skipIndexVerification = 1;
		skipIndexVerificationEnabled = 1;
	    }
	}

	cwmp_param_handler_iter(node, CWMP_ITER_NEXT_LEVEL, indexes,
				n_indexes, get_parameter_value, iter_ctx);

	if(skipIndexVerificationEnabled)
	{
	    skipIndexVerification = 0;
	}

	goto Exit;
    }

    /* Parameter is of simple type. Get its value. */
    if (handler->access & CWMP_PARAM_ACCESS_READ)
    {
	if(!skipIndexVerification && n_indexes > 0 && 
	   tr069_rpa_verifyParameterIndexes(handler, indexes, n_indexes))
	{
	    name = cwmp_param_instance_name(handler->name, indexes, n_indexes);
	    cwmp_error_set(iter_ctx->err, CWMP_ERR_INVALID_PARM_NAME, "invalid indexes: %s", name);
	    str_free(&name);
	    goto Exit;
	}
	value = handler->u.simple_cb.get(handler, indexes, iter_ctx->err);
	    
	/* special handling of 9002 CWMP errors */
	if((CWMP_ERR_INTERNAL_ERROR == iter_ctx->err->code) && 
	   (PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_B_CWMP__SUPPRESS_9002)->ds.boolean))
	{
	    /* default values are 0 for numerical/boolean/date and empty string for strings */
	    cwmp_error_clear(iter_ctx->err);
	    memset(&value, 0, sizeof(value));
	    if(CWMP_PARAM_TYPE_STRING == handler->type)
	    {
		value.string = PANOS_StrDup("");
	    }
	}
	    
	if (iter_ctx->err->code)
	    goto Exit;
    }

    /* Encode value */
    (iter_ctx->num_params)++;

    if(NULL == parameter_list)
    {
	dummyNode = xml_alloc("param_list");
	parameter_list = &dummyNode;
    }
    
    if (NULL==iter_ctx->xml_tag)
    {
	param_value_struct = xml_add(parameter_list, CWMP_PARAMETER_VALUE_STRUCT);
	name = cwmp_param_instance_name(handler->name, indexes, n_indexes);
	xml_set_str(param_value_struct, CWMP_NAME, name);
	str_free(&name);
	cwmp_any_set_xml(handler->type, value, xml_set(param_value_struct, CWMP_VALUE));
    }
    else
    {
	char * tmp = cwmp_any2str(handler->type, value);
	param_value_struct = xml_add(parameter_list, iter_ctx->xml_tag);
	xml_append_str(param_value_struct, tmp);
	PANOS_VFree(tmp);
    }

    if(iter_ctx->csb)
    {
	if(cwmp_soap_buffer_encode_xml(iter_ctx->csb, param_value_struct))
	{
	    cwmp_error_set(iter_ctx->err, CWMP_ERR_RESRC_EXCEEDED, "response envelope too large");
	}

	rg_error(LINFO, "csb buf:%p len:%u capacity:%u num_params:%u err:%d", iter_ctx->csb->buf, iter_ctx->csb->len, iter_ctx->csb->capacity, iter_ctx->num_params, iter_ctx->err->code);
    }

    if(NULL != dummyNode)
    {
	xml_free(&dummyNode);
    }
    
    cwmp_any_free(handler->type, value);

Exit:

    return iter_ctx->err->code;
}

/* Get value of parameter_name and encode it in parameter_list. May
 * return error in err. */

void cwmp_params_get_parameter_value(cwmp_param_t *t,
	char *parameter_name, xml_t **parameter_list, char* xml_tag, cwmp_error_t *err)
{
    add_parameter_value_iter_context_t ctx = { .t = t, .parameter_list = parameter_list,
					       .xml_tag = xml_tag, .err = err, 
					       .csb=NULL, .num_params = 0U };
    cwmp_params_get_parameter_value_ctx(parameter_name, &ctx);
}

static void cwmp_params_get_parameter_value_ctx(char *parameter_name, add_parameter_value_iter_context_t *ctx)
{
	u32 indexes[MAX_CWMP_INDEXES];
	int n_indexes;
	cwmp_param_handler_node_t **node;

	rg_error(LINFO, "[PAN_API::TR069] GetParamVal param=%s", parameter_name);
	node = param_handler_search(&(ctx->t->handlers), parameter_name, indexes,
	&n_indexes, ctx->err);
	if (!node)
	return;

	get_parameter_value(*node, indexes, n_indexes, ctx);
}

void *cwmp_params_get_parameter_values(void *context, xml_t **args,
	cwmp_session_t *sess)
{
	cwmp_param_t *t = context;
	xml_t **parameter_names = xml_get(args, CWMP_PARAMETER_NAMES);
	xml_t **parameter_name = xml_get_son(parameter_names);
	xml_t *resp = NULL; 
	cwmp_error_t err = {};
	cwmp_soap_buffer *csb = cwmp_session_get_csb(sess);
	add_parameter_value_iter_context_t ctx = { .t = t, .parameter_list = NULL, .xml_tag = NULL,
						   .err = &err, .csb=csb, 
						   .num_params = 0U };
	char listSizeClause[sizeof(GPV_RESP_LIST_SIZE_PLACEHOLDER)] = "";

	rg_error(LINFO, "csb buf: GPV response initiated");

	csb->len = 0;

	if(cwmp_session_set_soap_header(sess))
	{ 
	    cwmp_error_set(&err, CWMP_ERR_RESRC_EXCEEDED, "response envelope too large");
	    goto Error;
	}

	if(cwmp_soap_buffer_write(csb, "%s", GPV_RESP_OPEN))
	{
	    cwmp_error_set(&err, CWMP_ERR_RESRC_EXCEEDED, "response envelope too large");
	    goto Error;
	}

	for (; parameter_name; parameter_name = xml_get_next(parameter_name))
	{
	    cwmp_params_get_parameter_value_ctx(xml_get_str(parameter_name, ""), &ctx);

	    if (err.code)
	    {
		rg_error(LINFO, "GPV failure err:%d", err.code);
		goto Error;
	    }
	}

	snprintf(listSizeClause, sizeof(listSizeClause), "%d]\"", ctx.num_params);
	cwmp_soap_buffer_subst(csb, GPV_RESP_LIST_SIZE_PLACEHOLDER, listSizeClause);

	if(cwmp_soap_buffer_write(csb, "%s", GPV_RESP_CLOSE))
	{
	    cwmp_error_set(&err, CWMP_ERR_RESRC_EXCEEDED, "response envelope too large");
	    goto Error;
	}

	if(cwmp_session_set_soap_footer(sess))
	{ 
	    cwmp_error_set(&err, CWMP_ERR_RESRC_EXCEEDED, "response envelope too large");
	    goto Error;
	}

	rg_error(LINFO, "GPV response #params:%u size:%u ", ctx.num_params, csb->len);

	cwmp_session_method_return_envelope(sess, csb->buf);
	return NULL;
Error:
	cwmp_soap_encode_fault(&resp, err.code, err.str);
	cwmp_error_clear(&err);
	cwmp_session_method_return(sess, resp);
	return NULL;
}

/* Set value of parameter_name to value. Value is read according to parameter
 * type. Add old parameter value to old_values list. On error, set *err to the
 * error code and string. */
static cwmp_param_status_t cwmp_params_set_parameter_value(cwmp_param_t *t,
	char *parameter_name, xml_t **xml_value,
	 cwmp_error_t *err)
{
	u32 indexes[MAX_CWMP_INDEXES];
	int n_indexes;
	cwmp_param_handler_node_t **node;
	cwmp_param_handler_t *handler;
	cwmp_param_value_t value;
	cwmp_param_status_t res = CWMP_PARAM_STATUS_OK;
	node = param_handler_search(&t->handlers, parameter_name, indexes,
	&n_indexes, err);
	if (!node)
        {
            rg_error(LNOTICE, "node not found, name: %s", parameter_name);
            return CWMP_PARAM_STATUS_OK;
        }
	handler = (*node)->param_handler;
	if (!(handler->access & CWMP_PARAM_ACCESS_WRITE))
	{
            err->code = CWMP_ERR_NON_WRITE_PARM;
            rg_error(LNOTICE, "access doesn't match, name: %s", parameter_name);
            return CWMP_PARAM_STATUS_OK;
	}
	if (!is_simple_object_type(handler))
	{
            err->code = CWMP_ERR_INVALID_PARM_TYPE;
            rg_error(LNOTICE, "not simple object type, name: %s", parameter_name);
            return CWMP_PARAM_STATUS_OK;
	}
	value = cwmp_any_get_xml(xml_value, handler->type, err);
	if (err->code)
	goto Exit;

	/* Set new value */
	res = handler->u.simple_cb.set(handler, indexes, value, err);
	if (err->code)
	goto Exit;

	/* Set as notified value, to prevent getting notification of this set
	 * operation */
	cwmp_set_notified_value(t, handler, parameter_name, value);

Exit:
	cwmp_any_free(handler->type, value);
	return res;
}

void *cwmp_params_set_parameter_values(void *context, xml_t **args,
	cwmp_session_t *sess)
{
	cwmp_param_t *t = context;
	xml_t **parameter_list = xml_set(args, CWMP_PARAMETER_LIST);
	xml_t **parameter_value_struct = xml_get_son(parameter_list);
	xml_t *resp = NULL, **param_fault = NULL;
	cwmp_error_t err = {};
	cwmp_param_status_t res = CWMP_PARAM_STATUS_OK;
	const char* errMsg = NULL;

	if (!IS_OK(DCF_BeginSetSession()))
	{
		err.code = CWMP_ERR_INTERNAL_ERROR;
		param_fault = cwmp_soap_encode_fault(&resp,	err.code, NULL);
		E_GO;
	}

	for (; parameter_value_struct; parameter_value_struct = xml_get_next(parameter_value_struct))
	{
		char *parameter_name = xml_get_str(parameter_value_struct, CWMP_NAME);
		xml_t **value = xml_get(parameter_value_struct, CWMP_VALUE);
		cwmp_param_status_t param_res = CWMP_PARAM_STATUS_OK;

		if (!value)
			err.code = CWMP_ERR_INVALID_PARM_VAL;
		else
		{
				param_res = cwmp_params_set_parameter_value(t, parameter_name, xml_get(parameter_value_struct, CWMP_VALUE), &err);
		}

		if (err.code)
		{
			if (!param_fault)
			{
				param_fault = cwmp_soap_encode_fault(&resp,	CWMP_ERR_INVALID_ARGS, NULL);
			}
			cwmp_soap_encode_set_param_values_fault(param_fault, parameter_name, err.code, err.str);
			cwmp_error_clear(&err); /* Note: since Transactional DCF implementation, DCF ignore setParamValue after the 1st error */
		}
		else if (param_res == CWMP_PARAM_STATUS_REBOOT)
			res = CWMP_PARAM_STATUS_REBOOT;
	}

	if (!resp)
	{
		SYSTEM_STATUS panStat;
		panStat = DCF_CommitSetSession(&errMsg);
		if (!IS_OK(panStat))
		{
			err.code = CWMP_ERR_INTERNAL_ERROR;
			err.str = PANOS_StrDup(errMsg);
			param_fault = cwmp_soap_encode_fault(&resp,	err.code, err.str);
		}		
	}
	else
	{
		DCF_RollbackSetSession(&errMsg); /* Will not use this errMsg, as already encoded cwmp-soap-fault */
	}

	if (!resp)
	{
	/* Save ParameterKey */
		t->cb->save_parameter_key(t->context, xml_get_str(args, CWMP_PARAMETER_KEY));
	}

	if (resp)
	{
		E_GO;
	}

	/* Create response */
	resp = xml_alloc(CWMP_NS(CWMP_SET_PARAMETER_VALUES_RESPONSE));
	xml_set_int(&resp, CWMP_STATUS, res);

	if (res == CWMP_PARAM_STATUS_REBOOT)
	{
	t->cb->reboot_request(t->context);
	}

E_EXIT:
	cwmp_error_clear(&err);
	cwmp_session_method_return(sess, resp);
	return NULL;
}

typedef struct {
	cwmp_param_t *t;
	xml_t **parameter_list;
} get_parameter_attribute_iter_context_t;

static int get_parameter_attribute_iter_cb(cwmp_param_handler_node_t *node,
	u32 indexes[MAX_CWMP_INDEXES], int n_indexes, void *context)
{
	get_parameter_attribute_iter_context_t *iter_data = context;
	cwmp_param_handler_t *handler = node->param_handler;
	cwmp_params_attributes_t * attrib;
	xml_t **access_list, **pas; /* ParameterAttributeStruct */
	char *name;

	if (!is_simple_object_type(handler))
	return 0;

	name = cwmp_param_instance_name(handler->name, indexes, n_indexes);
	attrib = iter_data->t->cb->get_attributes(iter_data->t->context, name);

	/* Encode response */
	pas = xml_add(iter_data->parameter_list, CWMP_PARAMETER_ATTRIBUTE_STRUCT);
	xml_set_str(pas, CWMP_NAME, name);
	str_free(&name);
	xml_set_int(pas, CWMP_NOTIFICATION, attrib->notification);
	access_list = xml_set(pas, CWMP_ACCESS_LIST);
	if (attrib->access_list && CWMP_ACCESS_SUBSCRIBER)
	{
	xml_set_str(xml_add(access_list, CWMP_TYPE_STRING), "",
		PAN_LOOKUP_Get(access_list_entities, CWMP_ACCESS_SUBSCRIBER));
	}
	cwmp_add_array_type_attr(access_list, CWMP_NS(CWMP_TYPE_STRING));

	return 0;
}

void *cwmp_params_get_parameter_attributes(void *context, xml_t **args,
	cwmp_session_t *sess)
{
	xml_t **parameter_names = xml_get(args, CWMP_PARAMETER_NAMES);
	xml_t **parameter_name = xml_get_son(parameter_names);
	xml_t *resp = xml_alloc(CWMP_NS(CWMP_GET_PARAMETER_ATTRIBUTES_RESPONSE));
	xml_t **parameter_list = xml_set(&resp, CWMP_PARAMETER_LIST);
	cwmp_error_t err = {};
	get_parameter_attribute_iter_context_t iter_data = { context,
	parameter_list };

	for (; parameter_name; parameter_name = xml_get_next(parameter_name))
	{
	char *parameter_name_str = xml_get_str(parameter_name, "");
	u32 indexes[MAX_CWMP_INDEXES];
	int n_indexes;
	cwmp_param_handler_node_t **node;

	/* Verify legal parameter name */
	node = param_handler_search(&iter_data.t->handlers, parameter_name_str,
		indexes, &n_indexes, &err);
	if (!node)
		goto Error;

	cwmp_param_handler_iter(*node, CWMP_ITER_TOP_DOWN, indexes, n_indexes,
		get_parameter_attribute_iter_cb, &iter_data);
	}

	cwmp_add_array_type_attr(parameter_list,
	CWMP_NS(CWMP_PARAMETER_ATTRIBUTE_STRUCT));

	cwmp_session_method_return(sess, resp);
	return NULL;
Error:
	cwmp_soap_encode_fault(&resp, err.code, err.str);
	cwmp_error_clear(&err);
	cwmp_session_method_return(sess, resp);
	return NULL;
}

typedef struct {
	cwmp_param_t *t;
	cwmp_params_set_attributes_t *attrib;
} set_parameter_attribute_iter_context_t;

static int set_parameter_attribute_iter_cb(cwmp_param_handler_node_t *node,
	u32 indexes[MAX_CWMP_INDEXES], int n_indexes, void *context)
{
	set_parameter_attribute_iter_context_t *iter_data = context;
	cwmp_param_handler_t *handler = node->param_handler;
	int old_notification_change = iter_data->attrib->notification_change;
	int ret = 0;

	if (!is_simple_object_type(handler))
	return ret;

	rg_error(LINFO, "[PAN_API::TR069]SetParamAttributes param=%s notification=%d",
		handler->name, iter_data->attrib->attrib.notification);

	if (handler->notification & CWMP_NOTIFY_DISABLED && iter_data->attrib->attrib.notification & CWMP_NOTIFICATION_ACTIVE){
	    iter_data->attrib->notification_change = 0;
	}
	/* NDS_CHANGE let tr-069 RPA know about the new notification mode */
	else {
	    ret = tr069_rpa_set_param_notification(handler, indexes, n_indexes, iter_data->attrib->attrib.notification);
	}

	if(!ret)
	{
		cwmp_param_value_t value;
		cwmp_error_t err = {};
		iter_data->attrib->name = cwmp_param_instance_name(handler->name, indexes,
			n_indexes);

		iter_data->t->cb->set_attributes(iter_data->t->context, iter_data->attrib);
		if (!(handler->flags & CWMP_FLAG_CONST_PARAM))
		{
		value = handler->u.simple_cb.get(handler, indexes, &err);
		if (err.code==0)
		{
			char * tmp = cwmp_any2str(handler->type,value);
			iter_data->t->cb->set_notified_value(NULL,iter_data->attrib->name,tmp,1);
			PANOS_VFree(tmp);
			cwmp_any_free(handler->type, value);
		}
		else
		{
			rg_error(LWARN, "couldn't read parameter value");
			PANOS_VFree(err.str);
		}
		}
		str_free(&iter_data->attrib->name);
	}

	iter_data->attrib->notification_change = old_notification_change;

	return ret;
}

void *cwmp_params_set_parameter_attributes(void *context, xml_t **args,
	cwmp_session_t *sess)
{
	cwmp_param_t *t = context;
	xml_t **parameter_list = xml_get(args, CWMP_PARAMETER_LIST);
	xml_t **spas = xml_get_son(parameter_list); /* SetParameterAttributesStruct
						 */
	xml_t *resp = xml_alloc(CWMP_NS(CWMP_SET_PARAMETER_ATTRIBUTES_RESPONSE));
	cwmp_error_t err = {};

	for (; spas; spas = xml_get_next(spas))
	{
	int xml_err = 0;
	cwmp_params_set_attributes_t attrib = {
		.notification_change = xml_get_bool_full(spas,
		CWMP_NOTIFICATION_CHANGE, &xml_err),
		.access_list_change = xml_get_bool_full(spas,
		CWMP_ACCESS_LIST_CHANGE, &xml_err),
		.attrib = {
		.notification = xml_get_int(spas, CWMP_NOTIFICATION),
		.access_list = CWMP_ACCESS_NONE,
		},
	};
	xml_t **access_list_item = xml_get_son(xml_get(spas, CWMP_ACCESS_LIST));
	u32 indexes[MAX_CWMP_INDEXES];
	int n_indexes;
	cwmp_param_handler_node_t **node;
	set_parameter_attribute_iter_context_t iter_data = { t, &attrib };

	if (xml_err)
	{
		err.code = CWMP_ERR_INVALID_ARGS;
		goto Error;
	}

	/* Extract access list */
	for (; access_list_item;
		access_list_item = xml_get_next(access_list_item))
	{
		char *access_entity_str = xml_get_str(access_list_item, "");
		cwmp_param_write_access_t access_entity = PAN_LOOKUP_GetKey(access_list_entities, access_entity_str, CWMP_ACCESS_LAST);		
		if (access_entity == CWMP_ACCESS_LAST)
		{
			err.code = CWMP_ERR_INVALID_ARGS;
			goto Error;
		}
		attrib.attrib.access_list |= access_entity;
	}

	/* Verify legal parameter name */
	node = param_handler_search(&t->handlers, xml_get_str(spas, CWMP_NAME),
		indexes, &n_indexes, &err);
	if (!node)
		goto Error;
	if (attrib.notification_change && (attrib.attrib.notification & CWMP_NOTIFY_FORCE_INFORM ) &&
		(*node)->param_handler->notification & CWMP_NOTIFY_DISABLED)
	{
		err.code = CWMP_ERR_REQUEST_REJECTED;
		goto Error;
	}

		err.code = cwmp_param_handler_iter(*node, CWMP_ITER_TOP_DOWN, indexes,
										   n_indexes, set_parameter_attribute_iter_cb, &iter_data);
	if (CWMP_ERR_NO_ERROR != err.code) {
			goto Error;
		}
	}
	cwmp_session_method_return(sess, resp);

	return NULL;
Error:
	cwmp_soap_encode_fault(&resp, err.code, err.str);
	cwmp_error_clear(&err);
	cwmp_session_method_return(sess, resp);
	return NULL;
}

static int cwmp_params_notify_cmp(cwmp_param_t *t, char *name,
	char *notified_value, cwmp_param_handler_t **handler, char **str_value, cwmp_param_value_t *value)
{
	u32 indexes[MAX_CWMP_INDEXES];
	int n_indexes;
	cwmp_param_handler_node_t **node;
	cwmp_error_t err = {};
	int ret;

	node = param_handler_search(&t->handlers, name, indexes, &n_indexes, &err);
	if (!node)
	goto Error;
	*handler = (*node)->param_handler;

	if ((*handler)->flags & CWMP_FLAG_CONST_PARAM)
	{
		return 0;
	}

	if (!is_simple_object_type(*handler))
	return 0; /* nothing to do for object types */

	*value = (*handler)->u.simple_cb.get(*handler, indexes, &err);
	if (err.code)
	{
	/* Ignore read errors - continue checking for changes. */
	cwmp_error_clear(&err);
	return 0;
	}
	*str_value = cwmp_any2str((*handler)->type, *value);
	ret = notified_value ? str_cmp(notified_value, *str_value) : 1;
	rg_error(LINFO, "param=%s oldVal=%s newVal=%s", name, notified_value? notified_value:"(null)", *str_value);
	return ret;
Error:
	/* Parameter not found.
	 * This may happen when OpenRG was changed by other management method, e.g.
	 * WBM.
	 * Remove this attribute.
	 * Ignore this change (as no notification can be sent on this parameter),
	 * and continue check for changes. */
	t->cb->delete_attributes(t->context, name);
	cwmp_error_clear(&err);
	return 0;
}

typedef int (*get_parameter_name_iter_cb_t)(void *context, char *name,
	char *notified_value, int forced);

typedef struct {
	cwmp_param_t *t;
	get_parameter_name_iter_cb_t cb;
	void *context;
	cwmp_notify_t notification;
} get_parameter_name_iter_t;

static int cwmp_params_notification_iter_forced_cb(
	cwmp_param_handler_node_t *node, u32 indexes[MAX_CWMP_INDEXES],
	int n_indexes, void *context)
{
	get_parameter_name_iter_t *data = context;
	cwmp_param_handler_t *handler = node->param_handler;
	char *name, *str_value;
	int ret;

	if (!(handler->notification & data->notification))
	return 0;

        rg_error(LINFO, "FOUND FORCED INFORM PARAM param=%s notification=%d", handler->name, handler->notification);
        
	name = cwmp_param_instance_name(handler->name, indexes, n_indexes);
	str_value = data->t->cb->get_notified_value(data->t->context, name);
	ret = data->cb(data->context, name, str_value, 1);
	str_free(&name);

	return ret;
}

static int cwmp_params_notification_iter_non_forced_cb(void *context,
	char *name, char *notified_value)
{
	get_parameter_name_iter_t *data = context;

	return data->cb(data->context, name, notified_value, 0);
}

/* If active_only!=0 iterate over all parameters with active notification
 * (either Forced Active notification or requested by ACS) only, otherwise
 * over all parameters with any notification level (including Forced
 * Active notification, Forced Inform or requested by ACS). Note that cb may
 * be called twice with the same parameter.
 * Return the value returned from last call to cb. */
static int cwmp_params_notification_iter(cwmp_param_t *t, int active_only,
	get_parameter_name_iter_cb_t cb, void *context)
{
	int ret = 0;
	u32 indexes[MAX_CWMP_INDEXES] = PAN_PARAM_IVECTOR_INITIALIZER;
	get_parameter_name_iter_t data = {t, cb, context,
	CWMP_NOTIFY_FORCE_ACTIVE };

	if (!active_only)
	data.notification |= CWMP_NOTIFY_FORCE_INFORM;

	/* First iterate through all Forced Active or Forced Inform parameters */
	ret = cwmp_param_handler_iter(t->handlers, CWMP_ITER_TOP_DOWN, indexes,
	0, cwmp_params_notification_iter_forced_cb, &data);
	if (ret)
	return ret;

	/* Now iterate through all ACS-requested parameters */
	return t->cb->notification_iter(t->context, active_only,
	cwmp_params_notification_iter_non_forced_cb, &data);
}

typedef struct {
	cwmp_param_t *t;
	xml_t **param_list;
	int params_added;
} cwmp_params_notify_inform_t;

static int cwmp_params_notify_iter_inform(void *context, char *name,
	char *notified_value, int forced)
{
    cwmp_params_notify_inform_t *data = context;
    char *str_value = NULL;
    cwmp_param_handler_t *handler = NULL;
    cwmp_error_t err = {};
    cwmp_param_value_t value;
    xml_t **param_value_struct;
    int ret = cwmp_params_notify_cmp(data->t, name, notified_value,
				     &handler, &str_value, &value);
    int forced_param = handler && (handler->notification &
				   (CWMP_NOTIFY_FORCE_INFORM|CWMP_NOTIFY_FORCE_ACTIVE));
    cwmp_params_attributes_t* param_attr = NULL;
    /* NDS_CHANGE (see below)
       int forced_active_param = handler && (handler->notification &
       CWMP_NOTIFY_FORCE_ACTIVE);
    */
    /* If current value of the named parameter differs from the notified
     * value as stored in rg_conf - check also that the parameter was not
     * added already by verifying that it is not marked forced active/inform.
     */
    if (forced || (ret && !forced_param))
    {
	/* Add parameter value to param_list. */
	param_value_struct = xml_add(data->param_list, CWMP_PARAMETER_VALUE_STRUCT);
	xml_set_str(param_value_struct, CWMP_NAME, name);
	cwmp_any_set_xml(handler->type, value,
			 xml_set(param_value_struct, CWMP_VALUE));
	/* Save in sent list */
	param_str_value_list_add(&data->t->sent, name, str_value);
	/* Count only changed parameters which are have been marked as active
	 * (forced or not-forced) or passive notification. Note that !forced
	 * means either passive or not-forced active notification. */

	/* ret != 0 for force inform parameters during bootstrap since there isn't any
	   notified value yet. That would cause the 'if(ret)' below to be taken thus
	   causing a value-change event to appear in the inform. To filter them out
	   the following block is added. The indicators are:
	   1. forced_param + NULL notified value
	   2. no notification is set by ACS.
	   Second condition is required since force param may become active (by ACS) 
	   and active params get NULL notified value when value-change is triggered by
	   the data source.
	*/
	if(forced_param && (NULL == notified_value))
	{
	    param_attr = data->t->cb->get_attributes(data->t->context, name);
	    if((NULL == param_attr) || (CWMP_NOTIFICATION_OFF == param_attr->notification))
	    {
		ret = 0;
	    }
	}

	/* NDS_CHANGE was:
	   if (ret && (!forced || forced_active_param))
	   But that would filter out 'value change' events that origin from a change
	   in FORCE INFORM param. Such params are processed in the force params
	   iteration (i.e. force == 1) only.
	*/
	if (ret)
	{
	    data->params_added++;
	    rg_error(LINFO, "val-change found for param=%s, initializing attrib-set", name);
	    mt_cwmp_check_and_init_active_param(name, str_value);
	}
    }
    if (handler)
    {
	cwmp_any_free(handler->type, value);
    }
    PANOS_VFree(err.str);
    PANOS_VFree(str_value);
    return 0;
}

int cwmp_params_notify_inform(cwmp_param_t *t, xml_t **param_list)
{
	cwmp_params_notify_inform_t data = { t, param_list };

	while (t->sent)
	param_str_value_list_delete(&t->sent);
	cwmp_params_notification_iter(t, 0, cwmp_params_notify_iter_inform, &data);
	return data.params_added;
}

void cwmp_params_notify_inform_response(cwmp_param_t *t)
{
	/* Merge the sent list to acked */
	while (t->sent)
	{
	t->cb->set_notified_value(t->context, t->sent->name,
		t->sent->str_value, 1);
	param_str_value_list_delete(&t->sent);
	}
}

static int can_add(cwmp_param_handler_t *handler, u32 indexes[MAX_CWMP_INDEXES])
{
	return handler->type == CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT &&
	(handler->access & CWMP_PARAM_ACCESS_WRITE) &&
	handler->u.multi_instance_object_cb.add &&
	(!handler->u.multi_instance_object_cb.can_add ||
	handler->u.multi_instance_object_cb.can_add(handler, indexes));
}

static int can_delete(cwmp_param_handler_t *handler,
	u32 indexes[MAX_CWMP_INDEXES])
{
	return handler->type == CWMP_PARAM_TYPE_OBJECT &&
	(handler->access & CWMP_PARAM_ACCESS_WRITE) &&
	handler->delete &&
	(!handler->u.object_cb.can_delete ||
	handler->u.object_cb.can_delete(handler, indexes));
}

static int get_parameter_name_iter_cb(cwmp_param_handler_node_t *node,
	u32 indexes[MAX_CWMP_INDEXES], int n_indexes, void *context)
{
	xml_t **parameter_list = context;
	xml_t **parameter_info_struct =
	xml_add(parameter_list, CWMP_PARAMETER_INFO_STRUCT);
	cwmp_param_handler_t *handler = node->param_handler;
	char *name = cwmp_param_instance_name(handler->name, indexes, n_indexes);
	int writable = handler->access & CWMP_PARAM_ACCESS_WRITE;

	if (handler->type == CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT)
	writable = can_add(handler, indexes);
	else if (handler->type == CWMP_PARAM_TYPE_OBJECT)
	writable = can_delete(handler, indexes);

	xml_set_str(parameter_info_struct, CWMP_NAME, name);
	xml_set_bool(parameter_info_struct, CWMP_WRITABLE, writable);
	str_free(&name);

	return 0;
}


void *cwmp_params_get_parameter_names(void *context, xml_t **args,
	cwmp_session_t *sess)
{
	cwmp_param_t *t = context;
	int xml_err = 0;
	char *path = xml_get_str(args, CWMP_PARAMETER_PATH);
	int next_level = xml_get_bool_full(args, CWMP_NEXT_LEVEL, &xml_err);
	u32 indexes[MAX_CWMP_INDEXES];
	int n_indexes;
	cwmp_param_handler_node_t **node;
	cwmp_error_t err = {};
	xml_t *resp = NULL, **parameter_list;

	if (xml_err)
	{
	err.code = CWMP_ERR_INVALID_ARGS;
	goto Error;
	}

	node = param_handler_search(&t->handlers, path, indexes, &n_indexes, &err);
	if (!node) {
	goto Error;
	}
	if (next_level && is_simple_object_type((*node)->param_handler))
	{
	err.code = CWMP_ERR_INVALID_ARGS;
	goto Error;
	}
	resp = xml_alloc(CWMP_NS(CWMP_GET_PARAMETER_NAMES_RESPONSE));
	parameter_list = xml_set(&resp, CWMP_PARAMETER_LIST);
	cwmp_param_handler_iter(*node,
	next_level ? CWMP_ITER_NEXT_LEVEL : CWMP_ITER_TOP_DOWN, indexes,
	n_indexes, get_parameter_name_iter_cb, parameter_list);
	cwmp_add_array_type_attr(parameter_list,
	CWMP_NS(CWMP_PARAMETER_INFO_STRUCT));
	cwmp_session_method_return(sess, resp);
	return NULL;
Error:
	cwmp_soap_encode_fault(&resp, err.code, err.str);
	cwmp_error_clear(&err);
	cwmp_session_method_return(sess, resp);
	return NULL;
}

typedef struct {
	cwmp_param_status_t *res;
	cwmp_error_t *err;
	int is_add;
} add_delete_object_iter_context_t;

static int add_delete_object_iter_cb(cwmp_param_handler_node_t *node,
	u32 indexes1[MAX_CWMP_INDEXES], int n_indexes, void *context)
{
	cwmp_param_handler_t *handler = node->param_handler;
	add_delete_object_iter_context_t *iter_data = context;
	cwmp_param_status_t res;
	cwmp_param_status_t (*func)(cwmp_param_handler_t *param,
	u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err);

	/* When adding object, avoid adding multi-instance objects childs */
	if (iter_data->is_add &&
	handler->type == CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT)
	{
	return 0;
	}

	/* When removing object, avoid deleting children objects which may not be
	 * deleted. XXX; Note that this does not work in a 3 level delete, since the
	 * lowest level may be deleted even if the second level cannot. Also note
	 * that delete of simple parameters which are children of an object which
	 * cannot be deleted will be executed. We can still live with the above
	 * problems since in current implementation there is no delete function for
	 * simple parameters, nor is there a delete function for more than 2 levels.
	 */
	if (!iter_data->is_add && !can_delete(handler, indexes1))
	return 0;

	func = iter_data->is_add ? handler->u.simple_cb.add : handler->delete;
	if (func)
	{
	res = func(handler, indexes1, iter_data->err);
	if (iter_data->err->code)
		return iter_data->err->code;
	if (res == CWMP_PARAM_STATUS_REBOOT)
		*iter_data->res = CWMP_PARAM_STATUS_REBOOT;
	}

	return 0;
}

void *cwmp_params_add_object(void *context, xml_t **args, cwmp_session_t *sess)
{
	cwmp_param_t *t = context;
	char *object_name = xml_get_str(args, CWMP_OBJECT_NAME);
	u32 indexes[MAX_CWMP_INDEXES], new_index;
	int n_indexes;
	cwmp_param_handler_node_t **node;
	cwmp_param_handler_t *handler;
	cwmp_param_status_t res;
	cwmp_error_t err = {};
	add_delete_object_iter_context_t iter_data = { &res, &err, 1 };
	xml_t *resp = xml_alloc(CWMP_NS(CWMP_ADD_OBJECT_RESPONSE));

	node = param_handler_search(&t->handlers, object_name, indexes, &n_indexes,
	&err);
	if (!node)
	goto Error;
	handler = (*node)->param_handler;
	if (!can_add(handler, indexes))
	{
	/* Error code should be 9006, but 9006 is not defined as possible
	 * fault for AddObject. */
	err.code = CWMP_ERR_INVALID_ARGS;
	goto Error;
	}

	/* Add instance */
	res = handler->u.multi_instance_object_cb.add(handler, indexes, &new_index,
	&err);
	if (err.code)
	goto Error;

	/* Save new instance index */
	indexes[n_indexes++] = new_index;

	/* Iterate over all childs */
	cwmp_param_handler_iter((*node)->son, CWMP_ITER_TOP_DOWN_NO_MULTI_INSTANCE,
	indexes, n_indexes, add_delete_object_iter_cb, &iter_data);
	if (err.code)
	goto Error;

	/* Save ParameterKey */
	t->cb->save_parameter_key(t->context,
	xml_get_str(args, CWMP_PARAMETER_KEY));

	/* Create response */
	xml_set_u32(&resp, CWMP_INSTANCE_NUMBER, new_index);
	xml_set_int(&resp, CWMP_STATUS, res);

	cwmp_session_method_return(sess, resp);
	return NULL;
Error:
	cwmp_soap_encode_fault(&resp, err.code, err.str);
	cwmp_error_clear(&err);
	cwmp_session_method_return(sess, resp);
	return NULL;
}

void *cwmp_params_delete_object(void *context, xml_t **args,
	cwmp_session_t *sess)
{
	cwmp_param_t *t = context;
	char *object_name = xml_get_str(args, CWMP_OBJECT_NAME);
	u32 indexes[MAX_CWMP_INDEXES];
	int n_indexes;
	cwmp_param_handler_node_t **node;
	cwmp_param_handler_t *handler;
	cwmp_param_status_t res = CWMP_PARAM_STATUS_OK;
	cwmp_error_t err = {};
	add_delete_object_iter_context_t iter_data = { &res, &err, 0 };
	xml_t *resp = xml_alloc(CWMP_NS(CWMP_DELETE_OBJECT_RESPONSE));

	node = param_handler_search(&t->handlers, object_name, indexes, &n_indexes,
	&err);
	if (!node)
	goto Error;
	handler = (*node)->param_handler;
	if (!can_delete(handler, indexes))
	{
	/* Error code should be 9006, but 9006 is not defined as possible
	 * fault for DeleteObject. */
	err.code = CWMP_ERR_INVALID_ARGS;
	goto Error;
	}

	/* Iterate over all childs, then the parameter's node */
	cwmp_param_handler_iter(*node, CWMP_ITER_BOTTOM_UP, indexes,
	n_indexes, add_delete_object_iter_cb, &iter_data);
	if (err.code)
	goto Error;

	/* Save ParameterKey */
	t->cb->save_parameter_key(t->context,
	xml_get_str(args, CWMP_PARAMETER_KEY));

	/* Remove parameter attributes */
	t->cb->delete_attributes(t->context, object_name);

	/* Create response */
	xml_set_int(&resp, CWMP_STATUS, res);

	cwmp_session_method_return(sess, resp);

	return NULL;
Error:
	cwmp_soap_encode_fault(&resp, err.code, err.str);
	cwmp_error_clear(&err);
	cwmp_session_method_return(sess, resp);
	return NULL;
}

int cwmp_params_always_exists(struct cwmp_param_handler_t *param,
	u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err)
{
	return 1;
}

/* Find handler+indexes+n_indexes by param name. */
int cwmp_params_find_param(cwmp_param_t *param, char *param_name,
	cwmp_param_handler_t **handler, u32 indexes[MAX_CWMP_INDEXES],
	int *n_indexes)
{
	cwmp_param_handler_node_t *hn = param->handlers;
	cwmp_error_t err = {};
	cwmp_param_handler_node_t **node = param_handler_search(&hn, param_name,
	indexes, n_indexes, &err);

	cwmp_error_clear(&err);
	if (!node)
	return 0;
	*handler = (*node)->param_handler;
	return 1;
}

