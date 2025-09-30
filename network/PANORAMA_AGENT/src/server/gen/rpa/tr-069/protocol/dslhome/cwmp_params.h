/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 *
 *  rg/pkg/dslhome/cwmp_params.h *
 *
 * This file is Jungo's confidential and proprietary property.
 * This file may not be copied,
 * distributed or otherwise used in any way without
 * the express prior approval of Jungo Ltd.
 * For information contact info@jungo.com
 *
 *
 */

#ifndef _CWMP_PARAMS_H_
#define _CWMP_PARAMS_H_

#include <time.h>
#include <rg_types.h>
#include <xml/rg_xml.h>
#include "cwmp_session.h"
#include "libpan.h"

typedef enum {
	CWMP_PARAM_TYPE_UNDEF = -1,
	CWMP_PARAM_TYPE_OBJECT = 0,
	CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT = 1,
	CWMP_PARAM_TYPE_STRING = 2,
	CWMP_PARAM_TYPE_HEXBINARY = 3,
	CWMP_PARAM_TYPE_INT = 4,
	CWMP_PARAM_TYPE_UNSIGNED_INT = 5,
	CWMP_PARAM_TYPE_BOOLEAN = 6,
	CWMP_PARAM_TYPE_DATETIME = 7,
	CWMP_PARAM_TYPE_BASE64 = 8,
	CWMP_PARAM_TYPE_UNSIGNED_INT_P = 9,  /* Unsigned int pointer. Will not be
					  * freed by the mechanism */
} cwmp_param_type_t;

#if 0
typedef enum {
	CWMP_PARAM_ACCESS_NONE = 0,
	CWMP_PARAM_ACCESS_READ = 1,
	CWMP_PARAM_ACCESS_WRITE = 2, /* For multi-instance objects - this indicates
				  * whether AddObject may be used on this
				  * instance.
				  * For objects - this indicates whether
				  * DeleteObject may be used on this instance.
				  */
	CWMP_PARAM_ACCESS_READ_WRITE =
	CWMP_PARAM_ACCESS_READ|CWMP_PARAM_ACCESS_WRITE,
} cwmp_param_access_t;
#else
typedef unsigned int cwmp_param_access_t;
#define CWMP_PARAM_ACCESS_NONE (0U)
#define CWMP_PARAM_ACCESS_READ (1U)
#define CWMP_PARAM_ACCESS_WRITE (2U)/* For multi-instance objects - this indicates
									 * whether AddObject may be used on this
									 * instance.
									 * For objects - this indicates whether
									 * DeleteObject may be used on this instance.
									 */
#define CWMP_PARAM_ACCESS_READ_WRITE (CWMP_PARAM_ACCESS_READ|CWMP_PARAM_ACCESS_WRITE)

#endif

typedef struct {
	u8 *buf;
	int len;
} cwmp_base64_t;

/* Allocate base64 object and set its buf to a duplicate of provided buf. */
cwmp_base64_t *cwmp_base64_alloc(u8 *buf, int len);
/* Allocate base64 object and set its buf to the provided buf. */
cwmp_base64_t *cwmp_base64_alloc_no_dup(u8 *buf, int len);
/* Free base64 object and its buf. */
void cwmp_base64_free(cwmp_base64_t *b64);

/* Status, as returned from SetParameterValues, AddObject or DeleteObject. */
typedef enum {
	CWMP_PARAM_STATUS_OK = 0,
	CWMP_PARAM_STATUS_REBOOT = 1,
} cwmp_param_status_t;

/* Max number of indexes in parameter name, as defined by DSLHome. E.g. the
 * following name as 2 indexes: "a.4.b.7.kuku". */
#define MAX_CWMP_INDEXES PAN_PARAM_IVECTOR_LEN

/* Union of all possible parameter value types. Used in order to pass values to
 * and from the set and get functions, respectively.
 *
 * Note that ownership of pointers in this union is as follows:
 *
 *  get() functions - allocated by the get() function, released by the caller
 *					of the get() function.
 *  set() functions - allocated and released by the caller of the set()
 *					function. */
typedef union {
	s32 int32;
	u32 uint32;
	int boolean;
	time_t date;
	cwmp_base64_t *base64;
	char *string;
} cwmp_param_value_t;

typedef struct cwmp_param_handler_t cwmp_param_handler_t;

/* Return index after provided index. If index == 0 - return first index.
 * Return 0 when no more indexes exist. */
typedef u32 (*cwmp_get_next_index_t)(struct cwmp_param_handler_t *param,
    u32 indexes[MAX_CWMP_INDEXES], u32 index);
#if 0
typedef enum {
	CWMP_NOTIFY_NONE = 0x0,
	CWMP_NOTIFY_DISABLED = 0x01,
	CWMP_NOTIFY_FORCE_INFORM = 0x02, /* Must appear in Inform message */
	CWMP_NOTIFY_FORCE_ACTIVE = 0x04, /* Active notification regardless of
					  * notification attribute settings */
} cwmp_notify_t;
#else
typedef unsigned int cwmp_notify_t;
#define CWMP_NOTIFY_NONE (0x0U)
#define CWMP_NOTIFY_DISABLED (0x1U)
#define CWMP_NOTIFY_FORCE_INFORM (0x2U)
#define CWMP_NOTIFY_FORCE_ACTIVE (0x4U)
#endif

struct cwmp_param_handler_t {
	char *name; /* Each index is represented as "%u". Object types should have
		 * names ending with ".". */
	cwmp_param_type_t type;
	cwmp_param_access_t access;
	cwmp_notify_t notification;

	/* All functions that accept u32 indexes[MAX_CWMP_INDEXES] use each u32 as
	 * a row index in a table. */

	/* Must be defined for object parameters with write access. */
	cwmp_param_status_t (*delete)(struct cwmp_param_handler_t *param,
	u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err);

	union {
	struct {
		/* The return value is a union of all possible return types. It is
		 * the caller's responsibility to select the correct type. The
		 * function may return an error indication by setting the 'err'
		 * parameter. */
		cwmp_param_value_t (*get)(struct cwmp_param_handler_t *param,
		u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err);
		/* 'value' is a union of all possible types. It is the callee's
		 * responsibility to select the correct type. The function may
		 * return an error by setting the 'err' parameter. */
		cwmp_param_status_t (*set)(struct cwmp_param_handler_t *param,
		u32 indexes[MAX_CWMP_INDEXES], cwmp_param_value_t value,
		cwmp_error_t *err);
		/* Call set with default value. */
		cwmp_param_status_t (*add)(struct cwmp_param_handler_t *param,
		u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err);
	} simple_cb;
	struct {
		/* Return non-zero if the object exists in this instance. Note
		 * that this MUST NOT be set to NULL. err is set only if indexes
		 * point to a non-existing instance. */
		int (*is_exists)(struct cwmp_param_handler_t *param,
		u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err);
		/* If function is NULL or returns a non-zero value - delete may be
		 * called on current parameter instance. */
		int (*can_delete)(struct cwmp_param_handler_t *param,
		u32 indexes[MAX_CWMP_INDEXES]);
	} object_cb;
	struct {
		/* Index iterator for multi-instance parameters */
	    cwmp_get_next_index_t get_next_index;
		/* Return non-zero if the multi-instance object exists. Note that
		 * this MUST NOT be set to NULL. err is set if indexes point to a
		 * non-existing instance. */
		int (*is_exists)(struct cwmp_param_handler_t *param,
		u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err);
		/* Allocate new index and return it in *new_index. Must be defined
		 * if parameter has write access. */
		cwmp_param_status_t (*add)(struct cwmp_param_handler_t *param,
		u32 indexes[MAX_CWMP_INDEXES], u32 *new_index,
		cwmp_error_t *err);
		/* If function is NULL or returns a non-zero value - add may be
		 * called on current parameter instance. */
		int (*can_add)(struct cwmp_param_handler_t *param,
		u32 indexes[MAX_CWMP_INDEXES]);
	} multi_instance_object_cb;
	} u;
	void *data; /* may be used by handlers */
	u32 flags; /* attribute flags for search */
};

#define	CWMP_FLAG_WAN_L3_CONN		0x01U
#define	CWMP_FLAG_L2_BRIDGEABLE		0x02U
#define	CWMP_FLAG_TR069_RPA			0x04U
#define CWMP_FLAG_CONST_PARAM	   0x08U

typedef struct cwmp_param_tag cwmp_param_t;

#define CWMP_NOTIFICATION_OFF 0U
#define CWMP_NOTIFICATION_PASSIVE 1U
#define CWMP_NOTIFICATION_ACTIVE 2U

typedef enum {
	CWMP_ACCESS_NONE = 0x00U, /* Only ACS allowed to change parameter */
	CWMP_ACCESS_SUBSCRIBER = 0x01U, /* Any LAN-side management entity may change
				 * parameter */
	CWMP_ACCESS_LAST = 0x02U
} cwmp_param_write_access_t;

/* Struct to hold GetParameterAttributesStruct data. */
typedef struct {
	uint32_t notification;
	cwmp_param_write_access_t access_list; /* list implemented as bit-wise OR
						* of all accessors. */
} cwmp_params_attributes_t;

/* Struct to hold SetParameterAttributesStruct data. */
typedef struct {
	char *name;
	cwmp_params_attributes_t attrib;
	int notification_change; /* !=  0 if notification should be changed */
	int access_list_change; /* !=  0 if access_list should be changed */
} cwmp_params_set_attributes_t;

/* Callback function that it called for each parameter with the specified
 * notification level. notified_value is the string representation of the value
 * which was sent in the last successfull Inform. Return 0 to continue
 * iterating, non-zero to stop. */
typedef int (*cwmp_params_notification_iter_cb_t)(void *cb_context,
	char *name, char *notified_value);

typedef struct {
	/* Return pointer to a static structure holding current parameter
	 * attribute. */
	cwmp_params_attributes_t *(*get_attributes)(void *context, char *name);

	/* Change parameter attributes. */
	void (*set_attributes)(void *context,
	cwmp_params_set_attributes_t *set_attrib);

	/* Delete parameter attributes. */
	void (*delete_attributes)(void *context, char *name);

	/* If active_only!=0 iterate over all parameters with active notification
	 * (as requested by ACS) only, otherwise over all parameters with any
	 * notification level (as requested by ACS). Return the value returned from
	 * last call to cb. */
	int (*notification_iter)(void *context, int active_only,
	cwmp_params_notification_iter_cb_t cb, void *cb_context);

	/* Get string representation of last notified value of parameter */
	char *(*get_notified_value)(void *context, char *name);

	/* Set string representation of last notified value of parameter. if create
	 * is non-zero - create notified value entry even if not exists. */
	void (*set_notified_value)(void *context, char *name, char *value,
	int create);

	/* Save ParameterKey */
	void (*save_parameter_key)(void *context, char *parameter_key);

	/* Save CommandKey */
	void (*save_command_key)(void *context, char *command_key);

	/* Require reboot after session end. */
	void (*reboot_request)(void *context);
} cwmp_params_cb_t;

cwmp_param_t *cwmp_params_open(cwmp_params_cb_t *cb, void *context);
void cwmp_params_close(cwmp_param_t *t);

/* Fill Inform parameter list with values of all parameters whose value was
 * changed from last notification, and all parameters marked as required for
 * Inform. Return number of changed parameters added. */
int cwmp_params_notify_inform(cwmp_param_t *t, xml_t **param_list);

/* Called when InformResponse is received from ACS */
void cwmp_params_notify_inform_response(cwmp_param_t *t);

/* Register the provided array of parameter handlers. Last array element
 * should have NULL name field. */
void cwmp_params_register(cwmp_param_t *t, cwmp_param_handler_t *handlers);

/* Unregister the provided array of parameter handlers. */
void cwmp_params_unregister(cwmp_param_t *t, cwmp_param_handler_t *handlers);

void *cwmp_params_get_parameter_values(void *context, xml_t **args,
	cwmp_session_t *sess);
void *cwmp_params_set_parameter_values(void *context, xml_t **args,
	cwmp_session_t *sess);
void cwmp_params_get_parameter_value(cwmp_param_t *t,
	char *parameter_name, xml_t **parameter_list, char* xml_tag, cwmp_error_t *err);
void *cwmp_params_get_parameter_attributes(void *context, xml_t **args,
	cwmp_session_t *sess);
void *cwmp_params_set_parameter_attributes(void *context, xml_t **args,
	cwmp_session_t *sess);
void *cwmp_params_get_parameter_names(void *context, xml_t **args,
	cwmp_session_t *sess);
void *cwmp_params_add_object(void *context, xml_t **args, cwmp_session_t *sess);
void *cwmp_params_delete_object(void *context, xml_t **args,
	cwmp_session_t *sess);

/* Helper function which may be used as is_exists. Return 1 always (always
 * exists) */
int cwmp_params_always_exists(struct cwmp_param_handler_t *param,
	u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err);

char *cwmp_param_instance_name(char *name, u32 indexes[MAX_CWMP_INDEXES],
	int n_indexes);

/* Find handler+indexes+n_indexes by param name. */
int cwmp_params_find_param(cwmp_param_t *param, char *param_name,
	cwmp_param_handler_t **handler, u32 indexes[MAX_CWMP_INDEXES],
	int *n_indexes);

/* Set datetime to 0001-01-01T00:00:00Z, which is spec-defined constant
 * for unknown time*/
void cwmp_set_datetime_unknown(xml_t **xml, char *path);
#endif

