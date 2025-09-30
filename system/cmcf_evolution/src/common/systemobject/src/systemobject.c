/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/**
 * @brief System object (SYSTEMOBJECT) - System Object Interface
 *
 * This Interface allows clients within the system to control the life cycle of system objects and access instantiated system objects
 *
 *
*/
#include "systemobject_private.h"
#include <unistd.h>


#ifdef SYSTEMOBJECT_DEBUG
#undef SYSTEMOBJECT_Create
#undef SYSTEMOBJECT_CreateEx
#undef SYSTEMOBJECT_Delete
#undef SYSTEMOBJECT_Clone
#undef SYSTEMOBJECT_AddChild
#undef SYSTEMOBJECT_DeleteChild
#undef SYSTEMOBJECT_Serialise
#undef SYSTEMOBJECT_Deserialise
#endif

#if defined(SYSTEMLOCATOR_MAX_POOL_SIZE)
#define SYSTEMUTIL_THR_CreateMemoryPool(_a, _b, _c, _d)\
            MEMMAN_API_MemoryPoolCreateFixedSizeP(_a, "systemlocator", NULL, SYSTEMLOCATOR_MAX_POOL_SIZE)
#else
/** @brief Defines the create memory pool of fixed size */
#define SYSTEMUTIL_THR_CreateMemoryPool(_a, _b, _c, _d)\
            MEMMAN_API_MemoryPoolCreateFixedSizeP(_a, "systemlocator", NULL, 8192)
#endif

/*
 * 'hidden' methods used from test harness only
 */
SYSTEM_STATUS SYSTEMOBJECT_TEST_GetRefCount(SYSTEMOBJECT_HANDLE sys_object_handle, uint32_t * ref_count);
SYSTEM_STATUS SYSTEMOBJECT_TEST_GetParentCount(SYSTEMOBJECT_HANDLE sys_object_handle, uint32_t * parent_count);


/* Our own private definition, so we could overrride in future tests if needed */
#ifdef SYSTEMOBJECT_TESTS
  #define SO_PRIVATE
#else
  #define SO_PRIVATE static
#endif

#ifdef SYSTEMOBJECT_TESTS
    void Call_Thread_Safe(bool Th_Val);
    bool Thread_Safe=false;
#endif


/*
 * Macros for handling property set flags. Should be passed as the start of the array
 */
#define SO_FLAG_BYTE(SO_FLAGS, bit)     (*(((uint8_t*)(SO_FLAGS)) + ((bit) / 8U)))
#define SO_FLAG_BIT( bit )              ((bit) % 8U)
#define SO_MASK( bit )                  (uint8_t) (1U << SO_FLAG_BIT( bit ))
#define SO_NOTMASK( bit )               (~(SO_MASK( bit )))
#define SO_SET_FLAG(SO_FLAGS, bit)      (SO_FLAG_BYTE((SO_FLAGS), (bit)) |= SO_MASK( bit ))
#define SO_CLEAR_FLAG(SO_FLAGS, bit)    (SO_FLAG_BYTE((SO_FLAGS), (bit)) &= SO_NOTMASK( bit ))
#define SO_FLAG_IS_SET(SO_FLAGS, bit)   (((SO_FLAG_BYTE((SO_FLAGS), (bit)) & SO_MASK( bit )) > 0U) ? (true) : (false))
#define SO_FLAGS(node, type_node)       (((uint8_t*)SO_OBJECT_DATA(node)) + ((type_node)->prop_flags_start_offset))

/*
 * POSIX definitions
 */
#define SO_POSIX_OK (0)

/*
* Alignment - Pass a number and will round up to the next multiple of 4 or 8
*/
#define SO_ALI4(X)  (((X) + 0x3U) & ((uint32_t)(~(uint32_t)0x3U)))
#define SO_ALI8(X)  (((X) + 0x7U) & ((uint32_t)(~(uint32_t)0x7U)))

/*
* How many bytes needed to store some bits
*/
#define SO_BITS2BYTES(X)        (SO_ALI8(X) / 0x8U)

/* Macros to find where the num_ba_elements and num_ia_elements array is */
#define SO_NUM_BA_ELEMENTS(X)   ((uint32_t*)(((uint8_t*)(X)) + SO_ALI4(sizeof(*(X)))))
#define SO_NUM_IA_ELEMENTS(X)   (SO_NUM_BA_ELEMENTS(X) + (X)->num_byte_arrays)

/* Macro to find where the object data is */
#define SO_OBJECT_DATA(X)       ((void*)(((uint8_t*)(X)) + SO_ALI4(sizeof(*(X)))))

#define SO_TRACE_ALL   ((uint32_t)DIAG_CMN_TRACE_FATAL       | \
                        (uint32_t)DIAG_CMN_TRACE_ERROR       | \
                        (uint32_t)DIAG_CMN_TRACE_WARN        | \
                        (uint32_t)DIAG_CMN_TRACE_INFO        | \
                        (uint32_t)DIAG_CMN_TRACE_FN_ENTRY    | \
                        (uint32_t)DIAG_CMN_TRACE_FN_EXIT     | \
                        (uint32_t)DIAG_CMN_TRACE_EVENT       | \
                        (uint32_t)DIAG_CMN_TRACE_PARAMS      | \
                        (uint32_t)DIAG_CMN_TRACE_RETURN)



typedef struct SO_BLOB_TAG
{
    uint8_t  *blob_buffer;
    uint32_t  blob_size;
} SO_BLOB;

#if 0 /* Turn to 1 in debug mode */
#define DIAG_LOG_ERROR(id, message) printf("Systemobject: "); printf message; printf("\n")
#define DIAG_LOG_INFO(id, message) printf("Systemobject: "); printf message; printf("\n")
#endif

/****************************************************************************
*                          SYSTEMOBJECT TYPES                               *
* ==========================================================================*
* Contains details about an object type. The memory for each SO node type   *
* is layed out as described in the diagram below. Where "padding" is used   *
* it is padded up to a 32 bit word boundary.  In order to enable more       *
* efficient dereferencing into the data block of an object, some extra      *
* indicies and offsets are stored for convenience.                          *
* ==========================================================================*
*                                                                           *
*    ---------------------------------------------------------------        *
*   | Header composed of a SO_TYPE_NODE structure                   |       *
*   |---------------------------------------------------------------|       *
*   | Padding up to 32 bit word                                     |       *
*   |---------------------------------------------------------------|       *
*   | An array containg the lengths of each of the byte arrays      |       *
*   | in an object of this type. The length of the array is         |       *
*   | given in the num_byte_arrays property of the SO_TYPE_NODE     |       *
*   | structure. Each element of the array is a uint32_t.           |       *
*   |---------------------------------------------------------------|       *
*   | An array containg the lengths of each of the integer arrays   |       *
*   | in an object of this type. The length of the array is         |       *
*   | given in the num_integer_arrays property of the SO_TYPE_NODE  |       *
*   | structure. Each element of the array is a uint32_t.           |       *
*    ---------------------------------------------------------------        *
*                                                                           *
****************************************************************************/
typedef struct so_type_node
{
    SYSTEMOBJECT_TYPE type;

    uint8_t *int_defintion;
    uint32_t num_integers;

    uint32_t num_strings;
    uint32_t num_languages;
    uint32_t num_locators;

    uint32_t num_byte_arrays;

    uint8_t *int_array_defintion;
    uint32_t num_integer_arrays;

    uint32_t num_blobs;

    uint32_t strings_start_offset;              /* Stored for convenience */
    uint32_t strings_first_prop_index;          /* Stored for convenience */

    uint32_t languages_start_offset;            /* Stored for convenience */
    uint32_t languages_first_prop_index;        /* Stored for convenience */

    uint32_t locators_start_offset;             /* Stored for convenience */
    uint32_t locators_first_prop_index;         /* Stored for convenience */

    uint32_t byte_arrays_start_offset;          /* Stored for convenience */
    uint32_t byte_arrays_first_prop_index;      /* Stored for convenience */

    uint32_t integer_arrays_start_offset;       /* Stored for convenience */
    uint32_t integer_arrays_first_prop_index;   /* Stored for convenience */

    uint32_t total_num_properties;              /* Stored for convenience */

    uint32_t prop_flags_start_offset;           /* Stored for convienienc */

    uint32_t total_data_size;                   /* Stored for convenience */

    uint32_t blob_arrays_first_prop_index;      /* Stored for convenience */
    uint32_t blob_arrays_start_offset;          /* Stored for convenience */

    SO_MEM_TAG next_type_node_tag;
    uint8_t *generic_mem_tag;
    bool client_pool;
    MEMMAN_API_MemoryPoolHandle  *mempool;
    MEMMAN_API_MemoryPoolHandle  *next_mempool;
} SO_TYPE_NODE;


/****************************************************************************
*                            SYSTEMOBJECTS                                  *
* ==========================================================================*
* Contains details about an actual instance of an object type. The memory   *
* for each SO node is layed out as described in the diagram below. Where    *
* "padding" is used it is padded up to a 32 bit word boundary.              *
* ==========================================================================*
*                                                                           *
*    ---------------------------------------------------------------        *
*   | Header composed of a SO_NODE structure                        |       *
*   |---------------------------------------------------------------|       *
*   | Padding up to 32 bit word                                     |       *
*   |---------------------------------------------------------------|       *
*   | An array containing the integer members of the object. The    |       *
*   | length of the array is given in the num_integers property of  |       *
*   | the SO_TYPE_NODE for the type of object instanciated. Each    |       *
*   | element of the array is a uint32_t                            |       *
*   |---------------------------------------------------------------|       *
*   | Padding up to 32 bit word                                     |       *
*   |---------------------------------------------------------------|       *
*   | An array containing the string members of the object. The     |       *
*   | length of the array is given in the num_strings property of   |       *
*   | the SO_TYPE_NODE for the type of object instanciated. Each    |       *
*   | element of the array is a SYSTEMSTRING_Handle                 |       *
*   |---------------------------------------------------------------|       *
*   | Padding up to 32 bit word                                     |       *
*   |---------------------------------------------------------------|       *
*   | An array containing the language members of the object. The   |       *
*   | length of the array is given in the num_languages property of |       *
*   | the SO_TYPE_NODE for the type of object instanciated. Each    |       *
*   | element of the array is a SYSTEMLANG_ISO639                   |       *
*   |---------------------------------------------------------------|       *
*   | Padding up to 32 bit word                                     |       *
*   |---------------------------------------------------------------|       *
*   | An array containing the locators members of the object. The   |       *
*   | length of the array is given in the num_locators property of  |       *
*   | the SO_TYPE_NODE for the type of object instanciated. Each    |       *
*   | element of the array is a SYSTEMLOCATOR_Handle                |       *
*   |---------------------------------------------------------------|       *
*   | Padding up to 32 bit word                                     |       *
*   |---------------------------------------------------------------|       *
*   | An array containing the byte array members of the object. The |       *
*   | length of the array is given in the num_byte_arrays property  |       *
*   | of the SO_TYPE_NODE for the type of object instanciated. Each |       *
*   | element of the array is defined in the following section.     |       *
*   |    -------------------------------------------------------    |       *
*   |   | A uint32_t containing the current number of elements  |   |       *
*   |   | in the byte array. This should always be less than or |   |       *
*   |   | equal to the maximum number of elements possible in   |   |       *
*   |   | this byte array which is given as part of the object  |   |       *
*   |   | type information.                                     |   |       *
*   |   |-------------------------------------------------------|   |       *
*   |   | The byte array data itself being an array of length   |   |       *
*   |   | given by the maximum length of this byte array        |   |       *
*   |   | stored in the object type. Each element of the array  |   |       *
*   |   | is of type uint8_t                                    |   |       *
*   |   |-------------------------------------------------------|   |       *
*   |   | Padding up to 32 bit word                             |   |       *
*   |    -------------------------------------------------------    |       *
*   |---------------------------------------------------------------|       *
*   | An array containing the integer array members of the object.  |       *
*   | The length of the array is given in the num_byte_arrays       |       *
*   | property of the SO_TYPE_NODE for the type of object           |       *
*   | instanciated. Each element of the array is defined in the     |       *
*   | following section.                                            |       *
*   |    -------------------------------------------------------    |       *
*   |   | A uint32_t containing the current number of elements  |   |       *
*   |   | in the integer array. This should always be less than |   |       *
*   |   | or equal to the maximum number of elements possible   |   |       *
*   |   | in this byte array which is given as part of the      |   |       *
*   |   | object type information.                              |   |       *
*   |   |-------------------------------------------------------|   |       *
*   |   | The integer array data itself being an array of       |   |       *
*   |   | length given by the maximum length of this integer    |   |       *
*   |   | array stored in the object type. Each element of the  |   |       *
*   |   | array is of type uint32_t                             |   |       *
*   |   |-------------------------------------------------------|   |       *
*   |   | Padding up to 32 bit word                             |   |       *
*   |    -------------------------------------------------------    |       *
*   |---------------------------------------------------------------|       *
*   | An array of bits representing the "set" status of each of the |       *
*   | members of the object. The bits are organised so that the     |       *
*   | first member of the object is stored in bit 0 of byte 0, the  |       *
*   | second member of the object is stored in bit 1 giving a       |       *
*   | map as follows where Mxxx is the xxxth member of the object   |       *
*   |                                                               |       *
*   |            ---------------------------------------            |       *
*   |           |BIT7|BIT6|BIT5|BIT4|BIT3|BIT2|BIT1|BIT0|           |       *
*   |           |---------------------------------------|           |       *
*   |   BYTE000 |M008|M007|M006|M005|M004|M003|M002|M001|           |       *
*   |           |---------------------------------------|           |       *
*   |   BYTE001 |M016|M015|M014|M013|M012|M011|M010|M009|           |       *
*   |           |---------------------------------------|           |       *
*   |   BYTE002 |M024|M023|M022|M021|M020|M019|M018|M017|           |       *
*   |           |---------------------------------------|           |       *
*   |   BYTE... |M...|M...|M...|M...|M...|M...|M...|M...|           |       *
*   |            ---------------------------------------            |       *
****************************************************************************/
/* System object child link */
typedef struct so_generic
{
    SO_MEM_TAG new_node_tag;
    MEMMAN_API_MemoryPoolHandle  *MemPoolHandle;

}SO_GENERIC;

typedef struct so_node
{
    SO_MEM_TAG          child_link_head_tag;    /* Tag to first child link, if object is a parent */
    SO_MEM_TAG          type_node_tag;          /* Tag to the type */
    uint32_t            num_parents;            /* Number of parents objects associated with this object */
    uint32_t            num_children;           /* Number of children objects associated with this object */
    uint32_t            ref_count;              /* Number of times this object has been cloned */
    SO_GENERIC *generic_tag;
    SO_BLOB *new_blob_node_tag;
#ifdef SYSTEMOBJECT_DEBUG
    SO_MEM_TAG          next;
    SO_MEM_TAG          prev;
#endif
}SO_NODE;

/* System object child link */
typedef struct so_child_link
{
    SO_MEM_TAG          next_child_link_tag;    /* Tag to next link */
    SO_MEM_TAG          child_tag;              /* Tag to actual child node */
    SYSTEMOBJECT_HANDLE child_handle;           /* child handle*/
}SO_CHILD_LINK;



SO_PRIVATE MEMMAN_API_MemoryPoolHandle     *f_SO_MemPoolHandle = NULL;
SO_PRIVATE MEMMAN_API_MemoryPoolHandle     *f_SOC_MemPoolHandle = NULL;
SO_PRIVATE MEMMAN_API_Allocator            *f_SO_MemAllocator = NULL;
SO_PRIVATE uint32_t                         f_SO_RefCount = 0U;
SO_PRIVATE pthread_mutex_t                  f_SO_Mutex = PTHREAD_MUTEX_INITIALIZER;
SO_PRIVATE SO_MEM_TAG                       f_SO_TypeLinkHeadTag = NULL;
SO_PRIVATE SO_MEM_TAG                       f_SOC_TypeLinkHeadTag = NULL;
SO_PRIVATE DIAG_LOG_uiSegmentId_t           f_SO_DiagSegId;
#ifdef SYSTEMOBJECT_DEBUG
SO_PRIVATE SO_MEM_TAG                       f_SO_objectHeadTag = NULL;
SO_PRIVATE SO_MEM_TAG                       f_SOC_objectHeadTag = NULL;
SO_PRIVATE uint32_t                         f_SO_RunningChildObjectCount=0;
SO_PRIVATE bool                             f_SO_DumpedOnce = false;
#endif
SYSTEMUTIL_HDL_ClientID_t   g_SYSTEMOBJECT_client_id = 0U;
SYSTEMUTIL_CTX_Context      g_SYSTEMOBJECT_ctxContext;


SO_PRIVATE SYSTEM_STATUS    SysObjSemWait               (void);
SO_PRIVATE void             SysObjSemRelease            (void);
SO_PRIVATE SYSTEM_STATUS    SysObjCreate                (SYSTEMOBJECT_TYPE sys_object_type, SYSTEMOBJECT_HANDLE *sys_object_handle);
SO_PRIVATE SYSTEM_STATUS    SysObjCreateEx        (SYSTEMOBJECT_TYPE sys_object_type, SYSTEMOBJECT_HANDLE *sys_object_handle, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjCompare               (const SO_NODE *node1, const SO_NODE *node2, bool *match, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjAddChildObjectHandle  (SO_NODE *p_parent_node, SO_MEM_TAG child_object_tag,SYSTEMOBJECT_HANDLE child_sys_obj_handle, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjGetChildObjectHandle  (const SO_NODE *p_parent_node, uint32_t idx, SO_MEM_TAG *child_object_tag,SYSTEMOBJECT_HANDLE *child_obj_handle, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjDeleteOwnedHandles    (const SO_NODE *node, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE void             SysObjFreeChildObjects      (const SO_NODE *p_parent_node, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjFindParentHandle(SYSTEMOBJECT_HANDLE parent_handle,SYSTEMOBJECT_HANDLE child_handle, SYSTEMOBJECT_HANDLE *immediate_parent);
SO_PRIVATE SYSTEM_STATUS    SysObjFreeChildObject( SO_NODE *p_parent_node, SYSTEMOBJECT_HANDLE child_handle, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE void             SysObjDeleteChildObject     (SO_MEM_TAG child_node_tag,SYSTEMOBJECT_HANDLE child_node_handle, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE void             SysObjReset                 (SO_NODE *node, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjGenericCheckIntId     (const SO_NODE *node, uint32_t prop_idx, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjGenericGetInt         (const SO_NODE *node, const SO_TYPE_NODE* type_node, uint32_t prop_idx, uint32_t *prop_value, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjGenericSetInt         (SO_NODE *node, const SO_TYPE_NODE* type_node, uint32_t prop_idx, uint32_t prop_value, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjGetByteArrayPointer   (const SO_NODE *node, uint32_t prop_idx, uint8_t **p_byte_array, uint32_t *max_array_size, uint32_t *current_array_size, uint32_t *property_flag_index, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjGetBlobPointer(const SO_NODE *node,uint32_t prop_idx,uint8_t **p_blob,uint32_t *property_flag_index,uint32_t blob_length, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjGetBlob_Pointer(const SO_NODE *node,uint32_t prop_idx,uint8_t **p_blob,uint32_t *blob_size,uint32_t *property_flag_index, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjGetBlob_Size(const SO_NODE *node,uint32_t prop_idx,uint32_t *blob_size, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjSetByteArraySize      (SO_NODE *node, uint32_t prop_idx, uint32_t array_data_size, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjSetByteArray          (SO_NODE *node, const SO_TYPE_NODE *type_node, uint32_t prop_idx, const uint8_t *p_byte_array, uint32_t current_array_size, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjSetBlob(SO_NODE *node,const SO_TYPE_NODE *type_node,uint32_t prop_idx,const uint8_t *p_blob,uint32_t current_blob_size, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjGenericSetISOLang     (SO_NODE *node, const SO_TYPE_NODE* type_node, uint32_t prop_idx, SYSTEMLANG_ISO639 iso_lang);
SO_PRIVATE void             SysObjGenericGetISOLang     (const SO_NODE *node, const SO_TYPE_NODE* type_node, uint32_t prop_idx, SYSTEMLANG_ISO639 *p_iso_lang);
SO_PRIVATE SYSTEM_STATUS    SysObjGetStringPointer      (const SO_NODE *node, uint32_t prop_idx, SYSTEMSTRING_Handle **pp_handle, uint32_t *property_flag_index, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjSetString             (SO_NODE *node, const SO_TYPE_NODE *type_node, uint32_t prop_idx, SYSTEMSTRING_Handle prop_value, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjGetIntegerArrayPointer(const SO_NODE *node, uint32_t prop_idx, uint32_t **p_int_array, uint32_t *max_array_elems, uint32_t *current_array_elems, uint32_t *property_flag_index, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjSetIntegerArraySize   (SO_NODE *node, uint32_t prop_idx, uint32_t num_elems, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjSetIntegerArray       (SO_NODE *node, const SO_TYPE_NODE *type_node, uint32_t prop_idx, const uint32_t *p_int_array, uint32_t current_array_elems, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjGetLocatorPointer     (const SO_NODE *node, uint32_t prop_idx, SYSTEMLOCATOR_Handle **pp_handle, uint32_t *property_flag_index, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjSetLocator            (SO_NODE *node, const SO_TYPE_NODE *type_node, uint32_t prop_idx, SYSTEMLOCATOR_Handle prop_value, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjSerialiseGetBufSize   (const SO_NODE *node, uint32_t *size, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjSerialise             (const SO_NODE *node, uint8_t **local_sys_object_buffer,uint32_t *serial_size, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjSerialiseChildren     (const SO_NODE *node, uint8_t **local_sys_object_buffer,uint32_t *serial_size, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE void             SysObjSerialiseHeader       (uint8_t **sys_object_buffer, SYSTEMOBJECT_TYPE type, uint32_t num_children,uint32_t *serial_size);
SO_PRIVATE void             SysObjSerialiseInt          (uint8_t **sys_object_buffer, uint32_t integer,uint32_t *serial_size);
SO_PRIVATE void             SysObjSerialiseIntEx          (uint8_t **sys_object_buffer, uint8_t definition, uint32_t integer, uint32_t *serial_size);
SO_PRIVATE SYSTEM_STATUS    SysObjSerialiseISOLang      (uint8_t **sys_object_buffer, SYSTEMLANG_ISO639 iso_lang,uint32_t *serial_size);
SO_PRIVATE void             SysObjSerialiseByteArray    (uint8_t **sys_object_buffer, const uint8_t *p_byte_array, uint32_t current_data_size,uint32_t *serial_size);
SO_PRIVATE void             SysObjSerialiseBlobArray(uint8_t **sys_object_buffer,const uint8_t *p_blob_array,uint32_t current_blob_size,uint32_t *serial_size);
SO_PRIVATE SYSTEM_STATUS    SysObjSerialiseLocator      (uint8_t **sys_object_buffer, SYSTEMLOCATOR_Handle locator_handle,uint32_t *serial_size);
SO_PRIVATE SYSTEM_STATUS    SysObjSerialiseString       (uint8_t **sys_object_buffer, SYSTEMSTRING_Handle string_handle,uint32_t *serial_size);
SO_PRIVATE void             SysObjSerialiseIntArray     (uint8_t **sys_object_buffer, const uint32_t *p_i_array, uint32_t current_array_elems,uint32_t *serial_size);
SO_PRIVATE SYSTEM_STATUS    SysObjDeserialise           (uint8_t **local_sys_object_buffer, SO_NODE *node,uint32_t *size, MEMMAN_API_MemoryPoolHandle  *mempool);
SO_PRIVATE SYSTEM_STATUS    SysObjDeserialiseChildren   (uint8_t **local_sys_object_buffer, SO_NODE *node,uint32_t *size, MEMMAN_API_MemoryPoolHandle  *mempool,bool client_pool);
SO_PRIVATE void             SysObjDeserialiseHeader     (uint8_t **sys_object_buffer, SYSTEMOBJECT_TYPE *p_type, uint32_t *p_num_children,uint32_t *size);
SO_PRIVATE void             SysObjDeserialiseInt        (uint8_t **sys_object_buffer, uint32_t *p_integer,uint32_t *size);
SO_PRIVATE void             SysObjDeserialiseIntEx        (uint8_t **sys_object_buffer, uint8_t int_defintion, uint32_t *p_integer,uint32_t *size);
SO_PRIVATE SYSTEM_STATUS    SysObjDeserialiseISOLang    (uint8_t **sys_object_buffer, SYSTEMLANG_ISO639 *p_iso_lang,uint32_t *size);
SO_PRIVATE void             SysObjDeserialiseByteArray  (uint8_t **sys_object_buffer, uint8_t **p_byte_array, uint32_t *p_current_data_size,uint32_t *size);
SO_PRIVATE void             SysObjDeserialiseBlobArray  (uint8_t **sys_object_buffer,uint8_t **p_blob_array,uint32_t *p_current_data_size,uint32_t *size);

SO_PRIVATE SYSTEM_STATUS    SysObjDeserialiseLocator    (uint8_t **sys_object_buffer, SYSTEMLOCATOR_Handle *p_locator_handle,uint32_t *size);SO_PRIVATE SYSTEM_STATUS    SysObjDeserialiseString     (uint8_t **sys_object_buffer, SYSTEMSTRING_Handle *p_string_handle,uint32_t *size);
SO_PRIVATE SYSTEM_STATUS    SysObjDeserialiseIntArray   (SO_NODE *node, uint8_t **sys_object_buffer, uint32_t property_id,uint32_t *size, MEMMAN_API_MemoryPoolHandle  *mempool);

SO_PRIVATE SYSTEM_STATUS    SysObjGetTypeNodeMemTag     (SYSTEMOBJECT_TYPE so_type, SO_MEM_TAG *type_node_mem_tag, bool *found);

SO_PRIVATE SYSTEM_STATUS    SysObjGetTypeNodeMemTagEx(SYSTEMOBJECT_TYPE so_type,MEMMAN_API_MemoryPoolHandle *p_mempool,SO_MEM_TAG *type_node_mem_tag,bool *found);

SO_PRIVATE SYSTEM_STATUS    SysObjRegisterType          (SYSTEMOBJECT_TYPE sys_object_type,
                                                         uint32_t num_integers,
                                                         uint32_t num_strings,
                                                         uint32_t num_languages,
                                                         uint32_t num_locators,
                                                         uint32_t num_byte_arrays,
                                                         const uint32_t *num_ba_elements,
                                                         uint32_t num_integer_arrays,
                                                         const uint32_t *num_ia_elements,
                                                         uint32_t num_blobs);


SO_PRIVATE SYSTEM_STATUS    SysObjDestroyRegisteredTypes(void);
SO_PRIVATE SYSTEM_STATUS    SysObjDestroyRegisteredTypesEx(void);


SO_PRIVATE SYSTEM_STATUS    SysObjInitDiag              (const DIAG_LOG_uiSegmentId_t * logging_id);
SO_PRIVATE SYSTEM_STATUS    SysObjInitOther             (void);
SO_PRIVATE SYSTEM_STATUS    SysObjTerm                  (void);
SO_PRIVATE SYSTEM_STATUS    SysObjRegisterMSOs(void);
SO_PRIVATE SYSTEM_STATUS SysObjRegisterTypeEx (SYSTEMOBJECT_TYPE sys_object_type,
                                               MEMMAN_API_MemoryPoolHandle *mempool,
                                               uint32_t                    num_integers,/*Number of integers*/
                                               const uint8_t               *int_defintion,
                                               uint32_t                    integer_size,
                                               uint32_t                    num_strings,
                                               uint32_t                    num_languages,
                                               uint32_t                    num_locators,
                                               uint32_t                    num_byte_arrays,
                                               const uint32_t              *num_ba_elements,
                                               uint32_t                    num_integer_arrays,/*Integer arrays*/
                                               const uint8_t               *int_array_defintion,
                                               uint32_t                    integer_array_size,
                                               const uint32_t              *num_ia_elements,
                                               uint32_t                    num_blobs);

SO_PRIVATE SYSTEM_STATUS SysObjGenericSetIntEx(SO_NODE *node,const SO_TYPE_NODE *type_node,uint32_t prop_idx,uint32_t prop_value, MEMMAN_API_MemoryPoolHandle  *mempool);

SO_PRIVATE SYSTEM_STATUS SysObjGenericGetIntEx(const SO_NODE *node,const SO_TYPE_NODE *type_node,uint32_t prop_idx,uint32_t *prop_value, MEMMAN_API_MemoryPoolHandle  *mempool);

SO_PRIVATE SYSTEM_STATUS SysObjDeregisterAllTypesEx(MEMMAN_API_MemoryPoolHandle *mempool);

int SYSTEMOBJECT_SystemUtil_PrintMsg(char *msg);
int SYSTEMOBJECT_SystemUtil_PrintError(char *msg);



#ifdef SYSTEMOBJECT_DEBUG
SO_PRIVATE void SysObjDebug(const char *file, int32_t line, bool test_dump);
#endif

static void *SYSTEMOBJECT_SystemUtil_AllocStaticP(uint32_t size)
{
    return MEMMAN_API_AllocStaticP(f_SO_MemPoolHandle,size);
}

static SYSTEM_STATUS SYSTEMOBJECT_SystemUtil_FreeStaticP(void *ptr)
{

    return MEMMAN_API_FreeStaticP(f_SO_MemPoolHandle,ptr);
}

static void *SYSTEMOBJECT_ClientPool_AllocStaticP(MEMMAN_API_MemoryPoolHandle  *mempool,
                                                  uint32_t size)
{
    return MEMMAN_API_AllocStaticP(mempool,size);
}

static SYSTEM_STATUS SYSTEMOBJECT_ClientPool_FreeStaticP(MEMMAN_API_MemoryPoolHandle  *mempool,uint8_t *ptr)
{

    return MEMMAN_API_FreeStaticP(mempool,ptr);
}



int SYSTEMOBJECT_SystemUtil_PrintMsg(char *msg)
{
        DIAG_DECLARE_FUNCTION("myPrintMsg");
        DIAG_LOG_FN_ENTRY(f_SO_DiagSegId);
        *msg = *msg;

        DIAG_LOG_ERROR(f_SO_DiagSegId, ("%s", msg));

        DIAG_LOG_RETURN(f_SO_DiagSegId, (""));

        return 0;
}

int SYSTEMOBJECT_SystemUtil_PrintError(char *msg)
{
        DIAG_DECLARE_FUNCTION("myPrintError");
        DIAG_LOG_FN_ENTRY(f_SO_DiagSegId);
        *msg = *msg;

        DIAG_LOG_ERROR(f_SO_DiagSegId, ("%s", msg));

        DIAG_LOG_RETURN(f_SO_DiagSegId, (""));

        return 0;
}




/*===========================================================================*/
/**  @brief Initialise the SYSTEMOBJECT interface. Must be called before any
  *         calls to other methods on this interface.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Init(void)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMOBJECT_Init");

    if (pthread_mutex_lock(&f_SO_Mutex) == SO_POSIX_OK)
    {
        /* The first caller causes the real initialisation to occur */
        if (f_SO_RefCount == 0U)
        {
            if (SysObjInitDiag(&f_SO_DiagSegId) != DIAG_LOG_STATUS_SUCCESS)
            {
                /* Really in trouble here. Can't call DIAG functions */
                printf("SYSTEMOBJECT_Init: SysObjInitOther daiag failure 0x%X\n",status);
            }
            else
            {
                status = SysObjInitOther();
                DIAG_LOG_INFO(f_SO_DiagSegId, ("SysObjInitOther status 0x%X\n",status));

                if (status == SYSTEMOBJECT_STATUS_OK)
                {
                    DIAG_LOG_INFO(f_SO_DiagSegId, ("OK"));
                }
                else
                {
                    DIAG_LOG_ERROR(f_SO_DiagSegId, ("SYSTEMOBJECT_Init() failed"));

                    if (DIAG_LOG_UnregisterTraceSegment(f_SO_DiagSegId) != DIAG_LOG_STATUS_SUCCESS)
                    {
                        DIAG_LOG_ERROR(f_SO_DiagSegId, ("DIAG_LOG_UnregisterTraceSegment() failed"));
                    }

                    if (DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS)
                    {
                        status = SYSTEMOBJECT_STATUS_NOT_OK;
                    }
                }
            }
        }
        else
        {
            /* Already initialised */
            DIAG_LOG_INFO(f_SO_DiagSegId, ("Already initialised OK"));
            status = SYSTEMOBJECT_STATUS_OK;
        }

        /* Increment the reference count */
        if (status == SYSTEMOBJECT_STATUS_OK)
        {
            f_SO_RefCount++;
        }

        /* Unlock the mutex */
        if (pthread_mutex_unlock(&f_SO_Mutex) != SO_POSIX_OK)
        {
            status = SYSTEMOBJECT_STATUS_NOT_OK;
            DIAG_LOG_ERROR(f_SO_DiagSegId, ("pthread_mutex_unlock() status 0x%X\n",status));
        }
    }
    else
    {
        /* Can't call DIAG because we don't know if we're initialised or not */
    }
    return status;
}


/*===========================================================================*/
/**  @brief Terminate the SYSTEMOBJECT interface.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Term(void)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMOBJECT_Term");

    if (pthread_mutex_lock(&f_SO_Mutex) == SO_POSIX_OK)
    {
        if (f_SO_RefCount > 0U)
        {
            /* The last caller causes the real termination to occur */
            if (f_SO_RefCount == 1U)
            {
                DIAG_LOG_INFO(f_SO_DiagSegId, ("Terminating."));
                status = SysObjTerm();

                if (DIAG_LOG_UnregisterTraceSegment(f_SO_DiagSegId) != DIAG_LOG_STATUS_SUCCESS)
                {
                    DIAG_LOG_ERROR(f_SO_DiagSegId, ("DIAG_LOG_UnregisterTraceSegment() failed"));
                    status = SYSTEMOBJECT_STATUS_NOT_OK;
                }
                if (DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS)
                {
                    status = SYSTEMOBJECT_STATUS_NOT_OK;
                }
            }
            else
            {
                /* Other components still using SYSTEMOBJECT */
                DIAG_LOG_INFO(f_SO_DiagSegId, ("Decrementing reference counter OK"));
                status = SYSTEMOBJECT_STATUS_OK;
            }
            if (status == SYSTEMOBJECT_STATUS_OK)
            {
                /* Decrement the reference count */
                f_SO_RefCount--;
            }
        }
        else
        {
            /* Already terminated but can't call DIAG because it has been terminated */
        }

        /* Unlock the mutex */
        if (pthread_mutex_unlock(&f_SO_Mutex) != SO_POSIX_OK)
        {
            status = SYSTEMOBJECT_STATUS_NOT_OK;
        }
    }
    else
    {
        /* Can't call DIAG because we don't know if we're initialised or not */
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to register a type of system
  *         object. All user defined (not Media Status or Media Selection
  *         object types) must have a type value greater than or equal to
  *         SYSTEMOBJECT_TYPE_MIN_USER_DEFINED. If an object type with the
  *         same sys_object_type value is already registered then the call will
  *         fail.
  *
  *  @param[in]  sys_object_type The type number of the registered class.
  *  @param[in]  num_integers The number of properties of type uint32_t.
  *  @param[in]  num_strings The number of properties of type SYSTEMSTRING.
  *  @param[in]  num_languages The number of properties of type SYSTEMLANG.
  *  @param[in]  num_locators The number of properties of type SYSTEMLOCATOR.
  *  @param[in]  num_byte_arrays The number of Byte Arrays.
  *  @param[in]  *num_ba_elements The number of elements in each Byte Array.
  *  @param[in]  num_integer_arrays The number of Integer Arrays.
  *  @param[in]  *num_ia_elements The number of elements in each Integer Array.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @post If successful, a new system object type has been registered and
  *        may now be used in all other SYSTEMOBJECT calls.
  *
  *  @sa SYSTEMOBJECT_Create().
  *
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_RegisterType(SYSTEMOBJECT_TYPE sys_object_type,
                                        uint32_t num_integers,
                                        uint32_t num_strings,
                                        uint32_t num_languages,
                                        uint32_t num_locators,
                                        uint32_t num_byte_arrays,
                                        const uint32_t *num_ba_elements,
                                        uint32_t num_integer_arrays,
                                        const uint32_t *num_ia_elements)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if (sys_object_type >= SYSTEMOBJECT_TYPE_MIN_USER_DEFINED)
        {
            status = SysObjRegisterType(sys_object_type,
                                        num_integers,
                                        num_strings,
                                        num_languages,
                                        num_locators,
                                        num_byte_arrays,
                                        num_ba_elements,
                                        num_integer_arrays,
                                        num_ia_elements,
                                        0U);
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to register a type of system
  *         object.
  *
  *  This variant allows the SYSTEMOBJECT to be created in the memory pool
  *  defined by @a mempool and the integer, string and array elements to be
  *  defined in the more efficient manner.
  *
  *  @param[in]  sys_object_type              The type number of the registered class.
  *  @param[in]  mempool                      The memory pool in which this system object should be created in.{HANDLE}
  *  @param[in]  num_integers                 The number of properties of type uint32_t.
  *  @param[in]  p_integer_definitions        The definition of the integers types.
  *  @param[in]  num_strings                  The number of properties of type SYSTEMSTRING.
  *  @param[in]  num_languages                The number of properties of type SYSTEMLANG.
  *  @param[in]  num_locators                 The number of properties of type SYSTEMLOCATOR.
  *  @param[in]  num_byte_arrays              The number of Byte Arrays.
  *  @param[in]  *num_ba_elements             The number of elements in each Byte Array.
  *  @param[in]  num_integer_arrays           The number of Integer Arrays.
  *  @param[in]  p_integer_arrays_definitions The definition of the integer array types.
  *  @param[in]  *num_ia_elements             The number of elements in each Integer Array.
  *  @param[in]  num_blobs                    The number of BLOBs.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @post If successful, a new system object type has been registered and
  *        may now be used in all other SYSTEMOBJECT calls.
  *
  *  @sa SYSTEMOBJECT_Create().
  *
  *  Example usage:
  *          status = SYSTEMOBJECT_RegisterType(SIM_SYSTEMOBJECT_TYPE_CARR_NWK,
  *  g_sim_plugin_memory_pool_handle,
  *  5,
  *   "iissb"
  *  // p_integer_definitions -
  *  integer - integer - short - short - byte
  *  …
  *  2,      // num_integer_arrays,
  *  "sb"    // p_integer_arrays_definitions - 1 array of shorts and 1 array of bytes
                                           );
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_RegisterTypeEx(SYSTEMOBJECT_TYPE sys_object_type,
                                       MEMMAN_API_MemoryPoolHandle *mempool,
                                       uint32_t                    num_integers,
                                       const char                  *p_integer_definitions,
                                       uint32_t                    num_strings,
                                       uint32_t                    num_languages,
                                       uint32_t                    num_locators,
                                       uint32_t                    num_byte_arrays,
                                       const uint32_t              *num_ba_elements,
                                       uint32_t                    num_integer_arrays,
                                       const char                  *p_integer_arrays_definitions,
                                       const uint32_t              *num_ia_elements,
                                       uint32_t                    num_blobs)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;
    uint8_t l_index = 0U;
    uint8_t *int_defintion = NULL;
    uint32_t integer_size=0U;
    uint8_t *int_array_defintion = NULL;
    uint32_t integer_array_size=0U;


    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if (sys_object_type >= SYSTEMOBJECT_TYPE_MIN_USER_DEFINED)
        {
            if(mempool!=NULL)
            {
                if ( ( num_integers != 0U ) && ( p_integer_definitions != NULL ) )
                {
                    /* Allocate the memory for the integer defintion */
                    int_defintion = SYSTEMOBJECT_ClientPool_AllocStaticP(mempool,num_integers);

                    if ( int_defintion == NULL )
                    {
                        status = SYSTEMOBJECT_STATUS_NOT_OK;
                    }
                    else
                    {
                        /* convert the integer definition into size, so that it will be easy to calculate the offset
                        Since there is no signed variation, we can use the size to differentiate amoung them */
                        for ( l_index = 0U; ( l_index < num_integers ) && ( status == SYSTEMOBJECT_STATUS_OK ); ++l_index )
                        {
                            switch( p_integer_definitions[l_index] )
                            {
                                case 'b':
                                case 'B':
                                {
                                    int_defintion[l_index] = SYSTEMOBJECT_BYTE_SIZE;
                                    integer_size += SYSTEMOBJECT_BYTE_SIZE;
                                }
                                break;

                                case 's':
                                case 'S':
                                {
                                    int_defintion[l_index] = SYSTEMOBJECT_SHORT_SIZE;
                                    integer_size += SYSTEMOBJECT_SHORT_SIZE;
                                }
                                break;

                                case 'i':
                                case 'I':
                                {
                                    int_defintion[l_index] = SYSTEMOBJECT_INT_SIZE;
                                    integer_size += SYSTEMOBJECT_INT_SIZE;
                                }
                                break;

                                default:
                                {
                                    status = SYSTEMOBJECT_STATUS_NOT_OK;
                                }
                                break;
                            }
                        }
                    }
                }

                if ( ( num_integer_arrays != 0U )
                      && ( p_integer_arrays_definitions != NULL )
                      && ( num_ia_elements != NULL ) )
                {
                    /* Allocate the memory for the integer defintion */
                    int_array_defintion = SYSTEMOBJECT_ClientPool_AllocStaticP(mempool,num_integer_arrays);

                    if ( int_array_defintion == NULL )
                    {
                        status = SYSTEMOBJECT_STATUS_NOT_OK;
                    }
                    else
                    {
                        /* convert the integer definition into size, so that it will be easy to calculate the offset
                        Since there is no signed variation, we can use the size to differentiate amoung them */
                        for ( l_index = 0U; ( l_index < num_integer_arrays ) && ( status == SYSTEMOBJECT_STATUS_OK ); ++l_index )
                        {
                            switch( p_integer_arrays_definitions[l_index] )
                            {
                                case 'b':
                                case 'B':
                                {
                                    int_array_defintion[l_index] = SYSTEMOBJECT_BYTE_SIZE;
                                    integer_array_size += (SYSTEMOBJECT_BYTE_SIZE*num_ia_elements[l_index]);
                                }
                                break;

                                case 's':
                                case 'S':
                                {
                                    int_array_defintion[l_index] = SYSTEMOBJECT_SHORT_SIZE;
                                    integer_array_size += (SYSTEMOBJECT_SHORT_SIZE*num_ia_elements[l_index]);
                                }
                                break;

                                case 'i':
                                case 'I':
                                {
                                    int_array_defintion[l_index] = SYSTEMOBJECT_INT_SIZE;
                                    integer_array_size += (SYSTEMOBJECT_INT_SIZE*num_ia_elements[l_index]);
                                }
                                break;

                                default:
                                {
                                    status = SYSTEMOBJECT_STATUS_NOT_OK;
                                }
                                break;
                            }
                        }
                    }
                }

                if ( status == SYSTEMOBJECT_STATUS_OK )
                {
                    status = SysObjRegisterTypeEx(sys_object_type,
                                                  mempool,
                                                  num_integers,/* integers */
                                                  int_defintion,
                                                  integer_size,
                                                  num_strings,
                                                  num_languages,
                                                  num_locators,
                                                  num_byte_arrays,
                                                  num_ba_elements,
                                                  num_integer_arrays,/* array of integers */
                                                  int_array_defintion,
                                                  integer_array_size,
                                                  num_ia_elements,
                                                    /* blob */
                                                  num_blobs);
                }

                if ( status != SYSTEMOBJECT_STATUS_OK )
                {
                    if ( int_defintion != NULL )
                    {
                        /* Free up the allocation memory */
                        (void)SYSTEMOBJECT_ClientPool_FreeStaticP(mempool,int_defintion);
                        int_defintion = NULL;
                    }

                    if ( int_array_defintion != NULL )
                    {
                        /* Free up the allocation memory */
                        (void)SYSTEMOBJECT_ClientPool_FreeStaticP(mempool,int_array_defintion);
                        int_array_defintion = NULL;
                    }

                }
            }
            else
            {
                status = SYSTEMOBJECT_STATUS_NOT_OK;
            }
        }
        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to create a system object.
  *
  *  @param[in]  sys_object_type The type of system object to be created.
  *  @param[out] *sys_object_handle Returned handle to the created sys object.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @post If successful, a system object of the specified type has been
  *        created and a handle for reference returned.
  *
  *  @sa SYSTEMOBJECT_Delete().
  *  @sa SYSTEMOBJECT_Clone().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE sys_object_type,
                                  SYSTEMOBJECT_HANDLE *sys_object_handle)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {

#ifdef SYSTEMOBJECT_TESTS
        if(Thread_Safe == true)
        {
            (void)sleep(5U);
        }
#endif
        if (sys_object_handle != NULL)
        {
            status = SysObjCreate(sys_object_type, sys_object_handle);
        }

        SysObjSemRelease();
    }

    return (status);
}

/*===========================================================================*/
/**  @brief Allows clients within the system to create a system object from clients mem pool.
  *
  *  @param[in]  sys_object_type The type of system object to be created.
  *  @param[in]  mempool  The memory pool in which this system object should be created in.{HANDLE}
  *  @param[out] *sys_object_handle Returned handle to the created sys object.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @post If successful, a system object of the specified type has been
  *        created and a handle for reference returned.
  *
  *  @sa SYSTEMOBJECT_Delete().
  *  @sa SYSTEMOBJECT_Clone().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_CreateEx(SYSTEMOBJECT_TYPE sys_object_type,
                                  MEMMAN_API_MemoryPoolHandle  *mempool,
                                  SYSTEMOBJECT_HANDLE *sys_object_handle)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {

        if (sys_object_handle != NULL)
        {
            status = SysObjCreateEx(sys_object_type, sys_object_handle, mempool);
        }

        SysObjSemRelease();
    }

    return (status);
}



/*===========================================================================*/
/**  @brief Allows clients within the system to delete a system object. The
  *         function acts recursively on all contained objects such as child
  *         SYSTEMOBJECTs, SYSTEMLOCATORs and SYSTEMSTRINGs. They will each
  *         have their delete function called but of course their true
  *         deletion will be subject to the reference counting rules.
  *
  *  @param[in] sys_object_handle Handle to the sys object to be deleted.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @post If successful, the reference count on the specified system object
  *        has been decremented and if ref count == 0 the sys object deleted
  *        from the system.
  *
  *  @sa SYSTEMOBJECT_Create().
  *  @sa SYSTEMOBJECT_Clone().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Delete(SYSTEMOBJECT_HANDLE sys_object_handle)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_GENERIC *generic_tag = NULL;
    void *storedhandle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
       if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&storedhandle_object))
       {
           generic_tag = (SO_GENERIC*)storedhandle_object;
           node_tag = generic_tag->new_node_tag;

           if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
           {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK and still has outstanding references */
                if ((node != NULL) &&
                    (node->ref_count > 0U))
                {
                    status = SYSTEMOBJECT_STATUS_OK;

                    /* Decrement ref count */
                    node->ref_count--;

                    /* If this is the last ref then actually free the object memory */
                    if ((node->ref_count == 0U) && (node->num_parents == 0U))
                    {
                        /* Delete handles to SYSTEMLOCATORS, SYSTEMSTRINGS etc */
                        status = SysObjDeleteOwnedHandles(node, generic_tag->MemPoolHandle);

                        if (node->num_children > 0U)
                        {
                            /* Delete children too! */
                            SysObjFreeChildObjects(node, generic_tag->MemPoolHandle);
                        }

                        /* Reset object memory to zero's */
                        SysObjReset(node, generic_tag->MemPoolHandle);


                        /* Delete node */
                        SO_GENERIC_FREE(generic_tag->MemPoolHandle,(void*)node_tag);

                        (void)MEMMAN_API_FreeStaticP(generic_tag->MemPoolHandle,generic_tag);

                        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(sys_object_handle))
                        {
                            status = SYSTEMOBJECT_STATUS_NOT_OK;

                        }
                    }
                    else
                    {
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                    }
                }
                else
                {
                    if (node != NULL)
                    {
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                    }
                }
            }
        }
       SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to clone a system object.
  *
  *  @param[in]  sys_object_handle The system object handle to be cloned.
  *  @param[out] *new_sys_object_handle The cloned system object handle.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_Create().
  *  @sa SYSTEMOBJECT_Delete().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Clone(SYSTEMOBJECT_HANDLE sys_object_handle,
                                 SYSTEMOBJECT_HANDLE *new_sys_object_handle)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_GENERIC *generic_tag = NULL;
    void *storedhandle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
       if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&storedhandle_object))
       {
            generic_tag = (SO_GENERIC*)storedhandle_object;
            node_tag = generic_tag->new_node_tag;

            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {

                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK and params OK */
                if ((node != NULL) && (new_sys_object_handle != NULL))
                {
                    /* Clone object by incrementing ref count and returning same object handle */
                    if (node->ref_count < SO_MAX_NUM_CLONES)
                    {
                        node->ref_count++;
                        *new_sys_object_handle = sys_object_handle;
                        status = SYSTEMOBJECT_STATUS_OK;
                    }
                }

                if (node != NULL)
                {
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                }
            }
       }

       SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to compare one system object
  *         with another.
  *
  *  @param[in] sys_object_handle1 - The first system object handle
  *  @param[in] sys_object_handle2 -  The second system object handle
  *  @param[out] match -  The resultant boolean. true if a match
  *
  *  @return Returns #SYSTEM_STATUS_OK if request is successful,
  *          #SYSTEM_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_Create
  *  @sa SYSTEMOBJECT_Delete
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Compare(  SYSTEMOBJECT_HANDLE sys_object_handle1,
                                     SYSTEMOBJECT_HANDLE sys_object_handle2,
                                     bool *match)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag1 = NULL;
    SO_NODE *node1 = NULL;
    SO_MEM_TAG node_tag2 = NULL;
    SO_NODE *node2 = NULL;
    SO_GENERIC *generic_tag1 = NULL;
    SO_GENERIC *generic_tag2 = NULL;
    void *storedhandle_object = NULL;
    void *storedhandle_object1 = NULL;
    *match = false;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        bool handle1valid,handle2valid;
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle1,&storedhandle_object))
        {
            generic_tag1 = (SO_GENERIC*)storedhandle_object;
            node_tag1 = generic_tag1->new_node_tag;

            if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle2,&storedhandle_object1))
            {
                generic_tag2 = (SO_GENERIC*)storedhandle_object1;
                node_tag2 = generic_tag2->new_node_tag;

                handle1valid = SO_GENERIC_HANDLE_IS_VALID(generic_tag1->MemPoolHandle,node_tag1);
                handle2valid = SO_GENERIC_HANDLE_IS_VALID(generic_tag2->MemPoolHandle,node_tag2);

                if ((handle1valid == true) && (handle2valid == true))
                {
                    node1 = (SO_NODE*)SO_GENERIC_LOCK(generic_tag1->MemPoolHandle,node_tag1);
                    node2 = (SO_NODE*)SO_GENERIC_LOCK(generic_tag2->MemPoolHandle,node_tag2);

                    /* If locked OK and params OK */
                    if ((node1 != NULL) && (node2 != NULL))
                    {
                        *match = true;
                        status = SysObjCompare(node1, node2, match, generic_tag1->MemPoolHandle);
                    }

                    if (node1 != NULL)
                    {
                        SO_GENERIC_UNLOCK(generic_tag1->MemPoolHandle,node_tag1);
                    }
                    if (node2 != NULL)
                    {
                        SO_GENERIC_UNLOCK(generic_tag2->MemPoolHandle,node_tag2);
                    }
                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to add a system object to be
  *         to another system object. The object then becomes a child of the
  *         parent. The child object must have been either created or cloned
  *         before being added. The ownership of the handle of the child
  *         passed to this function will then belong to the parent object and
  *         will be deleted at the same time as the parent.
  *
  *  @param[in] parent_sys_object_handle The handle to the parent object.
  *  @param[in] child_sys_object_handle The handle of the child object.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @post If successful, a system object of the specified type has been added
  *        to the given parent object.
  *
  *  @sa SYSTEMOBJECT_Create().
  *  @sa SYSTEMOBJECT_Delete().
  *  @sa SYSTEMOBJECT_Clone().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_AddChild(SYSTEMOBJECT_HANDLE parent_sys_object_handle,
                                    SYSTEMOBJECT_HANDLE child_sys_object_handle)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG parent_node_tag = NULL;
    SO_MEM_TAG child_node_tag = NULL;
    SO_NODE *parent_node = NULL;
    SO_NODE *child_node = NULL;
    SO_GENERIC *generic_tag1 = NULL;
    SO_GENERIC *generic_tag2 = NULL;
    void *handle_object = NULL;
    void *handle_object1 = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        bool parentValid, childValid;

        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(parent_sys_object_handle,&handle_object))
        {
            generic_tag1 = (SO_GENERIC*)handle_object;
            parent_node_tag = generic_tag1->new_node_tag;

            if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(child_sys_object_handle,&handle_object1))
            {
                generic_tag2 = (SO_GENERIC*)handle_object1;
                child_node_tag = generic_tag2->new_node_tag;

                parentValid = SO_GENERIC_HANDLE_IS_VALID(generic_tag1->MemPoolHandle,parent_node_tag);
                childValid = SO_GENERIC_HANDLE_IS_VALID(generic_tag2->MemPoolHandle,child_node_tag);

                if ((parentValid == true) &&
                    (childValid == true) &&
                    (parent_sys_object_handle != child_sys_object_handle))
                {
                    parent_node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag1->MemPoolHandle,parent_node_tag);

                    /* If locked OK */
                    if (parent_node != NULL)
                    {
                        if (parent_node->num_children < SO_MAX_NUM_CHILDREN)
                        {
                            /* Lock child object and increment its parent count */
                            child_node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag2->MemPoolHandle,child_node_tag);

                            /* If locked OK, object is still valid,
                               can still add a parent to the child, and
                               if the object has been cloned / created before being added */
                            if ((child_node != NULL) &&
                                (child_node->num_parents < SO_MAX_NUM_PARENTS) &&
                                (child_node->ref_count > 0U))
                            {
                                status = SysObjAddChildObjectHandle(parent_node, child_node_tag,child_sys_object_handle,generic_tag2->MemPoolHandle );

                                if (status == SYSTEMOBJECT_STATUS_OK)
                                {
                                    /* Increment parents number of children */
                                    parent_node->num_children++;

                                    /* This childs number of parents is incremented */
                                    child_node->num_parents++;

                                    /* Now that this child is added to a parent object,
                                       we need to remove its corresponding create / clone reference */
                                    child_node->ref_count--;
                                }
                            }

                            if (child_node != NULL)
                            {
                                SO_GENERIC_UNLOCK(generic_tag2->MemPoolHandle,child_node_tag);
                            }
                        }

                        SO_GENERIC_UNLOCK(generic_tag1->MemPoolHandle,parent_node_tag);
                    }
                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve the number of child
  *         system objects contained within a specified system object. This
  *         method retrieves the number of system objects one level down within
  *         the specified system object (i.e. not the children's children).
  *
  *  @param[in]  parent_sys_object_handle Handle to the system object.
  *  @param[out] *num_child_objects Returned number of children system objects.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetChildObjectHandle().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetNumChildObjects(SYSTEMOBJECT_HANDLE parent_sys_object_handle,
                                              uint32_t *num_child_objects)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_GENERIC *generic_tag = NULL;
    void *handle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(parent_sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;

            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK and params OK */
                if ((node != NULL) && (num_child_objects != NULL))
                {
                    *num_child_objects = node->num_children;
                    status = SYSTEMOBJECT_STATUS_OK;
                }

                if (node != NULL)
                {
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve a system object
  *         handle for the specified child system object. The returned child
  *         handle is NOT a clone so it does not need to be (and should not be)
  *         deleted.
  *
  *  @param[in]  parent_sys_object_handle Handle to the parent system object.
  *  @param[in]  child_object_num ID of the child system object obtained from
  *              the call to #SYSTEMOBJECT_GetNumChildObjects.
  *  @param[out] *child_sys_object_handle The system object handle to the
  *              specified child system object handle.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetNumChildObjects().
  *  @sa SYSTEMOBJECT_GetType().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetChildObjectHandle(SYSTEMOBJECT_HANDLE parent_sys_object_handle,
                                                uint32_t child_object_num,
                                                SYSTEMOBJECT_HANDLE *child_sys_object_handle)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG parent_node_tag = NULL;
    SO_MEM_TAG child_node_tag = NULL;
    SO_GENERIC *generic_tag = NULL;
    SO_NODE *parent_node = NULL;
    void *handle_object = NULL;
    SYSTEMOBJECT_HANDLE Childobj_handle;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(parent_sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            parent_node_tag = generic_tag->new_node_tag;

            *child_sys_object_handle = (SYSTEMOBJECT_HANDLE)NULL;

            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,parent_node_tag))
            {
                parent_node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,parent_node_tag);

                /* If locked OK and params OK */
                if ((parent_node != NULL) &&
                    (child_object_num < parent_node->num_children) &&
                    (child_sys_object_handle != NULL))
                {
                    if (child_object_num < parent_node->num_children)
                    {
                        status = SysObjGetChildObjectHandle(parent_node,
                                                            child_object_num,
                                                            &child_node_tag,&Childobj_handle,generic_tag->MemPoolHandle);

                        if (status == SYSTEMOBJECT_STATUS_OK)
                        {

                            *child_sys_object_handle = Childobj_handle;
                        }
                    }
                }

                if (parent_node != NULL)
                {
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,parent_node_tag);
                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve the sys object type
  *         from the specified system object handle.
  *
  *  @param[in]  sys_object_handle Handle to the system object.
  *  @param[out] *sys_object_type The type of system object returned for the
  *              specified system object handle.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetType(SYSTEMOBJECT_HANDLE sys_object_handle,
                                   SYSTEMOBJECT_TYPE *sys_object_type)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_GENERIC *generic_tag = NULL;
    SO_TYPE_NODE *type_node = NULL;
    void *handle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;

            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);
                /* If locked OK */
                if (node != NULL)
                {
                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if (type_node != NULL)
                    {
                        *sys_object_type = type_node->type;
                        status = SYSTEMOBJECT_STATUS_OK;

                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    }

                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);

                }
            }
        }
        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve the size in bytes of
  *         buffer space required for a serialise operation. This will include
  *         space required by an object's child objects.
  *
  *  @param[in]  sys_object_handle Handle to the sys object.
  *  @param[out] *sys_object_size The size, in bytes, of the de-serialised
  *              specified system object.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_Serialise().
  *  @sa SYSTEMOBJECT_Deserialise().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetSize(SYSTEMOBJECT_HANDLE sys_object_handle,
                                   uint32_t *sys_object_size)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_GENERIC *generic_tag = NULL;
    SO_NODE *node = NULL;
    void *handle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;

            /* check valid handle */
            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK and params OK */
                if (node != NULL)
                {
                    if (sys_object_size != NULL)
                    {
                        *sys_object_size = 0U;
                        status = SysObjSerialiseGetBufSize(node, sys_object_size, generic_tag->MemPoolHandle);
                    }
                }
                if (node != NULL)
                {
                   SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                }
            }
        }

        SysObjSemRelease();
    }

    return (status);

}


/*===========================================================================*/
/**  @brief Allows clients within the system to serialise the specified system
  *         object into the supplied buffer.
  *
  *  @param[in]     sys_object_handle Handle to the sys object.
  *  @param[in]     *sys_object_buffer The buffer to which the system object is
  *                 to be serialised.
  *  @param[in,out] *size On input, this is the size of the buffer and should
  *                 be at least as large as the value returned by
  *                 #SYSTEMOBJECT_GetSize. On output, it indicates the number
  *                 of bytes written to the buffer at the end of the serialise
  *                 process.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_Deserialise().
  *  @sa SYSTEMOBJECT_GetSize().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Serialise(SYSTEMOBJECT_HANDLE sys_object_handle,
                                     uint8_t *sys_object_buffer,
                                     uint32_t *size)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_GENERIC *generic_tag = NULL;
    uint8_t *local_sys_object_buffer = sys_object_buffer;
    uint32_t required_size = 0U;
    void *handle_object = NULL;
    uint32_t serial_size = *size;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;
            /* check valid handle */
            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);
                /* If locked OK and params OK */
                if ((node != NULL) &&
                    (node->num_parents == 0U))
                {
                    /* check supplied buffer is big enough */
                    status = SysObjSerialiseGetBufSize(node, &required_size, generic_tag->MemPoolHandle);

                    if (*size < required_size)
                    {
                        status = SYSTEMOBJECT_STATUS_NOT_OK;
                    }

                    /* serialise if it should all fit */
                    if (status == SYSTEMOBJECT_STATUS_OK)
                    {
                        /* serialise object... */
                        *size = 0U;
                        status = SysObjSerialise(node, &local_sys_object_buffer,size, generic_tag->MemPoolHandle);
                    }

                    /* sanity check size of buffer for overrun */
                    if (*size > serial_size)
                    {
                        status = SYSTEMOBJECT_STATUS_NOT_OK;
                    }
                }


                SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);

            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to deserialise the specified
  *         buffer into a sys object.
  *
  *  @param[in]     *sys_object_buffer The buffer that contains the serialised
  *                 system object.
  *  @param[out]    *sys_object_handle Returned handle to the sys object.
  *  @param[in,out] *size On input, this is the size of the buffer and should
  *                 be at least as large as the value returned by
  *                 #SYSTEMOBJECT_GetSize. On output, it indicates the number
  *                 of bytes read from the buffer at the end of the deserialise
  *                 process.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_Serialise().
  *  @sa SYSTEMOBJECT_GetSize().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Deserialise(uint8_t* sys_object_buffer,
                                       SYSTEMOBJECT_HANDLE *sys_object_handle,
                                       uint32_t *size)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag;
    SO_NODE *node = NULL;
    SO_GENERIC *generic_tag = NULL;
    SYSTEMOBJECT_TYPE type;
    uint32_t num_children;
    uint8_t *local_sys_object_buffer = sys_object_buffer;
    void *handle_object = NULL;
    uint32_t deserial_size = *size;


    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        *size = 0U;
        SysObjDeserialiseHeader(&local_sys_object_buffer,
                                &type,
                                &num_children,size);

        
        status = SysObjCreate(type, sys_object_handle);

        if (status == SYSTEMOBJECT_STATUS_OK)
        {
            if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject((*sys_object_handle),&handle_object))
            {
                generic_tag = (SO_GENERIC*)handle_object;
                node_tag = generic_tag->new_node_tag;

                /* check valid handle */
                if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
                {
                    node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                    /* If locked OK and params OK */
                    if (node != NULL)
                    {
                        node->num_parents = 0U;
                        node->num_children = num_children;
                        node->ref_count = 1U;

                        /* deserialise object... */
                        status = SysObjDeserialise(&local_sys_object_buffer, node,size,generic_tag->MemPoolHandle);

                        /* sanity check buffer size for overrun */
                        if (*size > deserial_size)
                        {
                            status = SYSTEMOBJECT_STATUS_NOT_OK;
                        }
                    }

                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);

                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to set an integer property on
  *         the specified system object.
  *
  *  @param[in] sys_object_handle Handle to the sys object.
  *  @param[in] property_id ID of the property to be set.
  *  @param[in] prop_value Value of the property.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetInteger().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_HANDLE sys_object_handle,
                                      SYSTEMOBJECT_PROPID property_id,
                                      uint32_t prop_value)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_TYPE_NODE *type_node = NULL;
    void *handle_object = NULL;
    SO_GENERIC *generic_tag = NULL;
    DIAG_DECLARE_FUNCTION("SYSTEMOBJECT_SetInteger");

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;


            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK and property id is as expected */
                if (node != NULL)
                {
                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if(type_node != NULL)
                    {
                        DIAG_LOG_INFO(f_SO_DiagSegId, ("type_node->type 0x%X type_node->client_pool %d\n",type_node->type,type_node->client_pool));
                    }

                    if ((type_node != NULL) &&
                        (SYSTEM_OBJECT_CHECK_TYPES_OK(property_id,
                                                      type_node->type,
                                                      SYSTEMOBJECT_PROP_TYPE_I)))
                    {
                        /* Just call generic function as no objects exist, yet,
                           that don't conform to the generic format */
                        if(type_node->client_pool == false)
                        {
                            status = SysObjGenericSetInt(   node,
                                                            type_node,
                                                            SYSTEM_OBJECT_GET_PROPERTY_ID( property_id ),
                                                            prop_value, generic_tag->MemPoolHandle);
                        }
                        else
                        {
                            status = SysObjGenericSetIntEx( node,
                                                            type_node,
                                                            SYSTEM_OBJECT_GET_PROPERTY_ID( property_id ),
                                                            prop_value, generic_tag->MemPoolHandle);
                        }
                    }
                    if (type_node != NULL)
                    {
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);
                    }

                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve an integer property
  *         on the specified system object. Only properties that have been set
  *         may be retrieved.
  *
  *  @param[in]  sys_object_handle Handle to the sys object.
  *  @param[in]  property_id ID of the property to be retrieved.
  *  @param[out] *prop_value Value of the property.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_SetInteger().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetInteger(SYSTEMOBJECT_HANDLE sys_object_handle,
                                      SYSTEMOBJECT_PROPID property_id,
                                      uint32_t *prop_value)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_TYPE_NODE *type_node = NULL;
    void *handle_object = NULL;
    SO_GENERIC *generic_tag = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;

            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK, params OK and property id is as expected */
                if (node != NULL)
                {
                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if ((type_node != NULL) &&
                        (prop_value != NULL) &&
                        (SYSTEM_OBJECT_CHECK_TYPES_OK(property_id,
                                                      type_node->type,
                                                      SYSTEMOBJECT_PROP_TYPE_I)))
                    {
                        /* Just call generic function as no objects exist, yet,
                           that don't conform to the generic format */
                        if(type_node->client_pool == false)
                        {
                            status = SysObjGenericGetInt(   node,
                                                            type_node,
                                                            SYSTEM_OBJECT_GET_PROPERTY_ID( property_id ),
                                                            prop_value, generic_tag->MemPoolHandle);
                        }
                        else
                        {
                            status = SysObjGenericGetIntEx(   node,
                                                            type_node,
                                                            SYSTEM_OBJECT_GET_PROPERTY_ID( property_id ),
                                                            prop_value, generic_tag->MemPoolHandle);
                        }
                    }
                    if (type_node != NULL)
                    {

                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);
                    }

                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);

                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to set a string property on the
  *         specified system object. The ownership of the SYSTEMSTRING_Handle
  *         passed to this function will then belong to the object and will be
  *         deleted at the same time as the object. It should therefore be a
  *         clone unless it has been created purely to belong to the object.
  *
  *  @param[in] sys_object_handle Handle to the sys object.
  *  @param[in] property_id ID of the property to be retrieved.
  *  @param[in] prop_value Value of the property.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetString().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_SetString(SYSTEMOBJECT_HANDLE sys_object_handle,
                                     SYSTEMOBJECT_PROPID property_id,
                                     SYSTEMSTRING_Handle prop_value)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_TYPE_NODE *type_node = NULL;
    SO_GENERIC *generic_tag = NULL;
    void *handle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;

            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {

                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);


                /* If locked OK and property id is as expected */
                if (node != NULL)
                {

                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if ((type_node != NULL) &&
                        (SYSTEM_OBJECT_CHECK_TYPES_OK(property_id,
                                                      type_node->type,
                                                      SYSTEMOBJECT_PROP_TYPE_STRING)))
                    {
                        /* Just call generic function as no objects exist, yet,
                           that don't conform to the generic format */
                        status = SysObjSetString(   node,
                                                    type_node,
                                                    SYSTEM_OBJECT_GET_PROPERTY_ID( property_id ),
                                                    prop_value, generic_tag->MemPoolHandle);
                    }
                    if (type_node != NULL)
                    {
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    }
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);

                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve a string property on
  *         the specified system object. The returned handle is NOT a clone so
  *         it does not need to be (and should not be) deleted. Only properties
  *         that have been set may be retrieved.
  *
  *  @param[in]  sys_object_handle Handle to the sys object.
  *  @param[in]  property_id ID of the property to be retrieved.
  *  @param[out] *prop_value Value of the property.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_SetString().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetString(SYSTEMOBJECT_HANDLE sys_object_handle,
                                      SYSTEMOBJECT_PROPID property_id,
                                      SYSTEMSTRING_Handle *prop_value)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_TYPE_NODE *type_node = NULL;
    SO_GENERIC *generic_tag = NULL;
    SYSTEMSTRING_Handle *p_locator;
    uint32_t property_flag_index;
    void *handle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;
            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK, params OK and property id is as expected */
                if (node != NULL)
                {
                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if ((type_node != NULL) &&
                        (prop_value != NULL) &&
                        (SYSTEM_OBJECT_CHECK_TYPES_OK(property_id,
                                                      type_node->type,
                                                      SYSTEMOBJECT_PROP_TYPE_STRING)))
                    {
                        /* Get pointer to locator handle location */
                        status = SysObjGetStringPointer(node,
                                                        SYSTEM_OBJECT_GET_PROPERTY_ID( property_id ),
                                                        &p_locator,
                                                        &property_flag_index, generic_tag->MemPoolHandle);

                        if (status == SYSTEMOBJECT_STATUS_OK)
                        {
                            if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), property_flag_index))
                            {
                                /* Get locator handle */
                                *prop_value = *p_locator;
                            }
                            else
                            {
                                status = SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET;
                                *prop_value = 0UL;
                            }
                        }
                    }
                    if (type_node != NULL)
                    {
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);
                    }
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);

                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to set a byte array property on
  *         the specified system object.
  *
  *  @param[in] sys_object_handle Handle to the sys object.
  *  @param[in] property_id ID of the property to be retrieved.
  *  @param[in] *byte_array Pointer to byte array to set.
  *  @param[in] num_bytes Size of input array. Must not exceed the maximum size
  *             specified by the object type,
  *             e.g. SYSTEMOBJECT_CACI_BA_MAX_BYTES.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetByteArray().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_SetByteArray(SYSTEMOBJECT_HANDLE sys_object_handle,
                                        SYSTEMOBJECT_PROPID property_id,
                                        const uint8_t *byte_array,
                                        uint32_t num_bytes)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_TYPE_NODE *type_node = NULL;
    SO_GENERIC *generic_tag = NULL;
    void *handle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;
            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK and property id is as expected */
                if (node != NULL)
                {
                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if ((type_node != NULL) &&
                        ((byte_array != NULL) || (num_bytes == 0U)) &&
                        (SYSTEM_OBJECT_CHECK_TYPES_OK(property_id,
                                                      type_node->type,
                                                      SYSTEMOBJECT_PROP_TYPE_BA)))
                    {
                        status = SysObjSetByteArray(node,
                                                    type_node,
                                                    SYSTEM_OBJECT_GET_PROPERTY_ID( property_id ),
                                                    byte_array,
                                                    num_bytes, generic_tag->MemPoolHandle);
                    }
                    if (type_node != NULL)
                    {
                       SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);
                    }

                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to get a byte array property on
  *         the specified system object. Only properties that have been set may
  *         be retrieved.
  *
  *  @param[in]     sys_object_handle Handle to the sys object.
  *  @param[in]     property_id ID of the property to be retrieved.
  *  @param[out]    *byte_array Pointer to byte array buffer to retrieve data.
  *  @param[in,out] *array_size On input, size of array buffer. On output, size
  *                 of array retrieved.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_SetByteArray().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetByteArray(SYSTEMOBJECT_HANDLE sys_object_handle,
                                        SYSTEMOBJECT_PROPID property_id,
                                        uint8_t *byte_array,
                                        uint32_t *array_size)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_TYPE_NODE *type_node = NULL;
    SO_GENERIC *generic_tag = NULL;
    uint8_t *p_object_array;
    uint32_t data_size;
    uint32_t max_array_size; /* Not used */
    uint32_t property_flag_index;
    void *handle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;

            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
               node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK and property id is as expected */
                if (node != NULL)
                {

                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if ((type_node != NULL) &&
                        (array_size != NULL) &&
                        ((byte_array != NULL) || (*array_size == 0U)) &&
                        (SYSTEM_OBJECT_CHECK_TYPES_OK(property_id,
                                                      type_node->type,
                                                      SYSTEMOBJECT_PROP_TYPE_BA)))
                    {
                        /* Get pointer to start of objects byte array */
                        status = SysObjGetByteArrayPointer(node,
                                                           SYSTEM_OBJECT_GET_PROPERTY_ID( property_id ),
                                                           &p_object_array,
                                                           &max_array_size,
                                                           &data_size,
                                                           &property_flag_index, generic_tag->MemPoolHandle);

                        if (status == SYSTEMOBJECT_STATUS_OK)
                        {
                            status = SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET;
                            /* Only OK if the property flag is set */
                            if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), property_flag_index))
                            {
                                status = SYSTEMOBJECT_STATUS_NOT_OK;
                                /* If supplied array buffer is big enough to fit the data */
                                if (*array_size >= data_size)
                                {
                                    if (byte_array != NULL)
                                    {
                                        (void)memcpy(byte_array, p_object_array, (size_t)data_size);

                                        /* Return the number of bytes copied */
                                        *array_size = data_size;

                                        status = SYSTEMOBJECT_STATUS_OK;
                                    }
                                    else
                                    {
                                        if (data_size == 0U)
                                        {
                                            /* Even though the pointer is null, we're still OK */
                                            status = SYSTEMOBJECT_STATUS_OK;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (type_node != NULL)
                    {
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);
                    }
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to set a system locator property
  *         on the specified system object. The ownership of the
  *         SYSTEMLOCATOR_Handle passed to this function will then belong to
  *         the object and will be deleted at the same time as the object.
  *         It should therefore be a clone unless it has been created purely to
  *         belong to the object.
  *
  *  @param[in] sys_object_handle Handle to the sys object.
  *  @param[in] property_id ID of the property to be retrieved.
  *  @param[in] prop_value Value of the property.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetLocator().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_SetLocator(SYSTEMOBJECT_HANDLE sys_object_handle,
                                      SYSTEMOBJECT_PROPID property_id,
                                      SYSTEMLOCATOR_Handle prop_value)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_TYPE_NODE *type_node = NULL;
    SO_GENERIC *generic_tag = NULL;
    void *handle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;

            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK and property id is as expected */
                if (node != NULL)
                {

                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if ((type_node != NULL) &&
                        (SYSTEM_OBJECT_CHECK_TYPES_OK(property_id,
                                                      type_node->type,
                                                      SYSTEMOBJECT_PROP_TYPE_LOCATOR)))
                    {
                        /* Just call generic function as no objects exist, yet,
                           that don't conform to the generic format */
                        status = SysObjSetLocator(  node,
                                                    type_node,
                                                    SYSTEM_OBJECT_GET_PROPERTY_ID( property_id ),
                                                    prop_value, generic_tag->MemPoolHandle);
                    }
                    if (type_node != NULL)
                    {
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);
                    }
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve a system locator
  *         property on the specified system object.  The returned handle is
  *         NOT a clone so it does not need to be (and should not be) deleted.
  *         Only properties that have been set may be retrieved.
  *
  *  @param[in]  sys_object_handle Handle to the sys object.
  *  @param[in]  property_id ID of the property to be retrieved.
  *  @param[out] *prop_value Value of the property.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_SetLocator().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetLocator(SYSTEMOBJECT_HANDLE sys_object_handle,
                                      SYSTEMOBJECT_PROPID property_id,
                                      SYSTEMLOCATOR_Handle *prop_value)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_TYPE_NODE *type_node = NULL;
    SO_GENERIC *generic_tag = NULL;
    SYSTEMLOCATOR_Handle *p_locator;
    uint32_t property_flag_index;
    void *handle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;
            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK, params OK and property id is as expected */
                if (node != NULL)
                {

                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if ((type_node != NULL) &&
                        (prop_value != NULL) &&
                        (SYSTEM_OBJECT_CHECK_TYPES_OK(property_id,
                                                      type_node->type,
                                                      SYSTEMOBJECT_PROP_TYPE_LOCATOR)))
                    {
                        /* Get pointer to locator handle location */
                        status = SysObjGetLocatorPointer(   node,
                                                            SYSTEM_OBJECT_GET_PROPERTY_ID( property_id ),
                                                            &p_locator,
                                                            &property_flag_index, generic_tag->MemPoolHandle);

                        if (status == SYSTEMOBJECT_STATUS_OK)
                        {
                            if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), property_flag_index))
                            {
                                /* Get locator handle */
                                *prop_value = *p_locator;
                            }
                            else
                            {
                                status = SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET;
                                *prop_value = 0U;
                            }
                        }
                    }
                    if (type_node != NULL)
                    {
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);
                    }
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to set an ISO639 language property
  *         on the specified system object.
  *
  *  @param[in] sys_object_handle Handle to the sys object.
  *  @param[in] property_id ID of the property to be retrieved.
  *  @param[in] prop_value Value of the property.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetLanguage().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_SetLanguage(SYSTEMOBJECT_HANDLE sys_object_handle,
                                       SYSTEMOBJECT_PROPID property_id,
                                       SYSTEMLANG_ISO639 prop_value)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_TYPE_NODE *type_node = NULL;
    SO_GENERIC *generic_tag = NULL;
    uint32_t prop_idx = 0U;
    void *handle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;
            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {

                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);
                /* If locked OK and property id is as expected */
                if (node != NULL)
                {
                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if ((type_node != NULL) &&
                        (SYSTEM_OBJECT_CHECK_TYPES_OK(property_id,
                                                      type_node->type,
                                                      SYSTEMOBJECT_PROP_TYPE_LANG)))
                    {
                        prop_idx = SYSTEM_OBJECT_GET_PROPERTY_ID( property_id );
                        if (prop_idx < type_node->num_languages)
                        {
                            /* Just call generic function as no objects exist, yet,
                               that don't conform to the generic format */
                            status = SysObjGenericSetISOLang(   node,
                                                                type_node,
                                                                prop_idx,
                                                                prop_value);
                        }
                    }
                    if (type_node != NULL)
                    {
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);
                    }
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                }
            }
        }

        SysObjSemRelease();
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve an ISO639 language
  *         property on the specified system object. Only properties that
  *         have been set may be retrieved.
  *
  *  @param[in]  sys_object_handle Handle to the sys object.
  *  @param[in]  property_id ID of the property to be retrieved.
  *  @param[out] *prop_value Value of the property.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_SetLanguage().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetLanguage(SYSTEMOBJECT_HANDLE sys_object_handle,
                                       SYSTEMOBJECT_PROPID property_id,
                                       SYSTEMLANG_ISO639 *prop_value)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_TYPE_NODE *type_node = NULL;
    SO_GENERIC *generic_tag = NULL;
    uint32_t prop_idx = 0U;
    void *handle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;
            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK, params OK and property id is as expected */
                if (node != NULL)
                {
                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if ((type_node != NULL) &&
                        (prop_value != NULL) &&
                        (SYSTEM_OBJECT_CHECK_TYPES_OK(property_id,
                                                      type_node->type,
                                                      SYSTEMOBJECT_PROP_TYPE_LANG)))
                    {
                        prop_idx = SYSTEM_OBJECT_GET_PROPERTY_ID( property_id );
                        if (prop_idx < type_node->num_languages)
                        {
                            if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), (type_node->languages_first_prop_index + prop_idx)))
                            {
                                /* Just call generic function as no objects exist, yet,
                                   that don't conform to the generic format */
                                SysObjGenericGetISOLang(   node,
                                                                    type_node,
                                                                    prop_idx,
                                                                    prop_value);
                                status = SYSTEMOBJECT_STATUS_OK;
                            }
                            else
                            {
                                status = SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET;
                            }
                        }
                    }
                    if (type_node != NULL)
                    {
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    }
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);

                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to set an integer array property
  *         on the specified system object.
  *
  *  @param[in] sys_object_handle Handle to the sys object.
  *  @param[in] property_id ID of the property to be retrieved.
  *  @param[in] *int_array Pointer to byte array to set.
  *  @param[in] num_elements Number of elements in input array. Must not exceed
  *             the maximum size specified by the object type,
  *             e.g. SYSTEMOBJECT_CASI_IA_MAX_ELEMENTS.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetIntegerArray().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_SetIntegerArray(SYSTEMOBJECT_HANDLE sys_object_handle,
                                           SYSTEMOBJECT_PROPID property_id,
                                           const uint32_t *int_array,
                                           uint32_t num_elements)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_TYPE_NODE *type_node = NULL;
    SO_GENERIC *generic_tag = NULL;
    void *handle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;
            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK and property id is as expected */
                if (node != NULL)
                {
                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if ((type_node != NULL) &&
                        ((int_array != NULL) || (num_elements == 0U)) &&
                        (SYSTEM_OBJECT_CHECK_TYPES_OK(property_id,
                                                      type_node->type,
                                                      SYSTEMOBJECT_PROP_TYPE_IA)))
                    {
                        status = SysObjSetIntegerArray( node,
                                                        type_node,
                                                        SYSTEM_OBJECT_GET_PROPERTY_ID( property_id ),
                                                        int_array,
                                                        num_elements, generic_tag->MemPoolHandle);
                    }
                    if (type_node != NULL)
                    {
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);
                    }

                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);

                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to get an integer array property
  *         on the specified system object. Only properties that have been set
  *         may be retrieved.
  *
  *  @param[in]     sys_object_handle Handle to the sys object.
  *  @param[in]     property_id ID of the property to be retrieved.
  *  @param[out]    *int_array Pointer to int array buffer to retrieve data into.
  *  @param[in,out] *num_elements On input, number of elements in array buffer.
  *                 On output, number of elements in retrieved array.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_SetIntegerArray().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetIntegerArray(SYSTEMOBJECT_HANDLE sys_object_handle,
                                           SYSTEMOBJECT_PROPID property_id,
                                           uint32_t *int_array,
                                           uint32_t *num_elements)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_TYPE_NODE *type_node = NULL;
    SO_GENERIC *generic_tag = NULL;
    uint32_t *p_int_array = NULL;
    uint32_t current_num_elements = 0U;
    uint32_t max_array_size; /* Not used */
    uint32_t property_flag_index;
    void *handle_object = NULL;
    uint32_t total_size = 0U;
    uint32_t prop_idx;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;
            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK and property id is as expected */
                if (node != NULL)
                {
                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if ((type_node != NULL) &&
                        (num_elements != NULL) &&
                        ((int_array != NULL) || (*num_elements == 0U)) &&
                        (SYSTEM_OBJECT_CHECK_TYPES_OK(property_id,
                                                      type_node->type,
                                                      SYSTEMOBJECT_PROP_TYPE_IA)))
                    {
                        /* Get pointer to start of objects byte array */
                        status = SysObjGetIntegerArrayPointer(node,
                                                              SYSTEM_OBJECT_GET_PROPERTY_ID( property_id ),
                                                              &p_int_array,
                                                              &max_array_size,
                                                              &current_num_elements,
                                                              &property_flag_index, generic_tag->MemPoolHandle);

                        if (status == SYSTEMOBJECT_STATUS_OK)
                        {
                            status = SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET;
                            if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), property_flag_index))
                            {
                                status = SYSTEMOBJECT_STATUS_NOT_OK;

                                /* If supplied array buffer is big enough to fit the data */
                                if (*num_elements >= current_num_elements)
                                {
                                    if (int_array != NULL)
                                    {
                                        if(type_node->client_pool == false)
                                        {
                                            total_size = (sizeof(uint32_t)*current_num_elements);
                                        }
                                        else
                                        {
                                            prop_idx = SYSTEM_OBJECT_GET_PROPERTY_ID( property_id );
                                            total_size = ( current_num_elements * type_node->int_array_defintion[prop_idx] );
                                        }

                                        (void)memcpy(int_array, p_int_array, (size_t)total_size );

                                        /* Return the number of elements copied */
                                        *num_elements = current_num_elements;

                                        status = SYSTEMOBJECT_STATUS_OK;
                                    }
                                    else
                                    {
                                        if (current_num_elements == 0U)
                                        {
                                            /* Even though the pointer is null, we're still OK */
                                            status = SYSTEMOBJECT_STATUS_OK;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (type_node != NULL)
                    {
                       SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);
                    }
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                }
            }
        }
        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to delete a specified child system object
  *         from a parent system object. The deleted child
  *         handle can not be accessed once it is deleted.
  *
  *  @param[in]  parent_sys_object_handle Handle to the parent system object.
  *  @param[in]  child_sys_object_handle The system object handle to the
  *              specified child system object handle.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetNumChildObjects().
  *  @sa SYSTEMOBJECT_AddChild().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_DeleteChild(SYSTEMOBJECT_HANDLE parent_sys_object_handle,
                                       SYSTEMOBJECT_HANDLE child_sys_object_handle)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_GENERIC *generic_tag = NULL;
    SO_NODE *node = NULL;
    void *storedhandle_object = NULL;
    SYSTEMOBJECT_HANDLE immediate_parent;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {

      if(SYSTEMOBJECT_STATUS_OK == SysObjFindParentHandle(parent_sys_object_handle,child_sys_object_handle,&immediate_parent))
      {
         if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(immediate_parent,&storedhandle_object))
         {
             generic_tag = (SO_GENERIC*)storedhandle_object;
             node_tag = generic_tag->new_node_tag;

             if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
             {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK and still has outstanding references */
                if(node != NULL)
                {
                    if (node->num_children > 0U)
                    {
                        /* Delete child object */
                        if(SYSTEMOBJECT_STATUS_OK == (status = SysObjFreeChildObject(node,child_sys_object_handle,generic_tag->MemPoolHandle)))
                        {
                          node->num_children--;
                        }
                    }
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);

                  }
              }
           }
        }
      SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to set a blob property on
  *         the specified system object.
  *
  *         Note1 Only the creator of an object may write to the object.
  *         Note2 Only SystemObject that have been created using the RegisterEx or CreateEx methods support blob properties.
  *         Note3 Upon setting, SystemObject will try and allocate sufficient memory from the registered client's memory pool.
  *
  *  @param[in] sys_object_handle Handle to the sys object.
  *  @param[in] property_id ID of the property to be set.
  *  @param[in] *blob Pointer to blob to set.
  *  @param[in] blob_length Size of blob.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetByteArray().
  *  @sa SYSTEMOBJECT_RegisterEx().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_SetBlob(SYSTEMOBJECT_HANDLE sys_object_handle,
                                        SYSTEMOBJECT_PROPID property_id,
                                        const uint8_t *blob,
                                        uint32_t blob_length)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_TYPE_NODE *type_node = NULL;
    SO_GENERIC *generic_tag = NULL;
    void *handle_object = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;
            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK and property id is as expected */
                if (node != NULL)
                {
                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if ((type_node != NULL) &&
                        ((blob!= NULL) || (blob_length == 0U)) &&
                        (SYSTEM_OBJECT_CHECK_TYPES_OK(property_id,
                                                      type_node->type,
                                                      SYSTEMOBJECT_PROP_TYPE_BLOB)))
                    {

                        status = SysObjSetBlob(node,
                                               type_node,
                                               SYSTEM_OBJECT_GET_PROPERTY_ID( property_id ),
                                               blob,
                                               blob_length, generic_tag->MemPoolHandle);
                    }
                    if (type_node != NULL)
                    {
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);
                    }

                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);

                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to get a blob property on
  *         the specified system object. Only properties that have been set may
  *         be retrieved.
  *
  *         Note1 provided blob buffer shall be big enough to hold the entire blob, otherwise an error will be returned and blob_length parameter will be set to the actual size.
  *
  *  @param[in]     sys_object_handle Handle to the sys object.
  *  @param[in]     property_id ID of the property to be retrieved.
  *  @param[in]     *blob Pointer to buffer to retrieve blob data.
  *  @param[in,out] *blob_length On input, size of buffer. On output, actual size
  *                 of array retrieved.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_SetBlob().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetBlob(SYSTEMOBJECT_HANDLE sys_object_handle,
                                        SYSTEMOBJECT_PROPID property_id,
                                        uint8_t *blob,
                                        uint32_t *blob_length)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    SO_TYPE_NODE *type_node = NULL;
    SO_GENERIC *generic_tag = NULL;
    uint8_t *p_object_array;
    uint32_t property_flag_index;
    void *handle_object = NULL;
    uint32_t blob_size = 0U;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&handle_object))
        {
            generic_tag = (SO_GENERIC*)handle_object;
            node_tag = generic_tag->new_node_tag;
            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK and property id is as expected */
                if (node != NULL)
                {
                    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node->type_node_tag);

                    if ((type_node != NULL)&&
                        (blob_length!=NULL)&&
                        ((blob != NULL) || (*blob_length == 0U)) &&
                        (SYSTEM_OBJECT_CHECK_TYPES_OK(property_id,
                                                      type_node->type,
                                                      SYSTEMOBJECT_PROP_TYPE_BLOB)))
                    {

                        /* Get pointer to start of objects byte array */
                        status = SysObjGetBlob_Pointer(node,
                                                      SYSTEM_OBJECT_GET_PROPERTY_ID( property_id ),
                                                      &p_object_array,
                                                      &blob_size,
                                                      &property_flag_index,generic_tag->MemPoolHandle);


                        if (status == SYSTEMOBJECT_STATUS_OK)
                        {
                            status = SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET;

                            if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), property_flag_index))
                            {
                                status = SYSTEMOBJECT_STATUS_NOT_OK;
                                /* If supplied array buffer is big enough to fit the data */
                                if (*blob_length >= blob_size)
                                {
                                    /* If supplied array buffer is big enough to fit the data */
                                    if (blob != NULL)
                                    {
                                        (void)memcpy(blob, p_object_array, (size_t)blob_size);
                                         status = SYSTEMOBJECT_STATUS_OK;
                                         *blob_length = blob_size;
                                    }
                                    else
                                    {
                                        if (blob_length == 0U)
                                        {
                                            /* Even though the pointer is null, we're still OK */
                                            status = SYSTEMOBJECT_STATUS_OK;
                                        }
                                    }
                                }

                            }
                        }
                    }
                    if (type_node != NULL)
                    {
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node->type_node_tag);
                    }
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                }

            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to deserialise the specified
  *         buffer into a sys object.
  *
  *  @param[in]     *sys_object_buffer The buffer that contains the serialised
  *                 system object.
  *  @param[in]     *mempool The memory pool in which the system object is created.{HANDLE}
  *  @param[out]    *sys_object_handle Returned handle to the sys object.
  *  @param[in,out] *size On input, this is the size of the buffer and should
  *                 be at least as large as the value returned by
  *                 #SYSTEMOBJECT_GetSize. On output, it indicates the number
  *                 of bytes read from the buffer at the end of the deserialise
  *                 process.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_Serialise().
  *  @sa SYSTEMOBJECT_GetSize().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_DeserialiseEx(uint8_t* sys_object_buffer,
                                       MEMMAN_API_MemoryPoolHandle  *mempool,
                                       SYSTEMOBJECT_HANDLE *sys_object_handle,
                                       uint32_t *size)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag;
    SO_NODE *node = NULL;
    SO_GENERIC *generic_tag = NULL;
    SYSTEMOBJECT_TYPE type;
    uint32_t num_children;
    uint8_t *local_sys_object_buffer = sys_object_buffer;
    void *handle_object = NULL;
    uint32_t deserial_size = *size;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        *size = 0U;
        SysObjDeserialiseHeader(&local_sys_object_buffer,
                                &type,
                                &num_children,size);

        status = SysObjCreateEx(type, sys_object_handle, mempool);
        if (status == SYSTEMOBJECT_STATUS_OK)
        {
            if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject((*sys_object_handle),&handle_object))
            {
                generic_tag = (SO_GENERIC*)handle_object;
                node_tag = generic_tag->new_node_tag;

                /* check valid handle */
                if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
                {
                    node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                    /* If locked OK and params OK */
                    if (node != NULL)
                    {
                        node->num_parents = 0U;
                        node->num_children = num_children;
                        node->ref_count = 1U;

                        /* deserialise object... */
                        status = SysObjDeserialise(&local_sys_object_buffer, node,size, mempool);

                        /* sanity check buffer size for overrun */
                        if (*size > deserial_size)
                        {
                            status = SYSTEMOBJECT_STATUS_NOT_OK;
                        }
                    }
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);

                }
            }
        }

        SysObjSemRelease();
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to de-register all types associated with a specific
  *         memory pool.
  *
  *  This function de-registers all system object types registered using SYSTEMOBJECT_RegisterTypeEx()
  *  for a specific memory pool.
  *
  *  @param[in] mempool The memory pool in which the system object types to be de-registered are stored.{HANDLE}
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @pre All objects created from types registered with this memory pool must have been deleted before this method is called.
  *
  *  @sa SYSTEMOBJECT_RegisterTypeEx().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_DeregisterAllTypesEx(MEMMAN_API_MemoryPoolHandle *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(mempool!=NULL)
        {
            status = SysObjDeregisterAllTypesEx(mempool);
        }
        else
        {
            status = SYSTEMOBJECT_STATUS_NOT_OK;
        }
        SysObjSemRelease();
    }

    return (status);
}



/*===========================================================================*/
/**  @brief Wait for access to the system object api semaphore.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjSemWait(void)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    if (pthread_mutex_lock(&f_SO_Mutex) == SO_POSIX_OK)
    {
        if (f_SO_RefCount > 0U)
        {
            status = SYSTEMOBJECT_STATUS_OK;
        }
        else
        {
            (void)pthread_mutex_unlock(&f_SO_Mutex);
        }
    }
    return status;
}


/*===========================================================================*/
/**  @brief Release the system object api semaphore.
  */
/*===========================================================================*/
SO_PRIVATE void SysObjSemRelease(void)
{
    (void)pthread_mutex_unlock(&f_SO_Mutex);
}


/*===========================================================================*/
/**  @brief Create object of specified type
  *
  *  @param[in] sys_object_type - Type of object to create
  *  @param[out] sys_object_handle - Returned handle of new object.
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjCreate(  SYSTEMOBJECT_TYPE sys_object_type,
                                        SYSTEMOBJECT_HANDLE *sys_object_handle)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG new_node_tag = NULL;
    SO_NODE *node = NULL;
#ifdef SYSTEMOBJECT_DEBUG
    SO_NODE *node2 = NULL;
#endif
    SO_TYPE_NODE *type_node = NULL;
    SO_MEM_TAG type_node_mem_tag = NULL;
    bool found;
    SYSTEMUTIL_HDL_Handle_t   systemutil_handle  = 0U;
    SO_GENERIC *generic_node_tag = NULL;
    uint32_t idx;

    /* Find the object type node */
    status = SysObjGetTypeNodeMemTag(sys_object_type, &type_node_mem_tag, &found);
    if ((status == SYSTEMOBJECT_STATUS_OK) && (found == true))
    {
        type_node = (SO_TYPE_NODE*)SO_LOCK(type_node_mem_tag);
        status = SYSTEMOBJECT_STATUS_NOT_OK;
        if (type_node != NULL)
        {
            new_node_tag = SO_MALLOC(sizeof(SO_NODE) + type_node->total_data_size);

            if (new_node_tag != NULL)
            {
                node = (SO_NODE*)SO_LOCK(new_node_tag);

                if (node != NULL)
                {

                    generic_node_tag = (SO_GENERIC*)MEMMAN_API_AllocStaticP(f_SO_MemPoolHandle,sizeof(SO_GENERIC));

                    if(generic_node_tag == NULL)
                    {
                        /* Something went wrong, free memory */
                        SO_UNLOCK(new_node_tag);
                        SO_FREE(new_node_tag);
                    }
                    else
                    {
                        /*Store the generic tag in structure */
                        type_node->generic_mem_tag = (uint8_t *)generic_node_tag;
                        generic_node_tag->MemPoolHandle = f_SO_MemPoolHandle;
                        generic_node_tag->new_node_tag  = new_node_tag;
                        type_node->client_pool = false;

                        status = SYSTEMUTIL_HDL_Create(g_SYSTEMOBJECT_client_id,(void*)generic_node_tag,&systemutil_handle);
                        if (status == SYSTEMUTIL_STATUS_OK)
                        {
                            *sys_object_handle = (SYSTEMOBJECT_HANDLE)systemutil_handle;
                            node->child_link_head_tag = NULL;
                            node->type_node_tag = type_node_mem_tag;
                            node->num_parents = 0U;
                            node->num_children = 0U;
                            node->ref_count = 1U;

#ifdef SYSTEMOBJECT_DEBUG
                            node->next=f_SO_objectHeadTag;
                            node->prev=NULL;
                            if(node->next!=NULL)
                            {
                                node2 = SO_LOCK(node->next);
                                if(node2 != NULL)
                                {
                                    node2->prev=new_node_tag;
                                }
                                SO_UNLOCK(node->next);
                            }
                            f_SO_objectHeadTag = new_node_tag;
#endif

                            if(type_node->num_blobs > 0U)
                            {
                                node->new_blob_node_tag = (SO_BLOB*)MEMMAN_API_AllocStaticP(f_SO_MemPoolHandle,sizeof(SO_BLOB)* type_node->num_blobs);
                                if(node->new_blob_node_tag != NULL)
                                {
                                    for(idx = 0U; idx < type_node->num_blobs; idx++)
                                    {
                                        node->new_blob_node_tag[idx].blob_buffer = NULL;
                                        node->new_blob_node_tag[idx].blob_size = 0U;
                                    }
                                }
                            }

                            /* Init object memory to zero's */
                            (void)memset((void*)SO_OBJECT_DATA(node), 0, (size_t)type_node->total_data_size);
                             status = SYSTEMOBJECT_STATUS_OK;

                            SO_UNLOCK(new_node_tag);
                        }
                        else
                        {
                            MEMMAN_API_FreeStaticP(f_SO_MemPoolHandle,generic_node_tag);
                            SO_UNLOCK(new_node_tag);
                            SO_FREE(new_node_tag);
                            status = SYSTEMOBJECT_STATUS_NOT_OK;
                        }
                    }
                }
                else
                {
                    /* Something went wrong, free memory */
                    SO_FREE(new_node_tag);
                }
            }
#ifdef SYSTEMOBJECT_DEBUG
            else
            {
                SysObjDebug(__FILE__, __LINE__, true);
            }
#endif
            SO_UNLOCK(type_node_mem_tag);
        }
    }
    else
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
    }
    return (status);
}

/*===========================================================================*/
/**  @brief Create object of specified type
  *
  *  @param[in] sys_object_type - Type of object to create
  *  @param[out] sys_object_handle - Returned handle of new object.
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjCreateEx(SYSTEMOBJECT_TYPE sys_object_type,
                                        SYSTEMOBJECT_HANDLE *sys_object_handle,
                                        MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG new_node_tag = NULL;
    SO_NODE *node = NULL;
#ifdef SYSTEMOBJECT_DEBUG
    SO_NODE *node2 = NULL;
#endif
    SO_TYPE_NODE *type_node = NULL;
    SO_MEM_TAG type_node_mem_tag = NULL;
    bool found;
    SYSTEMUTIL_HDL_Handle_t   systemutil_handle  = 0U;
    SO_GENERIC *generic_node_tag = NULL;
    uint32_t idx;

    /* Find the object type node */
    status = SysObjGetTypeNodeMemTagEx(sys_object_type, mempool, &type_node_mem_tag, &found);

    if ((status == SYSTEMOBJECT_STATUS_OK) && (found == true))
    {
        type_node = (SO_TYPE_NODE *)SO_GENERIC_LOCK(mempool,type_node_mem_tag);
        status = SYSTEMOBJECT_STATUS_NOT_OK;

        if (type_node != NULL)
        {
            new_node_tag = SO_GENERIC_MALLOC(mempool,sizeof(SO_NODE) + type_node->total_data_size);

            if (new_node_tag != NULL)
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(mempool,new_node_tag);


                if (node != NULL)
                {

                    generic_node_tag = (SO_GENERIC*)MEMMAN_API_AllocStaticP(mempool,sizeof(SO_GENERIC));

                    if(generic_node_tag == NULL)
                    {
                        /* Something went wrong, free memory */
                        SO_GENERIC_UNLOCK(mempool, new_node_tag);
                        SO_GENERIC_FREE(mempool, new_node_tag);
                    }
                    else
                    {
                        type_node->generic_mem_tag = (uint8_t *)generic_node_tag;
                        generic_node_tag->MemPoolHandle = mempool;
                        generic_node_tag->new_node_tag  = new_node_tag;
                        type_node->client_pool = true;

                        status = SYSTEMUTIL_HDL_Create(g_SYSTEMOBJECT_client_id,(void*)generic_node_tag,&systemutil_handle);
                        if (status == SYSTEMUTIL_STATUS_OK)
                        {
                            *sys_object_handle = (SYSTEMOBJECT_HANDLE)systemutil_handle;
                            node->child_link_head_tag = NULL;
                            node->type_node_tag = type_node_mem_tag;
                            node->num_parents = 0U;
                            node->num_children = 0U;
                            node->ref_count = 1U;

#ifdef SYSTEMOBJECT_DEBUG
                            node->next=f_SOC_objectHeadTag;
                            node->prev=NULL;
                            if(node->next!=NULL)
                            {
                                node2 = SO_GENERIC_LOCK(mempool,node->next);
                                if(node2 != NULL)
                                {
                                    node2->prev=new_node_tag;
                                }
                                SO_GENERIC_UNLOCK(mempool,node->next);
                            }
                            f_SOC_objectHeadTag = new_node_tag;
#endif
                            status = SYSTEMOBJECT_STATUS_OK;

                            if(type_node->num_blobs > 0U)
                            {
                                node->new_blob_node_tag = (SO_BLOB*)MEMMAN_API_AllocStaticP(mempool,sizeof(SO_BLOB)* type_node->num_blobs);
                                if(node->new_blob_node_tag != NULL)
                                {
                                    for(idx = 0U; idx < type_node->num_blobs; idx++)
                                    {
                                        node->new_blob_node_tag[idx].blob_buffer = NULL;
                                        node->new_blob_node_tag[idx].blob_size = 0U;
                                    }
                                }
                                else
                                {
                                    status = SYSTEMOBJECT_STATUS_NOT_OK;
                                }
                            }

                            /* Init object memory to zero's */
                            (void)memset((void*)SO_OBJECT_DATA(node), 0, (size_t)type_node->total_data_size);

                            SO_GENERIC_UNLOCK(mempool,new_node_tag);
                        }
                        else
                        {
                            MEMMAN_API_FreeStaticP(mempool,generic_node_tag);
                            SO_GENERIC_UNLOCK(mempool,new_node_tag);
                            SO_GENERIC_FREE(mempool,new_node_tag);
                            status = SYSTEMOBJECT_STATUS_NOT_OK;
                        }
                    }
                }
                else
                {
                    /* Something went wrong, free memory */
                    SO_GENERIC_FREE(mempool,new_node_tag);
                }
            }
#ifdef SYSTEMOBJECT_DEBUG
            else
            {
                SysObjDebug(__FILE__, __LINE__,true);
            }
#endif
            SO_GENERIC_UNLOCK(mempool,type_node_mem_tag);
        }
    }
    else
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Traverses an object and children to compare with another object
  *
  *  @param[in] node1 - Pointer to first node
  *  @param[in] node1 - Pointer to second node
  *  @param[in,out] match - The current result of the match. Initiaised to
  *                         "true" any failures should set it to false and
  *                         return ASAP
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjCompare(const SO_NODE *node1, const SO_NODE *node2, bool *match, MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;
    SO_NODE *child_node1;
    SO_NODE *child_node2;

    SO_MEM_TAG child_object_tag1;
    SO_MEM_TAG child_object_tag2;
    uint32_t child_index;
    bool break_out = false;
    SYSTEMOBJECT_HANDLE child_handle;

    SO_TYPE_NODE *type_node = NULL;

   /*
    * Compare at this level
    */

    if (node1->type_node_tag == node2->type_node_tag)
    {
        type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node1->type_node_tag);

        if (type_node != NULL)
        {
            uint32_t i = 0U;

            for (i = 0U; (i < type_node->num_integers) && (break_out == false) ; i++)
            {
                SYSTEM_STATUS node1_status;
                uint32_t node1_value;

                SYSTEM_STATUS node2_status;
                uint32_t node2_value;

                if(type_node->client_pool == false)
                {
                    node1_status = SysObjGenericGetInt(node1, type_node, i, &node1_value, mempool);
                    node2_status = SysObjGenericGetInt(node2, type_node, i, &node2_value, mempool);
                }
                else
                {
                    node1_status = SysObjGenericGetIntEx(node1, type_node, i, &node1_value, mempool);
                    node2_status = SysObjGenericGetIntEx(node2, type_node, i, &node2_value, mempool);
                }

                if (node1_status != node2_status)
                {
                    break_out = true;
                    *match = false;
                }
                else
                {
                    if (SYSTEM_STATUS_IS_OK(node1_status))
                    {
                        if (node1_value != node2_value)
                        {
                            break_out = true;
                            *match = false;
                        }
                    }
                }
            }

            for (i = 0U; (i < type_node->num_strings) && (break_out == false); i++)
            {
                SYSTEM_STATUS node1_status;
                SYSTEMSTRING_Handle * node1_string;
                uint32_t node1_property_flag_index;


                SYSTEM_STATUS node2_status;
                SYSTEMSTRING_Handle * node2_string;
                uint32_t node2_property_flag_index;

                node1_status = SysObjGetStringPointer(node1, i, &node1_string, &node1_property_flag_index, mempool);
                node2_status = SysObjGetStringPointer(node2, i, &node2_string, &node2_property_flag_index, mempool);

                if (node1_status != node2_status)
                {
                    break_out = true;
                    *match = false;
                }
                else
                {
                    if (SYSTEM_STATUS_IS_OK(node1_status))
                    {
                        bool node1_set = SO_FLAG_IS_SET(SO_FLAGS(node1, type_node), node1_property_flag_index);
                        bool node2_set = SO_FLAG_IS_SET(SO_FLAGS(node2, type_node), node2_property_flag_index);
                        if (node1_set != node2_set)
                        {
                            break_out = true;
                            *match = false;
                        }
                        else
                        {
                            if (node1_set)
                            {
                                if (!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Equals(*node1_string, *node2_string, match)))
                                {
                                    break_out = true;
                                    *match = false;

                                }
                            }
                        }
                    }
                }
            }

            for (i = 0U; (i < type_node->num_languages) && (break_out == false); i++)
            {

                SYSTEMLANG_ISO639 node1_lang;

                SYSTEMLANG_ISO639 node2_lang;

                bool node1_set = SO_FLAG_IS_SET(SO_FLAGS(node1, type_node), (type_node->languages_first_prop_index + i));
                bool node2_set = SO_FLAG_IS_SET(SO_FLAGS(node2, type_node), (type_node->languages_first_prop_index + i));

                if (node1_set != node2_set)
                {
                    break_out = true;
                    *match = false;
                }
                else
                {
                    if (node1_set)
                    {
                       SysObjGenericGetISOLang(node1, type_node, i, &node1_lang);
                       SysObjGenericGetISOLang(node2, type_node, i, &node2_lang);

                        if (!SYSTEM_STATUS_IS_OK(SYSTEMLANG_Compare(&node1_lang, &node2_lang, match)))
                        {
                             break_out = true;
                             *match = false;
                        }

                      }

                }
            }

            for (i = 0U; (i < type_node->num_locators) && (break_out == false); i++)
            {
                SYSTEM_STATUS node1_status;
                SYSTEMLOCATOR_Handle* node1_locator;
                uint32_t node1_property_flag_index;


                SYSTEM_STATUS node2_status;
                SYSTEMLOCATOR_Handle* node2_locator;
                uint32_t node2_property_flag_index;

                node1_status = SysObjGetLocatorPointer(node1, i, &node1_locator, &node1_property_flag_index, mempool);
                node2_status = SysObjGetLocatorPointer(node2, i, &node2_locator, &node2_property_flag_index, mempool);

                if (node1_status != node2_status)
                {
                    break_out = true;
                    *match = false;

                }
                else
                {
                    if (SYSTEM_STATUS_IS_OK(node1_status))
                    {
                        bool node1_set = SO_FLAG_IS_SET(SO_FLAGS(node1, type_node), node1_property_flag_index);
                        bool node2_set = SO_FLAG_IS_SET(SO_FLAGS(node2, type_node), node2_property_flag_index);
                        if (node1_set != node2_set)
                        {
                            break_out = true;
                            *match = false;
                        }
                        else
                        {
                            if (node1_set)
                            {
                                if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Compare(*node1_locator, *node2_locator, match)))
                                {
                                    break_out = true;
                                    *match = false;

                                }
                            }
                        }
                    }
                }
            }

            for (i = 0U; (i < type_node->num_byte_arrays) && (break_out == false); i++)
            {
                uint32_t max_array_size;

                SYSTEM_STATUS node1_status;
                uint8_t * node1_array;
                uint32_t node1_property_flag_index;
                uint32_t node1_current_size;


                SYSTEM_STATUS node2_status;
                uint8_t * node2_array;
                uint32_t node2_property_flag_index;
                uint32_t node2_current_size;

                node1_status = SysObjGetByteArrayPointer(node1, i, &node1_array, &max_array_size, &node1_current_size, &node1_property_flag_index,mempool);
                node2_status = SysObjGetByteArrayPointer(node2, i, &node2_array, &max_array_size, &node2_current_size, &node2_property_flag_index,mempool);

                if (node1_status != node2_status)
                {
                    break_out = true;
                    *match = false;
                }
                else
                {
                    if (SYSTEM_STATUS_IS_OK(node1_status))
                    {
                        bool node1_set = SO_FLAG_IS_SET(SO_FLAGS(node1, type_node), node1_property_flag_index);
                        bool node2_set = SO_FLAG_IS_SET(SO_FLAGS(node2, type_node), node2_property_flag_index);
                        if (node1_set != node2_set)
                        {
                            break_out = true;
                            *match = false;
                        }
                        else
                        {
                            if (node1_set)
                            {
                                if (node1_current_size != node2_current_size)
                                {
                                    break_out = true;
                                    *match = false;
                                }
                                else
                                {
                                    if (memcmp(node1_array, node2_array, (size_t) node1_current_size) != 0)
                                    {
                                        break_out = true;
                                        *match = false;
                                    }
                                }
                            }
                        }
                    }
                }
            }

            for (i = 0U; (i < type_node->num_integer_arrays) && (break_out == false); i++)
            {
                uint32_t max_array_size = 0U;

                SYSTEM_STATUS node1_status;
                uint32_t * node1_array = NULL;
                uint32_t node1_property_flag_index = 0U;
                uint32_t node1_current_size = 0U;


                SYSTEM_STATUS node2_status;
                uint32_t * node2_array = NULL;
                uint32_t node2_property_flag_index = 0U;
                uint32_t node2_current_size = 0U;

                node1_status = SysObjGetIntegerArrayPointer(node1, i, &node1_array, &max_array_size, &node1_current_size, &node1_property_flag_index,mempool);
                node2_status = SysObjGetIntegerArrayPointer(node2, i, &node2_array, &max_array_size, &node2_current_size, &node2_property_flag_index,mempool);

                if (node1_status != node2_status)
                {
                    break_out = true;
                    *match = false;
                }
                else
                {
                    if (SYSTEM_STATUS_IS_OK(node1_status))
                    {
                        bool node1_set = SO_FLAG_IS_SET(SO_FLAGS(node1, type_node), node1_property_flag_index);
                        bool node2_set = SO_FLAG_IS_SET(SO_FLAGS(node2, type_node), node2_property_flag_index);
                        if (node1_set != node2_set)
                        {
                            break_out = true;
                            *match = false;
                        }
                        else
                        {
                            if (node1_set)
                            {
                                if (node1_current_size != node2_current_size)
                                {
                                    break_out = true;
                                    *match = false;
                                }
                                else
                                {
                                    if(type_node->client_pool == false)
                                    {
                                        if (memcmp(node1_array, node2_array, ((size_t) node1_current_size) * sizeof(uint32_t)) != 0)
                                        {
                                            break_out = true;
                                            *match = false;
                                        }
                                    }
                                    else
                                    {
                                        if (memcmp(node1_array, node2_array, ((size_t) node1_current_size) * type_node->int_array_defintion[i]) != 0)
                                        {
                                            break_out = true;
                                            *match = false;
                                        }
                                    }

                                }
                            }
                        }
                    }
                }
            }
            for (i = 0U; (i < type_node->num_blobs) && (break_out == false); i++)
            {
                SYSTEM_STATUS node1_status;
                uint8_t * node1_array;
                uint32_t node1_property_flag_index;
                uint32_t node1_current_size;


                SYSTEM_STATUS node2_status;
                uint8_t * node2_array;
                uint32_t node2_property_flag_index;
                uint32_t node2_current_size;

                node1_status = SysObjGetBlob_Pointer(node1,i,&node1_array,&node1_current_size,&node1_property_flag_index,mempool);
                node2_status = SysObjGetBlob_Pointer(node2,i,&node2_array,&node2_current_size,&node2_property_flag_index,mempool);

                if (node1_status != node2_status)
                {
                    break_out = true;
                    *match = false;
                }
                else
                {
                    if (SYSTEM_STATUS_IS_OK(node1_status))
                    {
                        bool node1_set = SO_FLAG_IS_SET(SO_FLAGS(node1, type_node), node1_property_flag_index);
                        bool node2_set = SO_FLAG_IS_SET(SO_FLAGS(node2, type_node), node2_property_flag_index);
                        if (node1_set != node2_set)
                        {
                            break_out = true;
                            *match = false;
                        }
                        else
                        {
                            if (node1_set)
                            {
                                if (node1_current_size != node2_current_size)
                                {
                                    break_out = true;
                                    *match = false;
                                }
                                else
                                {
                                    if (memcmp(node1_array, node2_array, (size_t) node1_current_size) != 0)
                                    {
                                        break_out = true;
                                        *match = false;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    else
    {
        *match = false;
        break_out = true;
    }

    if ((break_out != true) &&
        (node1->num_parents == node2->num_parents) &&
        (node1->num_children == node2->num_children))
    {
        if (node1->num_children != 0U)
        {
            for(child_index = 0U; child_index < node1->num_children; child_index++)
            {
                status = SysObjGetChildObjectHandle(node1, child_index, &child_object_tag1,&child_handle, mempool);
                if (status == SYSTEMOBJECT_STATUS_OK)
                {
                    status = SysObjGetChildObjectHandle(node2, child_index, &child_object_tag2,&child_handle, mempool);
                    if (status == SYSTEMOBJECT_STATUS_OK)
                    {
                        status = SYSTEMOBJECT_STATUS_NOT_OK;

                        child_node1 = (SO_NODE*)SO_GENERIC_LOCK(mempool,child_object_tag1);
                        child_node2 = (SO_NODE*)SO_GENERIC_LOCK(mempool,child_object_tag2);

                        if ((child_node1 != NULL) && (child_node2 != NULL))
                        {
                            status = SysObjCompare(child_node1, child_node2, match, mempool);
                        }
                        if (child_node1 != NULL)
                        {
                            SO_GENERIC_UNLOCK(mempool,child_object_tag1);
                        }
                        if (child_node2 != NULL)
                        {
                            SO_GENERIC_UNLOCK(mempool,child_object_tag2);
                        }
                        if ((status != SYSTEMOBJECT_STATUS_OK) || (*match == false))
                        {
                            break_out = true;
                        }
                    }
                    else
                    {
                        break_out = true;
                    }
                }
                else
                {
                    break_out = true;
                }

                if (break_out != false)
                {
                    break;
                }
            }
        }
    }
    else
    {
        *match = false;
    }
    return (status);
}



/*===========================================================================*/
/**  @brief Add child object handle to parent object
  *
  *  @param[in] p_parent_header - Pointer to object node
  *  @param[in] child_object_tag - Child object handle to add.
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjAddChildObjectHandle(SO_NODE *p_parent_node,
                                                    SO_MEM_TAG child_object_tag,SYSTEMOBJECT_HANDLE child_sys_obj_handle,
                                                    MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG this_link_tag_iterator = NULL;
    SO_MEM_TAG next_link_tag_iterator = NULL;
    SO_MEM_TAG new_child_link_tag = NULL;
    SO_CHILD_LINK *p_this_link_iterator = NULL;
    SO_CHILD_LINK *p_new_child_link = NULL;

    /* Create new child link */
    new_child_link_tag = SO_GENERIC_MALLOC(mempool,sizeof(SO_CHILD_LINK));

#ifdef SYSTEMOBJECT_DEBUG
    f_SO_RunningChildObjectCount+=sizeof(SO_CHILD_LINK);
#endif

    if (new_child_link_tag != NULL)
    {
        p_new_child_link = (SO_CHILD_LINK*)SO_GENERIC_LOCK(mempool,new_child_link_tag);
    }

    if (p_new_child_link != NULL)
    {
        /* Set child link's object tag to specified child tag, and set next
           link to NULL as it will be added to the end of the list */
        p_new_child_link->child_tag = child_object_tag;
        p_new_child_link->next_child_link_tag = NULL;
        p_new_child_link->child_handle=child_sys_obj_handle;

        /* If list is empty then add at head */
        if (p_parent_node->child_link_head_tag == NULL)
        {
            p_parent_node->child_link_head_tag = new_child_link_tag;
            status = SYSTEMOBJECT_STATUS_OK;
        }
        else
        {
            /* Deference first link, must exist as the list must not be empty if we got here */
            p_this_link_iterator = (SO_CHILD_LINK*)SO_GENERIC_LOCK(mempool,p_parent_node->child_link_head_tag);

            if (p_this_link_iterator != NULL)
            {
                /* Find the end of the child list and add there */
                while (p_this_link_iterator->next_child_link_tag != NULL)
                {
                    /* Move to next link in list, unlocking current link tag */
                    next_link_tag_iterator = p_this_link_iterator->next_child_link_tag;
                    SO_GENERIC_UNLOCK(mempool,this_link_tag_iterator);

                    this_link_tag_iterator = next_link_tag_iterator;

                    /* Reset link pointer in case lock fails */
                    p_this_link_iterator = NULL;

                    /* Lock & dereference link */
                    p_this_link_iterator = (SO_CHILD_LINK*)SO_GENERIC_LOCK(mempool,this_link_tag_iterator);

                    if (p_this_link_iterator == NULL)
                    {
                        /* If we fail to lock the link then break here */
                        break;
                    }
                }

                /* If successfully got to the end of the list, then add new link */
                if (p_this_link_iterator != NULL)
                {
                    p_this_link_iterator->next_child_link_tag = new_child_link_tag;
                    SO_GENERIC_UNLOCK(mempool,this_link_tag_iterator);
                    status = SYSTEMOBJECT_STATUS_OK;
                }
            }
        }

        if (p_new_child_link != NULL)
        {
            SO_GENERIC_UNLOCK(mempool,new_child_link_tag);
        }
    }
#ifdef SYSTEMOBJECT_DEBUG
    else
    {
        SysObjDebug(__FILE__, __LINE__, true);
    }
#endif

    if (status != SYSTEMOBJECT_STATUS_OK)
    {
        /* Something went wrong, free memory */
        if (new_child_link_tag != NULL)
        {
#ifdef SYSTEMOBJECT_DEBUG
            f_SO_RunningChildObjectCount-=sizeof(SO_CHILD_LINK);
#endif

            SO_GENERIC_FREE(mempool,new_child_link_tag);
        }
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Get child object handle from parent object
  *
  *  @param[in] p_parent_header - Pointer to object node
  *  @param[in] index - Index into linked list of child objects to return.
  *  @param[out] child_object_tag - Returned child object
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjGetChildObjectHandle(const SO_NODE *p_parent_node,
                                                    uint32_t idx,
                                                    SO_MEM_TAG *child_object_tag,SYSTEMOBJECT_HANDLE *child_handle,
                                                    MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG this_link_tag_iterator = NULL;
    SO_MEM_TAG next_link_tag_iterator = NULL;
    SO_CHILD_LINK *p_this_link_iterator = NULL;
    uint32_t our_index = 0U;

    /* Go through list */
    if (p_parent_node->child_link_head_tag != NULL)
    {
        p_this_link_iterator = (SO_CHILD_LINK*)SO_GENERIC_LOCK(mempool,p_parent_node->child_link_head_tag);
    }

    if (p_this_link_iterator != NULL)
    {
        /* Run through list to get to specified index, unless we reach the end first */
        while ((p_this_link_iterator->next_child_link_tag != NULL) &&
               (our_index < idx))
        {
            our_index++;

            /* Move to next link in list, unlocking current link tag */
            next_link_tag_iterator = p_this_link_iterator->next_child_link_tag;
            SO_GENERIC_UNLOCK(mempool,this_link_tag_iterator);

            this_link_tag_iterator = next_link_tag_iterator;

            /* Reset link pointer in case lock fails */
            p_this_link_iterator = NULL;

            /* Lock & dereference link */
            p_this_link_iterator = (SO_CHILD_LINK*)SO_GENERIC_LOCK(mempool,this_link_tag_iterator);

            if (p_this_link_iterator == NULL)
            {
                /* If we fail to lock the link then break here */
                break;
            }
        }

        /* Unlock link and return child tag */
        if ((p_this_link_iterator != NULL) && (our_index == idx))
        {
            *child_object_tag = p_this_link_iterator->child_tag;
            *child_handle = p_this_link_iterator->child_handle;

            SO_GENERIC_UNLOCK(mempool,this_link_tag_iterator);
            status = SYSTEMOBJECT_STATUS_OK;
        }
        else if (p_this_link_iterator != NULL)
        {
            /* Unlock the link */
            SO_GENERIC_UNLOCK(mempool,this_link_tag_iterator);
        }
        else
        {
            /* Don't know how to unlock this... */
        }
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Deletes handles to owned objects such as SYSTEMLOCATOR and
  *         SYSTEMSTRING
  *
  *  @param[in] node - Pointer to object node
  *
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjDeleteOwnedHandles(const SO_NODE *node, MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;
    SYSTEMLOCATOR_Handle *p_loc_handle;
    SYSTEMSTRING_Handle *p_string_handle;
    uint32_t property_flag_index; /* Not used */
    SO_TYPE_NODE *type_node = NULL;
    uint32_t prop_idx;
    uint8_t *blob_array = NULL;
    uint32_t blob_size = 0U;
    SO_BLOB *type_blob = NULL;


    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if (type_node != NULL)
    {
        /* Handle the Locators */
        for (prop_idx = 0U; prop_idx < type_node->num_locators; prop_idx++)
        {
            status = SysObjGetLocatorPointer(   node,
                                                prop_idx,
                                                &p_loc_handle,
                                                &property_flag_index, mempool);

            if (status == SYSTEMOBJECT_STATUS_OK)
            {
                if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), property_flag_index) &&
                    (*p_loc_handle != SYSTEMLOCATOR_NULL_HANDLE))
                {
                    if (SYSTEMLOCATOR_Delete(*p_loc_handle) != SYSTEMLOCATOR_STATUS_OK)
                    {
                        status = SYSTEMOBJECT_STATUS_NOT_OK;
                    }
                }
            }
        }
        /* Handle the Strings */
        for (prop_idx = 0U; prop_idx < type_node->num_strings; prop_idx++)
        {
            status = SysObjGetStringPointer(node,
                                            prop_idx,
                                            &p_string_handle,
                                            &property_flag_index, mempool);

            if (status == SYSTEMOBJECT_STATUS_OK)
            {
                if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), property_flag_index) &&
                    (*p_string_handle != SYSTEMSTRING_NULL_HANDLE))
                {
                    if (SYSTEMSTRING_Destroy(*p_string_handle) != SYSTEMSTRING_STATUS_OK)
                    {
                        status = SYSTEMOBJECT_STATUS_NOT_OK;
                    }
                }
            }
        }

        /* Handle the Blobs */
        if(type_node->num_blobs > 0U)
        {
            type_blob  = (SO_BLOB *)node->new_blob_node_tag;

            for (prop_idx = 0U; prop_idx < type_node->num_blobs; prop_idx++)
            {
                status =  SysObjGetBlob_Pointer(node,prop_idx,&blob_array,&blob_size,&property_flag_index,mempool);

                if (status == SYSTEMOBJECT_STATUS_OK)
                {
                    if(SO_FLAG_IS_SET(SO_FLAGS(node, type_node), property_flag_index) && (blob_array != NULL))
                    {
                        if (!SYSTEM_STATUS_IS_OK(SYSTEMOBJECT_ClientPool_FreeStaticP(mempool,blob_array)))
                        {
                            status = SYSTEMOBJECT_STATUS_NOT_OK;
                        }
                        else
                        {
                            type_blob[prop_idx].blob_buffer = NULL;
                            type_blob[prop_idx].blob_size = 0U;
                        }
                    }
                }

            }

            if ( node->new_blob_node_tag!= NULL )
            {
                /* Free up the allocation memory */
                (void)SYSTEMOBJECT_ClientPool_FreeStaticP(mempool,(uint8_t *)node->new_blob_node_tag);
            }
        }

        /* Unlock the type node memory */
        SO_GENERIC_UNLOCK(mempool,node->type_node_tag);
    }
    else
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;

    }
    return (status);
}


/*===========================================================================*/
/**  @brief Free child objects of associated parent object
  *
  *  @param[in] p_parent_node - Pointer to object node
  *
  */
/*===========================================================================*/
SO_PRIVATE void SysObjFreeChildObjects(const SO_NODE *p_parent_node, MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SO_MEM_TAG this_link_tag_iterator = p_parent_node->child_link_head_tag;
    SO_MEM_TAG next_link_tag_iterator = NULL;
    SO_CHILD_LINK *p_this_link_iterator = NULL;

    /* Go through list */
    if (this_link_tag_iterator != NULL)
    {
        p_this_link_iterator = (SO_CHILD_LINK*)SO_GENERIC_LOCK(mempool,p_parent_node->child_link_head_tag);
    }

    /* Run through list deleting as we go */
    while (p_this_link_iterator != NULL)
    {
        /* Store next link tag */
        next_link_tag_iterator = p_this_link_iterator->next_child_link_tag;

        /* Delete current child object */
        SysObjDeleteChildObject(p_this_link_iterator->child_tag,p_this_link_iterator->child_handle,mempool);

        /* Delete the child link too */
        p_this_link_iterator->child_tag = NULL;
        p_this_link_iterator->next_child_link_tag = NULL;

        /* Free child link memory */
#ifdef SYSTEMOBJECT_DEBUG
        f_SO_RunningChildObjectCount-=sizeof(SO_CHILD_LINK);
#endif
        SO_GENERIC_FREE(mempool,this_link_tag_iterator);


        /* Now current link tag to next link tag */
        this_link_tag_iterator = next_link_tag_iterator;

        /* Reset link pointer in case lock fails */
        p_this_link_iterator = NULL;

        if (this_link_tag_iterator != NULL)
        {
            /* Lock & dereference link */
            p_this_link_iterator = (SO_CHILD_LINK*)SO_GENERIC_LOCK(mempool,this_link_tag_iterator);

            if (p_this_link_iterator == NULL)
            {
                /* If we fail to lock the link then break here */
                break;
            }
        }
    }
}


/*===========================================================================*/
/**  @brief Free a specified child object (and its children) of associated parent object
  *
  *  @param[in] p_parent_node - Pointer to object node
  *  @param[in] child_handle - required child handle to be deleted
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjFreeChildObject(SO_NODE *p_parent_node, SYSTEMOBJECT_HANDLE child_handle,
                                                    MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SO_MEM_TAG prev_link_tag_iterator = p_parent_node->child_link_head_tag;
    SO_MEM_TAG this_link_tag_iterator = p_parent_node->child_link_head_tag;
    SO_MEM_TAG next_link_tag_iterator = NULL;
    SO_CHILD_LINK *p_this_link_iterator = NULL;
    SO_CHILD_LINK *p_prev_link_iterator = NULL;
    void *storedhandle_object = NULL;
    SO_NODE *node = NULL;
    SO_MEM_TAG node_tag = NULL;
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_GENERIC *generic_tag = NULL;

    /* Go through list */
    if (this_link_tag_iterator != NULL)
    {
        p_this_link_iterator = (SO_CHILD_LINK*)SO_GENERIC_LOCK(mempool,this_link_tag_iterator);
    }

    /* Run through list deleting as we go */
    while (p_this_link_iterator != NULL)
    {
        /* Store next link tag */
        next_link_tag_iterator = p_this_link_iterator->next_child_link_tag;

        if(p_this_link_iterator->child_handle == child_handle)
        {

            /*delete the child handle and its associated child objects */
            if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(child_handle,&storedhandle_object))
            {
                generic_tag = (SO_GENERIC*)storedhandle_object;
                node_tag = generic_tag->new_node_tag;
                node = (SO_NODE*)SO_GENERIC_LOCK(mempool,node_tag);

                if (node != NULL)
                {
                    status = SYSTEMOBJECT_STATUS_OK;

                    /* If this is the last ref then actually free the object memory */
                    if ((node->ref_count == 0U) && (node->num_parents == 1U))
                    {
                        /* Delete handles to SYSTEMLOCATORS, SYSTEMSTRINGS etc */
                        status = SysObjDeleteOwnedHandles(node, mempool);

                        if (node->num_children > 0U)
                        {
                            /* Delete children too! */
                            SysObjFreeChildObjects(node, mempool);
                        }

                        /* Reset object memory to zero's */
                        SysObjReset(node, mempool);

                        /* Delete node */
                        SO_GENERIC_FREE(mempool,(void*)node_tag);
                        (void)SYSTEMUTIL_HDL_GetObject(child_handle,&storedhandle_object);
                        generic_tag = (SO_GENERIC*)storedhandle_object;
                        (void)MEMMAN_API_FreeStaticP(mempool,generic_tag);

                        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(child_handle))
                        {
                            status = SYSTEMOBJECT_STATUS_NOT_OK;
                        }
                    }
                    else
                    {
                        if(node->num_parents >0U)
                        {
                          node->num_parents--;
                        }

                        SO_GENERIC_UNLOCK(mempool,node_tag);
                    }
                }
            }

#ifdef SYSTEMOBJECT_DEBUG
        f_SO_RunningChildObjectCount-=sizeof(SO_CHILD_LINK);
#endif

            /*if the node is the head, make next node as the head*/
            if(this_link_tag_iterator == p_parent_node->child_link_head_tag)
            {
                p_parent_node->child_link_head_tag=next_link_tag_iterator;
            }
            else
            {
                /*if node is not the head, link previous node to the next node*/
                p_prev_link_iterator = (SO_CHILD_LINK*)SO_GENERIC_LOCK(mempool,prev_link_tag_iterator);

                if(p_prev_link_iterator != NULL)
                {
                    p_prev_link_iterator->next_child_link_tag=next_link_tag_iterator;
                }
            }

            SO_GENERIC_FREE(mempool,this_link_tag_iterator);

            status = SYSTEMOBJECT_STATUS_OK;
            break;
        }
        else
        {
            prev_link_tag_iterator=this_link_tag_iterator;
            this_link_tag_iterator = next_link_tag_iterator;

            /* Reset link pointer in case lock fails */
            p_this_link_iterator = NULL;

            if (this_link_tag_iterator != NULL)
            {
                /* Lock & dereference link */
                p_this_link_iterator = (SO_CHILD_LINK*)SO_GENERIC_LOCK(mempool,this_link_tag_iterator);
            }
        }
    }

    return status;
}

/*===========================================================================*/
/**  @brief Delete child object, free the memory if its no longer
  *  referenced at all
  *
  *  @param[in] child_node_tag - child node memory tag
  *
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjFindParentHandle(SYSTEMOBJECT_HANDLE parent_handle,SYSTEMOBJECT_HANDLE child_handle,
                                                       SYSTEMOBJECT_HANDLE *immediate_parent)
{
    SO_NODE *parent_node = NULL;
    void *storedhandle_object = NULL;
    SO_MEM_TAG node_tag = NULL;
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG this_link_tag_iterator = NULL;
    SO_MEM_TAG l_this_link_tag_iterator = NULL;
    SO_CHILD_LINK *p_this_link_iterator = NULL;
    SO_GENERIC *generic_tag = NULL;

    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(parent_handle,&storedhandle_object))
    {
        generic_tag = (SO_GENERIC*)storedhandle_object;
        node_tag = generic_tag->new_node_tag;

        if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag))
        {
            parent_node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

            if(parent_node != NULL)
            {
                this_link_tag_iterator = parent_node->child_link_head_tag;
                if (this_link_tag_iterator != NULL)
                {
                    p_this_link_iterator = (SO_CHILD_LINK*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,this_link_tag_iterator);
                }

                while (p_this_link_iterator != NULL)
                {
                    if(p_this_link_iterator->child_handle == child_handle)
                    {
                        *immediate_parent = parent_handle;
                        status = SYSTEMOBJECT_STATUS_OK;
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,this_link_tag_iterator);
                        /* Condition to break out of the loop */
                        p_this_link_iterator = NULL;
                    }
                    else
                    {
                        if(SYSTEMOBJECT_STATUS_OK ==(status = SysObjFindParentHandle(p_this_link_iterator->child_handle, child_handle,immediate_parent)))
                        {
                            SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,this_link_tag_iterator);
                            break;
                        }
                        else
                        {
                            l_this_link_tag_iterator = this_link_tag_iterator;
                            this_link_tag_iterator = p_this_link_iterator->next_child_link_tag;
                            SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,l_this_link_tag_iterator);
                            p_this_link_iterator = NULL;

                            if (this_link_tag_iterator != NULL)
                            {
                                /* Lock & dereference link */
                                p_this_link_iterator = (SO_CHILD_LINK*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,this_link_tag_iterator);
                            }
                        }
                    }
                }

                SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
            }
        }
    }

  return status;
}



/*===========================================================================*/
/**  @brief Delete child object, free the memory if its no longer
  *  referenced at all
  *
  *  @param[in] child_node_tag - child node memory tag
  *
  */
/*===========================================================================*/
SO_PRIVATE void SysObjDeleteChildObject(SO_MEM_TAG child_node_tag,SYSTEMOBJECT_HANDLE child_node_handle,
                                              MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SO_NODE *child_node = NULL;
    void *storedhandle_object = NULL;
    SO_GENERIC *generic_tag = NULL;

    child_node = (SO_NODE*)SO_GENERIC_LOCK(mempool,child_node_tag);

    /* Only allow delete if the child object not already deleted */
    if ((child_node != NULL) &&
        (child_node->num_parents > 0U))
    {
        child_node->num_parents--;

        /* Free the child object if its no longer referenced, either independantly or by a parent */
        if ((child_node->ref_count == 0U) && (child_node->num_parents == 0U))
        {
            if (child_node->num_children > 0U)
            {
                /* Delete this child objects children too! */
                SysObjFreeChildObjects(child_node, mempool);
            }

            (void)SysObjDeleteOwnedHandles(child_node, mempool);

            /* OK to actually free the object memory */
            SysObjReset(child_node, mempool);
            SO_GENERIC_FREE(mempool,(void*)child_node_tag);
            if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(child_node_handle,&storedhandle_object))
            {
                generic_tag = (SO_GENERIC*)storedhandle_object;
                (void)MEMMAN_API_FreeStaticP(mempool,generic_tag);
            }

            (void)SYSTEMUTIL_HDL_Destroy(child_node_handle);
        }
        else
        {
            /* child not deleted, so unlock it */
            SO_GENERIC_UNLOCK(mempool,child_node_tag);
        }
    }
    else if (child_node != NULL)
    {
        SO_GENERIC_UNLOCK(mempool,child_node_tag);
    }
    else
    {
        /* Something's wrong... Child node is NULL? */
    }
}


/*===========================================================================*/
/**  @brief Reset the object
  *
  *  @param[in] child_node - child node pointer
  *
  */
/*===========================================================================*/
SO_PRIVATE void SysObjReset(SO_NODE *node, MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SO_TYPE_NODE *type_node = NULL;
#ifdef SYSTEMOBJECT_DEBUG
    SO_NODE *node2=NULL;
    if((node->prev==NULL)&&(node->next==NULL))
    {
      f_SO_objectHeadTag=NULL;
      f_SOC_objectHeadTag=NULL;

    }
    else
    {
        if(node->prev!=NULL)
        {
            node2 = SO_GENERIC_LOCK(mempool,node->prev);
            if(node2 != NULL)
            {
                node2->next=node->next;
            }
            SO_GENERIC_UNLOCK(mempool,node->prev);
        }
        else
        {
            f_SO_objectHeadTag = node->next;
            f_SOC_objectHeadTag = node->next;
        }

        if(node->next!=NULL)
        {
            node2 = SO_GENERIC_LOCK(mempool,node->next);
            if(node2 != NULL)
            {
                node2->prev=node->prev;
            }
            SO_GENERIC_UNLOCK(mempool,node->next);
        }
    }
#endif

    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if (type_node != NULL)
    {
       /* Reset object data to zero's */
       (void)memset((void*)SO_OBJECT_DATA(node), 0, (size_t)type_node->total_data_size);

       /* Delete node */
       node->child_link_head_tag = NULL;
       node->num_parents = 0U;
       node->num_children = 0U;

       SO_GENERIC_UNLOCK( mempool,node->type_node_tag );
    }
}


/*===========================================================================*/
/**  @brief Check if the integer property id is within the expected index
  *  range and get its index
  *
  *  @param[in] type - Object type
  *  @param[in] property_id - Property id of requested uint32_t
  *  @param[out] index - index into objects int array
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjGenericCheckIntId(const SO_NODE* node,
                                             uint32_t prop_idx, MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;

    SO_TYPE_NODE *type_node = NULL;

    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if (type_node != NULL)
    {
        if (prop_idx < type_node->num_integers)
        {
            status = SYSTEMOBJECT_STATUS_OK;
        }

        SO_GENERIC_UNLOCK(mempool,node->type_node_tag);
    }
    return (status);
}

/*===========================================================================*/
/**  @brief A generic function to get an integer property from an object.
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - Property id of requested uint32_t, used as index
  *                           into the array
  *  @param[out] prop_value - Returned property value
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjGenericGetInt(const SO_NODE *node,
                                         const SO_TYPE_NODE *type_node,
                                         uint32_t prop_idx,
                                         uint32_t *prop_value, MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;

    /* Check if property id is valid */
    status = SysObjGenericCheckIntId(node, prop_idx, mempool);

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        /* Only allow data to be read if it hhas been written */
        /* Index may be used as the bit for the property_set_flags */
        if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), prop_idx))
        {
            /* uint32_t array starts after the object header */
            *prop_value = ((uint32_t*)SO_OBJECT_DATA(node))[ prop_idx ];
        }
        else
        {
            *prop_value = 0U;
            status = SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET;
        }
    }
    return (status);
}


/*===========================================================================*/
/**  @brief A generic function to set an integer property from an object.
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - Property id to set, used as index
  *                           into the array
  *  @param[out] prop_value - Property value to set
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjGenericSetInt(SO_NODE *node,
                                         const SO_TYPE_NODE *type_node,
                                         uint32_t prop_idx,
                                         uint32_t prop_value, MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;

    /* Check if property idx is valid */
    status = SysObjGenericCheckIntId(node, prop_idx, mempool);

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        /* uint32_t array starts after the object header */
        ((uint32_t*)SO_OBJECT_DATA(node))[ prop_idx ] = prop_value;

        /* Set the flag to say the property has been set */
        /* Index may be used as the bit for the property_set_flags */
        SO_SET_FLAG(SO_FLAGS(node, type_node), prop_idx);
    }

    return (status);
}

/*===========================================================================*/
/**  @brief Gets a pointer to the objects byte array, as well as its max size
  *  and its current size.
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - Property id
  *  @param[out] p_object_array - Pointer to pointer to return start of
  *                               object's byte array
  *  @param[out] max_array_size - max size of objects array
  *  @param[out] current_data_size - current size of objects byte array data
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjGetByteArrayPointer(const SO_NODE *node,
                                               uint32_t prop_idx,
                                               uint8_t **p_byte_array,
                                               uint32_t *max_array_size,
                                               uint32_t *current_array_size,
                                               uint32_t *property_flag_index,
                                               MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint32_t *p_byte_array_size;
    uint8_t *p_byte_array_start;
    uint32_t offset = 0U;
    uint32_t ba_idx;
    SO_TYPE_NODE *type_node = NULL;

    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if (type_node != NULL)
    {
        /* actual property id used as offset into int array*/
        if (prop_idx < type_node->num_byte_arrays)
        {
            *max_array_size = SO_NUM_BA_ELEMENTS(type_node)[ prop_idx ];

            /* Skip any byte arrays before this one in the data block */
            for(ba_idx = 0U; ba_idx < prop_idx; ba_idx++)
            {
                offset += (sizeof(uint32_t) + SO_NUM_BA_ELEMENTS(type_node)[ ba_idx ]);
                offset = SO_ALI4( offset );
            }
            p_byte_array_start = (((uint8_t*)SO_OBJECT_DATA(node)) + type_node->byte_arrays_start_offset + offset);


            /* First 32 bits is the current size */
            p_byte_array_size = (uint32_t*)p_byte_array_start;
            *current_array_size = *p_byte_array_size;

            *p_byte_array = (uint8_t*)(p_byte_array_size + 1);

            /* Byte array property_set_flag bit */
            *property_flag_index = type_node->byte_arrays_first_prop_index + prop_idx;

            status = SYSTEMOBJECT_STATUS_OK;
        }

        SO_GENERIC_UNLOCK(mempool,node->type_node_tag);
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Sets the objects's 'actual byte array data size'
  *  internal property
  *
  *  @param[in] node - Object node pointer
  *  @param[out] array_data_size - New size of objects byte array data
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjSetByteArraySize(SO_NODE *node,
                                            uint32_t prop_idx,
                                            uint32_t array_data_size,
                                            MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint32_t *p_byte_array_size;
    uint8_t *p_byte_array_start;
    uint32_t offset = 0U;
    uint32_t ba_idx;
    SO_TYPE_NODE *type_node = NULL;

    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if (type_node != NULL)
    {
        /* Actual property id used as offset into array*/
        if (prop_idx < type_node->num_byte_arrays)
        {
            /* Skip any byte arrays before this one in the data block */
            for(ba_idx = 0U; ba_idx < prop_idx; ba_idx++)
            {
                offset += (sizeof(uint32_t) + SO_NUM_BA_ELEMENTS(type_node)[ ba_idx ]);
                offset = SO_ALI4( offset );
            }
            p_byte_array_start = (((uint8_t*)SO_OBJECT_DATA(node)) + type_node->byte_arrays_start_offset + offset);

            /* First 32 bits is the current size */
            p_byte_array_size = (uint32_t*)p_byte_array_start;
            *p_byte_array_size = array_data_size;
            status = SYSTEMOBJECT_STATUS_OK;
        }

        SO_GENERIC_UNLOCK(mempool,node->type_node_tag);
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Sets the objects's byte array and sizes
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - Property id
  *  @param[in] p_byte_array - pointer to byte array data
  *  @param[in] current_data_size - Current size of objects byte array data
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjSetByteArray(SO_NODE *node,
                                        const SO_TYPE_NODE *type_node,
                                        uint32_t prop_idx,
                                        const uint8_t *p_byte_array,
                                        uint32_t current_array_size, MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint8_t *my_p_object_array;
    uint32_t my_max_array_size;
    uint32_t my_current_array_size; /* unused */
    uint32_t property_flag_index;

    /* Get pointers */
    status = SysObjGetByteArrayPointer( node,
                                        prop_idx,
                                        &my_p_object_array,
                                        &my_max_array_size,
                                        &my_current_array_size,
                                        &property_flag_index, mempool);
    if ((status == SYSTEMOBJECT_STATUS_OK) && (current_array_size <= my_max_array_size))
    {
        /* Set byte arrays data size */
        status = SysObjSetByteArraySize(node, prop_idx, current_array_size, mempool);

        if (status == SYSTEMOBJECT_STATUS_OK)
        {
            /* Copy data into objects byte array */
            if ((my_p_object_array != NULL) && (p_byte_array != NULL))
            {
                (void )memcpy(my_p_object_array, p_byte_array, (size_t)current_array_size);
            }

            /* Set the flag to say the property has been set */
            SO_SET_FLAG(SO_FLAGS(node, type_node), property_flag_index);

        }
    }
    else
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Sets an objects ISO 639 lang
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - Property id
  *  @param[in] iso_lang - ISO 639 lang
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjGenericSetISOLang(SO_NODE *node,
                                             const SO_TYPE_NODE *type_node,
                                             uint32_t prop_idx,
                                             SYSTEMLANG_ISO639 iso_lang)
{
    SYSTEMLANG_ISO639 *p_object_iso_lang;

    p_object_iso_lang = (SYSTEMLANG_ISO639*)(((uint8_t*)SO_OBJECT_DATA(node)) + type_node->languages_start_offset);
    p_object_iso_lang += prop_idx;
    *p_object_iso_lang = iso_lang;

    /* Set the property set flag */
    SO_SET_FLAG(SO_FLAGS(node, type_node), (type_node->languages_first_prop_index + prop_idx));

    return (SYSTEMOBJECT_STATUS_OK);
}


/*===========================================================================*/
/**  @brief Gets an objects ISO 639 lang
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - Property id
  *  @param[out] p_iso_lang - Pointer to ISO 639 lang to return
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE void SysObjGenericGetISOLang(const SO_NODE *node,
                                             const SO_TYPE_NODE *type_node,
                                             uint32_t prop_idx,
                                             SYSTEMLANG_ISO639 *p_iso_lang)
{

    SYSTEMLANG_ISO639 *p_object_iso_lang;

    p_object_iso_lang = (SYSTEMLANG_ISO639*)(((uint8_t*)SO_OBJECT_DATA(node)) + type_node->languages_start_offset);
    p_object_iso_lang += prop_idx;
    *p_iso_lang = *p_object_iso_lang;


}


/*===========================================================================*/
/**  @brief Sets a string property.
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - ID of system locator property
  *  @param[in] prop_value - string value
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS SysObjSetString(  SO_NODE *node,
                                const SO_TYPE_NODE *type_node,
                                uint32_t prop_idx,
                                SYSTEMSTRING_Handle prop_value, MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SYSTEMSTRING_Handle *p_locator;
    uint32_t property_flag_index;

    /* Get pointer to locator handle location */
    status = SysObjGetStringPointer(node, prop_idx, &p_locator, &property_flag_index, mempool);

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        /* Set locator handle */
        *p_locator = prop_value;
        /* Set the property flag */
        SO_SET_FLAG(SO_FLAGS(node, type_node), property_flag_index);
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Check if the locator property id is valid and return a pointer
  *  to locators place in the object
  *
  *  @param[in] node - Pointer to object node
  *  @param[in] property_id - Property id of requested uint32_t
  *  @param[out] pp_handle - Pointer to where to get / set the locator
  *                             handle
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjGetStringPointer(const SO_NODE *node,
                                            uint32_t prop_idx,
                                            SYSTEMSTRING_Handle **pp_handle,
                                            uint32_t *property_flag_index, MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_TYPE_NODE *type_node = NULL;

    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if (type_node != NULL)
    {
        if (prop_idx < type_node->num_strings)
        {
            *pp_handle = (SYSTEMSTRING_Handle*)(((uint8_t*)SO_OBJECT_DATA(node)) + type_node->strings_start_offset);
            *pp_handle += prop_idx;
            *property_flag_index = type_node->strings_first_prop_index + prop_idx;
            status = SYSTEMOBJECT_STATUS_OK;
        }

        SO_GENERIC_UNLOCK(mempool,node->type_node_tag);
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Gets a pointer to the objects integer array
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - Property id
  *  @param[out] p_object_array - Pointer to pointer to return start of
  *                               object's integer array
  *  @param[out] max_array_elems - max size of objects array in elements NOT
  *                               bytes
  *  @param[out] current_data_elems - current size of objects integer array data
  *                               again this is in elements
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjGetIntegerArrayPointer(const SO_NODE *node,
                                                  uint32_t prop_idx,
                                                  uint32_t **p_int_array,
                                                  uint32_t *max_array_elems,
                                                  uint32_t *current_array_elems,
                                                  uint32_t *property_flag_index,
                                                  MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint8_t *p_array_start = NULL;
    uint32_t *p_int_array_size = NULL;
    uint32_t ia_idx;
    uint32_t offset = 0U;
    SO_TYPE_NODE *type_node = NULL;

    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if (type_node != NULL)
    {
        if (prop_idx < type_node->num_integer_arrays)
        {
            /* actual property id used as offset into int array*/
            if(type_node->client_pool == false)
            {

                *max_array_elems = SO_NUM_IA_ELEMENTS(type_node)[ prop_idx ];

                p_int_array_size = (uint32_t*) (((uint8_t*)SO_OBJECT_DATA(node)) + type_node->integer_arrays_start_offset);

                if(p_int_array_size != NULL)
                {
                    /* Skip any byte arrays before this one in the data block */
                    for(ia_idx = 0U; ia_idx < prop_idx; ia_idx++)
                    {
                        p_int_array_size += (1U + SO_NUM_IA_ELEMENTS(type_node)[ ia_idx ]);
                    }
                    /* First 32 bits is the current size */
                    *current_array_elems = *p_int_array_size;

                    *p_int_array = (p_int_array_size + 1U);
                }

                /* Byte array property_set_flag bit */
                *property_flag_index = type_node->integer_arrays_first_prop_index + prop_idx;

                status = SYSTEMOBJECT_STATUS_OK;
            }
            else
            {
                *max_array_elems = SO_NUM_IA_ELEMENTS(type_node)[ prop_idx ];
                offset = 0U;

                /* Skip any byte arrays before this one in the data block */
                for(ia_idx = 0U; ia_idx < prop_idx; ia_idx++)
                {
                    offset += (sizeof(uint32_t) + (SO_NUM_IA_ELEMENTS(type_node)[ ia_idx ] * type_node->int_array_defintion[ ia_idx ]));
                    offset = SO_ALI4( offset );
                }

                p_array_start = (((uint8_t*)SO_OBJECT_DATA(node)) + type_node->integer_arrays_start_offset + offset);

                if(p_array_start != NULL)
                {
                    /* First 32 bits is the current size */
                    p_int_array_size = (uint32_t*)p_array_start;
                    *current_array_elems = *p_int_array_size;

                    /* Skip the number of elemention fields */
                    *p_int_array = (p_int_array_size + 1U);
                }

                /* array property_set_flag bit */
                *property_flag_index = type_node->integer_arrays_first_prop_index + prop_idx;

                status = SYSTEMOBJECT_STATUS_OK;
            }
        }

        SO_GENERIC_UNLOCK(mempool,node->type_node_tag);
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Gets a pointer to the objects's 'actual integer array data size'
  *  internal property. Note that this value is in elements
  *
  *  @param[in] node - Object node pointer
  *  @param[out] num_elems - Number of elements actually in the array
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjSetIntegerArraySize(SO_NODE *node,
                                               uint32_t prop_idx,
                                               uint32_t num_elems,
                                               MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint32_t *p_int_array_size;
    uint8_t *p_array_start;
    uint32_t ia_idx;
    uint32_t offset;
    SO_TYPE_NODE *type_node = NULL;

    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if (type_node != NULL)
    {
        /* actual property id used as offset into int array*/
        if (prop_idx < type_node->num_integer_arrays)
        {

            if(type_node->client_pool == false)
            {
                p_int_array_size = (uint32_t*) (((uint8_t*)SO_OBJECT_DATA(node)) + type_node->integer_arrays_start_offset);

                /* Skip any byte arrays before this one in the data block */
                for(ia_idx = 0U; ia_idx < prop_idx; ia_idx++)
                {
                    p_int_array_size += (1U + SO_NUM_IA_ELEMENTS(type_node)[ ia_idx ]);
                }

                *p_int_array_size = num_elems;
                status = SYSTEMOBJECT_STATUS_OK;
            }
            else
            {
                offset = 0U;

                /* Skip any byte arrays before this one in the data block */
                for(ia_idx = 0U; ia_idx < prop_idx; ia_idx++)
                {
                    offset += (sizeof(uint32_t) + (SO_NUM_IA_ELEMENTS(type_node)[ ia_idx ] * type_node->int_array_defintion[ ia_idx ]));
                    offset = SO_ALI4( offset );
                }

                p_array_start = (((uint8_t*)SO_OBJECT_DATA(node)) + type_node->integer_arrays_start_offset + offset);

                /* First 32 bits is the current size */
                p_int_array_size = (uint32_t*)p_array_start;

                *p_int_array_size = num_elems;
                status = SYSTEMOBJECT_STATUS_OK;
            }

        }

        SO_GENERIC_UNLOCK(mempool,node->type_node_tag);
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Sets the objects's integer array and sizes
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - Property id
  *  @param[in] p_object_array - pointer to integer array data
  *  @param[in] current_data_elems - Size of integer array data
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjSetIntegerArray(SO_NODE *node,
                                           const SO_TYPE_NODE *type_node,
                                           uint32_t prop_idx,
                                           const uint32_t *p_int_array,
                                           uint32_t current_array_elems,MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint32_t *my_p_int_array = NULL;
    uint32_t my_object_array_max_elems = 0U;
    uint32_t my_object_array_current_elems = 0U; /* unused */
    uint32_t property_flag_index = 0U;
    uint32_t total_size = 0U;

    /* Get pointer to start of objects integer array and return its max num elements */
    status = SysObjGetIntegerArrayPointer(node,
                                          prop_idx,
                                          &my_p_int_array,
                                          &my_object_array_max_elems,
                                          &my_object_array_current_elems,
                                          &property_flag_index, mempool);

    /* If we got the pointer OK, and the passed in data size is <= objects max array size */
    if ((status == SYSTEMOBJECT_STATUS_OK) && (current_array_elems <= my_object_array_max_elems))
    {
        /* Set arrays element size */
        status = SysObjSetIntegerArraySize(node, prop_idx, current_array_elems, mempool);

        if (status == SYSTEMOBJECT_STATUS_OK)
        {
            if (p_int_array != NULL)
            {
                if(type_node->client_pool == false)
                {
                    total_size = (sizeof(uint32_t)*current_array_elems);
                }
                else
                {
                    total_size = ( current_array_elems * type_node->int_array_defintion[prop_idx] );
                }

                /* Copy data into objects integer array */
                (void)memcpy(my_p_int_array, p_int_array, (size_t)total_size);

            }

            /* Set property flag */
            SO_SET_FLAG(SO_FLAGS(node, type_node), property_flag_index);
        }
    }
    else
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Check if the locator property id is valid and return a pointer
  *  to locators place in the object
  *
  *  @param[in] node - Pointer to object node
  *  @param[in] property_id - Property id of requested uint32_t
  *  @param[out] pp_handle - Pointer to where to get / set the locator
  *                             handle
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjGetLocatorPointer(const SO_NODE *node,
                                             uint32_t prop_idx,
                                             SYSTEMLOCATOR_Handle **pp_handle,
                                             uint32_t *property_flag_index,
                                             MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_TYPE_NODE *type_node = NULL;

    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if (type_node != NULL)
    {
        if (prop_idx < type_node->num_locators)
        {
            *pp_handle = (SYSTEMLOCATOR_Handle*)(((uint8_t*)SO_OBJECT_DATA(node)) + type_node->locators_start_offset);
            *pp_handle += prop_idx;
            *property_flag_index = type_node->locators_first_prop_index + prop_idx;
            status = SYSTEMOBJECT_STATUS_OK;
        }

        SO_GENERIC_UNLOCK(mempool,node->type_node_tag);
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Sets a system locator property.
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - ID of system locator property
  *  @param[in] prop_value - System locator value
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS SysObjSetLocator(SO_NODE *node,
                               const SO_TYPE_NODE *type_node,
                               uint32_t prop_idx,
                               SYSTEMLOCATOR_Handle prop_value, MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SYSTEMLOCATOR_Handle *p_locator;
    uint32_t property_flag_index;

    /* Get pointer to locator handle location */
    status = SysObjGetLocatorPointer(node, prop_idx, &p_locator, &property_flag_index, mempool);

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        /* Set locator handle */
        *p_locator = prop_value;
        /* Set the property flag */
        SO_SET_FLAG(SO_FLAGS(node, type_node), property_flag_index);
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Sets the objects's byte array and sizes
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - Property id
  *  @param[in] p_byte_array - pointer to byte array data
  *  @param[in] current_data_size - Current size of objects byte array data
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjSetBlob(SO_NODE *node,
                                        const SO_TYPE_NODE *type_node,
                                        uint32_t prop_idx,
                                        const uint8_t *p_blob,
                                        uint32_t current_blob_size, MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint8_t *my_p_object_blob = NULL;
    uint32_t property_flag_index = 0U;

    /* Get pointers */
    status = SysObjGetBlobPointer( node,
                                   prop_idx,
                                   &my_p_object_blob,
                                   &property_flag_index,current_blob_size,mempool);

    if (status == SYSTEMOBJECT_STATUS_OK)
    {

        /* Copy data into objects byte array */
        if ((my_p_object_blob != NULL) && (p_blob != NULL))
        {

            (void )memcpy(my_p_object_blob, p_blob, (size_t)current_blob_size);

        }

        /* Set the flag to say the property has been set */
        SO_SET_FLAG(SO_FLAGS(node, type_node), property_flag_index);

    }
    else
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Gets a pointer to the objects byte array, as well as its max size
  *  and its current size.
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - Property id
  *  @param[out] p_object_array - Pointer to pointer to return start of
  *                               object's byte array
  *  @param[out] max_array_size - max size of objects array
  *  @param[out] current_data_size - current size of objects byte array data
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjGetBlobPointer(const SO_NODE *node,
                                               uint32_t prop_idx,
                                               uint8_t **p_blob,
                                               uint32_t *property_flag_index,
                                               uint32_t blob_length,
                                               MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_TYPE_NODE *type_node = NULL;
    SO_BLOB *type_blob = NULL;

    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if (type_node != NULL)
    {

        /* actual property id used as offset into int array*/
        if (prop_idx < type_node->num_blobs)
        {
            type_blob  = (SO_BLOB *)node->new_blob_node_tag;

            type_blob[prop_idx].blob_size   =  blob_length;

            if(0U != blob_length)
            {
                type_blob[prop_idx].blob_buffer =  (uint8_t*)MEMMAN_API_AllocStaticP(mempool,blob_length);
            }
            else
            {
                type_blob[prop_idx].blob_buffer = NULL;
            }

            *p_blob = type_blob[prop_idx].blob_buffer;


            /* Blob array property_set_flag bit */
            *property_flag_index = type_node->blob_arrays_first_prop_index + prop_idx;

            status = SYSTEMOBJECT_STATUS_OK;
        }

        SO_GENERIC_UNLOCK(mempool, node->type_node_tag);
    }
    return (status);
}

/*===========================================================================*/
/**  @brief Gets a pointer to the objects byte array, as well as its max size
  *  and its current size.
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - Property id
  *  @param[out] p_object_array - Pointer to pointer to return start of
  *                               object's byte array
  *  @param[out] max_array_size - max size of objects array
  *  @param[out] current_data_size - current size of objects byte array data
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjGetBlob_Pointer(const SO_NODE *node,
                                               uint32_t prop_idx,
                                               uint8_t **p_blob,
                                               uint32_t *blob_size,
                                               uint32_t *property_flag_index,
                                               MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_TYPE_NODE *type_node = NULL;
    SO_BLOB *type_blob = NULL;

    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if (type_node != NULL)
    {
        /* actual property id used as offset into int array*/
        if (prop_idx < type_node->num_blobs)
        {
            type_blob  = (SO_BLOB *)node->new_blob_node_tag;
            *p_blob = type_blob[prop_idx].blob_buffer;
            *blob_size = type_blob[prop_idx].blob_size;
            status = SYSTEMOBJECT_STATUS_OK;

            /* Blob array property_set_flag bit */
            *property_flag_index = type_node->blob_arrays_first_prop_index + prop_idx;
        }

        SO_GENERIC_UNLOCK(mempool, node->type_node_tag);
    }
    return (status);
}

/*===========================================================================*/
/**  @brief Gets the blob size.
  *
  *  @param[in]  node - Object node pointer
  *  @param[in]  prop_idx - Property id
  *  @param[out] blob_size - size of the blob required to serialise
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjGetBlob_Size(const SO_NODE *node,
                                               uint32_t prop_idx,
                                               uint32_t *blob_size,
                                               MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_TYPE_NODE *type_node = NULL;
    SO_BLOB *type_blob = NULL;

    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if (type_node != NULL)
    {
        /* actual property id used as offset into int array*/
        if (prop_idx < type_node->num_blobs)
        {
            type_blob  = (SO_BLOB *)node->new_blob_node_tag;
            *blob_size = type_blob[prop_idx].blob_size;
            status = SYSTEMOBJECT_STATUS_OK;
        }

        SO_GENERIC_UNLOCK(mempool,node->type_node_tag);
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Traverses and object and children to sum the data space required
  *  for a serialise operation.
  *
  *  @param[in] sys_object_buffer - Pointer to buffer pointer
  *  @param[out] size - size of required buffer
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjSerialiseGetBufSize(const SO_NODE *node, uint32_t *size,
                                                         MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;
    SO_NODE *child_node;
    SO_MEM_TAG child_object_tag;
    uint32_t child_index;
    uint32_t loc_size = 0U;
	uint32_t blob_size = 0U;
    uint32_t string_size = 0U;
    int lang_size = 0;
    SYSTEMLOCATOR_Handle *p_loc_handle;
    SYSTEMSTRING_Handle *p_string_handle;
    SYSTEMLANG_ISO639 lang_value;
    uint32_t property_flag_index; /* Not used */
    SO_TYPE_NODE *type_node = NULL;
    uint32_t idx;
	SYSTEMOBJECT_HANDLE child_handle;

   /*
    * Add the header size size of SO_PRIVATE data
    */
    if (node == NULL)
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
    }
    else
    {
        type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

        if (type_node != NULL)
        {
            *size = *size + SYSTEMOBJECT_SERIALISED_HEADER_SIZE + type_node->total_data_size;
           /*
            * For objects that contain SYSTEMLOCATOR, SYSTEMSTRINGS or SYSTEMLANGS
            * remove the handle size and add the actual contained object size
            */
            for (idx = 0U; ((idx < type_node->num_locators) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
            {
                status = SysObjGetLocatorPointer(   node,
                                                    idx,
                                                    &p_loc_handle,
                                                    &property_flag_index, mempool);

                if (status == SYSTEMOBJECT_STATUS_OK)
                {
                    if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), property_flag_index))
                    {
                        if (*p_loc_handle != SYSTEMLOCATOR_NULL_HANDLE)
                        {
                            if (SYSTEMLOCATOR_GetSerializedSize(*p_loc_handle,
                                                                &loc_size) == SYSTEMLOCATOR_STATUS_OK)
                            {
                                /* size includes handle (from node->object_size) as we need to
                                   know if its SYSTEMLOCATOR_NULL_HANDLE  - we then send the handle in the serialized object */
                                *size = *size + loc_size;
                            }
                            else
                            {
                                status = SYSTEMOBJECT_STATUS_NOT_OK;
                            }
                        }
                    }
                }
            }
            for (idx = 0U; ((idx < type_node->num_strings) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
            {
                status = SysObjGetStringPointer(node,
                                                idx,
                                                &p_string_handle,
                                                &property_flag_index, mempool);
                if (status == SYSTEMOBJECT_STATUS_OK)
                {
                    if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), property_flag_index))
                    {
                        if (*p_string_handle != SYSTEMSTRING_NULL_HANDLE)
                        {
                            if (SYSTEMSTRING_GetSerializedSize(*p_string_handle, &string_size) == SYSTEMSTRING_STATUS_OK)
                            {
                                /* size includes handle (from node->object_size) as we need to
                                   know if its SYSTEMSTRING_NULL_HANDLE - we then send the size in the serialized object */
                                *size = *size + string_size;
                            }
                            else
                            {

                                status = SYSTEMOBJECT_STATUS_NOT_OK;
                            }
                        }
                    }
                }
            }
            for (idx = 0U; ((idx < type_node->num_languages) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
            {
                SysObjGenericGetISOLang(   node,
                                                    type_node,
                                                    idx,
                                                    &lang_value);
                status = SYSTEMOBJECT_STATUS_OK;

                if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), (idx + type_node->languages_first_prop_index)))
                {
                    if (SYSTEMLANG_GetSerializedSize(&lang_value, &lang_size) == SYSTEMLANG_STATUS_OK)
                    {
                        *size = (*size + (uint32_t)lang_size) - (uint32_t) sizeof(SYSTEMLANG_ISO639);
                    }
                    else
                    {
                        status = SYSTEMOBJECT_STATUS_NOT_OK;
                    }
                }
            }
            for (idx = 0U; ((idx < type_node->num_blobs) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
            {
                status = SysObjGetBlob_Size(node, idx, &blob_size, mempool);
                *size = *size + blob_size;
            }

            SO_GENERIC_UNLOCK(mempool,node->type_node_tag);
        }

        if ((node->num_children != 0U) && (status == SYSTEMOBJECT_STATUS_OK))
        {
            for(child_index = 0U; child_index < node->num_children; child_index++)
            {
                status = SysObjGetChildObjectHandle(node, child_index, &child_object_tag,&child_handle, mempool);
                if (status == SYSTEMOBJECT_STATUS_OK)
                {
                    child_node = (SO_NODE*)SO_GENERIC_LOCK(mempool,child_object_tag);
                    status = SysObjSerialiseGetBufSize(child_node, size, mempool);

                    SO_GENERIC_UNLOCK(mempool,child_object_tag);
                }
                else
                {
                    break;
                }
            }
        }
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Serialise a system object to network byte order.
  *
  *  Updates the buffer pointer after writing the data to the buffer. Will
  *  recurse through any child objects.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[in] node - pointer to object header
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjSerialise(const SO_NODE *node, uint8_t **local_sys_object_buffer,uint32_t *size,
                                            MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;

    /* local variables used for serialising individual properties */
    SYSTEMLOCATOR_Handle *p_handle;
    SYSTEMLANG_ISO639 lang_value;
    SYSTEMSTRING_Handle *p_stringHandle;
    uint32_t int_value;
    uint8_t *p_byte_array = NULL;
    uint8_t *p_blob_array = NULL;
    uint32_t *p_int_array = NULL;
    uint32_t array_max_size = 0U;
    uint32_t array_current_size = 0U;
    uint32_t property_flag_index; /* Not used */
    SO_TYPE_NODE *type_node = NULL;
    uint32_t idx;
    uint32_t blob_size = 0U;


    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if (type_node != NULL)
    {
         SysObjSerialiseHeader( local_sys_object_buffer,
                                        type_node->type,
                                        node->num_children,size);
         status = SYSTEMOBJECT_STATUS_OK;

            /* Propertry Set SO_FLAGS - Must be done first because used during deserialise */
            memcpy( (void*)(*local_sys_object_buffer),
                    ((void*)SO_FLAGS(node, type_node)),
                    (size_t)SO_BITS2BYTES( type_node->total_num_properties ));
            *local_sys_object_buffer += SO_BITS2BYTES( type_node->total_num_properties );
            *size += SO_BITS2BYTES( type_node->total_num_properties);
            /* Integers */
            for(idx = 0U; ((idx < type_node->num_integers) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
            {
                if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), idx))
                {
                    if(type_node->client_pool == false)
                    {
                        if ((status = SysObjGenericGetInt(node, type_node, idx, &int_value, mempool)) == SYSTEMOBJECT_STATUS_OK)
                        {
                            SysObjSerialiseInt(local_sys_object_buffer, int_value,size);

                        }
                    }
                    else
                    {
                        if ((status = SysObjGenericGetIntEx(node, type_node, idx, &int_value, mempool)) == SYSTEMOBJECT_STATUS_OK)
                        {
                            SysObjSerialiseIntEx(local_sys_object_buffer, type_node->int_defintion[idx], int_value, size);
                        }
                    }
                }
            }
            /* Languages */
            for(idx = 0U; ((idx < type_node->num_languages) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
            {
                if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), (idx + type_node->languages_first_prop_index)))
                {
                    SysObjGenericGetISOLang(node, type_node, idx, &lang_value);
                    status = SysObjSerialiseISOLang(local_sys_object_buffer, lang_value,size);

                }
            }
            /* Locators */
            for(idx = 0U; ((idx < type_node->num_locators) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
            {
                if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), (idx + type_node->locators_first_prop_index)))
                {
                    if ((status = SysObjGetLocatorPointer(node, idx, &p_handle, &property_flag_index, mempool)) == SYSTEMOBJECT_STATUS_OK)
                    {
                        status = SysObjSerialiseLocator(local_sys_object_buffer, *p_handle,size);
                    }
                }
            }
            /* Strings */
            for(idx = 0U; ((idx < type_node->num_strings) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
            {
                if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), (idx + type_node->strings_first_prop_index)))
                {
                    if ((status = SysObjGetStringPointer(node, idx, &p_stringHandle, &property_flag_index, mempool)) == SYSTEMOBJECT_STATUS_OK)
                    {
                        status = SysObjSerialiseString(local_sys_object_buffer, *p_stringHandle,size);
                    }
                }
            }
            /* Integer Arrays */
            for(idx = 0U; ((idx < type_node->num_integer_arrays) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
            {
                if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), (idx + type_node->integer_arrays_first_prop_index)))
                {
                    if ((status = SysObjGetIntegerArrayPointer(node, idx, &p_int_array, &array_max_size, &array_current_size, &property_flag_index, mempool)) == SYSTEMOBJECT_STATUS_OK)
                    {

                        if(type_node->client_pool == false)
                        {
                            SysObjSerialiseIntArray(local_sys_object_buffer, p_int_array, array_current_size,size);
                        }
                        else
                        {
                            SysObjSerialiseInt(local_sys_object_buffer, array_current_size,size);
                            *size +=array_current_size*type_node->int_array_defintion[idx];

                            if(p_int_array != NULL)
                            {
                                memcpy((void*)*local_sys_object_buffer,(void*)p_int_array,(size_t)array_current_size*type_node->int_array_defintion[idx]);
                                *local_sys_object_buffer = *local_sys_object_buffer +(array_current_size*type_node->int_array_defintion[idx]);
                            }
                        }
                    }
                }
            }
            /* Byte Arrays */
            for(idx = 0U; ((idx < type_node->num_byte_arrays) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
            {
                if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), (idx + type_node->byte_arrays_first_prop_index)))
                {
                    if ((status = SysObjGetByteArrayPointer(node, idx, &p_byte_array, &array_max_size, &array_current_size, &property_flag_index,mempool)) == SYSTEMOBJECT_STATUS_OK)
                    {

                         SysObjSerialiseByteArray(local_sys_object_buffer, p_byte_array, array_current_size,size);


                    }
                }
            }
            /*Blobs*/
            if(type_node->num_blobs > 0U)
            {
                for(idx = 0U; ((idx < type_node->num_blobs) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
                {
                    if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), (idx + type_node->blob_arrays_first_prop_index)))
                    {

                        if ((status = SysObjGetBlob_Pointer(node,idx,&p_blob_array,&blob_size,&property_flag_index,mempool)) == SYSTEMOBJECT_STATUS_OK)
                        {

                            SysObjSerialiseBlobArray(local_sys_object_buffer, p_blob_array, blob_size,size);

                        }
                    }
                }
            }

            /* ...and do any children */
            if (status == SYSTEMOBJECT_STATUS_OK)
            {
                status = SysObjSerialiseChildren(node, local_sys_object_buffer,size, mempool);
            }

        SO_GENERIC_UNLOCK(mempool,node->type_node_tag);
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Serialise a system object's children.
  *
  *  Handles the recursion through child objects.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[in] node - pointer to object header
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjSerialiseChildren(const SO_NODE *node, uint8_t **local_sys_object_buffer,uint32_t *serial_size,
                                                        MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG child_object_tag;
    SO_NODE *child_node;
    uint32_t child_index;
	SYSTEMOBJECT_HANDLE child_handle;

    if (node->num_children > 0U)
    {
        for(child_index = 0U; child_index < node->num_children; child_index++)
        {
            status = SysObjGetChildObjectHandle(node, child_index, &child_object_tag,&child_handle, mempool);
            if (status == SYSTEMOBJECT_STATUS_OK)
            {
                child_node = (SO_NODE*)SO_GENERIC_LOCK(mempool,child_object_tag);

                /* If locked OK and params OK */
                if (child_node != NULL)
                {
                    status = SysObjSerialise(child_node, local_sys_object_buffer,serial_size, mempool);
                }

                SO_GENERIC_UNLOCK(mempool,child_object_tag);
            }
            else
            {
                break;
            }
        }
    }
    else
    {
        status = SYSTEMOBJECT_STATUS_OK;
    }
    return (status);
}



/*===========================================================================*/
/**  @brief Serialise a system object header to network byte order.
  *
  *  Updates the buffer pointer after writing the data to the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[in] node - pointer to object header
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE void SysObjSerialiseHeader(uint8_t **sys_object_buffer,
                                           SYSTEMOBJECT_TYPE type,
                                           uint32_t num_children,uint32_t *serial_size)
{

    SysObjSerialiseInt(sys_object_buffer, (uint32_t)type,serial_size);
    SysObjSerialiseInt(sys_object_buffer, num_children,serial_size);


}


/*===========================================================================*/
/**  @brief Serialise a uint32_t to network byte order.
  *
  *  Updates the buffer pointer after writing the data to the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[in] integer  - data value
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE void SysObjSerialiseInt(uint8_t **sys_object_buffer,
                                        uint32_t integer,uint32_t *size)
{
    *((*sys_object_buffer)++) = (uint8_t )((integer & 0xFF000000U)>>24);
    *((*sys_object_buffer)++) = (uint8_t )((integer & 0x00FF0000U)>>16);
    *((*sys_object_buffer)++) = (uint8_t )((integer & 0x0000FF00U)>>8);
    *((*sys_object_buffer)++) = (uint8_t ) (integer & 0x000000FFU);
    *size = *size+4U;

}


/*===========================================================================*/
/**  @brief Serialise an integer based on its definition to network byte order.
  *
  *  Updates the buffer pointer after writing the data to the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[in] definition  - integer definition
  *  @param[in] integer  - data value
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE void SysObjSerialiseIntEx(uint8_t **sys_object_buffer,
                                          uint8_t definition,
                                          uint32_t integer,uint32_t *size)
{
    switch(definition)
    {
        case SYSTEMOBJECT_BYTE_SIZE:
        {
            *((*sys_object_buffer)++) = (uint8_t ) (integer & 0x000000FFU);
            *size += SYSTEMOBJECT_BYTE_SIZE;
        }
        break;

        case SYSTEMOBJECT_SHORT_SIZE:
        {
            *((*sys_object_buffer)++) = (uint8_t )((integer & 0x0000FF00U)>>8);
            *((*sys_object_buffer)++) = (uint8_t ) (integer & 0x000000FFU);
            *size += SYSTEMOBJECT_SHORT_SIZE;
        }
        break;

        case SYSTEMOBJECT_INT_SIZE:
        default:
        {
            *((*sys_object_buffer)++) = (uint8_t )((integer & 0xFF000000U)>>24);
            *((*sys_object_buffer)++) = (uint8_t )((integer & 0x00FF0000U)>>16);
            *((*sys_object_buffer)++) = (uint8_t )((integer & 0x0000FF00U)>>8);
            *((*sys_object_buffer)++) = (uint8_t ) (integer & 0x000000FFU);
            *size += SYSTEMOBJECT_INT_SIZE;
        }
        break;
    }
}


/*===========================================================================*/
/**  @brief Serialise a SYSTEMLANG_ISO639 to network byte order.
  *
  *  Updates the buffer pointer after writing the data to the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[in] iso_lang  - data value
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjSerialiseISOLang(uint8_t **sys_object_buffer,
                                            SYSTEMLANG_ISO639 iso_lang,uint32_t *serial_size)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    int size = 0;

    if (SYSTEMLANG_GetSerializedSize(&iso_lang, &size) == SYSTEMLANG_STATUS_OK)
    {
        if (SYSTEMLANG_Serialize(   &iso_lang,
                                    *sys_object_buffer,
                                    &size) == SYSTEMLANG_STATUS_OK)
        {
            *sys_object_buffer = *sys_object_buffer + size;
            *serial_size = *serial_size + (uint32_t)size;
            status = SYSTEMOBJECT_STATUS_OK;
        }
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Serialise a byte array to network byte order.
  *
  *  Updates the buffer pointer after writing the data to the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[in] p_byte_array - pointer to data values
  *  @param[in] current_array_size - current size of array
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE void SysObjSerialiseByteArray(uint8_t **sys_object_buffer,
                                              const uint8_t *p_byte_array,
                                              uint32_t current_array_size,
                                              uint32_t *serial_size)
{
    uint32_t count;
    SysObjSerialiseInt(sys_object_buffer, current_array_size,serial_size);
    for (count = 0U; count < current_array_size; count++)
    {
         *((*sys_object_buffer)++) = *(p_byte_array++);
    }
    *serial_size = *serial_size+current_array_size;

}

/*===========================================================================*/
/**  @brief Serialise a blob array to network byte order.
  *
  *  Updates the buffer pointer after writing the data to the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[in] p_byte_array - pointer to data values
  *  @param[in] current_array_size - current size of array
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE void SysObjSerialiseBlobArray(uint8_t **sys_object_buffer,
                                              const uint8_t *p_blob_array,
                                              uint32_t current_blob_size,
                                              uint32_t *serial_size)
{
    uint32_t count;
    SysObjSerialiseInt(sys_object_buffer, current_blob_size,serial_size);
    for (count = 0U; count < current_blob_size; count++)
    {
         *((*sys_object_buffer)++) = *(p_blob_array++);
    }
    *serial_size = *serial_size+current_blob_size;

}



/*===========================================================================*/
/**  @brief Serialise a system locator to network byte order.
  *
  *  Updates the buffer pointer after writing the data to the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[in] locator - locator value
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjSerialiseLocator(uint8_t **sys_object_buffer,
                                            SYSTEMLOCATOR_Handle locator_handle,
                                            uint32_t *serial_size)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;
    uint32_t size = 0U;

    /* Always send locator handle so if its null, when doing deserialise,
       we know to just set null there too */
    SysObjSerialiseInt(sys_object_buffer, locator_handle,serial_size);
    if (locator_handle != SYSTEMLOCATOR_NULL_HANDLE)
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
        if (SYSTEMLOCATOR_GetSerializedSize(locator_handle,
                                            &size) == SYSTEMLOCATOR_STATUS_OK)
        {
            if (SYSTEMLOCATOR_Serialize(locator_handle,
                                        *sys_object_buffer,
                                        &size) == SYSTEMLOCATOR_STATUS_OK)
            {
                *sys_object_buffer = *sys_object_buffer + size;
                *serial_size = *serial_size + size;
                status = SYSTEMOBJECT_STATUS_OK;
            }
        }
    }
    return (status);
}



/*===========================================================================*/
/**  @brief Serialise a system string to network byte order.
  *
  *  Updates the buffer pointer after writing the data to the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[in] string - string value
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjSerialiseString(uint8_t **sys_object_buffer,
                                           SYSTEMSTRING_Handle string_handle,
                                           uint32_t *serial_size)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint32_t size;

    /* Send string size, 0 if string handle is NULL */
    if (string_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        if (SYSTEMSTRING_GetSerializedSize(string_handle,
                                           &size) == SYSTEMSTRING_STATUS_OK)
        {
            SysObjSerialiseInt(sys_object_buffer, size,serial_size);
            status = SYSTEMOBJECT_STATUS_OK;
                if (SYSTEMSTRING_Serialize(string_handle,
                                           *sys_object_buffer,
                                           &size) == SYSTEMSTRING_STATUS_OK)
                {
                    *sys_object_buffer = *sys_object_buffer + size;
					*serial_size = *serial_size + size;
                    status = SYSTEMOBJECT_STATUS_OK;
                }

        }
    }
    else
    {
        size = 0U;
        SysObjSerialiseInt(sys_object_buffer, size,serial_size);
        status = SYSTEMOBJECT_STATUS_OK;
    }
    return (status);
}

/*===========================================================================*/
/**  @brief Serialise an integer array to network byte order.
  *
  *  Updates the buffer pointer after writing the data to the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[in] p_i_array - pointer to data values
  *  @param[in] current_array_elems - current size of array
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE void SysObjSerialiseIntArray(uint8_t **sys_object_buffer,
                                             const uint32_t *p_i_array,
                                             uint32_t current_array_elems,
                                             uint32_t *serial_size)
{

    uint32_t count;
    SysObjSerialiseInt(sys_object_buffer, current_array_elems,serial_size);

    for (count = 0U; count < current_array_elems; count++)
    {
        SysObjSerialiseInt(sys_object_buffer, p_i_array[count],serial_size);
    }

}


/*===========================================================================*/
/**  @brief Deserialise a system object from network byte order.
  *
  *  Updates the buffer pointer after reading the data from the buffer. Will
  *  also recursively create child objects.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[out] p_node - pointer to system object header
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjDeserialise(uint8_t **local_sys_object_buffer, SO_NODE *node,uint32_t *size,
                                               MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;

    SYSTEMLOCATOR_Handle locator_handle;
    SYSTEMSTRING_Handle string_handle;
    SYSTEMLANG_ISO639 lang_value;
    uint32_t int_value;
    uint8_t *p_array = NULL;
    uint32_t array_current_size;
    SO_TYPE_NODE *type_node = NULL;
    uint32_t idx;

    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if (type_node != NULL)
    {

        /* Propertry Set SO_FLAGS - Must be done first because used during deserialise */
        memcpy( ((void*)SO_FLAGS(node, type_node)),(void*)(*local_sys_object_buffer),(size_t)SO_BITS2BYTES( type_node->total_num_properties ));
        *local_sys_object_buffer += SO_BITS2BYTES( type_node->total_num_properties );
        *size += SO_BITS2BYTES( type_node->total_num_properties );
        /* Integers */
        for(idx = 0U; ((idx < type_node->num_integers) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
        {
            if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), idx))
            {
                if(type_node->client_pool == false)
                {
                    SysObjDeserialiseInt(local_sys_object_buffer, &int_value,size);

                    status = SysObjGenericSetInt(node,
                                                type_node,
                                                idx,
                                                int_value,mempool);
                }
                else
                {
                    SysObjDeserialiseIntEx(local_sys_object_buffer, type_node->int_defintion[idx], &int_value, size);

                    status = SysObjGenericSetIntEx(node,
                                                type_node,
                                                idx,
                                                int_value,mempool);
                }

            }
        }
        /* Languages */
        for(idx = 0U; ((idx < type_node->num_languages) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
        {

            if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), (idx + type_node->languages_first_prop_index)))
            {
                if ((status = SysObjDeserialiseISOLang(local_sys_object_buffer, &lang_value,size)) == SYSTEMOBJECT_STATUS_OK)
                {
                    status = SysObjGenericSetISOLang(node, type_node, idx, lang_value);
                }
            }
        }
        /* Locators */
        for(idx = 0U; ((idx < type_node->num_locators) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
        {

            if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), (idx + type_node->locators_first_prop_index)))
            {
                if ((status = SysObjDeserialiseLocator(local_sys_object_buffer, &locator_handle,size)) == SYSTEMOBJECT_STATUS_OK)
                {
                    status = SysObjSetLocator(node, type_node, idx, locator_handle, mempool);
                }
            }
        }
        /* Strings */
        for(idx = 0U; ((idx < type_node->num_strings) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
        {
            if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), (idx + type_node->strings_first_prop_index)))
            {
                if ((status = SysObjDeserialiseString(local_sys_object_buffer, &string_handle,size)) == SYSTEMOBJECT_STATUS_OK)
                {
                    status = SysObjSetString(node, type_node, idx, string_handle,mempool);

                    if((SYSTEMOBJECT_STATUS_OK != status) && (SYSTEMSTRING_NULL_HANDLE != string_handle))
                    {
                        (void)SYSTEMSTRING_Destroy(string_handle);
                    }
                }
            }
        }
        /* Integer Arrays */
        for(idx = 0U; ((idx < type_node->num_integer_arrays) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
        {

            if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), (idx + type_node->integer_arrays_first_prop_index)))
            {
                status = SysObjDeserialiseIntArray(node, local_sys_object_buffer, idx,size, mempool);
            }
        }
        /* Byte Arrays */
        for(idx = 0U; ((idx < type_node->num_byte_arrays) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
        {

            if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), (idx + type_node->byte_arrays_first_prop_index)))
            {
                 SysObjDeserialiseByteArray(local_sys_object_buffer, &p_array, &array_current_size,size);

                 status = SysObjSetByteArray(node, type_node, idx, p_array, array_current_size, mempool);

            }
        }
        /* Blob Arrays */
        for(idx = 0U; ((idx < type_node->num_blobs) && (status == SYSTEMOBJECT_STATUS_OK)); idx++)
        {

            if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), (idx + type_node->blob_arrays_first_prop_index)))
            {
                 SysObjDeserialiseBlobArray(local_sys_object_buffer, &p_array, &array_current_size,size);
                 status = SysObjSetBlob(node, type_node, idx, p_array, array_current_size, mempool);

            }
        }

        SO_GENERIC_UNLOCK(mempool,node->type_node_tag);

        /* ...and children */
        if (status == SYSTEMOBJECT_STATUS_OK)
        {
            status = SysObjDeserialiseChildren(local_sys_object_buffer, node,size, mempool,type_node->client_pool);
        }
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Deserialise a system object's children.
  *
  *  Handles the recursion through child objects.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[out] p_node - pointer to system object header
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjDeserialiseChildren(uint8_t **local_sys_object_buffer, SO_NODE *node,uint32_t *size,
                                                   MEMMAN_API_MemoryPoolHandle  *mempool,bool client_pool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SYSTEMOBJECT_HANDLE child_handle = SYSTEMOBJECT_HANDLE_INVALID;
    SO_MEM_TAG child_node_tag = NULL;
    SO_NODE *child_node;
    uint32_t child_index;
    SYSTEMOBJECT_TYPE type;
    uint32_t num_children = 0U;
    void *storedhandle_object = NULL;
    SO_GENERIC *generic_tag = NULL;

    if (node->num_children > 0U)
    {
        for(child_index = 0U; child_index < node->num_children; child_index++)
        {
            
            SysObjDeserialiseHeader(   local_sys_object_buffer,
                                                &type,
                                                &num_children,size);
            /* create new object of correct type */
            if(client_pool == false)
            {
                status = SysObjCreate(type, &child_handle);
                
            }
            else
            {
                status = SysObjCreateEx(type,&child_handle,mempool);
            }

            if (status == SYSTEMOBJECT_STATUS_OK)
            {
                /* add child to parent */
                if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(child_handle,&storedhandle_object))
                {
                    generic_tag = (SO_GENERIC*)storedhandle_object;
                    child_node_tag = generic_tag->new_node_tag;
                    status = SysObjAddChildObjectHandle(node, child_node_tag,child_handle, mempool);
                }
                else
                {
                    status = SYSTEMOBJECT_STATUS_NOT_OK;
                }
            }
            if (status == SYSTEMOBJECT_STATUS_OK)
            {
                /* copy to new header, deserialise child */
                if (child_node_tag != NULL)
                {
                    child_node = (SO_NODE*)SO_GENERIC_LOCK(mempool,child_node_tag);

                    /* If locked OK */
                    if (child_node != NULL)
                    {
                        child_node->num_children = num_children;
                        child_node->num_parents = 1U;
                        child_node->ref_count = 0U;
                        status = SysObjDeserialise(local_sys_object_buffer, child_node,size, mempool);
                    }

                    SO_GENERIC_UNLOCK(mempool,child_node_tag);
                }
            }

            if(status != SYSTEMOBJECT_STATUS_OK)
            {
                /*come out of the loop,no point to proceed if failure occurs */
                child_index = node->num_children;
            }
        }
    }
    else
    {
        status = SYSTEMOBJECT_STATUS_OK;
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Deserialise a system object header from network byte order.
  *
  *  Updates the buffer pointer after reading the data from the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[out] p_node - pointer to system object header
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE void SysObjDeserialiseHeader(uint8_t **sys_object_buffer,
                                             SYSTEMOBJECT_TYPE *p_type,
                                             uint32_t *p_num_children,
                                             uint32_t *size)
{

    SysObjDeserialiseInt(sys_object_buffer, (uint32_t*)p_type,size);
    SysObjDeserialiseInt(sys_object_buffer, p_num_children,size);

}


/*===========================================================================*/
/**  @brief Deserialise an uint32_t from network byte order.
  *
  *  Updates the buffer pointer after reading the data from the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[out] p_integer - pointer to uint32_t
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE void SysObjDeserialiseInt(uint8_t **sys_object_buffer,
                                          uint32_t *p_integer,
                                          uint32_t *size)
{
    *p_integer = 0U;
    *p_integer |= (uint32_t )*((*sys_object_buffer)++);
    *p_integer <<= 8;
    *p_integer |= (uint32_t )*((*sys_object_buffer)++);
    *p_integer <<= 8;
    *p_integer |= (uint32_t )*((*sys_object_buffer)++);
    *p_integer <<= 8;
    *p_integer |= (uint32_t )*((*sys_object_buffer)++);
    *size = *size +4U;

}


/*===========================================================================*/
/**  @brief Deserialise an integer based on its definition from network byte order.
  *
  *  Updates the buffer pointer after reading the data from the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[in] int_defintion  - integer definition
  *  @param[out] p_integer - pointer to uint32_t
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE void SysObjDeserialiseIntEx(uint8_t **sys_object_buffer,
                                             uint8_t int_defintion,
                                             uint32_t *p_integer,
                                             uint32_t *size)
{
    switch(int_defintion)
    {
        case SYSTEMOBJECT_BYTE_SIZE:
        {
            *p_integer = 0U;
            *p_integer |= (uint32_t )*((*sys_object_buffer)++);
            *size += SYSTEMOBJECT_BYTE_SIZE;
        }
        break;

        case SYSTEMOBJECT_SHORT_SIZE:
        {
            *p_integer = 0U;
            *p_integer |= (uint32_t )*((*sys_object_buffer)++);
            *p_integer <<= 8;
            *p_integer |= (uint32_t )*((*sys_object_buffer)++);
            *size += SYSTEMOBJECT_SHORT_SIZE;
        }
        break;

        case SYSTEMOBJECT_INT_SIZE:
        default:
        {
            *p_integer = 0U;
            *p_integer |= (uint32_t )*((*sys_object_buffer)++);
            *p_integer <<= 8;
            *p_integer |= (uint32_t )*((*sys_object_buffer)++);
            *p_integer <<= 8;
            *p_integer |= (uint32_t )*((*sys_object_buffer)++);
            *p_integer <<= 8;
            *p_integer |= (uint32_t )*((*sys_object_buffer)++);
            *size += SYSTEMOBJECT_INT_SIZE;
        }
        break;
    }

}


/*===========================================================================*/
/**  @brief Deserialise a SYSTEMLANG_ISO639 from network byte order.
  *
  *  Updates the buffer pointer after reading the data from the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[out] p_iso_lang - pointer to SYSTEMLANG_ISO639
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjDeserialiseISOLang(uint8_t **sys_object_buffer,
                                              SYSTEMLANG_ISO639 *p_iso_lang,
                                              uint32_t *deserial_size)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    int size = 0;

    if (SYSTEMLANG_GetSerializedSize(p_iso_lang, &size) == SYSTEMLANG_STATUS_OK)
    {
        if (SYSTEMLANG_DeSerialize( *sys_object_buffer,
                                    p_iso_lang,
                                    &size) == SYSTEMLANG_STATUS_OK)
        {
            *sys_object_buffer = *sys_object_buffer + size;
            *deserial_size = *deserial_size +(uint32_t)size;
            status = SYSTEMOBJECT_STATUS_OK;
        }
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Deserialise a byte array from network byte order.
  *
  *  Updates the buffer pointer after reading the data from the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[out] p_byte_array - pointer to pre-allocated space for byte array
  *  @param[out] p_current_array_size - current size of array
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE void SysObjDeserialiseByteArray(uint8_t **sys_object_buffer,
                                                uint8_t **p_byte_array,
                                                uint32_t *p_current_data_size,
                                                uint32_t *size)
{
    SysObjDeserialiseInt(sys_object_buffer, p_current_data_size,size);


        /* no actual tomfoolery required for byte array,
           just record the position in the buffer where
           data begins */
        *p_byte_array = *sys_object_buffer;

        /* Increment pointer to end of byte array */
        (*sys_object_buffer) += *p_current_data_size;
        *size+=*p_current_data_size;

}

/*===========================================================================*/
/**  @brief Deserialise a blob array from network byte order.
  *
  *  Updates the buffer pointer after reading the data from the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[out] p_byte_array - pointer to pre-allocated space for byte array
  *  @param[out] p_current_array_size - current size of array
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE void SysObjDeserialiseBlobArray(uint8_t **sys_object_buffer,
                                           uint8_t **p_blob_array,
                                           uint32_t *p_current_data_size,
                                           uint32_t *size)
{
    SysObjDeserialiseInt(sys_object_buffer, p_current_data_size,size);

    /* no actual tomfoolery required for byte array,
       just record the position in the buffer where
       data begins */
    *p_blob_array = *sys_object_buffer;

    /* Increment pointer to end of byte array */
    (*sys_object_buffer) += *p_current_data_size;
    *size+=*p_current_data_size;

}



/*===========================================================================*/
/**  @brief Deserialise a system locator from network byte order.
  *
  *  Updates the buffer pointer after reading the data from the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[out] p_locator_handle - pointer to system locator
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjDeserialiseLocator(uint8_t **sys_object_buffer,
                                              SYSTEMLOCATOR_Handle *p_locator_handle,
                                              uint32_t *deserial_size)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;
    uint32_t size = 0U;

    /* Check if handle sent is null */
    SysObjDeserialiseInt(sys_object_buffer, p_locator_handle,deserial_size);
    if (*p_locator_handle != SYSTEMLOCATOR_NULL_HANDLE)
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
        if (SYSTEMLOCATOR_DeSerialize(  *sys_object_buffer,
                                        p_locator_handle,
                                        &size) == SYSTEMLOCATOR_STATUS_OK)
        {
            *sys_object_buffer = *sys_object_buffer + size;
            *deserial_size = *deserial_size + size;
            status = SYSTEMOBJECT_STATUS_OK;
        }
    }
    return (status);
}

/*===========================================================================*/
/**  @brief Deserialise a system string from network byte order.
  *
  *  Updates the buffer pointer after reading the data from the buffer.
  *
  *  @param[in,out] sys_object_buffer - Pointer to buffer pointer
  *  @param[out] p_locator_handle - pointer to system string
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjDeserialiseString(uint8_t **sys_object_buffer,
                                             SYSTEMSTRING_Handle *p_string_handle,
                                             uint32_t *deserial_size)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;
    uint32_t size = 0U;

    /* Force the handle to a NULL string handle */
    *p_string_handle = SYSTEMSTRING_NULL_HANDLE;


    /* Check if 0 size was sent */
    SysObjDeserialiseInt(sys_object_buffer, &size,deserial_size);
    if (size != 0U)
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;

        if (SYSTEMSTRING_DeSerialize(p_string_handle,
                                     *sys_object_buffer,
                                     &size) == SYSTEMSTRING_STATUS_OK)
        {
            *sys_object_buffer = *sys_object_buffer + size;
			*deserial_size = *deserial_size + size;
            status = SYSTEMOBJECT_STATUS_OK;
        }
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Deserialise an integer array from network byte order.
  *
  *  Updates the buffer pointer after reading the data from the buffer. Note
  *  that we just unscramble data "in place" in the buffer and return a pointer
  *  to this unscambled data.
  *
  *  @param[in] node Pointer to node object to copy data into
  *  @param[in,out] sys_object_buffer Pointer to data buffer
  *  @param[in] property_id Property id to use when setting data
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjDeserialiseIntArray(SO_NODE *node, uint8_t **sys_object_buffer, uint32_t prop_idx,uint32_t *size,
                                                   MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint32_t *my_p_object_array = NULL;
    uint32_t my_object_array_max_elems = 0U;
    uint32_t my_object_array_current_elems = 0U; /* unused */
    uint32_t property_flag_index = 0U;
    uint32_t current_array_elems = 0U;
    uint32_t count;
    SO_TYPE_NODE *type_node = NULL;


    type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,node->type_node_tag);

    if(type_node != NULL)
    {
        SysObjDeserialiseInt(sys_object_buffer, &current_array_elems,size);

        /* Get pointer to start of objects integer array and return its max num elements */
        status = SysObjGetIntegerArrayPointer(node,
                                              prop_idx,
                                              &my_p_object_array,
                                              &my_object_array_max_elems,
                                              &my_object_array_current_elems,
                                              &property_flag_index, mempool);

        if ((status == SYSTEMOBJECT_STATUS_OK) && (current_array_elems <= my_object_array_max_elems))
        {
            /* Set arrays element size */
            status = SysObjSetIntegerArraySize(node, prop_idx, current_array_elems, mempool);

            if (status == SYSTEMOBJECT_STATUS_OK)
            {
                if(type_node->client_pool == false)
                {
                    for (count = 0U; count < current_array_elems; count++)
                    {
                        SysObjDeserialiseInt(sys_object_buffer, &my_p_object_array[count],size);
                    }
                }
                else
                {
                    *size +=(current_array_elems*type_node->int_array_defintion[prop_idx]);
                    memcpy((void*)my_p_object_array,(void*)*sys_object_buffer,(size_t)((current_array_elems)*(type_node->int_array_defintion[prop_idx])));
                    *sys_object_buffer = *sys_object_buffer + (current_array_elems*type_node->int_array_defintion[prop_idx]);
                }
            }

        }
        SO_GENERIC_UNLOCK(mempool,node->type_node_tag);
    }
    return (status);
}

SO_PRIVATE SYSTEM_STATUS SysObjGetTypeNodeMemTag(   SYSTEMOBJECT_TYPE so_type,
                                                    SO_MEM_TAG *type_node_mem_tag,
                                                    bool *found)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;
    SO_MEM_TAG curr_type_node_tag = f_SO_TypeLinkHeadTag;
    SO_MEM_TAG next_type_node_tag = NULL;
    SO_TYPE_NODE *p_curr_type_node;

    *found = false;
    while ( (curr_type_node_tag != NULL) &&
            (status == SYSTEMOBJECT_STATUS_OK) &&
            (*found == false))
    {
        p_curr_type_node = SO_LOCK(curr_type_node_tag);
        if (p_curr_type_node != NULL)
        {
            if (p_curr_type_node->type == so_type)
            {
                *type_node_mem_tag = curr_type_node_tag;
                *found = true;
            }
            next_type_node_tag = p_curr_type_node->next_type_node_tag;
            SO_UNLOCK(curr_type_node_tag);
            curr_type_node_tag = next_type_node_tag;
        }
        else
        {
            status = SYSTEMOBJECT_STATUS_NOT_OK;
        }
    }
    return (status);
}

SO_PRIVATE SYSTEM_STATUS SysObjGetTypeNodeMemTagEx( SYSTEMOBJECT_TYPE so_type,
                                                    MEMMAN_API_MemoryPoolHandle *p_mempool,
                                                    SO_MEM_TAG *type_node_mem_tag,
                                                    bool *found )
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;
    SO_MEM_TAG curr_type_node_tag = f_SOC_TypeLinkHeadTag;
    MEMMAN_API_MemoryPoolHandle *p_curr_pool = f_SOC_MemPoolHandle;
    MEMMAN_API_MemoryPoolHandle *p_next_pool = NULL;
    SO_MEM_TAG next_type_node_tag = NULL;
    SO_TYPE_NODE *p_curr_type_node = NULL;

    *found = false;
    while ( (curr_type_node_tag != NULL) &&
            (status == SYSTEMOBJECT_STATUS_OK) &&
            (*found == false))
    {
        p_curr_type_node = SO_GENERIC_LOCK(p_curr_pool,curr_type_node_tag);
        if (p_curr_type_node != NULL)
        {
            if ((p_curr_type_node->type == so_type) && (p_mempool == p_curr_pool))
            {
                /* Check the matching type is from the same pool as the requested pool. This
                   ensures we can lock the type on the correct pool at object creation time */
                *type_node_mem_tag = curr_type_node_tag;
                *found = true;
            }
            next_type_node_tag = p_curr_type_node->next_type_node_tag;
            p_next_pool = p_curr_type_node->next_mempool;

            SO_GENERIC_UNLOCK(p_curr_pool,curr_type_node_tag);

            curr_type_node_tag = next_type_node_tag;
            p_curr_pool = p_next_pool;
        }
        else
        {
            status = SYSTEMOBJECT_STATUS_NOT_OK;
        }
    }
    return (status);
}

SO_PRIVATE SYSTEM_STATUS SysObjInitDiag(const DIAG_LOG_uiSegmentId_t * logging_id)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_FAILURE;

    if (DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
    {
        if (DIAG_LOG_RegisterTraceSegment("SOBJ",
                                          (uint32_t)strlen("SOBJ"),
                                          (DIAG_CMN_tRPCTable_t*)NULL,
                                          (DIAG_LOG_uiSegmentId_t*) logging_id) == DIAG_LOG_STATUS_SUCCESS)
        {
            if (DIAG_LOG_SetTraceSettings(*logging_id, (uint32_t)SO_TRACE_ALL) == DIAG_LOG_STATUS_SUCCESS)
            {
                status = DIAG_LOG_STATUS_SUCCESS;
            }
        }
    }

    return status;
}

/*===========================================================================*/
/**  @brief Allows clients within the system to register a type of system
  *         object.
  *
  *  @param[in]  sys_object_type The type number of the registered class.
  *  @param[in]  num_integers The number of properties of type uint32_t.
  *  @param[in]  num_strings The number of properties of type SYSTEMSTRING.
  *  @param[in]  num_languages The number of properties of type SYSTEMLANG.
  *  @param[in]  num_locators The number of properties of type SYSTEMLOCATOR.
  *  @param[in]  num_byte_arrays The number of Byte Arrays.
  *  @param[in]  *num_ba_elements The number of elements in each Byte Array.
  *  @param[in]  num_integer_arrays The number of Integer Arrays.
  *  @param[in]  *num_ia_elements The number of elements in each Integer Array.
  *
  *  @return #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @return #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @post If successful, a new system object type has been registered and
  *        may now be used in all other SYSTEMOBJECT calls.
  *
  *  @sa SYSTEMOBJECT_Create().
  *
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjRegisterType(SYSTEMOBJECT_TYPE sys_object_type,
                                        uint32_t num_integers,
                                        uint32_t num_strings,
                                        uint32_t num_languages,
                                        uint32_t num_locators,
                                        uint32_t num_byte_arrays,
                                        const uint32_t *num_ba_elements,
                                        uint32_t num_integer_arrays,
                                        const uint32_t *num_ia_elements,
                                        uint32_t num_blobs)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG new_type_node_tag  = NULL;
    SO_TYPE_NODE *p_new_type_node = NULL;
    uint32_t curr_prop_idx = 0U;
    uint32_t curr_prop_offset = 0U;
    uint32_t idx;
    bool found;

    /*
    * Make sure it this type hasn't been registered already
    */
    status = SysObjGetTypeNodeMemTag(sys_object_type, &new_type_node_tag, &found);
    if ((status == SYSTEMOBJECT_STATUS_OK) && (found == false))
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
        /*
        * Allocate enough space for the type node including arrays for the number of elements
        * in the byte arrays and integer arrays
        */
        new_type_node_tag = SO_MALLOC(  sizeof(SO_TYPE_NODE) +
                                        ((num_byte_arrays) * sizeof(uint32_t)) +
                                        ((num_integer_arrays) * sizeof(uint32_t)));
        if (new_type_node_tag != NULL)
        {
            p_new_type_node = (SO_TYPE_NODE*)SO_LOCK(new_type_node_tag);
            if (p_new_type_node != NULL)
            {
                p_new_type_node->type = sys_object_type;
                /* Integers */
                p_new_type_node->num_integers = num_integers;
                curr_prop_idx += num_integers;
                curr_prop_offset += num_integers * sizeof(uint32_t);
                curr_prop_offset = SO_ALI4( curr_prop_offset );
                /* Strings */
                p_new_type_node->strings_first_prop_index = curr_prop_idx;
                p_new_type_node->strings_start_offset = curr_prop_offset;
                p_new_type_node->num_strings = num_strings;
                curr_prop_idx += num_strings;
                curr_prop_offset += num_strings * sizeof(SYSTEMSTRING_Handle);
                curr_prop_offset = SO_ALI4( curr_prop_offset );
                /* Languages */
                p_new_type_node->languages_first_prop_index = curr_prop_idx;
                p_new_type_node->languages_start_offset = curr_prop_offset;
                p_new_type_node->num_languages = num_languages;
                curr_prop_idx += num_languages;
                curr_prop_offset += num_languages * sizeof(SYSTEMLANG_ISO639);
                curr_prop_offset = SO_ALI4( curr_prop_offset );
                /* Locators */
                p_new_type_node->locators_first_prop_index = curr_prop_idx;
                p_new_type_node->locators_start_offset = curr_prop_offset;
                p_new_type_node->num_locators = num_locators;
                curr_prop_idx += num_locators;
                curr_prop_offset += num_locators * sizeof(SYSTEMLOCATOR_Handle);
                curr_prop_offset = SO_ALI4( curr_prop_offset );
                /* Byte Arrays */
                p_new_type_node->byte_arrays_first_prop_index = curr_prop_idx;
                p_new_type_node->byte_arrays_start_offset = curr_prop_offset;
                p_new_type_node->num_byte_arrays = num_byte_arrays;
                curr_prop_idx += num_byte_arrays;
                for(idx = 0U; idx < num_byte_arrays; idx++)
                {
                    SO_NUM_BA_ELEMENTS(p_new_type_node)[ idx ] = num_ba_elements[ idx ];
                    curr_prop_offset += sizeof(uint32_t) + (num_ba_elements[ idx ] * sizeof(uint8_t));
                    curr_prop_offset = SO_ALI4( curr_prop_offset );
                }
                /* Integer Arrays */
                p_new_type_node->integer_arrays_first_prop_index = curr_prop_idx;
                p_new_type_node->integer_arrays_start_offset = curr_prop_offset;
                p_new_type_node->num_integer_arrays = num_integer_arrays;
                curr_prop_idx += num_integer_arrays;
                for(idx = 0U; idx < num_integer_arrays; idx++)
                {
                    SO_NUM_IA_ELEMENTS(p_new_type_node)[ idx ] = num_ia_elements[ idx ];
                    curr_prop_offset += sizeof(uint32_t) + (num_ia_elements[ idx ] * sizeof(uint32_t));
                    curr_prop_offset = SO_ALI4( curr_prop_offset );
                }

                /* Blobs */
                p_new_type_node->blob_arrays_first_prop_index = curr_prop_idx;
                p_new_type_node->num_blobs = num_blobs;
                p_new_type_node->total_num_properties = curr_prop_idx + num_blobs;
                p_new_type_node->prop_flags_start_offset = curr_prop_offset;
                curr_prop_offset += num_blobs * sizeof(uint32_t);

                p_new_type_node->total_data_size =  curr_prop_offset +
                    (SO_BITS2BYTES( p_new_type_node->total_num_properties ) * sizeof(uint8_t));
                /*
                * Insert into the linked list of types
                */
                p_new_type_node->next_type_node_tag = f_SO_TypeLinkHeadTag;
                p_new_type_node->mempool = f_SO_MemPoolHandle;
                p_new_type_node->next_mempool = f_SO_MemPoolHandle;
                f_SO_TypeLinkHeadTag = new_type_node_tag;
                SO_UNLOCK(new_type_node_tag);

                status = SYSTEMOBJECT_STATUS_OK;
            }
            else
            {
                /* Lock failed so free the memory */
                SO_FREE(new_type_node_tag);
            }
        }
#ifdef SYSTEMOBJECT_DEBUG
        else
        {
            SysObjDebug(__FILE__, __LINE__, true);
        }
#endif
    }
    return (status);
}

SO_PRIVATE SYSTEM_STATUS SysObjRegisterMSOs(void)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;

    status = SysObjRegisterType(SYSTEMOBJECT_TYPE_SCI,          /* sys_object_type */
                                SYSTEMOBJECT_SCI_NUM_INTEGERS,  /* num_integers */
                                0U,                              /* num_strings */
                                0U,                              /* num languages */
                                0U,                              /* num locators */
                                0U,                              /* num_byte_arrays */
                                NULL,                           /* num_ba_elements */
                                0U,                              /* num_integer_arrays */
                                NULL,                            /* num_ia_elements */
                                0U);                             /* num_blobs */

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_ESI,          /* sys_object_type */
                                    SYSTEMOBJECT_ESI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                            /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_DSI,          /* sys_object_type */
                                    SYSTEMOBJECT_DSI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_SSI,          /* sys_object_type */
                                    SYSTEMOBJECT_SSI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_STI,          /* sys_object_type */
                                    SYSTEMOBJECT_STI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    SYSTEMOBJECT_STI_NUM_LANGUAGES, /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ba_elements = SYSTEMOBJECT_DBI_BA_MAX_BYTES;

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_DBI,          /* sys_object_type */
                                    SYSTEMOBJECT_DBI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    SYSTEMOBJECT_DBI_NUM_BYTE_ARRAYS,/* num_byte_arrays */
                                    &num_ba_elements,               /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_SEI,          /* sys_object_type */
                                    SYSTEMOBJECT_SEI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    SYSTEMOBJECT_SEI_NUM_LOCATORS,  /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_SPI,          /* sys_object_type */
                                    SYSTEMOBJECT_SPI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_VSI,          /* sys_object_type */
                                    SYSTEMOBJECT_VSI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_ASI,          /* sys_object_type */
                                    SYSTEMOBJECT_ASI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ba_elements = SYSTEMOBJECT_CACI_BA_MAX_BYTES;

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CACI,         /* sys_object_type */
                                    SYSTEMOBJECT_CACI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    SYSTEMOBJECT_CACI_NUM_BYTE_ARRAYS, /* num_byte_arrays */
                                    &num_ba_elements,               /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CASI,         /* sys_object_type */
                                    SYSTEMOBJECT_CASI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_VRSI,         /* sys_object_type */
                                    SYSTEMOBJECT_VRSI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_ISO,          /* sys_object_type */
                                    SYSTEMOBJECT_ISO_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    SYSTEMOBJECT_ISO_NUM_LANGUAGES, /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CAEI,         /* sys_object_type */
                                    SYSTEMOBJECT_CAEI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CPI,          /* sys_object_type */
                                    SYSTEMOBJECT_CPI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ba_elements = SYSTEMOBJECT_CAMI_BA_MAX_BYTES;

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CAMI,         /* sys_object_type */
                                    SYSTEMOBJECT_CAMI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    SYSTEMOBJECT_CAMI_NUM_BYTE_ARRAYS, /* num_byte_arrays */
                                    &num_ba_elements,               /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CATI,         /* sys_object_type */
                                    0U,                              /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_NSI,          /* sys_object_type */
                                    SYSTEMOBJECT_NSI_NUM_INTEGERS,  /* num_integers */
                                    SYSTEMOBJECT_NSI_NUM_STRINGS,   /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_AVI,          /* sys_object_type */
                                    SYSTEMOBJECT_AVI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_EOCI,         /* sys_object_type */
                                    SYSTEMOBJECT_EOCI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_TTI,          /* sys_object_type */
                                    SYSTEMOBJECT_TTI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    SYSTEMOBJECT_TTI_NUM_LANGUAGES, /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CCI,          /* sys_object_type */
                                    SYSTEMOBJECT_CCI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_DVBCSI,       /* sys_object_type */
                                    SYSTEMOBJECT_DVBCSI_NUM_INTEGERS,  /* num_integers */
                                    SYSTEMOBJECT_DVBCSI_NUM_STRINGS,   /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ia_elements[2] = {SYSTEMOBJECT_CARI_IA_ADDITIONALTPIDS_MAX, SYSTEMOBJECT_CARI_IA_ADDITIONALTPIDS_MAX};

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CARI,          /* sys_object_type */
                                    SYSTEMOBJECT_CARI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                            /* num_ba_elements */
                                    SYSTEMOBJECT_CARI_NUM_INTEGER_ARRAYS, /* num_integer_arrays */
                                    &num_ia_elements[0],                     /* num_ia_elements */
                                    0U);                                  /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ia_elements = SYSTEMOBJECT_SFSI_IA_SYMBOL_RATES_MAX;

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_SFSI,         /* sys_object_type */
                                    SYSTEMOBJECT_SFSI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    SYSTEMOBJECT_SFSI_NUM_INTEGER_ARRAYS, /* num_integer_arrays */
                                    &num_ia_elements,                     /* num_ia_elements */
                                    0U);                                  /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_SDSI,          /* sys_object_type */
                                    SYSTEMOBJECT_SDSI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_S2DSI,        /* sys_object_type */
                                    SYSTEMOBJECT_S2DSI_NUM_INTEGERS,/* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ba_elements = SYSTEMOBJECT_CAVI_BA_MAX_BYTES;

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CAVI,         /* sys_object_type */
                                    0U,                              /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    SYSTEMOBJECT_CAVI_NUM_BYTE_ARRAYS, /* num_byte_arrays */
                                    &num_ba_elements,               /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CDSI,         /* sys_object_type */
                                    SYSTEMOBJECT_CDSI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ia_elements = SYSTEMOBJECT_CFSI_IA_SYMBOL_RATES_MAX;

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CFSI,         /* sys_object_type */
                                    SYSTEMOBJECT_CFSI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    SYSTEMOBJECT_CFSI_NUM_INTEGER_ARRAYS, /* num_integer_arrays */
                                    &num_ia_elements,                     /* num_ia_elements */
                                    0U);                                  /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_OTVCI,        /* sys_object_type */
                                    SYSTEMOBJECT_OTVCI_NUM_INTEGERS,/* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_STSI,         /* sys_object_type */
                                    SYSTEMOBJECT_STSI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_OTVCSI,        /* sys_object_type */
                                    SYSTEMOBJECT_OTVCSI_NUM_INTEGERS,/* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_MSSI,        /* sys_object_type */
                                    SYSTEMOBJECT_MSSI_NUM_INTEGERS,/* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_TTSI,        /* sys_object_type */
                                    SYSTEMOBJECT_TTSI_NUM_INTEGERS,/* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_TSI,          /* sys_object_type */
                                    SYSTEMOBJECT_TSI_NUM_INTEGERS,  /* num_integers */
                                    0U,                             /* num_strings */
                                    0U,                             /* num languages */
                                    0U,                             /* num locators */
                                    0U,                             /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CAPI,        /* sys_object_type */
                                    SYSTEMOBJECT_CAPI_NUM_INTEGERS,/* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    SYSTEMOBJECT_CAPI_NUM_BLOBS);    /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ba_elements = SYSTEMOBJECT_SAI_BA_MAX_BYTES;

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_SAI,         /* sys_object_type */
                                    SYSTEMOBJECT_SAI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    SYSTEMOBJECT_SAI_NUM_LOCATORS, /* num locators */
                                    SYSTEMOBJECT_SAI_NUM_BYTE_ARRAYS, /* num_byte_arrays */
                                    &num_ba_elements,               /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_ECI,          /* sys_object_type */
                                    SYSTEMOBJECT_ECI_NUM_INTEGERS,  /* num_integers */
                                    SYSTEMOBJECT_ECI_NUM_STRINGS,   /* num_strings */
                                    SYSTEMOBJECT_ECI_NUM_LANGUAGES, /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ia_elements = SYSTEMOBJECT_SCSI_IA_COMPONENT_IDS_MAX;

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_SCSI,        /* sys_object_type */
                                    SYSTEMOBJECT_SCSI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    SYSTEMOBJECT_SCSI_NUM_INTERGER_ARRAYS, /* num_integer_arrays */
                                    &num_ia_elements,                      /* num_ia_elements */
                                    0U);                                   /* num_blobs */

    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ia_elements = SYSTEMOBJECT_S2FSI_IA_SYMBOL_RATES_MAX;

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_S2FSI,         /* sys_object_type */
                                    SYSTEMOBJECT_S2FSI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    SYSTEMOBJECT_S2FSI_NUM_INTEGER_ARRAYS, /* num_integer_arrays */
                                    &num_ia_elements,                      /* num_ia_elements */
                                    0U);                                   /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_AVCI,        /* sys_object_type */
                                    SYSTEMOBJECT_AVCI_NUM_INTEGERS,/* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_DTTDSI,          /* sys_object_type */
                                    SYSTEMOBJECT_DTTDSI_NUM_INTEGERS,  /* num_integers */
                                    0U,                                /* num_strings */
                                    0U,                                /* num languages */
                                    0U,                                /* num locators */
                                    0U,                                /* num_byte_arrays */
                                    NULL,                              /* num_ba_elements */
                                    0U,                                /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ba_elements = SYSTEMOBJECT_MHCDBI_BA_MAX_BYTES;

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_MHCDBI,            /* sys_object_type */
                                    SYSTEMOBJECT_MHCDBI_NUM_INTEGERS,    /* num_integers */
                                    0U,                                  /* num_strings */
                                    0U,                                  /* num languages */
                                    0U,                                  /* num locators */
                                    SYSTEMOBJECT_MHCDBI_NUM_BYTE_ARRAYS, /* num_byte_arrays */
                                    &num_ba_elements,                    /* num_ba_elements */
                                    0U,                                  /* num_integer_arrays */
                                    NULL,                               /* num_ia_elements */
                                    0U);                               /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_MHCCI,          /* sys_object_type */
                                    SYSTEMOBJECT_MHCCI_NUM_INTEGERS,  /* num_integers */
                                    SYSTEMOBJECT_MHCCI_NUM_STRINGS,   /* num_strings */
                                    0U,                               /* num languages */
                                    0U,                               /* num locators */
                                    0U,                               /* num_byte_arrays */
                                    NULL,                             /* num_ba_elements */
                                    0U,                               /* num_integer_arrays */
                                    NULL,                           /* num_ia_elements */
                                    0U);                            /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ba_elements = SYSTEMOBJECT_MHCSI_BA_MAX_BYTES;

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_MHCSI,               /* sys_object_type */
                                    SYSTEMOBJECT_MHCSI_NUM_INTEGERS,       /* num_integers */
                                    SYSTEMOBJECT_MHCSI_NUM_STRINGS,        /* num_strings */
                                    0U,                                    /* num languages */
                                    0U,                                    /* num locators */
                                    SYSTEMOBJECT_MHCSI_NUM_BYTE_ARRAYS,    /* num_byte_arrays */
                                    &num_ba_elements,                       /* num_ba_elements */
                                    0U,                                    /* num_integer_arrays */
                                    NULL,                                 /* num_ia_elements */
                                    0U);                                 /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_DSCI,          /* sys_object_type */
                                    SYSTEMOBJECT_DSCI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                            /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ba_elements[3] = {SYSTEMOBJECT_DRMI_BA_DEVICE_ID_MAX_BYTES, SYSTEMOBJECT_DRMI_BA_EVENT_ID_MAX_BYTES, SYSTEMOBJECT_DRMI_BA_HFECM_MAX_BYTES};

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_DRMI,               /* sys_object_type */
                                    SYSTEMOBJECT_DRMI_NUM_INTEGERS,       /* num_integers */
                                    0U,                                   /* num_strings */
                                    0U,                                   /* num languages */
                                    0U,                                   /* num locators */
                                    SYSTEMOBJECT_DRMI_NUM_BYTE_ARRAYS,    /* num_byte_arrays */
                                    num_ba_elements,                      /* num_ba_elements */
                                    0U,                                   /* num_integer_arrays */
                                    NULL,                                 /* num_ia_elements */
                                    SYSTEMOBJECT_DRMI_NUM_BLOBS);          /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_DRMSI,          /* sys_object_type */
                                    SYSTEMOBJECT_DRMSI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                            /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    SYSTEMOBJECT_DRMSI_NUM_BLOBS);    /* num_blobs */
    }


    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_MESI,          /* sys_object_type */
                                    SYSTEMOBJECT_MESI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    SYSTEMOBJECT_MESI_NUM_LANGUAGES, /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                            /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_MSCI,          /* sys_object_type */
                                    SYSTEMOBJECT_MSCI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                            /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ba_elements[2] = {SYSTEMOBJECT_PSI_BA_MAX_BYTES, SYSTEMOBJECT_PSI_BA_MAX_BYTES};

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_PSI,           /* sys_object_type */
                                    0U,                              /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    SYSTEMOBJECT_PSI_NUM_BYTE_ARRAYS, /* num_byte_arrays */
                                    &num_ba_elements[0],               /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }


    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_SSO,         /* sys_object_type */
                                    0U,                              /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_PPI,          /* sys_object_type */
                                    SYSTEMOBJECT_PPI_NUM_INTEGERS,  /* num_integers */
                                    0U,                                /* num_strings */
                                    0U,                                /* num languages */
                                    0U,                                /* num locators */
                                    0U,                                /* num_byte_arrays */
                                    NULL,                              /* num_ba_elements */
                                    0U,                                /* num_integer_arrays */
                                    NULL,                              /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_MSTI,          /* sys_object_type */
                                    SYSTEMOBJECT_MSTI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    SYSTEMOBJECT_MSTI_NUM_LANGUAGES, /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                          /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }


    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_EAC3I,         /* sys_object_type */
                                    0U,                              /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                          /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ia_elements = SYSTEMOBJECT_PRMT_IA_PIDS_MAX;

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_PRMT,          /* sys_object_type */
                                    0U,                              /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    SYSTEMOBJECT_PRMT_NUM_INTEGER_ARRAYS, /* num_integer_arrays */
                                    &num_ia_elements,              /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }
    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_DTI,          /* sys_object_type */
                                    SYSTEMOBJECT_DTI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                             /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                          /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }
    
    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_KAI,          /* sys_object_type */
                                    SYSTEMOBJECT_KAI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                             /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                          /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }
    
    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_SMI,          /* sys_object_type */
                                    SYSTEMOBJECT_SMI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                             /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                          /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }
    

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_PCMI,         /* sys_object_type */
                                    SYSTEMOBJECT_PCMI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ba_elements[2U] = {SYSTEMOBJECT_ABRDSI_BA_MAX_BYTES,SYSTEMOBJECT_ABRDSI_BA_ASSET_ID_MAX_BYTES};

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_ABRDSI,         /* sys_object_type */
                                    0U,                              /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    SYSTEMOBJECT_ABRDSI_NUM_BYTE_ARRAYS, /* num_byte_arrays */
                                    num_ba_elements,               /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }
    
    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_RTI,               /* sys_object_type */
                                    SYSTEMOBJECT_RTI_NUM_INTEGERS,       /* num_integers */
                                    0U,                                   /* num_strings */
                                    0U,                                   /* num languages */
                                    0U,                                   /* num locators */
                                    0U,                                    /* num_byte_arrays */
                                    NULL,                                 /* num_ba_elements */
                                    0U,                                   /* num_integer_arrays */
                                    NULL,                                 /* num_ia_elements */
                                    0U);                                  /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_IPTVDSI,          /* sys_object_type */
                                    SYSTEMOBJECT_IPTVDSI_NUM_INTEGERS,  /* num_integers */
                                    SYSTEMOBJECT_IPTVDSI_NUM_STRINGS,   /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                           /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ba_elements[2U] = {SYSTEMOBJECT_EABR_BA_MAX_BYTES,SYSTEMOBJECT_EABR_BA_HFECM_MAX_BYTES};

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_EABR,          /* sys_object_type */
                                    SYSTEMOBJECT_EABR_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    SYSTEMOBJECT_EABR_NUM_BYTE_ARRAYS, /* num_byte_arrays */
                                    num_ba_elements,               /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    SYSTEMOBJECT_EABR_NUM_BLOBS);    /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ba_elements = SYSTEMOBJECT_CADI_BA_MAX_BYTES;

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CADI,          /* sys_object_type */
                                    SYSTEMOBJECT_CADI_NUM_INTEGERS,  /* num_integers */
                                    0U,                               /* num_strings */
                                    0U,                               /* num languages */
                                    0U,                               /* num locators */
                                    SYSTEMOBJECT_CADI_NUM_BYTE_ARRAYS, /* num_byte_arrays */
                                    &num_ba_elements,                   /* num_ba_elements */
                                    0U,                               /* num_integer_arrays */
                                    NULL,                             /* num_ia_elements */
                                    0U);                              /* num_blobs */
    }
    
    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        uint32_t num_ba_elements = SYSTEMOBJECT_DRMVI_BA_MAX_BYTES;

        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_DRMVI,         /* sys_object_type */
                                    0U,                              /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    SYSTEMOBJECT_DRMVI_NUM_BYTE_ARRAYS, /* num_byte_arrays */
                                    &num_ba_elements,               /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }


    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CLCI,             /* sys_object_type */
                                    SYSTEMOBJECT_CLCI_NUM_INTEGERS,     /* num_integers */
                                    0U,                                 /* num_strings */
                                    SYSTEMOBJECT_CLCI_NUM_LANGUAGES,    /* num languages */
                                    0U,                                 /* num locators */
                                    0U,                                 /* num_byte_arrays */
                                    NULL,                               /* num_ba_elements */
                                    0U,                                 /* num_integer_arrays */
                                    NULL,                               /* num_ia_elements */
                                    0U);                                /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CLCSI,         /* sys_object_type */
                                    SYSTEMOBJECT_CLCSI_NUM_INTEGERS, /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                            /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_BRI,               /* sys_object_type */
                                    SYSTEMOBJECT_BRI_NUM_INTEGERS,       /* num_integers */
                                    0U,                                   /* num_strings */
                                    0U,                                   /* num languages */
                                    0U,                                   /* num locators */
                                    0U,                                    /* num_byte_arrays */
                                    NULL,                                 /* num_ba_elements */
                                    0U,                                   /* num_integer_arrays */
                                    NULL,                                 /* num_ia_elements */
                                    0U);                                  /* num_blobs */
    }


    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_TXI,           /* sys_object_type */
                                    SYSTEMOBJECT_TXI_NUM_INTEGERS,   /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                            /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }
    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_UNTI,               /* sys_object_type */
                                    0U,                                   /* num_integers */
                                    0U,                                   /* num_strings */
                                    0U,                                   /* num languages */
                                    0U,                                   /* num locators */
                                    0U,                                   /* num_byte_arrays */
                                    NULL,                                 /* num_ba_elements */
                                    0U,                                   /* num_integer_arrays */
                                    NULL,                                 /* num_ia_elements */
                                    0U);                                  /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_UNTCI,              /* sys_object_type */
                                    0U,                                   /* num_integers */
                                    0U,                                   /* num_strings */
                                    0U,                                   /* num languages */
                                    0U,                                   /* num locators */
                                    0U,                                   /* num_byte_arrays */
                                    NULL,                                 /* num_ba_elements */
                                    0U,                                   /* num_integer_arrays */
                                    NULL,                                 /* num_ia_elements */
                                    0U);                                  /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_SSUL,               /* sys_object_type */
                                    SYSTEMOBJECT_SSUL_NUM_INTEGERS,       /* num_integers */
                                    0U,                                   /* num_strings */
                                    0U,                                   /* num languages */
                                    0U,                                   /* num locators */
                                    0U,                                   /* num_byte_arrays */
                                    NULL,                                 /* num_ba_elements */
                                    0U,                                   /* num_integer_arrays */
                                    NULL,                                 /* num_ia_elements */
                                    0U);                                  /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_SSUM,               /* sys_object_type */
                                    0U,                                   /* num_integers */
                                    SYSTEMOBJECT_SSUM_NUM_STRINGS,        /* num_strings */
                                    SYSTEMOBJECT_SSUM_NUM_LANGUAGES,      /* num languages */
                                    0U,                                   /* num locators */
                                    0U,                                   /* num_byte_arrays */
                                    NULL,                                 /* num_ba_elements */
                                    0U,                                   /* num_integer_arrays */
                                    NULL,                                 /* num_ia_elements */
                                    0U);                                  /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_UNTT,               /* sys_object_type */
                                    SYSTEMOBJECT_UNTT_NUM_INTEGERS,       /* num_integers */
                                    0U,                                   /* num_strings */
                                    0U,                                   /* num languages */
                                    0U,                                   /* num locators */
                                    0U,                                   /* num_byte_arrays */
                                    NULL,                                 /* num_ba_elements */
                                    0U,                                   /* num_integer_arrays */
                                    NULL,                                 /* num_ia_elements */
                                    SYSTEMOBJECT_UNTT_NUM_BLOBS);         /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CONTI,          /* sys_object_type */
                                    0U,                               /* num_integers */
                                    SYSTEMOBJECT_CONTI_NUM_STRINGS,   /* num_strings */
                                    0U,                               /* num languages */
                                    0U,                               /* num locators */
                                    0U,                               /* num_byte_arrays */
                                    NULL,                             /* num_ba_elements */
                                    0U,                               /* num_integer_arrays */
                                    NULL,                             /* num_ia_elements */
                                    0U);                              /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_CDS,              /* sys_object_type */
                                    SYSTEMOBJECT_CDS_NUM_INTEGERS,      /* num_integers */
                                    0U,                                 /* num_strings */
                                    0U,                                 /* num languages */
                                    0U,                                 /* num locators */
                                    0U,                                 /* num_byte_arrays */
                                    NULL,                               /* num_ba_elements */
                                    0U,                                 /* num_integer_arrays */
                                    NULL,                               /* num_ia_elements */
                                    0U);                                /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_DPLTI,             /* sys_object_type */
                                    SYSTEMOBJECT_DPLTI_NUM_INTEGERS,    /* num_integers */
                                    0U,                                 /* num_strings */
                                    0U,                                 /* num languages */
                                    0U,                                 /* num locators */
                                    0U,                                 /* num_byte_arrays */
                                    NULL,                               /* num_ba_elements */
                                    0U,                                 /* num_integer_arrays */
                                    NULL,                               /* num_ia_elements */
                                    0U);                                /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_DPLAI,             /* sys_object_type */
                                    SYSTEMOBJECT_DPLAI_NUM_INTEGERS,    /* num_integers */
                                    SYSTEMOBJECT_DPLAI_NUM_STRINGS,     /* num_strings */
                                    0U,                                 /* num languages */
                                    0U,                                 /* num locators */
                                    0U,                                 /* num_byte_arrays */
                                    NULL,                               /* num_ba_elements */
                                    0U,                                 /* num_integer_arrays */
                                    NULL,                               /* num_ia_elements */
                                    0U);                                /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_SDUI,             /* sys_object_type */
                                    SYSTEMOBJECT_SDUI_NUM_INTEGERS,     /* num_integers */
                                    0U,                                 /* num_strings */
                                    0U,                                 /* num languages */
                                    0U,                                 /* num locators */
                                    0U,                                 /* num_byte_arrays */
                                    NULL,                               /* num_ba_elements */
                                    0U,                                 /* num_integer_arrays */
                                    NULL,                               /* num_ia_elements */
                                    0U);                                /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_MSRI,          /* sys_object_type */
                                    SYSTEMOBJECT_MSRI_NUM_INTEGERS,  /* num_integers */
                                    0U,                              /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                            /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_MSAD,          /* sys_object_type */
                                    0U,                              /* num_integers */
                                    SYSTEMOBJECT_MSAD_NUM_STRINGS,   /* num_strings */
                                    0U,                              /* num languages */
                                    0U,                              /* num locators */
                                    0U,                              /* num_byte_arrays */
                                    NULL,                            /* num_ba_elements */
                                    0U,                              /* num_integer_arrays */
                                    NULL,                            /* num_ia_elements */
                                    0U);                             /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_UNTOUI,           /* sys_object_type */
                                    SYSTEMOBJECT_UNTOUI_NUM_INTEGERS,   /* num_integers */
                                    0U,                                 /* num_strings */
                                    0U,                                 /* num languages */
                                    0U,                                 /* num locators */
                                    0U,                                 /* num_byte_arrays */
                                    NULL,                               /* num_ba_elements */
                                    0U,                                 /* num_integer_arrays */
                                    NULL,                               /* num_ia_elements */
                                    0U);                                /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_UNTHWC,           /* sys_object_type */
                                    SYSTEMOBJECT_UNTHWC_NUM_INTEGERS,   /* num_integers */
                                    0U,                                 /* num_strings */
                                    0U,                                 /* num languages */
                                    0U,                                 /* num locators */
                                    0U,                                 /* num_byte_arrays */
                                    NULL,                               /* num_ba_elements */
                                    0U,                                 /* num_integer_arrays */
                                    NULL,                               /* num_ia_elements */
                                    0U);                                /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_UNTSWC,           /* sys_object_type */
                                    SYSTEMOBJECT_UNTSWC_NUM_INTEGERS,   /* num_integers */
                                    0U,                                 /* num_strings */
                                    0U,                                 /* num languages */
                                    0U,                                 /* num locators */
                                    0U,                                 /* num_byte_arrays */
                                    NULL,                               /* num_ba_elements */
                                    0U,                                 /* num_integer_arrays */
                                    NULL,                               /* num_ia_elements */
                                    0U);                                /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_ABRI,             /* sys_object_type */
                                    SYSTEMOBJECT_ABRI_NUM_INTEGERS,     /* num_integers */
                                    0U,                                 /* num_strings */
                                    0U,                                 /* num languages */
                                    0U,                                 /* num locators */
                                    0U,                                 /* num_byte_arrays */
                                    NULL,                               /* num_ba_elements */
                                    0U,                                 /* num_integer_arrays */
                                    NULL,                               /* num_ia_elements */
                                    0U);                                /* num_blobs */
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        status = SysObjRegisterType(SYSTEMOBJECT_TYPE_DPLSI,            /* sys_object_type */
                                    SYSTEMOBJECT_DPLSI_NUM_INTEGERS,    /* num_integers */
                                    0U,                                 /* num_strings */
                                    0U,                                 /* num languages */
                                    0U,                                 /* num locators */
                                    0U,                                 /* num_byte_arrays */
                                    NULL,                               /* num_ba_elements */
                                    0U,                                 /* num_integer_arrays */
                                    NULL,                               /* num_ia_elements */
                                    0U);                                /* num_blobs */
    }

    return (status);
}

SO_PRIVATE SYSTEM_STATUS SysObjDestroyRegisteredTypes(void)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;

    SO_MEM_TAG curr_type_node_tag = f_SO_TypeLinkHeadTag;
    SO_MEM_TAG next_type_node_tag = NULL;
    SO_TYPE_NODE *p_curr_type_node;

    while ((curr_type_node_tag != NULL) && (status == SYSTEMOBJECT_STATUS_OK))
    {
        p_curr_type_node = SO_LOCK(curr_type_node_tag);
        if (p_curr_type_node != NULL)
        {
            next_type_node_tag = p_curr_type_node->next_type_node_tag;
            SO_UNLOCK(curr_type_node_tag);
            SO_FREE(curr_type_node_tag);
            curr_type_node_tag = next_type_node_tag;
        }
        else
        {
            status = SYSTEMOBJECT_STATUS_NOT_OK;
        }
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        f_SO_TypeLinkHeadTag = NULL;

#ifdef SYSTEMOBJECT_DEBUG
        f_SO_objectHeadTag = NULL;
#endif
    }

    return (status);
}

SO_PRIVATE SYSTEM_STATUS SysObjDestroyRegisteredTypesEx(void)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;

    SO_MEM_TAG curr_type_node_tag = f_SOC_TypeLinkHeadTag;
    SO_MEM_TAG next_type_node_tag = NULL;
    MEMMAN_API_MemoryPoolHandle  *mempool = f_SOC_MemPoolHandle;
    MEMMAN_API_MemoryPoolHandle  *next_mempool = NULL;
    SO_TYPE_NODE *p_curr_type_node;

    while ((curr_type_node_tag != NULL) && (status == SYSTEMOBJECT_STATUS_OK))
    {
        p_curr_type_node = SO_GENERIC_LOCK(mempool,curr_type_node_tag);
        if (p_curr_type_node != NULL)
        {
            if ( p_curr_type_node->int_defintion != NULL )
            {
                /* Free up the allocation memory */
                (void)SYSTEMOBJECT_ClientPool_FreeStaticP(mempool,p_curr_type_node->int_defintion);
            }
            if ( p_curr_type_node->int_array_defintion != NULL )
            {
                /* Free up the allocation memory */
                (void)SYSTEMOBJECT_ClientPool_FreeStaticP(mempool,p_curr_type_node->int_array_defintion);
            }

            next_type_node_tag = p_curr_type_node->next_type_node_tag;
            next_mempool = p_curr_type_node->next_mempool;
            SO_GENERIC_UNLOCK(mempool,curr_type_node_tag);
            SO_GENERIC_FREE(mempool,curr_type_node_tag);
            curr_type_node_tag = next_type_node_tag;
            mempool = next_mempool;
        }
        else
        {
            status = SYSTEMOBJECT_STATUS_NOT_OK;
        }
    }

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        f_SOC_TypeLinkHeadTag = NULL;
        f_SOC_MemPoolHandle = NULL;

    }

    return (status);
}



SO_PRIVATE SYSTEM_STATUS SysObjInitOther(void)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SysObjInitOther");


        /* Initialise the Memory Management Pool */
    if (MEMMAN_API_Init() == MEMMAN_API_STATUS_OK)
    {

      if (SYSTEMUTIL_THR_Init() == SYSTEMUTIL_STATUS_OK)
      {
            if(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_CreateMemoryPool(&f_SO_MemPoolHandle,
                                                     SYSTEMOBJECT_CFG_FILE,
                                                     SYSTEMOBJECT_POOL_PREFIX,
                                                     true)))
            {
                f_SO_MemAllocator = MEMMAN_API_CreateAllocatorP(f_SO_MemPoolHandle,
                                                                sizeof(MEMMAN_API_Handle),    /* Don't need user data in elements, just the handle */
                                                                128U,                         /* 128 seems like a good number to start with */
                                                                4U);                          /* Grow by 4 elements at a time if we need to */
                if (f_SO_MemAllocator == NULL)
                {
                    status = SYSTEMOBJECT_STATUS_NOT_OK;
                    DIAG_LOG_ERROR(f_SO_DiagSegId, ("Failed to create allocator"));
                }
                if(status == SYSTEMOBJECT_STATUS_OK)
                {
                    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(&g_SYSTEMOBJECT_ctxContext,
                                                          SYSTEMOBJECT_SystemUtil_AllocStaticP,
                                                          SYSTEMOBJECT_SystemUtil_FreeStaticP,
                                                          SYSTEMOBJECT_SystemUtil_PrintMsg,
                                                          SYSTEMOBJECT_SystemUtil_PrintError))
                    {
                        DIAG_LOG_ERROR(f_SO_DiagSegId, ("Failed to create CTX context!"));
                        status = SYSTEMOBJECT_STATUS_NOT_OK;
                    }
                    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Init())
                    {
                        DIAG_LOG_ERROR(f_SO_DiagSegId, ("Failed to initialise SYSTEMUTIL_HDL API!"));
                        status = SYSTEMOBJECT_STATUS_NOT_OK;
                    }
                    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_CreateClient(&g_SYSTEMOBJECT_client_id,g_SYSTEMOBJECT_ctxContext))
                    {
                        DIAG_LOG_ERROR(f_SO_DiagSegId, ("Failed to create SYSTEMUTIL_HDL_Client!"));
                        status = SYSTEMOBJECT_STATUS_NOT_OK;
                    }
                    else
                    {
                        status = SYSTEMOBJECT_STATUS_OK;
                    }

                }
            }
            else
            {
                DIAG_LOG_ERROR(f_SO_DiagSegId, ("Failed to create SYSTEMUTIL_THR_CreateMemoryPool!"));
                status = SYSTEMOBJECT_STATUS_NOT_OK;
            }
        }
        else
        {
            status = SYSTEMOBJECT_STATUS_NOT_OK;
            DIAG_LOG_ERROR(f_SO_DiagSegId, ("Failed to init SYSTEMUTIL_THREAD"));
        }
    }

    else
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
        DIAG_LOG_ERROR(f_SO_DiagSegId, ("Failed to init MEMMAN"));
    }
    /* Initialise the system libraries */
    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
        DIAG_LOG_ERROR(f_SO_DiagSegId, ("SYSTEMSTRING_Init() failed"));
    }
    if (SYSTEMLOCATOR_Init() != SYSTEMLOCATOR_STATUS_OK)
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
        DIAG_LOG_ERROR(f_SO_DiagSegId, ("SYSTEMLOCATOR_Init() failed"));
    }
    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        /* Register the Media Status / Selection Objects */
        if (SysObjRegisterMSOs() != SYSTEMOBJECT_STATUS_OK)
        {
            status = SYSTEMOBJECT_STATUS_NOT_OK;
            DIAG_LOG_ERROR(f_SO_DiagSegId, ("Failed to register MSO's"));
        }
    }
    return status;
}

/*===========================================================================*/
/**  @brief Allows clients within the system to register a type of system
  *         object.
  *
  *  This variant allows the SYSTEMOBJECT to be created in the memory pool
  *  defined by @a mempool and the integer, string and array elements to be
  *  defined in the more efficient manner.
  *
  *  @param[in]  sys_object_type              The type number of the registered class.
  *  @param[in]  mempool                      The memory pool in which this system object should be created in.
  *  @param[in]  num_integers                 The number of properties of type uint32_t.
  *  @param[in]  p_integer_definitions        The definition of the integers types.
  *  @param[in]  num_strings                  The number of properties of type SYSTEMSTRING.
  *  @param[in]  p_string_definitions         The definition of the string types.
  *  @param[in]  num_languages                The number of properties of type SYSTEMLANG.
  *  @param[in]  num_locators                 The number of properties of type SYSTEMLOCATOR.
  *  @param[in]  num_byte_arrays              The number of Byte Arrays.
  *  @param[in]  *num_ba_elements             The number of elements in each Byte Array.
  *  @param[in]  num_integer_arrays           The number of Integer Arrays.
  *  @param[in]  p_integer_arrays_definitions The definition of the integer array types.
  *  @param[in]  *num_ia_elements             The number of elements in each Integer Array.
  *  @param[in]  num_blobs                    The number of BLOBs.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @post If successful, a new system object type has been registered and
  *        may now be used in all other SYSTEMOBJECT calls.
  *
  *  @sa SYSTEMOBJECT_Create().
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjRegisterTypeEx (SYSTEMOBJECT_TYPE sys_object_type,
                                               MEMMAN_API_MemoryPoolHandle *mempool,
                                               uint32_t                    num_integers,
                                               const uint8_t               *int_defintion,
                                               uint32_t                    integer_size,
                                               uint32_t                    num_strings,
                                               uint32_t                    num_languages,
                                               uint32_t                    num_locators,
                                               uint32_t                    num_byte_arrays,
                                               const uint32_t              *num_ba_elements,
                                               uint32_t                    num_integer_arrays,
                                               const uint8_t             *int_array_defintion,
                                               uint32_t                  integer_array_size,
                                               const uint32_t            *num_ia_elements,
                                               uint32_t                   num_blobs)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG new_type_node_tag  = NULL;
    SO_TYPE_NODE *p_new_type_node = NULL;
    uint32_t curr_prop_idx = 0U;
    uint32_t curr_prop_offset = 0U;
    uint32_t idx;
    bool found;

    /*
    * Make sure if this type hasn't been registered already
    */
    status = SysObjGetTypeNodeMemTagEx(sys_object_type, mempool, &new_type_node_tag, &found);

    if ((status == SYSTEMOBJECT_STATUS_OK) && (found == false))
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
        /*
        * Allocate enough space for the type node including arrays for the number of elements
        * in the byte arrays and integer arrays
        */

        new_type_node_tag = SO_GENERIC_MALLOC(  mempool, sizeof(SO_TYPE_NODE) +
                                        ((num_byte_arrays) * sizeof(uint32_t)) +
                                        ((num_integer_arrays) * sizeof(uint32_t)));

        if (new_type_node_tag != NULL)
        {
            p_new_type_node = (SO_TYPE_NODE*)SO_GENERIC_LOCK(mempool,new_type_node_tag);

            if (p_new_type_node != NULL)
            {
                p_new_type_node->type = sys_object_type;

                /* Integers */
                p_new_type_node->int_defintion = (uint8_t *)int_defintion;
                p_new_type_node->num_integers = num_integers;
                curr_prop_idx += num_integers;
                curr_prop_offset += integer_size;
                curr_prop_offset = SO_ALI4( curr_prop_offset );

                /* Strings */
                p_new_type_node->strings_first_prop_index = curr_prop_idx;
                p_new_type_node->strings_start_offset = curr_prop_offset;
                p_new_type_node->num_strings = num_strings;
                curr_prop_idx += num_strings;
                curr_prop_offset += num_strings * sizeof(SYSTEMSTRING_Handle);
                curr_prop_offset = SO_ALI4( curr_prop_offset );

                /* Languages */
                p_new_type_node->languages_first_prop_index = curr_prop_idx;
                p_new_type_node->languages_start_offset = curr_prop_offset;
                p_new_type_node->num_languages = num_languages;
                curr_prop_idx += num_languages;
                curr_prop_offset += num_languages * sizeof(SYSTEMLANG_ISO639);
                curr_prop_offset = SO_ALI4( curr_prop_offset );

                /* Locators */
                p_new_type_node->locators_first_prop_index = curr_prop_idx;
                p_new_type_node->locators_start_offset = curr_prop_offset;
                p_new_type_node->num_locators = num_locators;
                curr_prop_idx += num_locators;
                curr_prop_offset += num_locators * sizeof(SYSTEMLOCATOR_Handle);
                curr_prop_offset = SO_ALI4( curr_prop_offset );

                /* Byte Arrays */
                p_new_type_node->byte_arrays_first_prop_index = curr_prop_idx;
                p_new_type_node->byte_arrays_start_offset = curr_prop_offset;
                p_new_type_node->num_byte_arrays = num_byte_arrays;
                curr_prop_idx += num_byte_arrays;
                for(idx = 0U; idx < num_byte_arrays; idx++)
                {
                    SO_NUM_BA_ELEMENTS(p_new_type_node)[ idx ] = num_ba_elements[ idx ];
                    curr_prop_offset += sizeof(uint32_t) + (num_ba_elements[ idx ] * sizeof(uint8_t));
                    curr_prop_offset = SO_ALI4( curr_prop_offset );
                }

                /* Integer Arrays */
                p_new_type_node->integer_arrays_first_prop_index = curr_prop_idx;
                p_new_type_node->integer_arrays_start_offset = curr_prop_offset;
                p_new_type_node->num_integer_arrays = num_integer_arrays;
                curr_prop_idx += num_integer_arrays;
                if((int_array_defintion!=NULL) && (num_ia_elements!= NULL))
                {
                    p_new_type_node->int_array_defintion = (uint8_t *)int_array_defintion;
                    for(idx = 0U; idx < num_integer_arrays; idx++)
                    {
                        SO_NUM_IA_ELEMENTS(p_new_type_node)[ idx ] = num_ia_elements[ idx ];
                        /* based on the array defintion we can fetch the size of the each element inside the array */
                        curr_prop_offset += sizeof(uint32_t) + (num_ia_elements[ idx ] * int_array_defintion[ idx ]);
                        curr_prop_offset = SO_ALI4( curr_prop_offset );
                    }
                }

                /* Blobs */
                p_new_type_node->blob_arrays_first_prop_index = curr_prop_idx;
                p_new_type_node->num_blobs = num_blobs;
                p_new_type_node->total_num_properties = curr_prop_idx + num_blobs;
                p_new_type_node->prop_flags_start_offset = curr_prop_offset;
                curr_prop_offset += num_blobs * sizeof(uint32_t);

                p_new_type_node->total_data_size =  curr_prop_offset +
                    (SO_BITS2BYTES( p_new_type_node->total_num_properties ) * sizeof(uint8_t));

                /*
                * Insert into the linked list of types
                */

                p_new_type_node->next_type_node_tag = f_SOC_TypeLinkHeadTag;
                f_SOC_TypeLinkHeadTag = new_type_node_tag;
                p_new_type_node->mempool = mempool;
                p_new_type_node->next_mempool = f_SOC_MemPoolHandle;
                f_SOC_MemPoolHandle = mempool;

                SO_GENERIC_UNLOCK(mempool,new_type_node_tag);
                status = SYSTEMOBJECT_STATUS_OK;


            }
            else
            {
                /* Lock failed so free the memory */
                SO_GENERIC_FREE(mempool,new_type_node_tag);
            }
        }
#ifdef SYSTEMOBJECT_DEBUG
        else
        {
            SysObjDebug(__FILE__, __LINE__,true);
        }
#endif
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Internal Termninate functions
  *
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjTerm(void)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;
    uint32_t poolsize = 0U;
    uint32_t poolfree = 0U;

    DIAG_DECLARE_FUNCTION("SysObjTerm");

    if (SysObjDestroyRegisteredTypes() != SYSTEMOBJECT_STATUS_OK)
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
        DIAG_LOG_ERROR(f_SO_DiagSegId, ("SysObjDestroyRegisteredTypes() failed"));
    }
    if (SysObjDestroyRegisteredTypesEx() != SYSTEMOBJECT_STATUS_OK)
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
        DIAG_LOG_ERROR(f_SO_DiagSegId, ("SysObjDestroyRegisteredTypesEx() failed"));
    }
    if (SYSTEMLOCATOR_Term() != SYSTEMLOCATOR_STATUS_OK)
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
        DIAG_LOG_ERROR(f_SO_DiagSegId, ("SYSTEMLOCATOR_Term() failed"));
    }
    if (SYSTEMSTRING_Term() != SYSTEMSTRING_STATUS_OK)
    {
        status = SYSTEMOBJECT_STATUS_NOT_OK;
        DIAG_LOG_ERROR(f_SO_DiagSegId, ("SYSTEMSTRING_Term() failed"));
    }
    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_DestroyClient(g_SYSTEMOBJECT_client_id))
    {
       DIAG_LOG_ERROR(f_SO_DiagSegId, ("Failed to destroy SYSTEMUTIL_HDL client"));
    }
    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Term())
    {
       DIAG_LOG_ERROR(f_SO_DiagSegId, ("Failed to terminate SYSTEMUTIL_HDL"));
    }
    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextDestroy(g_SYSTEMOBJECT_ctxContext))
    {
       DIAG_LOG_ERROR(f_SO_DiagSegId, ("Failed to destroy SYSTEMUTIL context"));
    }
    if (MEMMAN_API_DestroyAllocatorP(   f_SO_MemPoolHandle,
                                        f_SO_MemAllocator) != MEMMAN_API_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_SO_DiagSegId, ("MEMMAN_API_DestroyAllocatorP() failed"));
        status = SYSTEMOBJECT_STATUS_NOT_OK;
    }
    poolsize = MEMMAN_API_GetMemorySizeP(f_SO_MemPoolHandle, MEMMAN_API_MemInfoPoolTotalSize);
    poolfree = MEMMAN_API_GetMemorySizeP(f_SO_MemPoolHandle, MEMMAN_API_MemInfoPoolFreeSize);
    if (poolfree != poolsize)
    {
        DIAG_LOG_WARN(f_SO_DiagSegId, ("Memory pool is not empty on Terminate(free:%d poolsize:%d)",poolfree,poolsize));
    }
    if (MEMMAN_API_MemoryPoolDestroyP(f_SO_MemPoolHandle) != MEMMAN_API_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_SO_DiagSegId, ("Failed to destroy memory pool"));
        status = SYSTEMOBJECT_STATUS_NOT_OK;
    }
    if (MEMMAN_API_Term() != MEMMAN_API_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_SO_DiagSegId, ("MEMMAN_API_Term() failed"));
        status = SYSTEMOBJECT_STATUS_NOT_OK;
    }
    return (status);
}

#ifdef SYSTEMOBJECT_DEBUG
SO_PRIVATE void SysObjDebug(const char *file, int32_t line, bool test_dump)
{
    SO_MEM_TAG p_rover = f_SO_objectHeadTag;
    SO_MEM_TAG old_rover = NULL;
    SO_TYPE_NODE *p_type_node= NULL;
    SO_NODE *p_curr_node = NULL;
    uint32_t total_mem_used = 0;

    DIAG_DECLARE_FUNCTION("SysObjDebug");

    /* Below piece of code is used for Debug logs, supporting the options dump once and
    dump full.DUMP ONCE being enabled only for Create,Addchild functions
    Ex:if create fails twice, then dump once will execute and set the flag */
    if ((false == test_dump) ||
        ((true == test_dump) && (false == f_SO_DumpedOnce)))
    {
        if (true == test_dump)
        {
            f_SO_DumpedOnce = true;
        }

        DIAG_LOG_ERROR(f_SO_DiagSegId, ("Dump of SO's (%s:%d)",file,line));

        while(p_rover!=NULL)
        {
            p_curr_node = SO_LOCK(p_rover);
            if (p_curr_node != NULL)
            {
                p_type_node = SO_LOCK(p_curr_node->type_node_tag);

                if(p_type_node != NULL )
                {
                    DIAG_LOG_ERROR(f_SO_DiagSegId, ("0x%08x T:%2d C:%2d P:%2d S:%d", p_curr_node,
                                                  p_type_node->type, p_curr_node->ref_count,p_curr_node->num_parents,p_type_node->total_data_size+sizeof(SO_NODE)));
                    total_mem_used+=p_type_node->total_data_size+sizeof(SO_NODE);
                    old_rover = p_rover;

                    p_rover = p_curr_node->next;

                    SO_UNLOCK(p_curr_node->type_node_tag);
                }
            }
            if (old_rover != NULL)
            {
                SO_UNLOCK(old_rover);
            }
        }

        DIAG_LOG_ERROR(f_SO_DiagSegId, ("Total 'object' memory used = %d",total_mem_used));
        DIAG_LOG_ERROR(f_SO_DiagSegId, ("Total memory used for child links %d",f_SO_RunningChildObjectCount));
        DIAG_LOG_ERROR(f_SO_DiagSegId, ("Memman reports %d bytes of %d used",MEMMAN_API_GetMemorySizeP(f_SO_MemPoolHandle, MEMMAN_API_MemInfoPoolTotalSize)-MEMMAN_API_GetMemorySizeP(f_SO_MemPoolHandle, MEMMAN_API_MemInfoPoolFreeSize),MEMMAN_API_GetMemorySizeP(f_SO_MemPoolHandle, MEMMAN_API_MemInfoPoolTotalSize)));
        DIAG_LOG_ERROR(f_SO_DiagSegId, ("Dump of SO's complete"));
    }
}
#endif

/*===========================================================================*/
/**  @brief Function only to be used for testing
  *
  *  Gives the reference count of a systemobject. This function is only intended
  *  to be used by the test suite.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_TEST_GetRefCount(SYSTEMOBJECT_HANDLE sys_object_handle, uint32_t * ref_count)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    void *storedhandle_object = NULL;
    SO_GENERIC *generic_tag = NULL;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&storedhandle_object))
        {
            generic_tag = (SO_GENERIC*)storedhandle_object;
            node_tag = generic_tag->new_node_tag;

            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag) == true)
            {
                node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,node_tag);

                /* If locked OK and still has outstanding references */
                if (node != NULL)
                {
                    *ref_count = node->ref_count;
                    status = SYSTEMOBJECT_STATUS_OK;
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                }
            }
        }
        SysObjSemRelease();
    }

    return (status);
}

/*===========================================================================*/
/**  @brief Function only to be used for testing
  *
  *  Gives the parent count of a systemobject. This function is only intended
  *  to be used by the test suite.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_TEST_GetParentCount(SYSTEMOBJECT_HANDLE sys_object_handle, uint32_t * parent_count)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    SO_MEM_TAG node_tag = NULL;
    SO_NODE *node = NULL;
    void *storedhandle_object = NULL;
    SO_GENERIC *generic_tag = NULL;
    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(sys_object_handle,&storedhandle_object))
        {
            generic_tag = (SO_GENERIC*)storedhandle_object;
            node_tag = generic_tag->new_node_tag;

            if (SO_GENERIC_HANDLE_IS_VALID(generic_tag->MemPoolHandle,node_tag) == true)
            {
                node = (SO_NODE*)SO_LOCK(node_tag);

                /* If locked OK and still has outstanding references */
                if (node != NULL)
                {
                    *parent_count = node->num_parents;
                    status = SYSTEMOBJECT_STATUS_OK;
                    SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,node_tag);
                }
            }
        }
        SysObjSemRelease();
    }

    return (status);
}

#ifdef SYSTEMOBJECT_TESTS
void Call_Thread_Safe(bool Th_Val)
{
	 Thread_Safe = Th_Val;
	 return;
}
#endif


#ifdef SYSTEMOBJECT_DEBUG
SYSTEM_STATUS SYSTEMOBJECT_Create_DEBUG(SYSTEMOBJECT_TYPE sys_object_type,
                                        SYSTEMOBJECT_HANDLE *sys_object_handle,
                                        const char *file,
                                        int32_t line)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMOBJECT_Create_DEBUG");

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        SysObjSemRelease();
        DIAG_LOG_FN_ENTRY(f_SO_DiagSegId);
        DIAG_LOG_PARAMS(f_SO_DiagSegId, ("type:0x%x handle:0x%x, file:%s line:%i",
                        sys_object_type,
                        sys_object_handle,
                        file,
                        line));

        status = SYSTEMOBJECT_Create(sys_object_type, sys_object_handle);

        if (status == SYSTEMOBJECT_STATUS_OK)
        {
            DIAG_LOG_INFO(f_SO_DiagSegId, ("returned handle:0x%x", *sys_object_handle));
            if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
            {
                void *handle_object = NULL;

                if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(*sys_object_handle,&handle_object))
                {
                    SO_GENERIC *generic_tag = NULL;
                    SO_MEM_TAG new_node_tag = NULL;
                    SO_NODE *node = NULL;

                    generic_tag = (SO_GENERIC*)handle_object;
                    new_node_tag = generic_tag->new_node_tag;

                    node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,new_node_tag);
                    if (node != NULL)
                    {
                        DIAG_LOG_WARN(f_SO_DiagSegId, ("C  > %#010x %#010x/%#010x (%s:%d)", *sys_object_handle, (uint32_t)generic_tag, (uint32_t)new_node_tag, file, line));
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,new_node_tag);
                    }
                }

                SysObjSemRelease();
            }

        }
        DIAG_LOG_FN_EXIT(f_SO_DiagSegId, status);
    }
    return(status);
}

SYSTEM_STATUS SYSTEMOBJECT_CreateEx_DEBUG(SYSTEMOBJECT_TYPE sys_object_type,
                                          MEMMAN_API_MemoryPoolHandle  *mempool,
                                          SYSTEMOBJECT_HANDLE *sys_object_handle,
                                          const char *file,
                                          int32_t line)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMOBJECT_CreateEx_DEBUG");

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        SysObjSemRelease();
        DIAG_LOG_FN_ENTRY(f_SO_DiagSegId);
        DIAG_LOG_PARAMS(f_SO_DiagSegId, ("type:0x%x handle:0x%x, file:%s line:%i",
                        sys_object_type,
                        sys_object_handle,
                        file,
                        line));

        status = SYSTEMOBJECT_CreateEx(sys_object_type, mempool, sys_object_handle);

        if (status == SYSTEMOBJECT_STATUS_OK)
        {
            DIAG_LOG_INFO(f_SO_DiagSegId, ("returned handle:0x%x", *sys_object_handle));
            DIAG_LOG_WARN(f_SO_DiagSegId, ("CE > %#010x (%s:%d)", *sys_object_handle, file, line));
        }
        DIAG_LOG_FN_EXIT(f_SO_DiagSegId, status);
    }
    return(status);
}


SYSTEM_STATUS SYSTEMOBJECT_Delete_DEBUG(SYSTEMOBJECT_HANDLE sys_object_handle,
                                        const char *file,
                                        int32_t line)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint32_t ref_count;
    DIAG_DECLARE_FUNCTION("SYSTEMOBJECT_Delete_DEBUG");

    status = SYSTEMOBJECT_TEST_GetRefCount(sys_object_handle, &ref_count);
    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        SysObjSemRelease();
        DIAG_LOG_FN_ENTRY(f_SO_DiagSegId);
        DIAG_LOG_PARAMS(f_SO_DiagSegId, ("handle:0x%x, file:%s line:%i",
                        sys_object_handle,
                        file,
                        line));
        DIAG_LOG_INFO(f_SO_DiagSegId, ("ref count:0x%x", ref_count));
        DIAG_LOG_WARN(f_SO_DiagSegId, ("D  < %#010x (%s:%d)", sys_object_handle, file, line));
        status = SYSTEMOBJECT_Delete(sys_object_handle);

        DIAG_LOG_FN_EXIT(f_SO_DiagSegId, status);
    }
    return (status);
}

SYSTEM_STATUS SYSTEMOBJECT_DumpObjects_DEBUG(const char *file,
                                             int32_t line)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        status = SYSTEMOBJECT_STATUS_OK;
        SysObjDebug(file,line,false);
        SysObjSemRelease();
    }

    return (status);
}

SYSTEM_STATUS SYSTEMOBJECT_Clone_DEBUG(SYSTEMOBJECT_HANDLE sys_object_handle,
                                       SYSTEMOBJECT_HANDLE *new_sys_object_handle,
                                       const char* file,
                                       int32_t line)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint32_t ref_count;
    DIAG_DECLARE_FUNCTION("SYSTEMOBJECT_Clone_DEBUG");

    status = SYSTEMOBJECT_TEST_GetRefCount(sys_object_handle, &ref_count);
    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        SysObjSemRelease();
        DIAG_LOG_FN_ENTRY(f_SO_DiagSegId);
        DIAG_LOG_PARAMS(f_SO_DiagSegId, ("handle:0x%x, clone:0x%x file:%s line:%i",
                        sys_object_handle,
                        new_sys_object_handle,
                        file,
                        line));

        status = SYSTEMOBJECT_Clone(sys_object_handle, new_sys_object_handle);

        DIAG_LOG_INFO(f_SO_DiagSegId, ("ref count:0x%x", ref_count));
        if (status == SYSTEMOBJECT_STATUS_OK)
        {
            DIAG_LOG_INFO(f_SO_DiagSegId, ("returned clone:0x%x", *new_sys_object_handle));
            DIAG_LOG_WARN(f_SO_DiagSegId, ("c  > %#010x < %#010x (%s:%d)", *new_sys_object_handle, sys_object_handle, file, line));
        }
        DIAG_LOG_FN_EXIT(f_SO_DiagSegId, status);
    }
    return (status);
}

SYSTEM_STATUS SYSTEMOBJECT_AddChild_DEBUG(SYSTEMOBJECT_HANDLE parent_sys_object_handle,
                                          SYSTEMOBJECT_HANDLE child_sys_object_handle,
                                          const char *file,
                                          int32_t line)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMOBJECT_AddChild_DEBUG");

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        SysObjSemRelease();
        DIAG_LOG_FN_ENTRY(f_SO_DiagSegId);
        DIAG_LOG_PARAMS(f_SO_DiagSegId, ("parent_handle:0x%x, child_handle:0x%x file:%s line:%i",
                        parent_sys_object_handle,
                        child_sys_object_handle,
                        file,
                        line));
        DIAG_LOG_WARN(f_SO_DiagSegId, ("AC > p %#010x c %#010x (%s:%d)", parent_sys_object_handle, child_sys_object_handle, file, line));

        status = SYSTEMOBJECT_AddChild(parent_sys_object_handle, child_sys_object_handle);

        DIAG_LOG_FN_EXIT(f_SO_DiagSegId, status);
    }
    return (status);
}


SYSTEM_STATUS SYSTEMOBJECT_DeleteChild_DEBUG(SYSTEMOBJECT_HANDLE parent_sys_object_handle,
                                          SYSTEMOBJECT_HANDLE child_sys_object_handle,
                                          const char *file,
                                          int32_t line)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint32_t ref_count;
    DIAG_DECLARE_FUNCTION("SYSTEMOBJECT_DeleteChild_DEBUG");

    status = SYSTEMOBJECT_TEST_GetRefCount(child_sys_object_handle, &ref_count);
    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        SysObjSemRelease();
        DIAG_LOG_FN_ENTRY(f_SO_DiagSegId);
        DIAG_LOG_PARAMS(f_SO_DiagSegId, ("parent_handle:0x%x, child_handle:0x%x file:%s line:%i",
                        parent_sys_object_handle,
                        child_sys_object_handle,
                        file,
                        line));
        DIAG_LOG_INFO(f_SO_DiagSegId, ("ref count:0x%x", ref_count));
        DIAG_LOG_WARN(f_SO_DiagSegId, ("DC < p %#010x c %#010x (%s:%d)", parent_sys_object_handle, child_sys_object_handle, file, line));

        status = SYSTEMOBJECT_DeleteChild(parent_sys_object_handle, child_sys_object_handle);

        DIAG_LOG_FN_EXIT(f_SO_DiagSegId, status);
    }
    return (status);
}


SYSTEM_STATUS SYSTEMOBJECT_Serialise_DEBUG(SYSTEMOBJECT_HANDLE sys_object_handle,
                                           uint8_t* sys_object_buffer,
                                           uint32_t* size,
                                           const char* file,
                                           int32_t line)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMOBJECT_Serialise_DEBUG");

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        SysObjSemRelease();
        DIAG_LOG_FN_ENTRY(f_SO_DiagSegId);
        DIAG_LOG_PARAMS(f_SO_DiagSegId, ("handle:0x%x, buffer:0x%x buf_size:0x%x file:%s line:%i",
                        sys_object_handle,
                        sys_object_buffer,
                        *size,
                        file,
                        line));

        status = SYSTEMOBJECT_Serialise(sys_object_handle, sys_object_buffer, size);

        if (status == SYSTEMOBJECT_STATUS_OK)
        {
            DIAG_LOG_INFO(f_SO_DiagSegId, ("returned buf_size:0x%x", *size));
        }
        DIAG_LOG_FN_EXIT(f_SO_DiagSegId, status);
    }
    return (status);
}

SYSTEM_STATUS SYSTEMOBJECT_Deserialise_DEBUG(uint8_t* sys_object_buffer,
                                             SYSTEMOBJECT_HANDLE *sys_object_handle,
                                             uint32_t *size,
                                             const char *file,
                                             int32_t line)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMOBJECT_Deserialise_DEBUG");

    if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
    {
        SysObjSemRelease();
        DIAG_LOG_FN_ENTRY(f_SO_DiagSegId);

        status = SYSTEMOBJECT_Deserialise(sys_object_buffer, sys_object_handle, size);

        DIAG_LOG_PARAMS(f_SO_DiagSegId, ("buffer:0x%x handle:0x%x buf_size:0x%x file:%s line:%i",
                        sys_object_buffer,
                        sys_object_handle,
                        *size,
                        file,
                        line));


        if (status == SYSTEMOBJECT_STATUS_OK)
        {
            DIAG_LOG_INFO(f_SO_DiagSegId, ("returned buf_size:0x%x", *size));
            if (SysObjSemWait() == SYSTEMOBJECT_STATUS_OK)
            {
                void *handle_object = NULL;

                if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_GetObject(*sys_object_handle,&handle_object))
                {
                    SO_GENERIC *generic_tag = NULL;
                    SO_MEM_TAG new_node_tag = NULL;
                    SO_NODE *node = NULL;

                    generic_tag = (SO_GENERIC*)handle_object;
                    new_node_tag = generic_tag->new_node_tag;

                    node = (SO_NODE*)SO_GENERIC_LOCK(generic_tag->MemPoolHandle,new_node_tag);
                    if (node != NULL)
                    {
                        DIAG_LOG_WARN(f_SO_DiagSegId, ("d  > %#010x %#010x/%#010x (%s:%d)", *sys_object_handle, (uint32_t)generic_tag, (uint32_t)new_node_tag, file, line));
                        SO_GENERIC_UNLOCK(generic_tag->MemPoolHandle,new_node_tag);
                    }
                }

                SysObjSemRelease();
            }
        }
        DIAG_LOG_FN_EXIT(f_SO_DiagSegId, status);
    }
    return (status);
}
#endif

/*===========================================================================*/
/**  @brief A generic function to get an integer property from an object.
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - Property id of requested uint32_t, used as index
  *                           into the array
  *  @param[out] prop_value - Returned property value
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjGenericGetIntEx(const SO_NODE *node,
                                         const SO_TYPE_NODE *type_node,
                                         uint32_t prop_idx,
                                         uint32_t *prop_value, MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint8_t  element_size;
    uint8_t  *element_addr;
    uint32_t l_index;
    uint32_t location = 0U;

    /* Check if property id is valid */
    status = SysObjGenericCheckIntId(node, prop_idx, mempool);

    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        /* Only allow data to be read if it hhas been written */
        /* Index may be used as the bit for the property_set_flags */
        if (SO_FLAG_IS_SET(SO_FLAGS(node, type_node), prop_idx))
        {
            *prop_value = 0U;

            for ( l_index = 0U; l_index < prop_idx; ++l_index )
            {
                location += type_node->int_defintion[l_index];
            }

            element_addr = (((uint8_t*)SO_OBJECT_DATA(node))+ location );
            element_size = type_node->int_defintion[l_index];

            if ( element_size == 1U )
            {
                /* bytes starts after the object header */
                *prop_value = (uint32_t)( (uint32_t)element_addr[0] & 0xFFU );
            }
            else if ( element_size == 2U )
            {
                /* short int starts after the object header */
                *prop_value = (uint32_t)((((uint32_t)element_addr[0])<<8U)|((uint32_t)element_addr[1]&0xFFU));
            }
            else if ( element_size == 4U )
            {
                /* int starts after the object header and store MSB(first)----LSB(last) */
                *prop_value = (uint32_t)((((uint32_t)element_addr[0])<<24U)
                                |(((uint32_t)element_addr[1])<<16U)
                                |(((uint32_t)element_addr[2])<<8U)
                                |((uint32_t)element_addr[3]&0xFFU));
            }
            else
            {
                status = SYSTEMOBJECT_STATUS_NOT_OK;
            }


        }
        else
        {
            *prop_value = 0U;
            status = SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET;
        }
    }

    return (status);
}


/*===========================================================================*/
/**  @brief A generic function to set an integer property from an object.
  *
  *  @param[in] node - Object node pointer
  *  @param[in] property_id - Property id to set, used as index
  *                           into the array
  *  @param[out] prop_value - Property value to set
  *
  *  @return Returns #SYSTEMOBJECT_STATUS_OK if successful,
  *          #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjGenericSetIntEx(SO_NODE *node,
                                         const SO_TYPE_NODE *type_node,
                                         uint32_t prop_idx,
                                         uint32_t prop_value, MEMMAN_API_MemoryPoolHandle  *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint8_t  element_size;
    uint8_t  *element_addr;
    uint32_t l_index;
    uint32_t location = 0U;


    /* Check if property idx is valid */
    status = SysObjGenericCheckIntId(node, prop_idx, mempool);


    if (status == SYSTEMOBJECT_STATUS_OK)
    {
        for ( l_index = 0U; l_index < prop_idx; ++l_index )
        {
            location += type_node->int_defintion[l_index];
        }

        element_addr = (((uint8_t*)SO_OBJECT_DATA(node))+ location );
        element_size = type_node->int_defintion[l_index];

        if ( element_size == SYSTEMOBJECT_BYTE_SIZE)
        {
            /* bytes starts after the object header */
            element_addr[0] = (uint8_t)( prop_value & 0xFFU );
        }
        else if ( element_size == SYSTEMOBJECT_SHORT_SIZE )
        {
            /* short int starts after the object header */
            element_addr[0] = (uint8_t)( ( prop_value >> 8U ) & 0xFFU );
            element_addr[1] = (uint8_t)( prop_value & 0xFFU );

        }
        else if ( element_size == SYSTEMOBJECT_INT_SIZE )
        {
            /* int starts after the object header and store MSB(first)----LSB(last) */
            element_addr[0] = (uint8_t)( ( prop_value >> 24U ) & 0xFFU );
            element_addr[1] = (uint8_t)( ( prop_value >> 16U ) & 0xFFU );
            element_addr[2] = (uint8_t)( ( prop_value >> 8U ) & 0xFFU );
            element_addr[3] = (uint8_t)( prop_value & 0xFFU );
        }
        else
        {
            status = SYSTEMOBJECT_STATUS_NOT_OK;
        }

        /* Set the flag to say the property has been set */
        /* Index may be used as the bit for the property_set_flags */
        SO_SET_FLAG(SO_FLAGS(node, type_node), prop_idx);
    }

    return (status);
}


/*===========================================================================*/
/**  @brief Allows clients within the system to de-register all types associated with a specific
  *         memory pool.
  *
  *  This function de-registers all system object types registered using SYSTEMOBJECT_RegisterTypeEx()
  *  for a specific memory pool.
  *
  *  @param[in] mempool The memory pool in which the system object types to be de-registered are stored.{HANDLE}
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @pre All objects created from types registered with this memory pool must have been deleted before this method is called.
  *
  *  @sa SYSTEMOBJECT_RegisterTypeEx().
  */
/*===========================================================================*/
SO_PRIVATE SYSTEM_STATUS SysObjDeregisterAllTypesEx(MEMMAN_API_MemoryPoolHandle *mempool)
{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;

    SO_MEM_TAG prev_type_node_tag = NULL;
    SO_MEM_TAG curr_type_node_tag = f_SOC_TypeLinkHeadTag;
    SO_MEM_TAG next_type_node_tag = NULL;

    SO_TYPE_NODE *p_curr_type_node = NULL;
    SO_TYPE_NODE *p_prev_type_node = NULL;

    MEMMAN_API_MemoryPoolHandle  *prev_mempool = NULL;
    MEMMAN_API_MemoryPoolHandle  *curr_mempool = f_SOC_MemPoolHandle;
    MEMMAN_API_MemoryPoolHandle  *next_mempool = NULL;

    /* Loop around linked list of registered types, removing those that match the supplied mempool */
    while ((curr_type_node_tag != NULL) && (status == SYSTEMOBJECT_STATUS_OK))
    {
        p_curr_type_node = SO_GENERIC_LOCK(curr_mempool,curr_type_node_tag);

        if (p_curr_type_node != NULL)
        {
            next_type_node_tag = p_curr_type_node->next_type_node_tag;
            next_mempool       = p_curr_type_node->next_mempool;

            if (curr_mempool == mempool)
            {
                /* This type needs to be removed, so free this object */
                if (p_curr_type_node->int_defintion != NULL)
                {
                    (void)SYSTEMOBJECT_ClientPool_FreeStaticP(mempool,p_curr_type_node->int_defintion);
                }
                if (p_curr_type_node->int_array_defintion != NULL)
                {
                    (void)SYSTEMOBJECT_ClientPool_FreeStaticP(mempool,p_curr_type_node->int_array_defintion);
                }

                /* Update the previous object in the linked list */
                if (prev_type_node_tag != NULL)
                {
                    p_prev_type_node = SO_GENERIC_LOCK(prev_mempool,prev_type_node_tag);

                    if (p_prev_type_node != NULL)
                    {
                        p_prev_type_node->next_type_node_tag = next_type_node_tag;
                        p_prev_type_node->next_mempool = next_mempool;
                        SO_GENERIC_UNLOCK(prev_mempool,prev_type_node_tag);
                    }
                    else
                    {
                        status = SYSTEMOBJECT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    f_SOC_TypeLinkHeadTag = next_type_node_tag;
                    f_SOC_MemPoolHandle = next_mempool;
                }

                SO_GENERIC_UNLOCK(mempool,curr_type_node_tag);
                SO_GENERIC_FREE(mempool,curr_type_node_tag);
            }
            else
            {
                SO_GENERIC_UNLOCK(curr_mempool,curr_type_node_tag);
                prev_type_node_tag = curr_type_node_tag;
                prev_mempool = curr_mempool;
            }

            /* Update the current type node and current mempool */
            curr_type_node_tag = next_type_node_tag;
            curr_mempool = next_mempool;
        }
        else
        {
            status = SYSTEMOBJECT_STATUS_NOT_OK;
        }
    }

    return (status);
}

