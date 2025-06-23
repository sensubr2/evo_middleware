#ifndef __load_h__
#define __load_h__

#ifdef NEED_BASIC_TYPES
typedef unsigned char u8;
typedef signed char i8;
typedef unsigned short u16;
typedef signed short i16;
#ifdef ENABLE_LP64_SUPPORT
typedef unsigned int u32;
typedef signed int i32;
#else
typedef unsigned long u32;
typedef signed long i32;
#endif
#endif

#define MAX_BUFFER_SIZE 0xFFFF
#define MAX_TREE_NODES 0xFFFF

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
	#ifndef WIN32
		#include "diag_log.h"
		extern DIAG_LOG_uiSegmentId_t      g_GRE_segment_id;
		#define FD_MSG(params) DIAG_DECLARE_FUNCTION ("VMLoad");DIAG_LOG_ERROR(g_GRE_segment_id,params);
	#else
		#define FD_MSG(params) EPGE_DBG(params)
	#endif /*WIN32*/
#else
	#define FD_MSG(params) EPGE_DBG(params)
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/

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

/* Fields: The size of this field's type is 1 word */
/* Methods: The size of this method's return type is 1 word */
#define ATT_ONE_WORD        0x1000

/* Fields: The size of this field's type is 2 words */
/* Methods: The size of this method's return type is 2 words */
#define ATT_TWO_WORDS       0x2000

/* A mask field to access ATT_ONE_WORD or ATT_TWO_WORDS */
#define ATT_SIZEMASK        0x3000

/* Methods: This method refers to data or string constants */
#define ATT_NEED_CLS_CONSTS 0x4000

/* Methods: This method refers to an external method */
#define ATT_IS_EXTERNAL     0x8000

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

typedef u16 ClassID;
typedef u16 MethodID;
typedef u16 FieldID;
typedef u16 NameID;

#define INVALID_ID_U16 (0xFFFF)
#define INVALID_ID (NameID)(-1)
#define INVALID_NAME (NameID)(-1)
#ifndef INVALID_INDEX
#define INVALID_INDEX (i16)(-1)
#endif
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

#ifdef DIRECTV
/* Use faster hashtable-based approach for DirecTV.  This is
 * significantly faster for very large java apps (such as the
 * JavaEPG), but it uses more memory: 4096 bytes for the hashtable
 * plus 4 bytes per class.
 *
 * There's no reason why this wouldn't also work for non-DirecTV code,
 * provided the extra memory requirements are deemed tolerable.  (The
 * hashtable size could probably be reduced somewhat, while still
 * retaining a lot of its benefit.) */
#define USE_CLASS_HASHTABLE
#endif

#ifdef USE_CLASS_HASHTABLE
#define CLASS_HASHTABLE_SIZE 1024
#define CLASS_HASH(n) ((n)%CLASS_HASHTABLE_SIZE)
#endif /*USE_CLASS_HASHTABLE*/


/* DCL : Maximum number of allowed dynamic fdrs loading */
#ifndef MAX_NUM_ALLOWED_DYN_FDRS
    /* Define the value only if it is not defined with project specific value */
    #define MAX_NUM_ALLOWED_DYN_FDRS     (1)
#endif

/* DCL : Define the max number of allowed classes for one FDR in DCL */
#ifndef MAX_NUM_CLASSES_IN_DYN_FDR
    /* Define the value only if it is not defined with project specific value */
    #define MAX_NUM_CLASSES_IN_DYN_FDR     (100)
#endif


/* Define to specify the default number of FDR's loaded in JVM
(Base fdr + incremental fdr) */
#define MAX_DEFAULT_FDR_LOADING     (2)

/* Define to specify the max number of FDR's loaded in JVM
(max num of new fdr's loaded + default fixed fdr's count)*/
#define MAX_ALLOWED_FDR_LOADING     (MAX_DEFAULT_FDR_LOADING + MAX_NUM_ALLOWED_DYN_FDRS)

/* Class start offset for the dynamic loaded fdr's with the given fdr buffer id */
#define CLASS_START_OFFSET(gp,fdr_index) ((gp->fd_buffers[0]->num_classes + gp->fd_buffers[1]->num_classes) \
                                             + ((fdr_index - MAX_DEFAULT_FDR_LOADING) * MAX_NUM_CLASSES_IN_DYN_FDR))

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
    u16 first_field_index; \
    u16 first_method_index; \
\
    u16 first_interface_index; \
    u16 constant_bytes; \
\

/* This is the size of a FDClass for >= 2.4 version FDR files (added super_hash) */

typedef struct FDClass {
    COMMON_CLS_FIELDS
    u32 hash_id;
    u16 fd_buffer_id;
    NameID package;
    u32 constants_offset;
    u32 super_hash;         /* JamesW : added for incremental support */
} FDClass;

/* This is the size of a FDClass for <= 2.3 version FDR files */
#define SIZEOF_2_3_FDCLASS 44

#define SIZEOF_FDCLASS sizeof(FDClass)

/* This struct has the same format regardless of FDR version. It is used as the type for
   the FDGlobals.classes array so that this array can be directly indexed regardless of
   FDR version.  */
typedef struct {
    COMMON_CLS_FIELDS
    u32 hash_id;
    u16 fd_buffer_id;
    NameID package;
    u32 constants_offset;
} Class;

/* Never allocate instances of this type - just cast FDClass */
/* objects to it to set fields using array-specific names */
typedef struct FDArray {
    COMMON_CLS_FIELDS
    u32 hash_id;
    u16 fd_buffer_id;
    u16 dummy;
    NameID elem_type;
    NameID base_type;
} FDArray;

typedef struct _METHOD_NAME_ID_ {
    NameID name;            /* 2 */
    NameID sig;             /* 4 */
}METHOD_NAME_ID;

typedef struct FDMethod {
    union {
        METHOD_NAME_ID  name_id;
        u32             pseudo_sig;
    }meth_prop;             /* 4 */

    u16 flags;              /* 6 */
    u8 num_exceptions;      /* 7 */
    u8 num_args;            /* 8 */

    u8 num_locals;          /* 9 */
    u8 max_stack;           /* 10 */
    ClassID owner_cls;      /* 12 */

    union {
        i32 code_offset;
        i32 native_index;
    } code;                 /* 16 */
    u32 name_hash;          /* 20 */
    u32 owner_cls_hash;     /* 24 */
    u16 fd_buffer_id;       /* 26 */
    u16 padding;            /* 28 */
    u32 sig_hash;           /* 32 */
} FDMethod;

/* This is the size of a FDMethod for <= 2.3 version FDR files. Note that the hash field
   of the FDMethod struct does not exist in this version of the FDR file */
#define SIZEOF_2_3_FDMETHOD 16

/* This is the size of a FDMethod for >= 2.4 version FDR files */
#define SIZEOF_FDMETHOD sizeof(FDMethod)

typedef struct FDField {
    NameID name;        /* 2 */
    NameID sig;         /* 4 */
    u16 flags;          /* 6 */
    u16 offset;         /* 8 */
    ClassID owner_cls;  /* 10 */
    u16 padding;        /* 12 */ /* JamesW added for incremental FDR support */
    u32 hash;           /* 16 */ /* JamesW added for incremental FDR support */
    u32 owner_cls_hash; /* 20 */ /* JamesW added for incremental FDR support */
} FDField;

/* This is the size of a FDField for <= 2.3 version FDR files. Note that the padding and hash fields
   of the FDField struct do not exist in this version of the FDR file */
#define SIZEOF_2_3_FDFIELD 10

/* This is the size of a FDField for >= 2.4 version FDR files */
#define SIZEOF_FDFIELD sizeof(FDField)

/*
 * A NameTree structure is used to keep track of names of classes,
 * fields, and methods.
 * (why not store string constants in a tree, instead of as constant data?)
 *
 */

/* The size of a 2.3 FDR TreeNode struct - padding & hash are missing in this version */

#define SIZEOF_2_3_TREENODE (6)

/* FDR version 2.4 TreeNode struct. Used for backwards compatability */
typedef struct TreeNode24 {
    i16 left;
    i16 right;
    u16 offset;
    u16 padding;
    u32 hash;
} TreeNode24;

typedef struct TreeNode {
    u16 left;       /* 2 */
    u16 right;      /* 4 */
    u32 offset;     /* 8 */
    u32 hash;       /* 12 */
} TreeNode;

typedef struct NameBuffer {
    u32 size;       /* JamesW : CQ20243 : increased to 32 bit. Note this is not stored in the FDR file */
    u32 used;       /* JamesW : CQ20243 : increased to 32 bit. Note this is not stored in the FDR file */
    u8 *data;
    u8 *base_data;
#ifdef FEATURE_DYNAMIC_CLASS_LOADING
    u8 *dyn_fdr_data[MAX_NUM_ALLOWED_DYN_FDRS];
#endif
} NameBuffer;

typedef struct NameTree {
    u16 max_nodes;
    u16 used_nodes;
#ifdef FEATURE_DYNAMIC_CLASS_LOADING
    i16 dyn_fdr_used_nodes[MAX_NUM_ALLOWED_DYN_FDRS];        /* This is filled with used node info from NEW inc fdr */
#endif
    u16 top_node;
    u16 top_base_node;
    u16 num_base_nodes;
    TreeNode *nodes;
    TreeNode *base_nodes;
#ifdef FEATURE_DYNAMIC_CLASS_LOADING
    TreeNode *dyn_fdr_nodes[MAX_NUM_ALLOWED_DYN_FDRS];       /* This contain NEW incrimental fdr info */
#endif
    NameBuffer *buf;
} NameTree;

/* A FDHeader contains all info relating to an existing FD buffer, or one */
/* that has been created a runtime.  Since it is saved as part of the FD */
/* file, it must have a representation with no pointers. */
/* However, FDHeaders created a runtime use pointers, and FDHeaders */
/* read in from disk get a runtime version created which replaces offsets */
/* with pointers, so the VM has a consistent way of accessing FD infomation */

#define FD_MAGIC 0x1A4CD00D
#define FD_MAGIC_SWAP 0x0DD04C1A

#define FD_MAJOR_VERSION 2
/* JamesW increased to 4 for incremental FDR support */
/* JamesW increased to 5 to cope with 32 bit NameTree.offset field */
/* JamesW increased to 6 for correctly swapped num_base_classes
            and base_classes_table in FD header */
/*minor ver 13 - For increasing the class llimit to 64K*/

/* NOTE : If you change this, please also review minorVersionOK() in mchai.c! */
#define FD_MINOR_VERSION 14 /*For optimizing .zip or .jar read time,
							 setting FDField.padding to 0 instead of garbage value
							 and using std string compare.
							 CQ ULive02234846*/

/* NOTE : if this struct changes please review the "magic" in swap.c for the 2.2 FDR version
   as well as the fdheader_flds array in this file!*/

/*fdcon is compiled as 32 bit executable. The Data in FDR file will always be as per 32 bit.
   This data will be converted to FDHeader at run time.*/
typedef struct FDHeader_FDR_File_Data {

    /* The first 8 words of a FD file are a header which contain info about */
    /* the data which follows. */

    u32 magic; /* 1 */

    u16 major_version; /* 2 */
    u16 minor_version;

    u32 fd_size; /* 3 */

    u16 fd_header_size; /* 4 */
    u8 byte_order;
    u8 flags;

    u32 crc; /* 5 */
    u32 base_crc; /* 6 */

    u32 vm_version; /* 7 */
    u32 main_class_hash; /* 8 */

    u16 num_classes;
    u16 num_fields;

    u16 num_methods;
    u16 num_interfaces;

    u16 num_clinits;
    u16 num_native_methods;

    u32 num_bytes_classfiles;

    u16 static_field_size;
    ClassID main_class;

    union {
        u32 cls_offset;
    } classes;

    union {
        u32 intf_offset;
    } interfaces;

    union {
        u32 clinit_offset;
    } clinits;

    union {
        u32 fld_offset;
    } fields;

    union {
        u32 meth_offset;
    } methods;

    union {
        u32 const_offset;
    } constants;

    union {
        u32 natv_offset;
    } native_table;

    union {
        u32 names_offset;
    } names;

    i32 static_buffer_dummy;
    u32 static_bitmap_dummy;
    u32 num_constants;
    u32 ldc_cache_dummy;
    /* jcw added for incremental support */
    union {
        u32 base_classes_hash_table_offset;
    } base_classes_table;
    /* jcw added for incremental support */
    u32 num_base_classes;
} FDHeader_FDR_File_Data;


typedef struct FDHeader {

    /* The first 8 words of a FD file are a header which contain info about */
    /* the data which follows. */

    u32 magic; /* 1 */

    u16 major_version; /* 2 */
    u16 minor_version;

    u32 fd_size; /* 3 */

    u16 fd_header_size; /* 4 */
    u8 byte_order;
    u8 flags;

    u32 crc; /* 5 */
    u32 base_crc; /* 6 */

    u32 vm_version; /* 7 */
    u32 main_class_hash; /* 8 */

    u16 num_classes;
    u16 num_fields;

    u16 num_methods;
    u16 num_interfaces;

    u16 num_clinits;
    u16 num_native_methods;

    u32 num_bytes_classfiles;

    u16 static_field_size;
    ClassID main_class;

    union {
        u32 cls_offset;
        FDClass *clsp;
    } classes;

    union {
        u32 intf_offset;
        ClassID *intfp;
    } interfaces;

    union {
        u32 clinit_offset;
        ClassID *clinitp;
    } clinits;

    union {
        u32 fld_offset;
        FDField *fldp;
    } fields;

    union {
        u32 meth_offset;
        FDMethod *methp;
    } methods;

    union {
        u32 const_offset;
        u32 *constp;
    } constants;

    union {
        u32 natv_offset;
        u32 *natvhashp;
    } native_table;

    union {
        u32 names_offset;
        u16 *namesp;
    } names;

    i32 *static_buffer;
    u32 *static_bitmap;
    u32 num_constants;
    u32 *ldc_cache;
    /* jcw added for incremental support */
    union {
        u32 base_classes_hash_table_offset;
        u32 *base_classes_hash_table_p;
    } base_classes_table;
    /* jcw added for incremental support */
    u32 num_base_classes;
} FDHeader;


/* FDGlobals holds info relating to all FD buffers loaded */

typedef struct fd_globals {
#if defined (NAME_TREES)
    NameBuffer buf;
    NameTree *cls_tree;
    NameTree *fld_meth_tree;
    NameTree *meth_sig_tree;
    NameTree the_cls_tree;
    NameTree the_fld_meth_tree;
    NameTree the_meth_sig_tree;

#endif
    Class **classes;
#ifdef USE_CLASS_HASHTABLE
    int *hash_next; /* next index in FDGlobals::classes[], or -1 at end of list */
    /* (can't put hash_next inside the Class struct, as it gets cast from an FDClass) */
#endif /*USE_CLASS_HASHTABLE*/
    u16 num_classes;
    u16 max_classes;
    u16 next_buffer_id;
    u16 base_in_rom;
    u16 num_native_meths;
    /* space for a u16 */
    FDHeader **fd_buffers;
#ifdef USE_CLASS_HASHTABLE
    int hashtable[CLASS_HASHTABLE_SIZE];
#endif /*USE_CLASS_HASHTABLE*/
} FDGlobals;

#define FDBUF(fdbuf) ((FDHeader *)(fdbuf))

#define CLASSES(fdbuf) (FDBUF(fdbuf)->classes.clsp)
#define INTERFACES(fdbuf) (FDBUF(fdbuf)->interfaces.intfp)
#define CLINITS(fdbuf) (FDBUF(fdbuf)->clinits.clinitp)
#define FIELDS(fdbuf) (FDBUF(fdbuf)->fields.fldp)
#define METHODS(fdbuf) (FDBUF(fdbuf)->methods.methp)
#define CONSTANTS(fdbuf) (FDBUF(fdbuf)->constants.constp)
#define NATIVE_HASH(fdbuf) (FDBUF(fdbuf)->native_table.natvhashp)

FDMethod *get_method(FDHeader *header, int i);

FDField *get_field(FDHeader *header, int i);

#define CODE_HEADER(m) (CodeHeader *)((m)->code.code_offset + (u8 *)(m))

    /* SIZEOF FIX */
#define BYTECODES(mp, ch) \
    (((u8 *)(ch) + SIZEOF_CODEHEADER) + \
                        ((mp)->num_exceptions * sizeof(ExceptionEntry)))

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

enum {
    METHNAME_CLINIT = 0,
    METHNAME_INIT,
    METHNAME_MAIN,
    METHNAME_RUN_STUB,
    METHNAME_FINALIZE,
    NUM_METHNAME
};

#define METHNAME_HASH_CLINIT    (0x3AB3F621) /* Hash value of '<clinit>' */
#define METHNAME_HASH_INIT      (0x34FA8912) /* Hash value of '<init>' */
#define METHNAME_HASH_MAIN      (0x0EB4A791) /* Hash value of 'main' */
#define METHNAME_HASH_RUN_STUB  (0x66E74B82) /* Hash value of 'run_stub' */
#define METHNAME_HASH_FINALIZE  (0x77EB6B66)

enum {
    METHSIG_VOID,
    METHSIG_STRING_ARR,
    METHSIG_STRING,
    NUM_METHSIG
};

#define METHSIG_HASH_VOID       (0x000A8EB9) /* Hash value of '()V' */
#define METHSIG_HASH_STRING_ARR (0xFF491F42) /* Hash value of '([Ljava/lang/String;)V' */
#define METHSIG_HASH_STRING     (0x1ECC0767) /* Hash value of '(Ljava/lang/String;)V' */
#define NUM_METHSIG_HASH        (0x02607EF1) /* Hash value of '(Ljava/lang/Object;)Z' */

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


int
is_subclass(FDGlobals *gp, ClassID src_cls, ClassID ref_cls);
FDerr
check_member_access(FDGlobals *gp, ClassID src_cls, NameID src_pkg,
                    ClassID ref_cls, NameID ref_pkg, u16 flags, u8 instr);

u8 *
get_tree_node(NameTree *tree, u16 i);

u8 *
get_tree_node_by_hash(NameTree *tree, u32 hash);

void
loader_init(FDGlobals *gp);

void
loader_cleanup(FDGlobals *gp);

FDerr
init_base_classes(FDGlobals *gp, FDHeader *base_fd, u16 extra_classes);

void
convert_fdbuf_to_pointers(FDHeader_FDR_File_Data *old_fd, FDHeader *new_fd);

void
swap_u32(u32 *data);

void
swap_fields(u8 *fld_lengths, u16 num_flds, u8 *data, u8 size);

void
byteswap_fd_buffer(FDHeader_FDR_File_Data *fdbuf);

FDerr
add_fdbuf_to_list(FDGlobals *gp, FDHeader *fdbuf);

FDerr
add_classes_to_list(FDGlobals *gp, FDHeader *fdbuf);

FDerr
update_external_code_offsets(FDGlobals *gp, FDHeader *fdbuf);

FDerr
update_name_trees_from_incremental(FDGlobals *gp, FDHeader *inc_fd);

FDerr
build_inc_fdr_class_lookup_tables(FDGlobals *gp, FDHeader *inc_fd,u16 fdbuff_id);

/* Build class look up table for base fdr */
FDerr
build_base_fdr_class_lookup_table(FDGlobals *gp);

FDerr
update_class_super_name(FDGlobals *gp, FDHeader *inc_fd);

FDerr
update_method_owner_class(FDGlobals *gp, FDHeader *inc_fd);

FDerr
update_field_owner_class(FDGlobals *gp, FDHeader *inc_fd);

FDerr
update_external_field_offsets(FDGlobals *gp, FDHeader *inc_fd);

FDerr
update_method_name(FDGlobals *gp, FDHeader *inc_fd);

int
init_tree(NameTree *tree, NameBuffer *buf, i16 size);

i16
add_tree_node(NameTree *tree, u8 *str);

FDerr
update_native_method_index(FDGlobals *gp, FDHeader *fdbuf);

#ifdef FEATURE_DYNAMIC_CLASS_LOADING

/* Adds the given fdr to the list(gp->fd_buffers) */
FDerr add_dynamic_fdbuf_to_list(FDGlobals *gp, FDHeader *fdbuf,u16 *fdr_index);

/* Adds the classes of dynamic loaded fdr to list(gp->classes) */
FDerr add_dynamic_fdr_classes_to_list(FDGlobals *gp, FDHeader *fdbuf,u16 fdr_index);

/* Updates the fdr buffer id in the FDR passed with fd_buffer_id */
void update_dynamic_fdr_index(FDGlobals *gp,FDHeader *fdbuf,u16 fdr_index);

/* DCL: Update the names tree information for dynamic loaded fdr */
FDerr update_dynamic_fdr_name_trees_information(FDGlobals *gp, FDHeader *inc_fd,u16 fdr_index);

/* Update the class name for each new class in FDR as FDCon gives
    name based on the base class number only */
FDerr update_class_name(FDGlobals *gp, FDHeader *fdbuf,u16 fdr_index);

/* Get the number of replacement classes */
void validate_new_classes(FDGlobals *gp, FDHeader *fdbuf,u16 *count);

/* Remove the fdr from the list(gp->fd_buffers) for the given fdr index */
FDerr remove_dynamic_fdbuff_from_list(FDGlobals *gp, u16 fd_index);

/* Remove the classes from list(gp->classes) for the given fdr */
FDerr remove_dynamic_fdr_classes_from_list(FDGlobals *gp, FDHeader* fd_buffer, u16 fdr_index);

/* Removes the class lookup table entry(gClassLookupTable[]) for the given fdr index */
FDerr remove_dynamic_fdr_class_lookup_table(FDGlobals *gp, u16 fdr_index);

/* Remove the unloaded fdr names tree data information */
FDerr remove_dynamic_fdr_names_tree_information(FDGlobals *gp, u16 fdr_index);

#endif  /* FEATURE_DYNAMIC_CLASS_LOADING */

#endif /* __load_h__ */

extern u16 gFdrMinorVersion;

#ifdef FIELD_SIZES

/* Layout of a FDHeader for <= 2.3 version FDR */
u8 fdheader_2_3_flds[] =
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
    (u8)sizeof(u32),  /* JCW (NDS) added for *static_buffer */ /*A 32 bit value is what is of interest here not exactly pointer value. sizeof(u32 *) is 64 bits (8 Bytes) on 64 bit platform.*/
    (u8)sizeof(u32),  /* JCW (NDS) added for *static_bitmap */ /*A 32 bit value is what is of interest here not exactly pointer value. sizeof(u32 *) is 64 bits (8 Bytes) on 64 bit platform.*/
    (u8)sizeof(u32),    /* JCW (NDS) added for num_constants */
};

/* Layout of a FDHeader for >= 2.4 version FDR */
/* NOTE : if the FDHeader struct or this array change, please review the "magic" in swap.c
   for the 2.2 FDR version */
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
    (u8)sizeof(u32),  /* JCW (NDS) added for *static_buffer */ /*A 32 bit value is what is of interest here not exactly pointer value. sizeof(u32 *) is 64 bits (8 Bytes) on 64 bit platform.*/
    (u8)sizeof(u32),  /* JCW (NDS) added for *static_bitmap */ /*A 32 bit value is what is of interest here not exactly pointer value. sizeof(u32 *) is 64 bits (8 Bytes) on 64 bit platform.*/
    (u8)sizeof(u32),    /* JCW (NDS) added for num_constants */
    (u8)sizeof(u32),  /* *ldc_cache */ /*A 32 bit value is what is of interest here not exactly pointer value. sizeof(u32 *) is 64 bits (8 Bytes) on 64 bit platform.*/
    (u8)sizeof(u32),    /* base_classes_hash_table_offset */
    (u8)sizeof(u32),    /* num_base_classes */
};

/* for backwards compatability with <= 2.3 FDR format */
u8 fdmethod_2_3_flds[] = {
    (u8)sizeof(NameID), /* name */
    (u8)sizeof(NameID), /* sig */
    (u8)sizeof(u16), /* flags */
    (u8)sizeof(u8), /* num_exceptions */
    (u8)sizeof(u8), /* num_args */
    (u8)sizeof(u8), /* num_locals */
    (u8)sizeof(u8), /* max_stack */
    (u8)sizeof(ClassID), /* owner_cls */
    (u8)sizeof(i32), /* code_offset */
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


/* for backwards compatability with <= 2.3 FDR format */
u8 fdfield_2_3_flds[] = {
    (u8)sizeof(NameID), /* name */
    (u8)sizeof(NameID), /* sig */
    (u8)sizeof(u16), /* flags */
    (u8)sizeof(u16), /* offset */
    (u8)sizeof(ClassID) /* owner_cls */
};

u8 fdfield_flds[] = {
    (u8)sizeof(NameID), /* name */
    (u8)sizeof(NameID), /* sig */
    (u8)sizeof(u16), /* flags */
    (u8)sizeof(u16), /* offset */
    (u8)sizeof(ClassID), /* owner_cls */
    (u8)sizeof(u16),    /* padding */
    (u8)sizeof(u32),    /* hash */
    (u8)sizeof(u32)     /* owner_cls_hash */
};

u8 fdclass_2_3_flds[] = {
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
    (u8)sizeof(u16), /* first_field_index */
    (u8)sizeof(u16), /* first_method_index */
    (u8)sizeof(u16), /* first_interface_index */
    (u8)sizeof(u16), /* constant_bytes */
    (u8)sizeof(u32), /* hash_id */
    (u8)sizeof(u16), /* fd_buffer_id */
    (u8)sizeof(u16), /* dummy */
    (u8)sizeof(u32), /* constants_offset */
    (u8)sizeof(u32), /* added for incremental support (super_hash) */
};

u8 fdtreenode_2_4_flds[] = {
    (u8)sizeof(i16), /* left */
    (u8)sizeof(i16), /* right */
    (u8)sizeof(u16), /* offset */
    (u8)sizeof(u16), /* padding */
    (u8)sizeof(u32), /* hash */
};

u8 fdtreenode_flds[] = {
    (u8)sizeof(u16), /* left */
    (u8)sizeof(u16), /* right */
    (u8)sizeof(u32), /* offset */
    (u8)sizeof(u32), /* hash */
};

#endif
