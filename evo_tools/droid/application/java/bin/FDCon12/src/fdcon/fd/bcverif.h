
enum {
	T_BOOLEAN = 4,	
	T_CHAR,			
	T_FLOAT,
	T_DOUBLE,		
	T_BYTE,			
	T_SHORT,
	T_INT,			
	T_LONG,
	NUM_PRIM_TYPES = T_LONG - T_BOOLEAN + 1
};


/*
 * ITEM_None never appears on the operand stack, locals or stack map
 * Its never accepted by any type and is used to represent out-of-range
 * elements in locals and operand stack
 */
enum {
	ITEM_Bogus = 0,
	ITEM_Integer,
	ITEM_Float,
	ITEM_Double,
	ITEM_Long,
	ITEM_Null,
	ITEM_InitObject,
	ITEM_Object,
	ITEM_NewObject,
	ITEM_None
};


#define MAX_OPS			128



typedef
struct _meth_info {
	u16 locals;
	u16 ops;
} METHINFO;

typedef
struct _type_map {
	u16 jpc;
	u16 locals;
	u16 ops;
	u8 *localsp;
	u8 *opsp;
} TYPE_MAP;

typedef
struct _bctype {
	u8 type;
	u8 pad;
	u16 info;		/* only used for ITEM_Object and ITEM_NewObject */
} STYPE;

typedef
struct _type_vector {
	u16 max;				/* max number of words */
	u16 len;				/* no of valid words */
	STYPE types[MAX_OPS];	/* types */
	i32 *errp;		/* error indicator */
} TYPE_VEC;


#define TYPE_BOGUS		{ ITEM_Bogus, 0, 0 }

