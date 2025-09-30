#ifndef __STUB_DEFS_H__
#define __STUB_DEFS_H__

#undef ITEM_SIZE
#define ITEM_SIZE       (64)

#undef VAL_SIZE
#define VAL_SIZE        (1024)

/* Hash table dimension */
#define HASH_STUBS_SIZE (70)

#define FUNCTION_SECTION "FUNCTIONS"

/* The maximum number of instances for one parameter i.e. its array dimension */
#define N_MAX_DIMENSION (10)
#define N_MAX_FIELDS    (10)


#define __MAKE_INSTANCE(_type, prefix_)  _type prefix_##_type
#define __GET_INSTANCE(_type, prefix_)    prefix_##_type

#define MAKE_INSTANCE(_type)             __MAKE_INSTANCE(_type,__)
#define GET_INSTANCE(_type)              __GET_INSTANCE(_type, __)
#define GET_UNION_INSTANCE(_var,_type)   _var.object.GET_INSTANCE(_type)
#define NEW_STUB_TYPE_SPEC(type, n, ...) TypeSpec_t ___##type = {.n_fields = n, {__VA_ARGS__} }
#define GET_FIELD_FMT_CODE(_type, _fmt, _field_str) \
do { \
	int i = 0; \
	(_fmt) = NULL; \
	if (!_field_str) { \
		 (_fmt) = ___##_type.fields_spec[0].format;\
		 break; \
	} \
	do { \
		if (!strcmp(___##_type.fields_spec[i].item_name, (_field_str))) { \
			(_fmt) = ___##_type.fields_spec[i].format; \
			break; \
		} \
		i ++; \
	}while (i < ___##_type.n_fields); \
} while(0)

typedef char *   STRING;

typedef struct OutParam_t {
	char name[ITEM_SIZE];
	int  dimension;
	int  unit_size;
	char *format; /* if different than NULL, then this is a primitive type and use this information
                       * to set the memory with sscanf(), especially important with string that have special convention
                       * to define their length: a string is a pointer of size sizeof(char *) but its length is 
                       * strlen() that is not necesseraly sizeof(char *). Otherwise, this a struct type and use the unit_size with memcpy.
		       */ 
	void *value[N_MAX_DIMENSION];
}OutParam_t;

typedef OutParam_t InParam_t;

typedef struct FieldSpec_t {
	char *format;
	char *item_name;
}FieldSpec_t;

typedef struct TypeSpec_t {
	 int n_fields;
	 FieldSpec_t fields_spec[N_MAX_FIELDS];
}TypeSpec_t;


typedef struct StubSpec_t {
	char symbolName[ITEM_SIZE]; /* for hash collision */
	void *returnValue;
	int nOuts; /* number of out parameters */
	int nIns; /* number of in parameters */
	OutParam_t *pValueList; /* the value for each out parameter */
	InParam_t *pInValueList;
	LIST_ENTRY(struct StubSpec_t) list_ref; /* hash collision */
}StubSpec_t;

typedef struct ConfigChunk_t {
	int  nouts;
	char name[ITEM_SIZE];
	char type[ITEM_SIZE];
	char obj_type[ITEM_SIZE];
	int  dimension;
	int  n_fields;
	char value[VAL_SIZE];
}ConfigChunk_t;


#endif /* __STUB_DEFS_H__ */
