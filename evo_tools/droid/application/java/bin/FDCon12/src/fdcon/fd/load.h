#ifndef __load_h__
#define __load_h__

#ifdef NEED_BASIC_TYPES
typedef unsigned char u8;
typedef signed char i8;
typedef unsigned short u16;
typedef signed short i16;
typedef unsigned long u32;
typedef signed long i32;
#endif

#define CP_NAME 0
#define CP_TYPE 1

#ifdef TARGET_BUILD
#define FD_ALLOC PDalloc
#define FD_FREE PDfree
#define FD_MSG PDdbg_msg
#define FD_MEMMOVE PDmemmove
#define FD_MEMCPY PDmemcpy
#define FD_MEMSET PDmemset
#else
#define FD_ALLOC malloc
#define FD_FREE free
#define FD_MSG printf
#define FD_MEMMOVE memmove
#define FD_MEMCPY memcpy
#define FD_MEMSET memset
#endif


typedef union CPEntry {
	u16 name_and_type[2];
	u16 index;
	u32 value;
	u8 *str;
} CPEntry;

enum {
    CONSTANT_Unknown = 0,
    CONSTANT_Utf8,
    CONSTANT_Unicode,   /* dummy */
    CONSTANT_Integer,
    CONSTANT_Float,
    CONSTANT_Long,
    CONSTANT_Double,
    CONSTANT_Class,
    CONSTANT_String,
    CONSTANT_Fieldref,
    CONSTANT_Methodref,
    CONSTANT_InterfaceMethodref,
    CONSTANT_NameAndType,
    CONSTANT_Long_Cont, 
    NUM_CONSTANTS
};
typedef i8 CPTag;

typedef struct LoadedMethod {
	CPEntry name;
	u16 type_index;
	u16 access_flags;
	u8 *code;
} LoadedMethod;

typedef struct LoadedField {
	CPEntry name;
	CPEntry type;
	u16 access_flags;
	u16 constant_index;
} LoadedField;

/* The size of LoadedClass should always be a multiple of 4 */
typedef struct LoadedClass {
	CPEntry name;
	CPEntry super_name;

	u16 package_index;
	u16 dummy;

	u16 access_flags;
	u16 num_fields;

	u16 num_methods;
	u16 num_interfaces;

	u16 num_cp;
	u16 max_str_len;

	u32 total_const_len;
	u32 num_data_consts;
	u8 *raw_class_file;
	u32 raw_class_size;
	u8 *end_raw_class;

	CPEntry *cp;
		/* used to hold CP index of defining class for */
		/* field and method ref entries */
	u16 *defining_class;
	u16 *orig_type;
	CPTag *tags;
	i16 *ref_map;

	CPEntry *interfaces;
	LoadedField *fields;
	LoadedMethod *methods;
} LoadedClass;

#define  ROUNDUP4(x)        (((x) + 0x03) & ~0x03)
#define  ROUNDUP2(x)        (((x) + 0x01) & ~0x01)

#define SIG_ARRAY       '['
#define SIG_BEG_CLASS   'L' 
#define SIG_END_CLASS   ';'
#define SIG_BEG_FUNC    '('
#define SIG_END_FUNC    ')'
#define SIG_BOOLEAN     'Z'
#define SIG_BYTE        'B'
#define SIG_CHAR        'C'
#define SIG_SHORT       'S'
#define SIG_INT         'I'
#define SIG_LONG        'J'
#define SIG_VOID        'V'
#define SIG_FLOAT       'F'
#define SIG_DOUBLE      'D'

#define ATT_PUBLIC          0x0001      /* class, fld, meth */
#define ATT_PRIVATE         0x0002      /* fld, meth */
#define ATT_PROTECTED       0x0004      /* fld, meth */
#define ATT_STATIC          0x0008      /* fld, meth */
#define ATT_FINAL           0x0010      /* class, fld, meth */
#define ATT_SYNCHRONIZED    0x0020      /* meth */
#define ATT_SUPER           0x0020      /* class */
#define ATT_VOLATILE        0x0040      /* fld */
#define ATT_TRANSIENT       0x0080      /* fld */
#define ATT_NATIVE          0x0100      /* meth */
#define ATT_INTERFACE       0x0200      /* class */
#define ATT_ABSTRACT        0x0400      /* class, meth */
#define ATT_STRICT          0x0800      /* meth (new in 1.2) */

/*  
    The following attribute flags are defined by the FD class loader.
    They are added to methods and fields after they have been loaded
    from .class files.
 */
    
/* Methods: The method should use the inherited method instead */
#define ATT_USESUPER    ATT_VOLATILE    /* 0x0040 */

/* Fields, Methods: This entity refers to object types */
#define ATT_IS_OBJ       ATT_INTERFACE   /* 0x0200 */

/* Methods: This method refers to data or string constants */
#define ATT_NEED_CLS_CONSTS 0x4000

/* Methods: This method refers to an external method */
#define ATT_IS_EXTERNAL 0x8000

/* Fields: The size of this field's type is 1 word */
/* Methods: The size of this method's return type is 1 word */
#define ATT_ONE_WORD    0x1000

/* Fields: The size of this field's type is 2 words */
/* Methods: The size of this method's return type is 2 words */
#define ATT_TWO_WORDS    0x2000

/* A mask field to access ATT_ONE_WORD or ATT_TWO_WORDS */
#define ATT_SIZEMASK    0x3000

#define IS_CONSTANT(fld) \
	((((fld.access_flags) & (ATT_STATIC + ATT_FINAL)) == \
											(ATT_STATIC + ATT_FINAL)) && \
		(fld.constant_index > 0))
#define IS_STATIC(flg) (((flg) & ATT_STATIC) == ATT_STATIC)
#define IS_OBJECT(flg) (((flg) & ATT_IS_OBJ) == ATT_IS_OBJ)
#define IS_TWO_WORDS(flg) (((flg) & ATT_TWO_WORDS) == ATT_TWO_WORDS)
#define IS_NATIVE(flg) (((flg) & ATT_NATIVE) == ATT_NATIVE)
#define IS_EXTERNAL(flg) (((flg) & ATT_IS_EXTERNAL) == ATT_IS_EXTERNAL)
#define IS_VOID(flg) (((flg) & ATT_SIZEMASK) == 0)
#define IS_ABSTRACT(flg) (((flg) & ATT_ABSTRACT) == ATT_ABSTRACT)
#define IS_FINAL(flg) (((flg) & ATT_FINAL) == ATT_FINAL)
#define IS_PUBLIC(flg) (((flg) & ATT_PUBLIC) == ATT_PUBLIC)
#define IS_PROTECTED(flg) (((flg) & ATT_PROTECTED) == ATT_PROTECTED)
#define IS_PRIVATE(flg) (((flg) & ATT_PRIVATE) == ATT_PRIVATE)

typedef i16 ClassID;
typedef i16 MethodID;
typedef i16 FieldID;

typedef i16 NameID;
#define INVALID_ID (NameID)(-1)
#define INVALID_NAME (NameID)(-1)
#define INVALID_INDEX (i16)(-1)
#define INVALID_OFFSET (u32)(0xFFFFFFFF)

#define SIZEOF_CODEHEADER 2

typedef struct CodeHeader {
	u16 code_len;
} CodeHeader;

typedef struct ExceptionEntry {
	u16 start_pc;
	u16 end_pc;
	u16 handler_pc;
	NameID  catch_type;
} ExceptionEntry;

#define CATCH_ALL (NameID)(-1)

#define CLS_FLAG_ARRAY 0x01
#define CLS_FLAG_CLINIT 0x02
#define CLS_FLAG_PRIM_ARRAY 0x04
#define CLS_FLAG_HAS_INTERFACES 0x08
#define CLS_FLAG_HAS_ABSTRACT_METHS 0x10
#define CLS_FLAG_HAS_FINAL_METHS 0x20
#define CLS_FLAG_NEEDS_CLINIT 0x40
#define CLS_FLAG_MISSING_CLASS 0x80

/* ADD abstract and final flags */

#define IS_ARRAY(clsp) ((((clsp)->flags) & CLS_FLAG_ARRAY) == CLS_FLAG_ARRAY)
#define IS_PRIM_ARRAY(clsp) ((((clsp)->flags) & \
					(CLS_FLAG_ARRAY + CLS_FLAG_PRIM_ARRAY)) \
							== (CLS_FLAG_ARRAY + CLS_FLAG_PRIM_ARRAY))

#define IS_INTERFACE(clsp) (((clsp)->access_flags & ATT_INTERFACE) == \
								ATT_INTERFACE)
#define IS_MISSING(clsp) (((clsp)->flags & CLS_FLAG_MISSING_CLASS) == \
								CLS_FLAG_MISSING_CLASS)
#define HAS_CLINIT(clsp) \
			((((clsp)->flags) & CLS_FLAG_CLINIT) == CLS_FLAG_CLINIT)
#define NEEDS_CLINIT(clsp) \
		((((clsp)->flags) & CLS_FLAG_NEEDS_CLINIT) == CLS_FLAG_NEEDS_CLINIT)

#define COMMON_CLS_FIELDS \
	NameID name; \
	NameID super_name; \
\
	u16 access_flags; \
	u8 flags; \
	u8 num_interfaces; \
\
	u16 num_fields; \
	u16 num_methods; \
\
	u16 num_consts; \
	u16 num_str_consts; \
\
	u8 instance_size; \
	u8 depth; \
	u8 num_instance_obj_fields; \
	u8 num_static_obj_fields; \
\
	u16 instance_flds_offset; \
	u16 static_flds_offset; \
\
	i16 first_field_index; \
	i16 first_method_index; \
\
	i16 first_interface_index; \
	u16 constant_bytes; \
\

typedef struct CommonClass {
	COMMON_CLS_FIELDS
} CommonClass;

/* 
The memory for a PreconClass contains:
	PreconClass structure

*/
	/* the offsets could be pointers if we want */
typedef struct PreconClass {
	COMMON_CLS_FIELDS
	i32 interfaces_offset;
	i32 fields_offset;
	i32 methods_offset;
	i32 constants_offset;
	i32 tmp_str_offset;
	i32 buf_size;
	i32 bytes_used;
	u32 num_bytes_strings;
	u8 *constant_strings;
	LoadedClass *lc;
	i16 clinit_index;

	u8  circ_status;	/* for circularity checking */
						/* 0 - unknown */
						/* 1 - in transit */
						/* 2 - okay */
	u8  intfc_idx;		/* interface idx used during circ check */
	NameID package;
    u32 super_hash;         /* JamesW : added for incremental support */
} PreconClass;

typedef struct FDClass {
	COMMON_CLS_FIELDS
	u32 hash_id;            /* JamesW note : This is the hashed name of this class */
	u16 fd_buffer_id;
	NameID package;
	u32 constants_offset;
    u32 super_hash;         /* JamesW : added for incremental support */
} FDClass;

	/* Never allocate instances of this type - just cast PreconClass */
	/* objects to it to set fields using array-specific names */
typedef struct PreconArray {
	COMMON_CLS_FIELDS
	NameID elem_type;
	NameID base_type;
} PreconArray;

	/* Never allocate instances of this type - just cast FDClass */
	/* objects to it to set fields using array-specific names */
typedef struct FDArray {
	COMMON_CLS_FIELDS
	u32 hash_id;            /* JamesW note : This is the hashed name of this array */
	u16 fd_buffer_id;
	u16 dummy;
	NameID elem_type;
	NameID base_type;
} FDArray;

#define PRECON_CLASS(g, i) (PreconClass *) ((g)->classes[i])
#define PRECON_INTERFACES(pc) (NameID *)((u8 *)(pc) + pc->interfaces_offset)
#define PRECON_FIELDS(pc) (PreconField *)((u8 *)(pc) + pc->fields_offset)
#define PRECON_METHODS(pc) (PreconMethod *)((u8 *)(pc) + pc->methods_offset)
#define PRECON_CONSTANTS(pc) (u32 *)((u8 *)(pc) + pc->constants_offset)
#define PRECON_TMP_STR(pc) (u8 *)((u8 *)(pc) + pc->tmp_str_offset)
#define PRECON_METH_EXCEPS(pm) \
				(ExceptionEntry *)((u8 *)(pm) + pm->exceptions_offset)
#define PRECON_METH_CODE(pm) ((u8 *)(pm) + pm->code_offset)
#define PRECON_METH_REFS(pm) (CPRef *)((u8 *)(pm) + pm->refs_offset)

#define MAX_REF_COUNT (u32)0x3FFF
#define MAX_CODE_LEN (u32)0xFFFF
#define MAX_EXCEP (u32)0xFF
#define MAX_ARGS (u32)0xFF
#define MAX_LOCALS (u32)0xFF
#define MAX_STACK (u32)0xFF
#define MAX_CLS_REF 0x3FF
#define MAX_STATIC_SIZE 0xFFFF
#define MAX_INSTANCE_SIZE 0xFF
#define MAX_INTERFACES (u32)0xFF

#define CP_FIELD_REFERENCE		0x0001
#define CP_METHOD_REFERENCE		0x0002
#define CP_CLASS_REFERENCE		0x0004
#define CP_DATA_REFERENCE		0x0008

/* This structure represents a unique reference to a constant pool entry */
/* in a method's bytecode at offset bytes from the start of the method */
/* ref_val is the value of the refernece - for constants, it is the */
/* original constant pool index.  For classes, fields, and methods, it */
/* is a NameID of the item being referred to. */

#define REF_KIND_MASK	0xF000
#define REF_LEN_MASK	0x0800
#define REF_CLASS_MASK	0x07FF

#define REF_LEN_0		0xF7FF
#define REF_LEN_1		0x0800

#define SET_REF_LEN_0(cprp) ((cprp)->ref_info &= REF_LEN_0)
#define SET_REF_LEN_1(cprp) ((cprp)->ref_info |= REF_LEN_1)

#define IS_REF_LEN_0(cprp) (((cprp)->ref_info & REF_LEN_1) == 0)
#define IS_REF_LEN_1(cprp) (((cprp)->ref_info & REF_LEN_1) == REF_LEN_1)

#define CLR_REF_CLASS(cprp) ((cprp)->ref_info &= ~REF_CLASS_MASK)
#define SET_REF_CLASS(cprp, cls) ((cprp)->ref_info |= ((cls) & REF_CLASS_MASK))

#define CLR_REF_KIND(cprp) ((cprp)->ref_info &= ~REF_KIND_MASK)
#define SET_REF_KIND(cprp, k) ((cprp)->ref_info |= (k))

#define REF_KIND(cprp) ((cprp)->ref_info & REF_KIND_MASK)
#define REF_CLS(cprp) ((ClassID)((cprp)->ref_info & REF_CLASS_MASK))

#define REF_CLASS 0x0000
#define REF_FIELD 0x1000
#define REF_METHOD 0x2000

#define REF_EXTERNAL_FIELD 0x3000
#define REF_EXTERNAL_METHOD 0x4000

#define REF_STRING 0x5000
#define REF_INT 0x6000
#define REF_FLOAT 0x7000
#define REF_LONG 0x8000
#define REF_DOUBLE 0x9000

typedef struct CPRef {
	u16 offset;
	u16 ref_info;
	union {
		u16 cp_index;
		NameID name;
	} ref_val;
	NameID ref_sig;
} CPRef;

typedef struct ExternalRef {
	u16 fd_buffer_id;
	NameID index;
} ExternalRef;

typedef struct SmapEntry {
	u16 jpc;
	u8 locals;
	u8 ops;
	u16 locals_offset;
	u16 ops_offset;
} SmapEntry;

typedef struct PreconMethod {
	NameID name;
	NameID type;

	u16 flags;
	u8 num_exceptions;
	u8 num_args;

	u8 num_locals;
	u8 max_stack;

	u16 ref_count;

	u16 code_len;
	u16 num_smaps;

	i32 exceptions_offset;
	i32 code_offset;
	i32 refs_offset;
	i32 smaps_offset;
} PreconMethod;

typedef struct FDMethod {
	NameID name;
	NameID sig;

	u16 flags;
	u8 num_exceptions;
	u8 num_args;

	u8 num_locals;
	u8 max_stack;
	ClassID owner_cls;

	union {
		i32 code_offset;
		i32 native_index;
	} code;
    u32 name_hash;
    u32 owner_cls_hash;
	u16 fd_buffer_id;
    u16 padding;
    u32 sig_hash;
} FDMethod;

typedef struct PreconField {
	NameID name;
	NameID sig;
	u16 flags;
	u16 offset;
	u16 dummy1;
} PreconField;

typedef struct FDField {
	NameID name;        /* 2 */
	NameID sig;         /* 4 */
	u16 flags;          /* 6 */
	u16 offset;         /* 8 */
	ClassID owner_cls;  /* 10 */
    u16 padding;        /* 12 */ /* JamesW(NDS) : incremental FDR support */
    u32 hash;           /* 16 */ /* JamesW(NDS) : incremental FDR support */
    u32 owner_cls_hash; /* 20 */ /* JamesW(NDS) : incremental FDR support */
} FDField;

/* This is the size of a FDField for >= 2.4 version FDR files */
#define SIZEOF_FDFIELD sizeof(FDField)

#define BUF_SIZE 16*1024
#define CLS_SIZE 100
#define FLD_METH_SIZE 200
#define METH_SIG_SIZE 50

/*
 * A NameTree structure is used to keep track of names of classes,
 * fields, and methods.
 * (why not store string constants in a tree, instead of as constant data?)
 *
 */
typedef struct TreeNode {
	i16 left;
	i16 right;
    u32 offset;
    u32 hash;
} TreeNode;

typedef struct NameBuffer {
	u32 size;
	u32 used;
	u8 *data;
	u8 *base_data;
} NameBuffer;

typedef struct NameTree {
	i16 max_nodes;
	i16 used_nodes;
	i16 top_node;
	i16 top_base_node;
	i16 num_base_nodes;
	TreeNode *nodes;
	TreeNode *base_nodes;
	NameBuffer *buf;
} NameTree;

#define MAX_TREE_NODES 0x7FFF

/* A FDHeader contains all info relating to an existing FD buffer, or one */
/* that has been created a runtime.  Since it is saved as part of the FD */
/* file, it must have a representation with no pointers. */
/* However, FDHeaders created a runtime use pointers, and FDHeaders */
/* read in from disk get a runtime version created which replaces offsets */
/* with pointers, so the VM has a consistent way of accessing FD infomation */

#define FD_MAGIC 0x1A4CD00D
#define FD_MAGIC_SWAP 0x0DD04C1A

/* This is the version number contained in the FDR file produced */
#define FD_MAJOR_VERSION 2
/* JamesW increased minor to 4 for incremental FDR support */
#define FD_MINOR_VERSION 6

/* This is the version number of the FDCON executable */
#define FDCON_MAJOR_VERSION 2
#define FDCON_MINOR_VERSION 6

#define HEADER_BIG_ENDIAN 0x1
#define HEADER_LITTLE_ENDIAN 0x2
#define HEADER_CROSS_ENDIAN 0x4

#define HEADER_NAME_TREES	0x1
#define HEADER_NAME_STRINGS	0x2
#define HEADER_HEAP_ALLOC	0x4

typedef struct FDHeader {

	/* The first 8 words of a FD file are a header which contain info about */
	/* the data which follows. */
//000
	u32 magic; /* 1 */
//004
	u16 major_version; /* 2 */
	u16 minor_version;
//008
	u32 fd_size; /* 3 */
//00c
	u16 fd_header_size; /* 4 */
	u8 byte_order;
	u8 flags;
//010
	u32 crc; /* 5 */
	u32 base_crc; /* 6 */
//018
	u32 reserved1; /* 7 */
	u32 main_class_hash; /* 8 */
//020
	u16 num_classes;
	u16 num_fields;
//024
	u16 num_methods;
	u16 num_interfaces;
//028
	u16 num_clinits;
	u16 num_native_methods;
//02c
	u32 num_bytes_classfiles;
//030
	u16 static_field_size;
	ClassID main_class;
//034
	union {
		u32 cls_offset;
		FDClass *clsp;
	} classes;
//038
	union {
		u32 intf_offset;
		ClassID *intfp;
	} interfaces;
//03c
	union {
		u32 clinit_offset;
		ClassID *clinitp;
	} clinits;
//040
	union {
		u32 fld_offset;
		FDField *fldp;
	} fields;
//044
	union {
		u32 meth_offset;
		FDMethod *methp;
	} methods;
//048
	union {
		u32 const_offset;
		u32 *constp;
	} constants;
//04c
	union {
		u32 natv_offset;
		u32 *natvhashp;
	} native_table;
//050
	union {
		u32 names_offset;
		i16 *namesp;
	} names;
//054
	i32 *static_buffer;
	u32 *static_bitmap;
	u32 num_constants;
//060
	u32 *ldc_cache;
//064
    /* jcw added for incremental support */
    union {
        u32 base_classes_hash_table_offset;
        u32 *base_classes_hash_table_p;
    } base_classes_table;
//068
    /* jcw added for incremental support */
    u32 num_base_classes;
//06c
} FDHeader;

/* A FDLoadInfo holds load-time information relating to a single FD Buffer */
/* Once the FD Buffer has been loaded, the FDLoadInfo is released */

typedef enum {
	LOAD_BEGIN = 0,
	LOAD_IN_PRECON,
	LOAD_IN_CONCEN,
	LOAD_CONCEN_DONE
} FDLoadState;

typedef struct FDLoadInfo {
	u32 total_methods;
	u32 total_fields;
	u32 total_interfaces;
	u32 total_clinits;
	u32 total_classes; /* classes and arrays */
	u32 total_bytecode;
	u32 total_constants;
	u32 total_num_constants;

	u16 max_meths_in_class;
	u16 max_flds_in_class;

	u16 total_static_size;
	u16 fd_buffer_id;

	u32 num_bytes_classfiles;

	ClassID first_cls_id;
	u16 total_native_methods;

	FDHeader *curr_fdbuf;
	u32 curr_fdbuf_size;

		/* Used for incremental loading */
	ExternalRef *external_meths;
	ExternalRef *external_flds;
	u16 num_external_flds;
	u16 num_external_meths;
	FDLoadState load_state;
	i16 save_top;
	u32 save_used;
	i16 save_num_used;
	int skip_finals;
    u32 num_base_classes;       /* jcw added for incremental support */
} FDLoadInfo;

/* FDGlobals holds info relating to all FD buffers loaded */

typedef struct fd_globals {
#ifdef CLASS_LOADING
	NameBuffer buf;
	NameTree *cls_tree;
	NameTree *fld_meth_tree;
	NameTree *meth_sig_tree;
	NameTree the_cls_tree;
	NameTree the_fld_meth_tree;
	NameTree the_meth_sig_tree;

		/* These values are valid for the current FD buffer being loaded */
		/* Their values are reset and recomputed each time a new FD */
		/* buffer is created. */
	FDLoadInfo *curr_load_info;
#endif
	FDClass **classes;
	u16 num_classes;
	u16 max_classes;
	u16 next_buffer_id;
	u16 base_in_rom;
	u16 num_native_meths;
	/* space for a u16 */
	FDHeader **fd_buffers;
} FDGlobals;

#define FDBUF(fdbuf) ((FDHeader *)(fdbuf))

#define CLASSES(fdbuf) (FDBUF(fdbuf)->classes.clsp)
#define INTERFACES(fdbuf) (FDBUF(fdbuf)->interfaces.intfp)
#define CLINITS(fdbuf) (FDBUF(fdbuf)->clinits.clinitp)
#define FIELDS(fdbuf) (FDBUF(fdbuf)->fields.fldp)
#define METHODS(fdbuf) (FDBUF(fdbuf)->methods.methp)
#define CONSTANTS(fdbuf) (FDBUF(fdbuf)->constants.constp)
#define NATIVE_HASH(fdbuf) (FDBUF(fdbuf)->native_table.natvhashp)
#define NAME_DATA(fdbuf) (FDBUF(fdbuf)->native_table.natvhashp)

#define GET_METHOD(fdbuf, i) (FDBUF(fdbuf)->methods.methp + i)
	/* SIZEOF FIX */
#define GET_FIELD(fdbuf, i) ((FDField *)((u8 *)(FDBUF(fdbuf)->fields.fldp) + \
							((i) * SIZEOF_FDFIELD)))

#define CODE_HEADER(m) (CodeHeader *)((m)->code.code_offset + (u8 *)(m))
	/* SIZEOF FIX */
#define BYTECODES(mp, ch) \
	(((u8 *)(ch) + SIZEOF_CODEHEADER) + \
						((mp)->num_exceptions * sizeof(ExceptionEntry)))

#define CLASS_IS_EXTERNAL(g, ci) ((ci) < ((g)->curr_load_info->first_cls_id))
enum {
	CLSID_OBJECT = 0,
	CLSID_STRING,
	CLSID_CLASS,
	CLSID_THREAD,
	CLSID_PRIMARR_Z,
	CLSID_PRIMARR_C,
	CLSID_PRIMARR_F,
	CLSID_PRIMARR_D,
	CLSID_PRIMARR_B,
	CLSID_PRIMARR_S,
	CLSID_PRIMARR_I,
	CLSID_PRIMARR_J,
	FD_errTHROWABLE,
	FD_errEXCEPTION,
	FD_errERROR,
	FD_errRUNTIME,
	FD_errMATH,
	FD_errINDEX,
	FD_errARRAY_INDEX,
	FD_errNEG_ARRAY_SIZE,
	FD_errARRAY_STORE,
	FD_errCLASS_CAST,
	FD_errSTRING_INDEX,
	FD_errNULL_PTR,
	FD_errILLEGAL_MONITOR,
	FD_errILLEGAL_THREAD,
	FD_errILLEGAL_ARG,
	FD_errNUM_FORMAT,
	FD_errNO_SUCH_ELEM,
	FD_errNO_MEMORY,
	FD_errVM_ERROR,
	NUM_CLSID
};

#ifdef DEFINE_CORE_NAMES

/* Classes which are always loaded into the main FD buffer, no matter what */
char *core_classes[] = {
	"java/lang/Object",
	"java/lang/String",
	"java/lang/Class",
	"java/lang/Thread",
	"[Z",
	"[C",
	"[F",
	"[D",
	"[B",
	"[S",
	"[I",
	"[J",
	"java/lang/Throwable",
	"java/lang/Exception",
	"java/lang/Error",
	"java/lang/RuntimeException",
	"java/lang/ArithmeticException",
	"java/lang/IndexOutOfBoundsException",
	"java/lang/ArrayIndexOutOfBoundsException",
	"java/lang/NegativeArraySizeException",
	"java/lang/ArrayStoreException",
	"java/lang/ClassCastException",
	"java/lang/StringIndexOutOfBoundsException",
	"java/lang/NullPointerException",
	"java/lang/IllegalMonitorStateException",
	"java/lang/IllegalThreadStateException",
	"java/lang/IllegalArgumentException",
	"java/lang/NumberFormatException",
	"java/util/NoSuchElementException",
	"java/lang/OutOfMemoryError",
	"java/lang/VirtualMachineError"
};
#endif /* DEFINE_CORE_NAMES */

enum {
	METHNAME_CLINIT = 0,
	METHNAME_INIT,
	METHNAME_MAIN,
	METHNAME_RUN_STUB,
	METHNAME_FINALIZE,
	NUM_METHNAME
};
	
#ifdef DEFINE_CORE_NAMES

char *core_method_names[] = {
	"<clinit>",
	"<init>",
	"main",
	"run_stub",
	"finalize"
};
#endif /* DEFINE_CORE_NAMES */

enum {
	METHSIG_VOID,
	METHSIG_STRING_ARR,
	METHSIG_STRING,
	NUM_METHSIG
};

#ifdef DEFINE_CORE_NAMES
char *core_method_sigs[] = {
	"()V",
	"([Ljava/lang/String;)V",
	"(Ljava/lang/String;)V"
};
#endif /* DEFINE_CORE_NAMES */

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

/* stack map types */
typedef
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
} SM_TYPE;


/* Possible values for the direction argument to ReverseFDBuffer */
#define TO_MY_ENDIANNESS 1
#define TO_OTHER_ENDIANNESS 0

FDerr
check_class_name(u8 *nm, u16 len, u16 *pkg);

#ifdef LOAD_CHECKS
FDerr
check_class_flags(u16 flags);
FDerr
check_field_name(u8 *nm, u16 len);
FDerr
check_method_name(u8 *nm, u16 len);
int
check_access_flags(u16 flags);
FDerr
check_field_flags(u16 cls_flags, u16 flags);
FDerr
check_method_flags(i16 meth_name, u16 cls_flags, u16 flags);
FDerr
check_field_type(u8 *sig, u16 len, u16 *size, int is_return);
FDerr
check_method_desc(u8 *sig, u16 len);
FDerr
check_utf8(u8 *p);
FDerr
check_cp_entry(LoadedClass *lc, u16 i, CPTag expected);
FDerr
check_final_methods(FDGlobals *gp, FDHeader *fdbuf);
#endif
#if defined(CLASS_LOADING) || defined(CLDC)
int
is_subclass(FDGlobals *gp, ClassID src_cls, ClassID ref_cls);
FDerr
check_member_access(FDGlobals *gp, ClassID src_cls, NameID src_pkg, 
					ClassID ref_cls, NameID ref_pkg, u16 flags, u8 instr);
#endif

u8 *
load_constant_pool(u8 *cfile, LoadedClass *lc, u8 *last_byte, FDerr *errp);

u8 *
load_methods(u8 *file_ptr, LoadedClass *lc, FDerr *errp);

LoadedClass *
load_class_data(u8 *cfile, u32 cfile_len, FDerr *errp);

u8 *
load_fields(u8 *file_ptr, LoadedClass *lc, FDerr *errp);

NameID
add_object_sig(FDGlobals *gp, u8 *sig_str);

u8 *
find_attribute(u8 *file_ptr, LoadedClass *lc, u8 *attr_name, u16 num_attrs, 
				u8 **attr, u32 *attrlenp, FDerr *errp);
				
u8 *
load_interfaces(u8 *file_ptr, LoadedClass *lc);

u8 *
get_arg_size(u8 *sig_str, int *sizep);

i32
add_args_in_sig(FDGlobals *gp, u8 *sig_str, int *is_obj, u16 *retval_size);

u8*
get_variable_oplen(u8 *code_ptr, u8 *start_ptr, u8 *max);

u16
find_cp_reference(LoadedClass *lc, u8 *code_ptr, u16 *cp_index, u16 *ref_len,
				FDerr *errp);

PreconClass *
check_size(PreconClass *pc, u32 sz);

int
preconcentrate_fields(FDGlobals *gp, PreconClass **ppc, FDerr *errp);

int
preconcentrate_methods(FDGlobals *gp, PreconClass **ppc, FDerr *errp);

int
preconcentrate_bytecodes(FDGlobals *gp, PreconClass **ppc, u8 *code_ptr, 
							u16 meth_index, FDerr *errp);

int
preconcentrate_typelist(FDGlobals *gp, PreconClass *pc,
							u8 *srcp, u8 *dstp, int count);

int
preconcentrate_stackmap(FDGlobals *gp, PreconClass **ppc, u8 *attrp, 
							u32 attrlen, u16 meth_index);

int
preconcentrate_exceptions(FDGlobals *gp, PreconClass **ppc, u8 **code_ptrp, 
							u16 meth_index, FDerr *errp);

PreconClass *
preconcentrate_class(FDGlobals *gp, int cls, u8 *cfile, u32 cfile_len,
						u8 *cls_name, FDerr *errp);

PreconClass *
preconcentrate_array(FDGlobals *gp, int cls, u8 *cname);

PreconClass *
preconcentrate_missing_class(FDGlobals *gp, u8 *cls_name, int cls, FDerr *errp);

int
preconcentrate_constants(FDGlobals *gp, PreconClass **ppc);

FDerr
concentrate_methods(FDGlobals *gp, FDMethod *dest_meths, 
					PreconMethod *src_meths,
					FDClass *clsp, u8 **dest_bytecodes, ClassID owner,
					u32 *natv_hash, i32 *natv_hash_idx,
                    FDLoadInfo *info);
					
FDerr
concentrate_classes(FDGlobals *gp, FDLoadInfo *info, FDHeader *fdbuf);

void concentrate_external_refs(FDGlobals *gp, FDLoadInfo *info, FDHeader *fdbuf);

ClassID
calculate_class_order(FDGlobals *gp, ClassID *order, ClassID cls, i16 delta,
					  ClassID *map, FDClass **clist);
					  
int
order_fields(FDGlobals *gp, ClassID *cls_order);

int
order_classes(FDGlobals *gp);

void
calculate_superclasses(i16 num_classes, PreconClass **clsp, ClassID first_cls, 
						ClassID *supers);
						
i16
order_clinit_helper(FDGlobals *gp, ClassID cls, i16 num_classes, 
					ClassID first_cls, ClassID *order, ClassID *supers);

int
order_clinits(FDGlobals *gp, FDHeader *fd_buffer);

#ifdef LOAD_CHECKS
i16
find_referred_class(FDGlobals *gp, CPRef *ref, PreconClass *ref_cls);
#endif

i16
find_referred_field(FDGlobals *gp, CPRef *ref, PreconClass *ref_cls, 
					ClassID ref_clsid, PreconMethod *pm, u8 instr);

i16
find_referred_method(FDGlobals *gp, CPRef *ref, PreconClass *ref_cls, 
					ClassID ref_clsid, u8 instr);

i16
find_external_referred_method(FDGlobals *gp, CPRef *ref, PreconClass *ref_cls,
								ClassID ref_clsid, u8 instr);

i16
find_external_referred_field(FDGlobals *gp, CPRef *ref, PreconClass *ref_cls,
								ClassID ref_clsid, u8 instr);

int
reset_cp_references(FDGlobals *gp);

int
initialize_fd_header(FDHeader *fd_buf, FDLoadInfo *info, u32 buffer_size);

void
make_native_inits(FDGlobals *gp, FDLoadInfo *info, ClassID cls);
					
void
copy_mem(void *dest, void *src, u32 bytes);

u16
string_len(const u8 *str);

int
string_cmp(const u8 *s1, const u8 *s2);

void
sort_u32(u32 num_elems, u32 *data);

u32 
remove_duplicates(u32 num_elems, u32 *data);

u32
hash_string(u8 *str);

u32
hash_array(u8 *name);

u32
hash_class(u8 *name);

u32
hash_method(u8 *cname, u8 *mname, u8 *sig);

u8 *
resolve_cp_name(u16 i, LoadedClass *lc, CPTag expected);

FDerr
resolve_cp(LoadedClass *lc);

void
resolve_lc(LoadedClass *lc, FDerr *errp);

int
init_tree(NameTree *tree, NameBuffer *buf, i16 size);

int
init_trees(FDGlobals *gp, u16 buf_size, i16 cls_size, i16 fld_meth_size, i16 meth_sig_size);

#define find_tree_str(t, s) find_tree_node(t, s, 0, 0)

i16
find_tree_node(NameTree *tree, u8 *str, i16 *parent_index, int *compare);

i16
add_tree_node(NameTree *tree, u8 *str);

i16
add_new_node(NameTree *tree, u8 *str, i16 parent_index, int compare);

u8 *
get_tree_node(NameTree *tree, i16 i);

void
loader_init(FDGlobals *gp);

void
loader_cleanup(FDGlobals *gp);

FDerr
init_base_classes(FDGlobals *gp, FDHeader *base_fd, u16 extra_classes);

FDerr
loader_start(FDGlobals *gp);

FDerr
loader_end(FDGlobals *gp);

void
loader_fail(FDGlobals *gp);

i16
add_class_name(FDGlobals *gp, u8 *str);

int
add_class_to_list(FDGlobals *gp, PreconClass *clsp);

int
concentrate_fd_buffer(FDGlobals *gp, char *main_class);

FDerr
count_external_refs(FDGlobals *gp);

NameID
find_external_field(FDGlobals *gp, CPRef *ref, PreconClass *ref_cls, 
					u16 *ret_buffer_id);

NameID
find_external_method(FDGlobals *gp, CPRef *ref, PreconClass *ref_cls,
					u16 *ret_buffer_id);
void
convert_fdbuf_to_offsets(FDHeader *old_fd, FDHeader *new_fd);

void
convert_fdbuf_to_pointers(FDHeader *old_fd, FDHeader *new_fd);

void
swap_u32(u32 *data);

void
byteswap_fd_buffer(FDHeader *fdbuf, int direction);

FDerr
add_fdbuf_to_list(FDGlobals *gp, FDHeader *fdbuf);

FDerr
add_classes_to_list(FDGlobals *gp, FDHeader *fdbuf);

#if !defined(TARGET_BUILD) || (defined(DEBUG) && defined(CLASS_LOADING))
FDerr
load_incremental_names(FDGlobals *gp, FDHeader *fdbuf);
#endif

#ifndef READ_FUNCS
#define READ_FUNCS 1
#endif

#if READ_FUNCS
#define read_u32 read_u32
#define read_u16 read_u16
u8 *
read_u32(u32 *valp, u8 *src);
u8 *
read_u16(u16 *valp, u8 *src);
#else
#define read_u32(valp, src) \
(*(valp) = ((u32)((u8 *)src)[0] << 24) | ((u32)((u8 *)src)[1] << 16) | \
           ((u32)((u8 *)src)[2] << 8) | ((u32)((u8 *)src)[3]), \
		   (((u8 *)src)+4))
#define read_u16(valp, src) \
(*(valp) = (((u8 *)src)[0] << 8) | (((u8 *)src)[1]), (((u8 *)src)+2))
#endif


#endif /* __load_h__ */

#ifdef FIELD_SIZES

u8 fdheader_flds[] = 
{
	(u8)sizeof(u32), /* magic */
	(u8)sizeof(u16), /* major_version */
	(u8)sizeof(u16), /* minor_version */
	(u8)sizeof(u32), /* fd_size */
	(u8)sizeof(u16), /* fd_header_size */
	(u8)sizeof(u8), /* byte_order */
	(u8)sizeof(u8), /* flags */
	(u8)sizeof(u32), /* crc */
	(u8)sizeof(u32), /* base_crc */
	(u8)sizeof(u32), /* reserved1 */
	(u8)sizeof(u32), /* reserved2 */
	(u8)sizeof(u16), /* num_classes */
	(u8)sizeof(u16), /* num_fields */
	(u8)sizeof(u16), /* num_methods */
	(u8)sizeof(u16), /* num_interfaces */
	(u8)sizeof(u16), /* num_clinits */
	(u8)sizeof(u16), /* num_native_methods */
	(u8)sizeof(u32), /* num_bytes_classfiles */
	(u8)sizeof(u16), /* static_field_size */
	(u8)sizeof(ClassID), /* main_class */
	(u8)sizeof(u32), /* cls_offset */
	(u8)sizeof(u32), /* intf_offset */
	(u8)sizeof(u32), /* clinit_offset */
	(u8)sizeof(u32), /* fld_offset */
	(u8)sizeof(u32), /* meth_offset */
	(u8)sizeof(u32), /* const_offset */
	(u8)sizeof(u32), /* natv_offset */
	(u8)sizeof(u32), /* names_offset */
    /* JCW (NDS) NOTE : The num_constants field must also be swapped, and in order to
       make the swap code read this field, the preceeeding two pointers must also be 
       swapped - note that these are initialised after the swapping code so this does
       not matter */
	(u8)sizeof(i32 *),  /* JCW (NDS) added for *static_buffer */
	(u8)sizeof(u32 *),  /* JCW (NDS) added for *static_bitmap */
	(u8)sizeof(u32),     /* JCW (NDS) added for num_constants */
    (u8)sizeof(u32 *),  /* JCW (NDS) added for *ldc_cache */
    (u8)sizeof(u32),    /* JCW added for base_classes_hash_table_offset */
    (u8)sizeof(u32),    /* JCW added for num_base_classes */
};

u8 fdmethod_flds[] = {
	(u8)sizeof(NameID), /* name */
	(u8)sizeof(NameID), /* sig */
	(u8)sizeof(u16),    /* flags */
	(u8)sizeof(u8),     /* num_exceptions */
	(u8)sizeof(u8),     /* num_args */
	(u8)sizeof(u8),     /* num_locals */
	(u8)sizeof(u8),     /* max_stack */
	(u8)sizeof(ClassID),/* owner_cls */
	(u8)sizeof(i32),    /* code_offset */
	(u8)sizeof(u32),    /* name_hash */
    (u8)sizeof(u32),    /* owner_cls_hash */
    (u8)sizeof(u16),    /* fd_buffer_id */
    (u8)sizeof(u16),    /* padding */
    (u8)sizeof(u32),    /* sig_hash */
};

u8 fdfield_flds[] = {
	(u8)sizeof(NameID), /* name */
	(u8)sizeof(NameID), /* sig */
	(u8)sizeof(u16),    /* flags */
	(u8)sizeof(u16),    /* offset */
	(u8)sizeof(ClassID),/* owner_cls */
    (u8)sizeof(u16),    /* padding */
    (u8)sizeof(u32),    /* hash */
    (u8)sizeof(u32),    /* owner_cls_hash */
};

u8 fdclass_flds[] = {
	(u8)sizeof(NameID), /* name */
	(u8)sizeof(NameID), /* super_name */
	(u8)sizeof(u16), /* access_flags */
	(u8)sizeof(u8), /* flags */
	(u8)sizeof(u8), /* num_interfaces */
	(u8)sizeof(u16), /* num_fields */
	(u8)sizeof(u16), /* num_methods */
	(u8)sizeof(u16), /* num_consts */
	(u8)sizeof(u16), /* num_str_consts */
	(u8)sizeof(u8), /* instance_size */
	(u8)sizeof(u8), /* depth */
	(u8)sizeof(u8), /* num_instance_obj_fields */
	(u8)sizeof(u8), /* num_static_obj_fields */
	(u8)sizeof(u16), /* instance_flds_offset */
	(u8)sizeof(u16), /* static_flds_offset */
	(u8)sizeof(i16), /* first_field_index */
	(u8)sizeof(i16), /* first_method_index */
	(u8)sizeof(i16), /* first_interface_index */
	(u8)sizeof(u16), /* constant_bytes */
	(u8)sizeof(u32), /* hash_id */
	(u8)sizeof(u16), /* fd_buffer_id */
	(u8)sizeof(u16), /* dummy */
	(u8)sizeof(u32), /* constants_offset */
    (u8)sizeof(u32), /* super_hash */
};

u8 fdtreenode_flds[] = {
	(u8)sizeof(i16), /* left */
	(u8)sizeof(i16), /* right */
	(u8)sizeof(u32), /* offset */
	(u8)sizeof(u32), /* hash */
};

#endif
