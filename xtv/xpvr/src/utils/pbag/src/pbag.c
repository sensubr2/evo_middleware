/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Parameter Bag (Pbag) Library implementation file

  ===========================================================================
  \File       : pbag.c
  \Created    : May 12, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \Implementation Notes
		The Pbag Main Library Implementation is divided into three logical sections:
				1. Public Functions
				2. "Protected" Functions
				3. Private Functions

		1. Public Functions
				Public functions are exported to XTV Services. They are intended
				for use in system management (i.e. startup/shutdown). Examples:
				Pbag_Init() and Pbag_Term(). Public functions assume a legal state
				of the Pbag system before entry, and must assure a legal state upon
				exit. Exception: fatal Pbag Library errors.

				Public Functions must check for Pbag Library initialization or Fatal
				error before carrying out any functions. Exception: Pbag_Init, which
				performs initialization.

				In addition, Calling Requirements are specified in the header comments
				with each Public Function. If these requirements are met, the function
				should behave as described. If not, the results are (often) undefined.

		2. "Protected" Functions
				Protected functions are declared in "pbag_extensions.h" and intended
				exclusively for use by Pbag Library Extensions (for example, Play Pbags).
				Protected functions must check the validity of all parameters before
				processing, perform locking of the Pbag Module and insure a legal state
				of the Pbag Library before exiting, even in the case of Library Extension
				errors. Exception: fatal Pbag Library errors.

				Protected Functions must check for Pbag Library initialization or fatal
				error state before carrying out any functions.

				In addition, Calling Requirements are specified in the header comments
				with each Protected Function. If these requirements are met, the function
				should behave as described. If not, the results are (often) undefined.

		3. Private Functions
				Private Functions are "statically" declared and accessible only from
				within the module file (i.e. called from Public or Protected functions).
				These functions are written with the following critical assumptions,
				which must be assured by the caller:

					1. All input parameter values are valid and refer to valid entities.
						(For example, passing a PBag Handle to a private function
						requires that first the PBag Handle be fully validated.)

					2. All output parameters (i.e. pointers) are not NULL.

					3. Any required Pbag Module locking has been done.

				In addition, Calling Requirements are specified in the header comments
				with each Private Function. If these requirements are met, the function
				should behave as described. If not, the results are (often) undefined.
				
				Private functions need not ensure a legal state of the Pbag system
				before exiting, even when there is no error.

				Exception: Private functions which themselves validate their inputs
				(e.g. isValidHandle) do not assume validity, but rather check validity.

				"SHOULD" features
					In the comment headers of the private functions, a comment using the
					word "SHOULD" indicates a usage requirement that is	checked in debug
					builds only. In production builds, the condition is	handled in a
					reasonable way to avoid complete system failure whenever possible.
					(Example: decrementReferenceCount which SHOULD be called only when
					the reference count of a Pbag is nonzero).

\VDD Notes
	Version Date        Author		Description/CQs, etc...
	1.00	12/05/2007	MPfeffer	First version
	1.02    08/06/2007	MPfeffer	Added Polymorphic Pbag support (use of PBAG_TAG_ALL)
	1.03    11/06/2007	MPfeffer	XMACROS used for "pbag_registry.h" to remove dependency between
									"pbag_tags.h" and "pbag_registry.h"
	1.03.1  14/06/2007	MPfeffer	Minor change in XDEBUG statements.


 \*****************************************************************************/
#include "pvr_common.h"
#include "xinfo.h"
#include "ctlg.h"
#include "pvr.h"
#include "pbag.h"
#include "pbag_extension.h"
#include "pvr_utils.h"
#include "xutils.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PBAG", PVR)

typedef XULONG PBAG_HANDLE_ID;

/*-------------------------------------------------------------------------------*/
/* constants */
#define PBAG_HANDLE_ID_ILLEGAL  ((PBAG_HANDLE_ID) 0)
#define PBAG_ID_ILLEGAL			((PBAG_ID) 0)

#define MAX_PBAG_HANDLES		100

PRVFUNC PBAG_HANDLE genHandle(unsigned int handle_index, PBAG_TAG tag, PBAG_HANDLE_ID handle_id);
PRVFUNC PBAG_HANDLE_ID nextHandleId(void);
PRVFUNC XBOOL isValidHandle(PBAG_HANDLE handle);

PRVFUNC PBAG_ID nextPbagId(void);

PRVFUNC void setHandleId(unsigned int handle_index, PBAG_HANDLE_ID handle_id);
PRVFUNC void setHandleTag(unsigned int handle_index, PBAG_TAG tag);
PRVFUNC void setHandlePbagPtr(unsigned int handle_index, void *pPbag);

PRVFUNC PBAG_HANDLE_ID getHandleId(PBAG_HANDLE handle);
PRVFUNC PBAG_HANDLE_ID getHandleIdByIndex(unsigned int handle_index);
PRVFUNC PBAG_TAG getHandleTag(PBAG_HANDLE handle);
PRVFUNC PBAG_TAG getHandleTagByIndex(unsigned int handle_index);
PRVFUNC void *getHandlePbagPtr(PBAG_HANDLE handle);
PRVFUNC void *getHandlePbagPtrByIndex(unsigned int handle_index);

PRVFUNC unsigned int getEmbeddedHandleIndex(PBAG_HANDLE handle);
PRVFUNC PBAG_TAG getEmbeddedHandleTag(PBAG_HANDLE handle);
PRVFUNC PBAG_HANDLE_ID getEmbeddedHandleId(PBAG_HANDLE handle);

PRVFUNC XBOOL isValidHandleId(PBAG_HANDLE_ID handle_id);
PRVFUNC XBOOL isValidHandleIndex(unsigned int handle_index);
PRVFUNC XBOOL isValidTag(PBAG_TAG tag);

PRVFUNC unsigned int locateFreeHandleStore(void);
PRVFUNC void *locateFreePbag(PBAG_TAG tag);

PRVFUNC PBAG_HANDLE createNewHandle(PBAG_TAG tag, void *pPbag);
PRVFUNC void allocateHandleByIndex(unsigned int handle_index);
PRVFUNC void deallocateHandle(PBAG_HANDLE handle);
PRVFUNC void deallocateHandleByIndex(unsigned int handle_index);
PRVFUNC void allocatePbag(void *pPbag);
PRVFUNC void deallocatePbag(void *pPbag);

PRVFUNC XBOOL callPbagConstructor(PBAG_TAG tag, void *pPbag);
PRVFUNC XBOOL callPbagCopyConstructor(PBAG_TAG tag, void *pPbag, void *pSourcePbag);
PRVFUNC void callPbagDestructor(PBAG_TAG tag);

PRVFUNC void initPbagHeader(void *pPbag, unsigned int ref_count);

PRVFUNC PBAG_HANDLE addHandleToPbag(PBAG_HANDLE handle);
PRVFUNC XSTATUS createNewHandleAndPbag(PBAG_TAG tag, PBAG_HANDLE *pNewHandle);
PRVFUNC XSTATUS createNewHandleAndCopyPbag(PBAG_HANDLE source_handle, PBAG_HANDLE *pNewHandle );
PRVFUNC void disassociateHandleFromPbag (unsigned int handle_index);

PRVFUNC XBOOL constructPbag(PBAG_TAG tag, void *pNewPbag);
PRVFUNC XBOOL copyPbag(PBAG_TAG tag, void *pNewPbag, void *pFromPbag);

PRVFUNC void setPbagId(void *pPbag, PBAG_ID pbag_id);

PRVFUNC XBOOL isHandleFree(unsigned int handle_index);
PRVFUNC XBOOL isPbagFree(void *pPbag);

PRVFUNC void initReferenceCount(void *pPbag, unsigned int ref_count);
PRVFUNC void incrementReferenceCount(void *pPbag);
PRVFUNC void decrementReferenceCount(void *pPbag);
PRVFUNC XBOOL hasZeroReferences(void *pPbag);

PRVFUNC PBAG_HEADER *getPbagHeaderPtrFromPbagPtr(void *pPbag);
PRVFUNC PBAG_HEADER *getPbagHeaderPtrByHandle(PBAG_HANDLE handle);

PRVFUNC unsigned int getRegistryIndex(PBAG_TAG tag);

PRVFUNC XSTATUS PbagModuleLock(void);
PRVFUNC XSTATUS PbagModuleUnlock(void);

/*****************************************************************************/

/* Pbag Handle Field Definitions */

/***************************************************
 * Pbag Handle Fields: 
 *		index - array index in Pbag Handle Array
 *		tag   - PBAG type tag stored in the Pbag Handle array entry
 *      id	  - Id stored in the Pbag Handle array entry

 * These defines divide up the (32-bit) PBag handle.
 * |---index---|---tag---|---handle_id---|
 */

#define PBAG_HANDLE_INDEX_SHIFT		24
#define PBAG_HANDLE_INDEX_BITCOUNT  8
#define PBAG_HANDLE_INDEX_BITMASK	bitmask(PBAG_HANDLE_INDEX_BITCOUNT)
#define PBAG_HANDLE_INDEX_MAX		((unsigned int)(PBAG_HANDLE_INDEX_BITMASK))

/* Check that there are enough INDEX bits reserved to hold the array index value. */
STATIC_ASSERT ( MAX_PBAG_HANDLES <= PBAG_HANDLE_INDEX_MAX, CHECK_HANDLE_INDEX_BITCOUNT )

/* Check that the INDEX bits do not overrun the 32-bit storage limit */
STATIC_ASSERT( (PBAG_HANDLE_INDEX_SHIFT + PBAG_HANDLE_INDEX_BITCOUNT) <= 32,
				CHECK_PBAG_HANDLE_INDEX_RANGE )


#define PBAG_HANDLE_TAG_SHIFT		20
#define PBAG_HANDLE_TAG_BITCOUNT	4
#define PBAG_HANDLE_TAG_BITMASK		bitmask(PBAG_HANDLE_TAG_BITCOUNT)
#define PBAG_HANDLE_TAG_MAX			((PBAG_TAG)(PBAG_HANDLE_TAG_BITMASK))

/* Check that there are enough TAG bits reserved */
/* to hold all type tag values from PBAG_TAGS.H. */
STATIC_ASSERT ( (PBAG_TAG_LAST-1) <= PBAG_HANDLE_TAG_MAX, 
				CHECK_PBAG_HANDLE_TAG_BITCOUNT )

/* Check that the TAG field does not overrun the INDEX field, above. */
STATIC_ASSERT( (PBAG_HANDLE_TAG_SHIFT + PBAG_HANDLE_TAG_BITCOUNT) <= PBAG_HANDLE_INDEX_SHIFT,
				CHECK_PBAG_HANDLE_TAG_RANGE )

#define PBAG_HANDLE_ID_SHIFT		0
#define PBAG_HANDLE_ID_BITCOUNT		20
#define PBAG_HANDLE_ID_BITMASK		bitmask(PBAG_HANDLE_ID_BITCOUNT)
#define PBAG_HANDLE_ID_MAX			((PBAG_HANDLE_ID)(PBAG_HANDLE_ID_BITMASK))

/* Check that the ID field does not overrun the TAG field, above. */
STATIC_ASSERT( (PBAG_HANDLE_ID_SHIFT + PBAG_HANDLE_ID_BITCOUNT) <= PBAG_HANDLE_TAG_SHIFT,
				CHECK_PBAG_ID_RANGE )

/* Maximum value for a PBAG ID (stored in the PBAG header) */
#define PBAG_ID_MAX	((PBAG_ID) bitmask(32))

/*-------------------------------------------------------------------------------*/

/* Types */

/* Handle data */
typedef struct {
	PBAG_TAG			  tag;					/* Tag indicating which type of bag */
	void *				  data;					/* Pointer to the start of bag storage */
	unsigned int		  size;					/* Size of each bag */
	unsigned int		  count;				/* Number of bags that fit in the bag storage */
	PBAG_CONSTRUCTOR	  constructor;			/* Function to call to initialize new bag */
	PBAG_COPY_CONSTRUCTOR copy_constructor;		/* Function to call to copy bag contents to another bag */
	PBAG_DESTRUCTOR		  destructor;			/* Function to call to destroy bag contents. */
} PBAG_REGISTRY_ENTRY;

typedef struct {
	PBAG_HANDLE_ID	handle_id;
	PBAG_TAG		tag;
	void *			pPbag;
} PBAG_HANDLE_STORE;

/*-------------------------------------------------------------------------------*/
/* Variables */

/*
 * The "pbag_registry.h" file, which is just a list, is used to build different data structures,
 * for the Pbag Library.  Each use of this file must, therefore, define the framework of the data
 * to be created at compile time from that list. In the code which follows an "array of structs of
 * type PBAG_REGISTRY_ENTRY" (see above) is built. So PBAG_REGISTRY_HEADER, PBAG_REGISTRY_ITEM, and
 * PBAG_REGISTRY_FOOTER (used in "pbag_registry.h" describe the structure of a static array of 
 * PBAG_REGISTRY_ENTRY's. Then the array is then defined and initialized by including the data needed
 * for the array from "pbag_registry.h".  This scheme, known in the C Programming world as the "X Macro
 * technique," is used to enable Extension writers to supply * the needed information in only one place,
 * even thought parts of the information are needed, in different ways, in different parts of the Pbag
 * Library. See Also "pbag_tags.h". For reference: Google: X Macro Technique C, which describes this
 * established pattern of preprocessor use.
 */

#define PBAG_REGISTRY_NEED_INCLUDES

#define PBAG_REGISTRY_HEADER \
	static PBAG_REGISTRY_ENTRY PbagRegistry[] = {

#define PBAG_REGISTRY_ITEM(tag,data,size,count,constructor,copyconstructor,destructor) \
			{tag, data, size, count, constructor, copyconstructor, destructor},

#define PBAG_REGISTRY_FOOTER \
			{PBAG_TAG_UNDEF, 0, 0, 0, XNULL, XNULL, XNULL} \
	};

#include "pbag_registry.h"

#define PBAG_REGISTRY_SIZE (sizeof(PbagRegistry)/sizeof(PBAG_REGISTRY_ENTRY) - 1 )

static PBAG_HANDLE_STORE Pbag_Handle_Store[MAX_PBAG_HANDLES];

typedef enum {
	PBAG_LIBRARY_STATE_UNINITIALIZED,
	PBAG_LIBRARY_STATE_RUNNING,
	PBAG_LIBRARY_STATE_TERMINATED,
	PBAG_LIBRARY_STATE_FATAL
} PBAG_LIBRARY_STATE;

static PBAG_LIBRARY_STATE PbagLibraryState = PBAG_LIBRARY_STATE_UNINITIALIZED;

/* Required for Macro REMOVE_UNUSED_FUNCTION_WARNING, above. */
DEFINE_UNUSED_FUNCTION_VARIABLE_NAME;

/*-------------------------------------------------------------------------------*/
/* Function Prototypes */

/* Function Bodies */
/*-------------------------------------------------------------------------------*/

/*-------------------------------------------------------------------------------*/
/*								Public Functions								 */
/*-------------------------------------------------------------------------------*/
PUBFUNC XSTATUS Pbag_Init(void)
{
	XDEBUG_DEFINE_FUNC("Pbag_Init")
	XSTATUS stat = X_OK;
	XSTATUS lock_stat;

	XDEBUG_LOW_REPORT_0(0u,"Started.\n");

	/* Lock module. */
	lock_stat = PbagModuleLock();
	stat = lock_stat;

	/* Check lock. */
	if (lock_stat != X_OK) {
		PbagLibraryState = PBAG_LIBRARY_STATE_FATAL;
	}

	/* Peform API function. */
	if (stat == X_OK) {

		if (PbagLibraryState != PBAG_LIBRARY_STATE_RUNNING) {

			unsigned int handle_index;
			unsigned int registry_index;

			char *  	 PbagAddress;		/* Char * needed for use with += pointer arithmetic */
			char *		 LastPbagAddress;
		
			/* Initialize the pbag handles */
			for (handle_index = 0; handle_index < MAX_PBAG_HANDLES; handle_index++)
			{
				Pbag_Handle_Store[handle_index].handle_id = PBAG_HANDLE_ID_ILLEGAL;
			}

			/* Initialize the Pbag data storage for each tag in the registry. */
			for (registry_index = 0; registry_index < PBAG_REGISTRY_SIZE; registry_index++)
			{
/*				XDEBUG_HIGH_REPORT_4(0u,"Initializing. index=%d tag=%d, bagsize=%u, bagcount=%u",
					registry_index,
					PbagRegistry[registry_index].tag,
					PbagRegistry[registry_index].size,
					PbagRegistry[registry_index].count);
*/
				PbagAddress = (char *) PbagRegistry[registry_index].data;

				LastPbagAddress =
					PbagAddress + 
					PbagRegistry[registry_index].size * (PbagRegistry[registry_index].count-1);

				/* Initialize each bag's header to a clear and unused state. */
				for (; PbagAddress <= LastPbagAddress; PbagAddress += PbagRegistry[registry_index].size)
				{
					/* Mark the Pbag as unused. */
					setPbagId(PbagAddress, PBAG_ID_ILLEGAL);
				}
			}
			PbagLibraryState = PBAG_LIBRARY_STATE_RUNNING;
		}

		/* Verify library state. */
		if (PbagLibraryState != PBAG_LIBRARY_STATE_RUNNING)
		{
			PbagLibraryState = PBAG_LIBRARY_STATE_FATAL;
			stat = X_ERROR;
		}
	}

	/* Release lock. */
	if (lock_stat == X_OK)
	{
		lock_stat = PbagModuleUnlock();
		if (stat == X_OK)
			stat = lock_stat;
	}

	XDEBUG_LOW_REPORT_3(0u,"Initialization completed. registry size=%d, library state=%d, stat =%d",
		PBAG_REGISTRY_SIZE, PbagLibraryState, stat);

	return stat;
}

/*-------------------------------------------------------------------------------*/

PUBFUNC XSTATUS Pbag_Term(void)
{
	XDEBUG_DEFINE_FUNC("Pbag_Term")
	XSTATUS stat = X_OK;
	XSTATUS lock_stat;

	XDEBUG_LOW_REPORT_1(0u,"Terminating. Handle store size=%d", MAX_PBAG_HANDLES);

	/* Lock module. */
	lock_stat = PbagModuleLock();
	stat = lock_stat;

	/* Check lock. */
	if (lock_stat != X_OK) {
		PbagLibraryState = PBAG_LIBRARY_STATE_FATAL;
	}

	/* Perform API function. */
	if (stat == X_OK) {
		if (PbagLibraryState == PBAG_LIBRARY_STATE_RUNNING) {
			unsigned int handle_index;
			for (handle_index = 0; handle_index < MAX_PBAG_HANDLES; handle_index++)
			{
				if (Pbag_Handle_Store[handle_index].handle_id != PBAG_HANDLE_ID_ILLEGAL) {
					disassociateHandleFromPbag(handle_index);
					deallocateHandleByIndex(handle_index);
				}
			}
			PbagLibraryState = PBAG_LIBRARY_STATE_TERMINATED;
		}
	}

	/* Release lock. */
	if (lock_stat == X_OK)
	{
		lock_stat = PbagModuleUnlock();
		if (stat == X_OK)
			stat = lock_stat;
	}

	XDEBUG_LOW_REPORT_2(0u,"Termination completed. library state=%d, stat =%d", PbagLibraryState, stat);
	return stat;
}



/*-------------------------------------------------------------------------------*/
/*				Protected Functions: Used by Pbag Library Extensions			 */
/*-------------------------------------------------------------------------------*/

/*-------------------------------------------------------------------------------*/

PKGFUNC XSTATUS Pbag_Create(PBAG_TAG tag, PBAG_HANDLE *pHandle)
{
	XDEBUG_DEFINE_FUNC("Pbag_Create")
	XSTATUS stat = X_OK;
	XSTATUS lock_stat;
/*	XDEBUG_LOW_REPORT_2(0u,"Started. tag=%d, pHandle=%p", tag, pHandle);
*/
	/* Lock module. */
	lock_stat = PbagModuleLock();
	stat = lock_stat;

	/* Check lock. */
	if (lock_stat != X_OK) {
		PbagLibraryState = PBAG_LIBRARY_STATE_FATAL;
	}

	/* Check Library State. */
	if ((stat == X_OK) && (PbagLibraryState != PBAG_LIBRARY_STATE_RUNNING))
	{
			stat = X_ERROR;
	}

	/* Check Parameters. */
	if ((stat == X_OK) && (pHandle == XNULL))
	{
		XDEBUG_ERROR_2(0u,"Null pointer as pHandle parameter. tag=%d, pHandle=%p", tag, pHandle);
		XDEBUG_ASSERT(0);
		stat = XSTATUS_NULL_POINTER;
	}

	if ((stat == X_OK) && (isValidTag(tag) == XFALSE))
	{
		XDEBUG_ERROR_1(0u,"Invalid tag. tag=%d", tag);
		XDEBUG_ASSERT(0);
		stat = XSTATUS_INVALID_PARAMS;
	}

	/* Perform API function. */
	if (stat == X_OK)
	{
		stat = createNewHandleAndPbag(tag, pHandle);
	}

	/* Release lock. */
	if (lock_stat == X_OK)
	{
		lock_stat = PbagModuleUnlock();
		if (stat == X_OK)
			stat = lock_stat;
	}
/*	XDEBUG_LOW_REPORT_1(0u,"Finished. stat=%d", stat);
*/
	return stat;
}

/*-------------------------------------------------------------------------------*/

PKGFUNC XSTATUS Pbag_Copy(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle)
{
	XDEBUG_DEFINE_FUNC("Pbag_Copy")
	XSTATUS		  stat = X_OK;
	XSTATUS		  lock_stat;

/*	XDEBUG_LOW_REPORT_2(0u,"Started. source_handle=0x%lx, pHandle=%p", source_handle, pHandle);
*/
	/* Lock module. */
	lock_stat = PbagModuleLock();
	stat = lock_stat;

	/* Check lock. */
	if (lock_stat != X_OK) {
		PbagLibraryState = PBAG_LIBRARY_STATE_FATAL;
	}

	/* Check Library State. */
	if ((stat == X_OK) && (PbagLibraryState != PBAG_LIBRARY_STATE_RUNNING))
	{
			stat = X_ERROR;
	}

	/* Check Parameters. */
	if ((stat == X_OK) && (pHandle == XNULL))
	{
		XDEBUG_ERROR_2(0u,"Null pointer as pHandle parameter. source_handle=0x%lx, pHandle=%p", source_handle, pHandle);
		XDEBUG_ASSERT(0);
		stat = XSTATUS_NULL_POINTER;
	}

	if ((stat == X_OK) && (isValidHandle(source_handle) == XFALSE))
	{
		XDEBUG_ERROR_1(0u,"Invalid source_handle. handle=0x%lx", source_handle);
		XDEBUG_ASSERT(0);
		stat = XSTATUS_INVALID_PARAMS;
	}

	/* Perform API function. */
	if (stat == X_OK)
	{
		stat = createNewHandleAndCopyPbag(source_handle, pHandle);
	}

	/* Release lock. */
	if (lock_stat == X_OK)
	{
		lock_stat = PbagModuleUnlock();
		if (stat == X_OK)
			stat = lock_stat;
	}

/*	XDEBUG_LOW_REPORT_4(0u,"finished. source handle=0x%lx, new handle=0x%lx, tag=%d, stat=%d",
		source_handle, *pHandle, getEmbeddedHandleTag(source_handle), stat);
*/
	return stat;
}

/*-------------------------------------------------------------------------------*/

PKGFUNC XSTATUS Pbag_CloneHandle(PBAG_HANDLE source_handle, PBAG_HANDLE *pHandle)
{
	XDEBUG_DEFINE_FUNC("Pbag_CloneHandle")
	XSTATUS		  stat = X_OK;
	XSTATUS		  lock_stat;

/*	XDEBUG_LOW_REPORT_2(0u,"Started. source_handle=0x%lx, pHandle=%p", source_handle, pHandle);
*/
	/* Lock module. */
	lock_stat = PbagModuleLock();
	stat = lock_stat;

	/* Check lock. */
	if (lock_stat != X_OK) {
		PbagLibraryState = PBAG_LIBRARY_STATE_FATAL;
	}

	/* Check Library State. */
	if ((stat == X_OK) && (PbagLibraryState != PBAG_LIBRARY_STATE_RUNNING))
	{
			stat = X_ERROR;
	}

	/* Check Parameters. */
	if ((stat == X_OK) && (pHandle == XNULL))
	{
		XDEBUG_ERROR_2(0u,"Null pointer as pHandle parameter. source_handle=0x%lx, pHandle=%p", source_handle, pHandle);
		XDEBUG_ASSERT(0);
		stat = XSTATUS_NULL_POINTER;
	}

	if ((stat == X_OK) && (isValidHandle(source_handle) == XFALSE))
	{
		XDEBUG_ERROR_1(0u,"Invalid source_handle. handle=0x%lx", source_handle);
		XDEBUG_ASSERT(0);
		stat = XSTATUS_INVALID_PARAMS;
	}

	/* Perform API function. */
	if (stat == X_OK)
	{
		*pHandle = addHandleToPbag(source_handle);
		if (*pHandle == PBAG_HANDLE_ILLEGAL) {
			stat = XSTATUS_LIST_FULL;
		}
	}

	/* Release lock. */
	if (lock_stat == X_OK)
	{
		lock_stat = PbagModuleUnlock();
		if (stat == X_OK)
			stat = lock_stat;
	}

/*	XDEBUG_LOW_REPORT_4(0u,"finished. source handle=0x%lx, new handle=0x%lx, tag=%d, stat=%d",
		source_handle, *pHandle, getEmbeddedHandleTag(source_handle), stat);
*/
	return stat;
}

/*-------------------------------------------------------------------------------*/

PKGFUNC XSTATUS Pbag_Destroy(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("Pbag_Destroy")
	XSTATUS		  stat = X_OK;

	XSTATUS		  lock_stat;

/*	XDEBUG_LOW_REPORT_1(0u,"Started. handle=0x%lx", handle);
*/
	/* Lock module. */
	lock_stat = PbagModuleLock();
	stat = lock_stat;

	/* Check lock. */
	if (lock_stat != X_OK) {
		PbagLibraryState = PBAG_LIBRARY_STATE_FATAL;
	}

	/* Check Library State. */
	if ((stat == X_OK) && (PbagLibraryState != PBAG_LIBRARY_STATE_RUNNING))
	{
			stat = X_ERROR;
	}

	/* Check Parameters. */
	if ((stat == X_OK) && (isValidHandle(handle) == XFALSE))
	{
		XDEBUG_ERROR_1(0u,"Invalid handle. handle=0x%lx", handle);
		XDEBUG_ASSERT(0);
		stat = XSTATUS_INVALID_PARAMS;
	}

	/* Perform API function. */
	if (stat == X_OK)
	{
		disassociateHandleFromPbag(getEmbeddedHandleIndex(handle));
		deallocateHandle(handle);
	}

	/* Release Lock. */
	if (lock_stat == X_OK)
	{
		lock_stat = PbagModuleUnlock();
		if (stat == X_OK)
			stat = lock_stat;
	}

/*	XDEBUG_LOW_REPORT_3(0u,"finished. handle=0x%lx, tag=%d, stat=%d", handle, getEmbeddedHandleTag(handle), stat);
*/
	return stat;
}

/*-------------------------------------------------------------------------------*/

PKGFUNC XSTATUS Pbag_ValidateHandleWithTag(PBAG_HANDLE handle, PBAG_TAG tag, XBOOL *pIsValid)
{
	XDEBUG_DEFINE_FUNC("Pbag_ValidateHandleWithTag")
	XSTATUS stat = X_OK;
	XSTATUS lock_stat;

/*	XDEBUG_LOW_REPORT_3(0u,"Started. handle=0x%lx, tag=%d, pIsValid=%p", handle, tag, pIsValid);
*/
	/* Lock module. */
	lock_stat = PbagModuleLock();
	stat = lock_stat;

	/* Check lock. */
	if (lock_stat != X_OK) {
		PbagLibraryState = PBAG_LIBRARY_STATE_FATAL;
	}

	/* Check Library State. */
	if ((stat == X_OK) && (PbagLibraryState != PBAG_LIBRARY_STATE_RUNNING))
	{
			stat = X_ERROR;
	}

	/* Check Parameters. */
	if ((stat == X_OK) && (pIsValid == XNULL))
	{
		XDEBUG_ERROR_2(0u,"Null pointer as pIsValid parameter. handle=0x%lx, pIsValid=%p", handle, pIsValid);
		XDEBUG_ASSERT(0);
		stat = XSTATUS_NULL_POINTER;
	}

	if ((stat == X_OK) && (tag != PBAG_TAG_ALL) && (isValidTag(tag) == XFALSE))
	{
		XDEBUG_ERROR_2(0u,"Invalid tag. handle=0x%lx, tag=%d", handle, tag);
		XDEBUG_ASSERT(0);
		stat = XSTATUS_INVALID_PARAMS;
	}

	/* Perform API function. */
	if (stat == X_OK)
	{
		if ((isValidHandle(handle) == XTRUE) && ((tag == PBAG_TAG_ALL) || (getHandleTag(handle) == tag)))
		{
			*pIsValid = XTRUE;
		} else {
			*pIsValid = XFALSE;
		}
	}

	/* Release lock. */
	if (lock_stat == X_OK)
	{
		lock_stat = PbagModuleUnlock();
		if (stat == X_OK)
			stat = lock_stat;
	}

/*	XDEBUG_LOW_REPORT_4(0u,"finished. handle=0x%lx, tag=%d, isValid=%s, stat=%d",
		handle, tag, (*pIsValid == XTRUE) ? "XTRUE" : "XFALSE", stat);
*/
	return stat;
}

/*-------------------------------------------------------------------------------*/

PKGFUNC void *Pbag_GetPbagPtr(PBAG_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("Pbag_GetPbagPtr")
	XSTATUS internal_stat = X_OK;
	XSTATUS lock_stat;

	
	void *result_ptr = XNULL;
	
/*	XDEBUG_LOW_REPORT_1(0u,"Started. handle=0x%lx", handle);
*/
	/* Lock module. */
	lock_stat = PbagModuleLock();
	internal_stat = lock_stat;

	/* Check lock. */
	if (lock_stat != X_OK) {
		PbagLibraryState = PBAG_LIBRARY_STATE_FATAL;
	}

	/* Check Library State. */
	if ((internal_stat == X_OK) && (PbagLibraryState != PBAG_LIBRARY_STATE_RUNNING))
	{
			internal_stat = X_ERROR;
	}

	/* Check Parameters. */
	if ((internal_stat == X_OK) && (isValidHandle(handle) == XFALSE))
	{
		XDEBUG_ERROR_1(0u,"Invalid handle. handle=0x%lx", handle);
		XDEBUG_ASSERT(0);
		internal_stat = XSTATUS_INVALID_PARAMS;
	}

	/* Perform API function. */
	if (internal_stat == X_OK)
	{
		result_ptr = getHandlePbagPtr(handle);
	}

	/* Release lock. */
	if (lock_stat == X_OK)
	{
		lock_stat = PbagModuleUnlock();
		if (internal_stat == X_OK)
			internal_stat = lock_stat;
	}
	
/*	XDEBUG_LOW_REPORT_3(0u,"finished. handle=0x%lx, result_ptr=%p, internal_stat=%d", handle, result_ptr, internal_stat);
*/
	return result_ptr;
}

/*-------------------------------------------------------------------------------*/

PKGFUNC XSTATUS Pbag_GetTag(PBAG_HANDLE handle, PBAG_TAG *pTag)
{
	XDEBUG_DEFINE_FUNC("Pbag_GetTag")
	XSTATUS stat = X_OK;
	XSTATUS lock_stat;

/*	XDEBUG_LOW_REPORT_2(0u,"Started. handle=0x%lx, pTag=%p", handle, pTag);
*/
	/* Lock module. */
	lock_stat = PbagModuleLock();
	stat = lock_stat;

	/* Check lock. */
	if (lock_stat != X_OK) {
		PbagLibraryState = PBAG_LIBRARY_STATE_FATAL;
	}

	/* Check Library State. */
	if ((stat == X_OK) && (PbagLibraryState != PBAG_LIBRARY_STATE_RUNNING))
	{
			stat = X_ERROR;
	}

	/* Check Parameters. */
	if ((stat == X_OK) && (pTag == XNULL))
	{
		XDEBUG_ERROR_2(0u,"Null pointer as tag parameter. handle=0x%lx, pTag=%p", handle, pTag);
		XDEBUG_ASSERT(0);
		stat = XSTATUS_NULL_POINTER;
	}

	if ((stat == X_OK) && (isValidHandle(handle) == XFALSE))
	{
		XDEBUG_ERROR_2(0u,"Invalid handle. handle=0x%lx, pTag=%p", handle, pTag);
		XDEBUG_ASSERT(0);
		stat = XSTATUS_INVALID_PARAMS;
	}

	/* Perform API function. */
	if (stat == X_OK)
	{
		*pTag = getHandleTag(handle);
	}

	/* Release lock. */
	if (lock_stat == X_OK)
	{
		lock_stat = PbagModuleUnlock();
		if (stat == X_OK)
			stat = lock_stat;
	}

/*	XDEBUG_LOW_REPORT_3(0u,"finished. handle=0x%lx, tag=%d, stat=%d", handle, *pTag, stat);
*/
	return lock_stat;
}

/*-------------------------------------------------------------------------------*/
/*						Private Functions: Used by Pbag Library					 */
/*-------------------------------------------------------------------------------*/

PRVFUNC PBAG_HANDLE genHandle(unsigned int handle_index, PBAG_TAG tag, PBAG_HANDLE_ID handle_id)
/*!<
  \Description: Generate a handle from its parts.

  \Caller requirements:
		The handle_index, tag, and handle_id must be valid.

		The tag, and handle_id SHOULD match those in the associated handle store and that handle
		store SHOULD be a valid and allocated one.

  \Parameters:
		none

  \Returns:
		a PBAG_HANDLE

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("genHandle")
/*	XDEBUG_HIGH_REPORT_5(0u,"Started. handle_index=%u(0x%x), tag=%d(0x%x), handle_id=0x%lx",
			handle_index, handle_index, tag, tag, handle_id);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	{
		XBOOL assert = XFALSE;

		if (isValidHandleIndex(handle_index)) {
			PBAG_TAG stored_tag				= getHandleTagByIndex(handle_index);
			PBAG_HANDLE_ID stored_handle_id = getHandleIdByIndex(handle_index);

			if (isHandleFree(handle_index) == XTRUE) {
				XDEBUG_ERROR_3(0u,
						"Attempted to create a handle referring to an unallocated handle store. "
						"handle_index=%u, tag=%d, handle_id=0x%lx",
						handle_index, tag, handle_id);

				assert = XTRUE;
			}
			if (stored_tag != tag) {
				XDEBUG_ERROR_4(0u,
						"Attemped to create a handle with a mismatched tag. "
						"handle_index=%u, tag=%d, handle_id=0x%lx, "
						"handle_store[].tag=%d",
						handle_index, tag, handle_id, stored_tag);
				assert = XTRUE;
			}

			if (stored_handle_id != handle_id) {
				XDEBUG_ERROR_4(0u,
						"Attempted to create a handle with a mismatched handle_id. "
						"handle_index=%u, tag=%d, handle_id=0x%lx, "
						"handle_store[].handle_id=0x%lx",
						handle_index, tag, handle_id, stored_handle_id);
				assert = XTRUE;
			}
	
		} else {
			XDEBUG_ERROR_4(0u,
						"Attempted to create a handle with an invalid handle_index. "
						"handle_index=%u, tag=%d, handle_id=0x%lx, "
						"MAX handle index=%u",
						handle_index, tag, handle_id, MAX_PBAG_HANDLES-1);
			assert = XTRUE;
		}

		if (assert == XTRUE) {
			XDEBUG_ASSERT(0);
		}
	}
#endif	
	return  ( (XULONG)handle_index		<< PBAG_HANDLE_INDEX_SHIFT ) |
			( (XULONG)tag				<< PBAG_HANDLE_TAG_SHIFT )   |
			( (XULONG)handle_id			<< PBAG_HANDLE_ID_SHIFT );
}

/*-------------------------------------------------------------------------------*/

PRVFUNC PBAG_HANDLE_ID nextHandleId(void)
/*!<
  \Description: Generate a semi-unique Handle Store Id.

  \Caller requirements:
		none

  \Parameters:
		none

  \Returns:
		a PBAG_HANDLE_ID in the valid range, defined by PBAG_HANDLE_ID_MAX

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("nextHandleId")
	/* Define a legal starting point within the acceptable range. */
	static PBAG_HANDLE_ID nextHandleIdNum =
			(PBAG_HANDLE_ID_ILLEGAL + 1) % (PBAG_HANDLE_ID_MAX);

	PBAG_HANDLE_ID newHandleId = nextHandleIdNum;

	do {
		/* Obtain the next Id Num to be used. */
		nextHandleIdNum = (nextHandleIdNum + 1) % (PBAG_HANDLE_ID_MAX);
	} while (nextHandleIdNum == PBAG_HANDLE_ID_ILLEGAL);

	return newHandleId;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL isValidHandle(PBAG_HANDLE handle)
/*!<
  \Description: Validates a Pbag handle

  \Caller requirements:
		The library must be in running state.

		The Handle Store referenced SHOULD be an allocated one.
		The handle_id SHOULD be valid or be PBAG_HANDLE_ID_ILLEGAL.

  \Parameters:
		handle_index - index to the Handle Store

  \Returns:
		XTRUE - if and only if the handle has a valid embedded index, id, and tag type and
				the id and tag type match those in the associated handle store to which it
				refers

		XFALSE - otherwise

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("isValidHandle")

	XBOOL			isValid = XFALSE;
	unsigned int	handle_index;
	PBAG_HANDLE_ID	handle_id;

	PBAG_TAG		embedded_tag;
	PBAG_TAG		internal_tag;


/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle=0x%lx", handle);
*/
	/* Extract the index into the handle store. */
	handle_index = getEmbeddedHandleIndex(handle);

	/* Use a for loop to allow use of "break" for constraint checking. */
	/* This loop executes exactly once. Note the "break" at the end of the "for loop" */
	for (;;)
	{
		/* If the handle index is not in the required range... */
		if (isValidHandleIndex(handle_index) == XFALSE)
			break;

		/* Extract the handle Id. */
		handle_id = getEmbeddedHandleId(handle);

		/* If the handle Id is not valid (proper range and not PBAG_HANDLE_ID_ILLEGAL)... */
		if (isValidHandleId(handle_id) == XFALSE)
			break;

		/* If the handle Id doesn't match the stored handle Id... */
		if (Pbag_Handle_Store[handle_index].handle_id != handle_id)
			break;


		/* Extract the tags from the handle itself, and from the internal data structure. */
		embedded_tag = getEmbeddedHandleTag(handle);
		internal_tag = getHandleTag(handle);

		/* If the tag type is invalid... */
		if (isValidTag(embedded_tag) == XFALSE)
			break;

		/* If the tag in the handle itself doesn't match the internal tag... */
		if (embedded_tag != internal_tag)
			break;

		isValid = XTRUE;
/*
		XDEBUG_HIGH_REPORT_6(0u,
			"handle validation complete. isValid=%s, index=%u, "
			"ext_id=0x%lx, int_id=0x%lx, ext_tag=%d, int_tag=%d",
			(isValid == XTRUE) ? "XTRUE" : "XFALSE", handle_index,
			handle_id, Pbag_Handle_Store[handle_index].handle_id,
			embedded_tag, internal_tag);
*/
		break;
	}
	return isValid;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC PBAG_ID nextPbagId(void)
/*!<
  \Description: Generate a semi-unique Pbag Id.

  \Caller requirements:
		none

  \Parameters:
		none

  \Returns:
		a PBAG_ID in the valid range, defined by PBAG_ID_MAX

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("nextPbagId")
	/* Define a legal starting point within the acceptable range. */
	static PBAG_ID nextPbagIdNum =
			(PBAG_ID_ILLEGAL + 1) % (PBAG_ID_MAX);

	PBAG_ID newPbagId = nextPbagIdNum;

	do {
		/* Obtain the next Id Num to be used. */
		nextPbagIdNum = (nextPbagIdNum + 1) % (PBAG_ID_MAX);
	} while (nextPbagIdNum == PBAG_ID_ILLEGAL);

	return newPbagId;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void setHandleId(unsigned int handle_index, PBAG_HANDLE_ID handle_id)
/*!<
  \Description: Set the Handle id in the Handle Store at the given "handle_index".

  \Caller requirements:
		The handle_index SHOULD be valid.
		The handle_id, if not PBAG_HANDLE_ID_ILLEGAL, SHOULD be valid.
		The call SHOULD not overwrite an existing, valid, handle_id in the Handle Store.

  \Parameters:
		handle_index - index to the Handle Store

  \Returns:
		none

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("setHandleId")
/*	XDEBUG_HIGH_REPORT_2(0u,"Started. handle_index=%u, handle_id=0x%lx", handle_index, handle_id);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	{
		XBOOL assert = XFALSE;
		if (isValidHandleIndex(handle_index) == XTRUE) {
			if ((isHandleFree(handle_index) == XFALSE) && (handle_id != PBAG_HANDLE_ID_ILLEGAL)) {
				XDEBUG_ERROR_3(0u,
						"Attempted to overwrite Handle Id in an allocated handle store. "
						"handle_index=%u, handle_id=0x%lx, previous handle_id=0x%lx",
						handle_index, handle_id, Pbag_Handle_Store[handle_index].handle_id);
				assert = XTRUE;
			}
		} else {
			XDEBUG_ERROR_2(0u,"Attempted to set handle id with at an invalid Handle Store location. "
						"handle_index=%u, handle_id=0x%lx",
						handle_index, handle_id);
			assert = XTRUE;
		}

		if ((isValidHandleId(handle_id) == XFALSE) && (handle_id != PBAG_HANDLE_ID_ILLEGAL)) {
			XDEBUG_ERROR_2(0u,
					"Attemped to set inappropriate (too large) Handle Id in handle store. "
					"handle_index=%u, handle_id=0x%lx",
					handle_index, handle_id);
			assert = XTRUE;
		}

		if (assert == XTRUE) {
			XDEBUG_ASSERT(0);
		}
	}
#endif
	Pbag_Handle_Store[handle_index].handle_id = handle_id;
	return;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void setHandleTag(unsigned int handle_index, PBAG_TAG tag)
/*!<
  \Description: Set the Tag id in the Handle Store at the given "handle_index".

  \Caller requirements:
		The handle index SHOULD be valid.

		The Handle Store referenced SHOULD be an allocated one.
		The PBAG Tag SHOULD be a valid one.

  \Parameters:
		handle_index - index to the Handle Store

  \Returns:
		none

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("setHandleTag")
/*	XDEBUG_HIGH_REPORT_2(0u,"Started. handle_index=%u, tag=%d", handle_index, tag);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	{
		XBOOL assert = XFALSE;
		if (isValidHandleIndex(handle_index) == XTRUE) {
			if (isHandleFree(handle_index) == XTRUE) {
				XDEBUG_ERROR_2(0u,
						"Attempted to set Pbag Tag in unallocated handle store. handle_index=%u, tag=%d",
						handle_index, tag);
				assert = XTRUE;
			}
		} else {
			XDEBUG_ERROR_2(0u,"Attempted to set tag with at an invalid Handle Store location. "
						"handle_index=%u, tag=%d",
						handle_index, tag);
			assert = XTRUE;
		}
		if (isValidTag(tag) == XFALSE) {
			XDEBUG_ERROR_2(0u,
					"Attemped to set invalid tag in handle store. handle_index=%u, tag=%d",
					handle_index, tag);
			assert = XTRUE;
		}

		if (assert == XTRUE) {
			XDEBUG_ASSERT(0);
		}
	}
#endif
	Pbag_Handle_Store[handle_index].tag = tag;
	return;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void setHandlePbagPtr(unsigned int handle_index, void *pPbag)
/*!<
  \Description: Set the Pbag address in the Handle Store at the given "handle_index".

  \Caller requirements:
		The Handle Index must be valid.

		The Handle Store referenced SHOULD be an allocated one.

  \Parameters:
		handle_index - index to the Handle Store

  \Returns:
		none

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("setHandlePbagPtr")
/*	XDEBUG_HIGH_REPORT_2(0u,"Started. handle_index=%u, pPbag=%p", handle_index, pPbag);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	{
		if (isHandleFree(handle_index) == XTRUE) {
			XDEBUG_ERROR_2(0u,
				"Attempted to set Pbag Address in unallocated handle store. handle_index=%u, pbagaddress=%p",
				handle_index, pPbag);
			XDEBUG_ASSERT(0);
		}
	}
#endif
	Pbag_Handle_Store[handle_index].pPbag = pPbag;
	return;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC PBAG_HANDLE_ID getHandleId(PBAG_HANDLE handle)
/*!<
  \Description: Retrieve the Handle Id from the Handle Store associated with a given handle.

  \Caller requirements:
		The Handle must be validated.

  \Parameters:
		handle - the handle whose Handle Store Pbag Tag is desired

  \Returns:
		The handle Id from the Handle Store associated with the handle

\*----------------------------------------------------------------------------*/
{
	PBAG_HANDLE_ID handle_id = getHandleIdByIndex(getEmbeddedHandleIndex(handle));
	REMOVE_UNUSED_FUNCTION_WARNING(getHandleId);

	return handle_id;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC PBAG_HANDLE_ID getHandleIdByIndex(unsigned int handle_index)
/*!<
  \Description: Retrieve the Handle Id stored in the Handle Store at the given "handle_index".

  \Caller requirements:
		The Handle Index must be valid.

  \Parameters:
		handle_index - index to the Handle Store

  \Returns:
		The Stored Handle Id;
		Note: The value may be PBAG_HANDLE_ID_INVALID.

\*----------------------------------------------------------------------------*/
{
	return Pbag_Handle_Store[handle_index].handle_id;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC PBAG_TAG getHandleTag(PBAG_HANDLE handle)
/*!<
  \Description: Retrieve the Pbag Tag from the Handle Store associated with a given handle.

  \Caller requirements:
		The Handle must be validated.

  \Parameters:
		handle - the handle whose Handle Store Pbag Tag is desired

  \Returns:
		The pbag tag from the Handle Store associated with the handle

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("getHandleTag")
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle=0x%lx", handle);
*/
	{
		PBAG_TAG tag = getHandleTagByIndex(getEmbeddedHandleIndex(handle));
		return tag;
	}
}

/*-------------------------------------------------------------------------------*/

PRVFUNC PBAG_TAG getHandleTagByIndex(unsigned int handle_index)
/*!<
  \Description: Retrieve the Pbag Tag stored in the Handle Store at the given "handle_index".

  \Caller requirements:
		The Handle Index must be valid.

		The Handle Store referenced SHOULD be an allocated one.

  \Parameters:
		handle_index - index to the Handle Store

  \Returns:
		The Pbag Tag.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("getHandleTagByIndex")
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle_index=%u", handle_index);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	{
		if (isHandleFree(handle_index) == XTRUE) {
			XDEBUG_ERROR_1(0u,
					"Attempted to retrieve Pbag Tag from unallocated handle store. handle_index=%u",
					handle_index);
			XDEBUG_ASSERT(0);
		}
	}
#endif
	return Pbag_Handle_Store[handle_index].tag;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void *getHandlePbagPtr(PBAG_HANDLE handle)
/*!<
  \Description: Retrieve the Pbag address associated with a given handle.

  \Caller requirements:
		The Handle must be validated.

  \Parameters:
		handle - the handle whose associated Pbag is desired

  \Returns:
		The pbag address

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("getHandlePbagPtr")
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle=0x%lx", handle);
*/
	{
		void *pPbag = getHandlePbagPtrByIndex(getEmbeddedHandleIndex(handle));
		return pPbag;
	}
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void *getHandlePbagPtrByIndex(unsigned int handle_index)
/*!<
  \Description: Retrieve the Pbag address stored in the Handle Store at the given "handle_index".

  \Caller requirements:
		The Handle Index must be valid.

		The Handle Store referenced SHOULD be an allocated one.

  \Parameters:
		handle_index - index to the Handle Store

  \Returns:
		The pbag address.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("getHandlePbagPtrByIndex")
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle_index=%u", handle_index);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	{
		if (isHandleFree(handle_index) == XTRUE) {
			XDEBUG_ERROR_1(0u,
					"Attempted to retrieve Pbag Address from unallocated handle store. handle_index=%u",
					handle_index);
			XDEBUG_ASSERT(0);
		}
	}
#endif
	return Pbag_Handle_Store[handle_index].pPbag;
}

/*-------------------------------------------------------------------------------*/
PRVFUNC unsigned int getEmbeddedHandleIndex(PBAG_HANDLE handle)
/*!<
  \Description: Extract the Handle Store Index embedded in a handle.

  \Caller requirements:
		The Handle must be a validated handle.

		The embedded handle tag SHOULD be a valid Handle Store index.

  \Parameters:
		handle - the handle whose embedded handle store index is desired

  \Returns:
		The embedded tag value

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("getEmbeddedHandleIndex")
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle=0x%lx", handle);
*/
	{
		unsigned int handle_index = (unsigned int) ((handle >> PBAG_HANDLE_INDEX_SHIFT) & PBAG_HANDLE_INDEX_BITMASK);

#ifdef PBAG_LIB_DIAGNOSTIC_MODE
		{
			if (isValidHandleIndex(handle_index) == XFALSE) {
				XDEBUG_ERROR_3(0u,
					"Extracted invalid handle index from PBAG_HANDLE. handle=0x%lx, handle_index=%u (MAX index is %u)",
					handle, handle_index, MAX_PBAG_HANDLES-1);
				/* The following is #ifdef'd since this function is used */
				/* to verify user handles and may be "legally" invalid.  */
				#ifdef PBAG_LIB_ASSERT_ON_ERR
				XDEBUG_ASSERT(0);
				#endif
			}
		}
#endif

		return handle_index;
	}
}

/*-------------------------------------------------------------------------------*/

PRVFUNC PBAG_TAG getEmbeddedHandleTag(PBAG_HANDLE handle)
/*!<
  \Description: Extract the Pbag Tag embedded in a handle.

  \Caller requirements:
		The Handle must have valid internal fields.

		The embedded handle tag SHOULD be a valid Handle Tag.

  \Parameters:
		handle - the handle whose embedded tag is desired

  \Returns:
		The embedded tag value

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("getEmbeddedHandleTag")
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle=0x%lx", handle);
*/

	{
		PBAG_TAG tag = (PBAG_TAG) ((handle >> PBAG_HANDLE_TAG_SHIFT) & PBAG_HANDLE_TAG_BITMASK);
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
		{
			if (isValidTag(tag) == XFALSE) {
				XDEBUG_ERROR_2(0u,
					"Extracted invalid tag from PBAG_HANDLE. handle=0x%lx, tag=%d", handle, tag);
				/* The following is #ifdef'd since this function is used */
				/* to verify user handles and may be "legally" invalid.  */
				#ifdef PBAG_LIB_ASSERT_ON_ERR
				XDEBUG_ASSERT(0);
				#endif
			}
		}
#endif

		return tag;
	}
}

/*-------------------------------------------------------------------------------*/

PRVFUNC PBAG_HANDLE_ID getEmbeddedHandleId(PBAG_HANDLE handle)
/*!<
  \Description: Extract the Handle Id embedded in a handle.

  \Caller requirements:
		The Handle must be a validated handle.

  \Parameters:
		handle - the handle whose embedded handle Id is desired

  \Returns:
		The embedded handle id

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("getEmbeddedHandleId")
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle=0x%lx", handle);
*/
	{
		PBAG_HANDLE_ID handle_id = (PBAG_HANDLE_ID) ((handle >> PBAG_HANDLE_ID_SHIFT) & PBAG_HANDLE_ID_BITMASK);
		return handle_id;
	}
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL isValidHandleId(PBAG_HANDLE_ID handle_id)
/*!<
  \Description: Validate the given handle id.

  \Caller requirements:
		none.

  \Parameters:
		handle_id - handle Id to be validated

  \Returns:
		XTRUE - if the handle id is a valid handle Id, not including PBAG_HANDLE_ID_ILLEGAL.
		XFALSE - if handle id is invalid (i.e. too large) or PBAG_HANDLE_ID_ILLEGAL.
				(see PBAG_HANDLE_ID_MAX in this file.)

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("isValidHandleId")
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle_id=0x%lx", handle_id);
*/
	{
		XBOOL isValid = ((handle_id != PBAG_HANDLE_ID_ILLEGAL) && (handle_id < PBAG_HANDLE_ID_MAX)) ? XTRUE : XFALSE;
		return isValid;
	}
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL isValidHandleIndex(unsigned int handle_index)
/*!<
  \Description: Validate the given handle index.

  \Caller requirements:
		none.

  \Parameters:
		handle_index - handle store index to be validated

  \Returns:
		XTRUE - if the handle index refers to a valid handle store position;
		XFALSE - otherwise

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("isValidHandleIndex")
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle_index=%u", handle_index);
*/
	{
		XBOOL isValid = (handle_index < MAX_PBAG_HANDLES) ? XTRUE : XFALSE;
		return isValid;
	}
}


/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL isValidTag(PBAG_TAG tag)
/*!<
  \Description: Validate the given tag.

  \Caller requirements:
		none.

  \Parameters:
		tag - the PBAG Tag value to be validated

  \Returns:
		XTRUE - if the tag refers to a valid Pbag Tag Type.
		XFALSE - otherwise.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("isValidTag")
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. tag=%d", tag);
*/
	{
		XBOOL isValid = ( (tag < PBAG_TAG_LAST) && (tag > PBAG_TAG_FIRST) ) ? XTRUE : XFALSE;
		return isValid;
	}
}

/*-------------------------------------------------------------------------------*/

PRVFUNC unsigned int locateFreeHandleStore(void)
/*!<
  \Description: Locate a free (unallocated) Handle Store.

  \Caller requirements:
		none.

  \Parameters:
		none.

  \Returns:
		Index to the free handle store.
		MAX_PBAG_HANDLES - if none found.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("locateFreeHandleStore")
	unsigned int handle_index;

/*	XDEBUG_HIGH_REPORT_0(0u,"Started.");
*/
	/* Find available internal handle storage... */
	for (handle_index = 0; handle_index < MAX_PBAG_HANDLES; handle_index++)
	{
		if (Pbag_Handle_Store[handle_index].handle_id == PBAG_HANDLE_ID_ILLEGAL)
			break;
	}
	return handle_index;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void *locateFreePbag(PBAG_TAG tag)
/*!<
  \Description: Locate a free (unallocated) Pbag of the given Tag type.

  \Caller requirements:
		"tag" must be a valid tag type.
		The library must be in running state.

  \Parameters:
		tag - the tag type of the new handle.

  \Returns:
		Pointer to the located Pbag.
		XNULL - if none free.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("locateFreePbag")
	unsigned int	registry_index;
	char *			PbagAddress;
	char *			LastPbagAddress;
	void *			newPbagAddress = XNULL;


/*	XDEBUG_HIGH_REPORT_1(0u,"Started. tag=%d", tag);
*/
	registry_index = getRegistryIndex(tag);
	PbagAddress = (char *) PbagRegistry[registry_index].data;

	LastPbagAddress =
			PbagAddress + 
			PbagRegistry[registry_index].size * (PbagRegistry[registry_index].count-1);

	/* Find available Pbag Storage to which the handle will refer. */
	for (; PbagAddress <= LastPbagAddress; PbagAddress += PbagRegistry[registry_index].size)
	{
		/* If unused Pbag Storage is found... */
		if (isPbagFree(PbagAddress) == XTRUE)
		{
			newPbagAddress = PbagAddress;
			break;
		}
	}
	return newPbagAddress;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC PBAG_HANDLE createNewHandle(
							PBAG_TAG tag,
							void *pPbag)
/*!<
  \Description: Create a Handle structure of the given Tag type, pointing to the given Pbag.

  \Caller requirements:
		"tag" must be a valid tag type.
		The Pbag given must from the the given tag type's data area.

		The library must be in running state.

		The Pbag pointer SHOULD not be NULL.


  \Parameters:
		tag - the tag type of the new handle.
		pPbag - the pbag to associate with the new handle.

  \Returns:
		none.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("createNewHandle")
	PBAG_HANDLE newHandle = PBAG_HANDLE_ILLEGAL;

	unsigned int new_handle_index;

/*	XDEBUG_HIGH_REPORT_2(0u,"Started. tag=%d, pPbag=%p", tag, pPbag);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (pPbag == XNULL) {
		XDEBUG_ERROR_1(0u,
				"Attempt to associate NULL Pbag Pointer with new handle. tag=%d", tag);
		XDEBUG_ASSERT(0);
	}
#endif

	/* Find available internal handle storage... */
	new_handle_index = locateFreeHandleStore();
	if (new_handle_index < MAX_PBAG_HANDLES)
	{
		/* Allocate the handle. */
		allocateHandleByIndex(new_handle_index);

		/* Initialize the handle */
		setHandleTag(new_handle_index, tag);
	
		/* Point the handle to the pBag. */
		setHandlePbagPtr(new_handle_index, pPbag);

		/* Generate the external handle for return to the user. */
		newHandle = genHandle(new_handle_index, tag,
							  Pbag_Handle_Store[new_handle_index].handle_id);
	}

	return newHandle;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void allocateHandleByIndex(unsigned int handle_index)
/*!<
  \Description: Allocate a Handle structure at the given location in the Handle Store.

  \Caller requirements:
		"handle_index" must be a valid handle location.
		The library must be in running state.

		The handle store to be allocated SHOULD be in unallocated state.

  \Parameters:
		handle_index - the handle location to allocate.

  \Returns:
		none.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("allocateHandleByIndex")
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle_index=%u", handle_index);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (isHandleFree(handle_index) == XFALSE) {
		XDEBUG_ERROR_1(0u,
				"Attempt to allocate an already-allocated handle, handle_index=%u", handle_index);
		XDEBUG_ASSERT(0);
	}
#endif
	setHandleId(handle_index, nextHandleId());
	return;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void deallocateHandle(PBAG_HANDLE handle)
/*!<
  \Description: Deallocate Handle structure given a handle.

  \Caller requirements:
		"handle" must be a valid handle.
		The library must be in running state.

  \Parameters:
		handle - the handle to deallocate.

  \Returns:
		none.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("deallocateHandle")
	unsigned int handle_index = getEmbeddedHandleIndex(handle);
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle=0x%lx", handle);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (isHandleFree(handle_index) == XTRUE) {
		XDEBUG_ERROR_1(0u,
			"Attempt to deallocate a Handle which was not allocated handle=0x%lx",
			handle);

		XDEBUG_ASSERT(0);
	}
#endif

	deallocateHandleByIndex(handle_index);
	return;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void deallocateHandleByIndex(unsigned int handle_index)
/*!<
  \Description: Deallocate Handle structure given the index to the structure.

  \Caller requirements:
		"handle_index" must refer to a valid entry in the Handle Store.
		The library must be in running state.

		The handle_index SHOULD refer to a handle structure which is in allocated state.

  \Parameters:
		handle_index - index into the Handle Store array.

  \Returns:
		none.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("deallocateHandleByIndex")
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle_index=%u", handle_index);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (isHandleFree(handle_index) == XTRUE) {
		XDEBUG_ERROR_1(0u,"Attempt to deallocate a Handle by index which was not allocated handle_index=%u", handle_index);
		XDEBUG_ASSERT(0);
	}
#endif

	/* Deallocate the Pbag handle. */
	/* (This invalidates the user's external handle.) */
	setHandleId(handle_index, PBAG_HANDLE_ID_ILLEGAL);
	return;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void allocatePbag(void *pPbag)
/*!<
  \Description: Allocate a Pbag.

  \Caller requirements:
		The "pPbag" must point to a Pbag.
		The library must be in running state.

		The Pbag SHOULD be in deallocated state.

  \Parameters:
		pPbag - the pbag.

  \Returns:
		none.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("allocatePbag")
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. pPbag=%p", pPbag);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (isPbagFree(pPbag) == XFALSE) {
		XDEBUG_ERROR_1(0u,
				"Attempt to allocate an already-allocated Pbag, pPbag=%p",pPbag);
		XDEBUG_ASSERT(0);
	}
#endif

	setPbagId(pPbag, nextPbagId());
	return;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void deallocatePbag(void *pPbag)
/*!<
  \Description: Deallocate  a Pbag.

  \Caller requirements:
		The "pPbag" must point to a Pbag.
		The library must be in running state.

		The Pbag SHOULD be in allocated state.

  \Parameters:
		pPbag - the pbag.

  \Returns:
		none.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("deallocatePbag")
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. pPbag=%p", pPbag);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (isPbagFree(pPbag) == XTRUE) {
		XDEBUG_ERROR_1(0u,"Attempt to deallocate a Pbag which was not allocated pPbag=%p", pPbag);
		XDEBUG_ASSERT(0);
	}
#endif

	setPbagId(pPbag, PBAG_ID_ILLEGAL);
	return;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL callPbagConstructor(PBAG_TAG tag, void *pPbag)
/*!<
  \Description: Call the specified Pbag Extension "Constructor" to initialize the Pbag
		contents.

  \Caller requirements:
		The "tag" must be valid.
		The "pPBag" must point to pbags which are of the "tag" type.
		The library must be in running state.

		The Pbag SHOULD already be allocated.

  \Parameters:
		pPbag - the pbag.

  \Returns:
		XTRUE - if the constructor is defined in "PBAG_REGISTRY.H" and it returns XTRUE when called OR
				if the constructor is undefined in "PBAG_REGISTRY.H".

		XFALSE - if the constructor is defined in "PBAG_REGISTRY.H" for the given "tag" AND the
				 constructor returns XFALSE when called.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("callPbagConstructor")
	unsigned int registry_index;
	XBOOL boolean_status = XTRUE;

/*	XDEBUG_HIGH_REPORT_2(0u,"Started. tag=%d, pPbag=%p", tag, pPbag);
*/
	registry_index	= getRegistryIndex(tag);

	/* Call the (optional) pbag constructor. */
	if (PbagRegistry[registry_index].constructor != XNULL) {
		boolean_status = PbagRegistry[registry_index].constructor(pPbag);
		XDEBUG_HIGH_REPORT_3(0u,"Constructor finished. tag=%d, pbag addr=%p, boolean_stat=%s",
			tag, pPbag, (boolean_status == XTRUE) ? "XTRUE" : "XFALSE");
	} else {
		XDEBUG_HIGH_REPORT_2(0u,"No constructor defined. tag=%d, pbag addr=%p",
			tag, pPbag);
	}

	return boolean_status;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL callPbagCopyConstructor(PBAG_TAG tag, void *pPbag, void *pSourcePbag)
/*!<
  \Description: Call the specified Pbag Extension "Copy Constructor" to copy the source Pbag
		contents to the destination Pbag.

  \Caller requirements:
		The "tag" must be valid.
		The "pPBag" and "pSourcePbag" must point to pbags which are of the "tag" type.
		The library must be in running state.

		The Pbag Extension of the given "tag" SHOULD define a copy constructor in "PBAG_REGISTRY.H".
		The Source and Destination Pbags SHOULD be allocated when the copy constructor is called.

  \Parameters:
		tag - the tag type of the pbags.
		pPbag - the pbag into which to copy.
		pSourcePbag - the pbag from which to copy.

  \Returns:
		XTRUE - only if the copy constructor is defined in "PBAG_REGISTRY.H" and it returns XTRUE when called.
		XFALSE - if the copy constructor is not defined in "PBAG_REGISTRY.H" for the given "tag" OR the
				copy constructor returns XFALSE when called.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("callPbagCopyConstructor")
	XBOOL boolean_status = XTRUE;
	unsigned int registry_index = getRegistryIndex(tag);

/*	XDEBUG_HIGH_REPORT_3(0u,"Started. tag=%d, pPbag=%p, pSourcePbag=%p", tag, pPbag, pSourcePbag);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	{
		int isDestFree   = (isPbagFree(pPbag) == XTRUE);
		int isSourceFree = (isPbagFree(pSourcePbag) == XTRUE);

		if (isDestFree || isSourceFree) {
			XDEBUG_ERROR_5(0u,
				"Attempt to call copy %s unallocated pBag%s: tag=%d, pFromPbag=%p, pToPbag=%p",
				isDestFree ? (isSourceFree ? "TO and FROM" : "TO") : "FROM",
				(isDestFree && isSourceFree) ? "s" : "",
				tag, pSourcePbag, pPbag);
			XDEBUG_ASSERT(0);
		}
	}
#endif

	if (PbagRegistry[registry_index].copy_constructor != XNULL) {
		/* Call the (required) pbag copy constructor. */
		boolean_status = PbagRegistry[registry_index].copy_constructor(pPbag, pSourcePbag);
/*		XDEBUG_HIGH_REPORT_4(0u,"Copy Constructor finished. tag=%d, pbag addr=%p, source pbag addr=%p, boolean_stat=%s",
			tag, pPbag, pSourcePbag, (boolean_status == XTRUE) ? "XTRUE" : "XFALSE");
*/
	} else {
		XDEBUG_ERROR_1(0u,"Copy Constructor not defined: tag=%d", tag);
		XDEBUG_ASSERT(0);

		boolean_status = XFALSE;
	}

/*	XDEBUG_HIGH_REPORT_4(0u,"Copy constructor finished. tag=%d, pbag srcaddr=%p, destaddr=%p, boolean_stat=%s",
		tag, pSourcePbag, pPbag, (boolean_status == XTRUE) ? "XTRUE" : "XFALSE");
*/
	return boolean_status;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void callPbagDestructor(PBAG_TAG tag)
/*!<
  \Description: Call the specified Pbag Extension "Destructor" to perform any necessary
				Pbag data cleanup. This function always succeeds (assuming the calling
				requirements are met.)

  \Caller requirements:
		The "tag" must be valid.
		The Pbag Library Extension "destructor" must be a function which ALWAYS succeeds.
		The library must be in running state.

		The Pbag SHOULD be allocated when the destructor is called.

  \Parameters:
		tag - the tag type of the Pbag being destroyed
		pPbag - the pbag

  \Returns: none.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("callPbagDestructor")
	unsigned int registry_index	= getRegistryIndex(tag);

/*	XDEBUG_HIGH_REPORT_2(0u,"Started. tag=%d, pPbag=%p", tag, pPbag);
*/
/*	if (isPbagFree(pPbag) == XTRUE) {
		XDEBUG_ERROR_2(0u,
			"Attempt to call destructor on unallocated pBag: tag=%d, pPbag=%p", tag, pPbag);
		XDEBUG_ASSERT(0);
	}*/

	/* Call the (optional) pbag destructor. */
	if (PbagRegistry[registry_index].destructor != XNULL) {
		PbagRegistry[registry_index].destructor();
/*		XDEBUG_HIGH_REPORT_2(0u,"Destructor finished. tag=%d, pbag addr=%p", tag, pPbag);
*/
	}
/*	else {
		XDEBUG_HIGH_REPORT_2(0u,"No destructor defined. tag=%d, pbag addr=%p", tag, pPbag);
	}
*/
/*	XDEBUG_HIGH_REPORT_2(0u,"Destructor finished. tag=%d, pPbag=%p", tag, pPbag);
*/
	return;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void initPbagHeader(void *pPbag, unsigned int ref_count)
/*!<
  \Description: Initialize the Header of a (new) Pbag, not including the "allocation"
				flag of the header.

  \Caller requirements:
		The "pPBag" must point to a pbag.
		The library must be in running state.

		The Pbag SHOULD be allocated prior to initializing the header.

  \Parameters:
		pPbag - the pbag
		ref_count - the number of handles referring to the (new) Pbag

  \Returns: none.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("initPbagHeader")
/*	XDEBUG_HIGH_REPORT_2(0u,"Started. pPbag=%p, ref_count=%u", pPbag, ref_count);
*/
	if (isPbagFree(pPbag) == XTRUE) {
		XDEBUG_ERROR_1(0u,
			"Attempt to initialize header of unallocated pBag: pPbag=%p", pPbag);
		XDEBUG_ASSERT(0);
	}

	/* Set the reference count to its initial value. */
	initReferenceCount(pPbag, ref_count);
	return;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC PBAG_HANDLE addHandleToPbag(PBAG_HANDLE handle)
/*!<
  \Description: Add a handle structure pointing to an existing Pbag.

  \Caller requirements:
		The "handle" must be fully validated.
		The library must be in running state.

  \Parameters:
		handle - the handle to an existing Pbag

  \Returns:
		The new handle;
		If there is no space for new handles, the function returns PBAG_HANDLE_ILLEGAL.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("addHandleToPbag")
	PBAG_TAG	tag		   = getHandleTag(handle);
	void *		pPbag      = getHandlePbagPtr(handle);
	PBAG_HANDLE newHandle;
	
/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle=0x%lx", handle);
*/
	newHandle = createNewHandle(tag, pPbag);
	if (newHandle != PBAG_HANDLE_ILLEGAL)
	{
		/* Increment the pbag's handle count. */
		incrementReferenceCount(pPbag);
	}

	return newHandle;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS createNewHandleAndPbag(PBAG_TAG tag, PBAG_HANDLE *pNewHandle)
/*!<
  \Description: Create a handle structure pointing to a new Pbag of the requested type.

  \Caller requirements:
		The "tag" must be valid.
		The library must be in running state.
		The "pNewHandle" must point to space to place the new PBAG_HANDLE.

  \Parameters:
		tag - the tag type of the new Pbag
		pNewHandle - the new Pbag's handle; (In case of any error, PBAG_HANDLE_ILLEGAL)

  \Returns:
		X_OK - if the copy is successful.
		PBAG_ERROR_CREATE_FAILED - the Pbag Library Extension construction failed.
		PBAG_ERROR_NO_SPACE		 - no more room for new Handle structures.
		PBAG_ERROR_NO_PBAG_SPACE - no more room for new Pbags of the needed Tag type.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("createNewHandleAndPbag")
	XSTATUS		stat = X_OK;
	XBOOL		construction_result;

	void *		pNewPbag;

/*	XDEBUG_HIGH_REPORT_2(0u,"Started. tag=%d, pNewHandle=%p", tag, pNewHandle);
*/
	*pNewHandle = PBAG_HANDLE_ILLEGAL;


	/* Locate a free Pbag. Don't allocate yet. */
	pNewPbag = locateFreePbag(tag);
	if (pNewPbag != XNULL)
	{
		/* Create a new handle to the Pbag. */
		*pNewHandle = createNewHandle(tag, pNewPbag);
		if (*pNewHandle != PBAG_HANDLE_ILLEGAL)
		{
			/* Allocate the located Pbag. */
			allocatePbag(pNewPbag);

			construction_result = constructPbag(tag, pNewPbag);

			/* If the construction fails... */
			if (construction_result != XTRUE)
			{
				deallocatePbag(pNewPbag);
				deallocateHandle(*pNewHandle);
				*pNewHandle = PBAG_HANDLE_ILLEGAL;
				stat = XSTATUS_ERROR;
			}
		} else {
			stat = XSTATUS_LIST_FULL;
		}
	} else {
		stat = XSTATUS_OVER_SIZE;
	}

	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XSTATUS createNewHandleAndCopyPbag(
					PBAG_HANDLE source_handle, PBAG_HANDLE *pNewHandle )
/*!<
  \Description: Create a handle structure pointing and a new Pbag to which it points (copied from an
				existing Pbag.)

  \Caller requirements:
		The "source_handle" must refer to a valid, allocated pbag handle
		data structure. The handle data structure, in turn, must refer
		to an allocated Pbag.
		The library must be in running state.
		The "pNewHandle" must point to space in which to place the new PBAG_HANDLE.

  \Parameters:
		source_handle - the handle to the Pbag to copy.
		pNewHandle - the new Pbag's handle. (In case of any error, PBAG_HANDLE_ILLEGAL)

  \Returns:
		X_OK - if the copy is successful.
		PBAG_ERROR_COPY_FAILED   - the Pbag Library Extension copy construction failed.
		PBAG_ERROR_NO_SPACE		 - no more room for new Handle structures.
		PBAG_ERROR_NO_PBAG_SPACE - no more room for new Pbags of the needed Tag type.

\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("createNewHandleAndCopyPbag")

	XSTATUS		  stat = X_OK;
	PBAG_TAG	  tag /* = getHandleTag(source_handle) */;

	XBOOL		  copy_result;

	void *		  pFromPbag;
	void *		  pNewPbag;

/*	XDEBUG_HIGH_REPORT_2(0u,"Started. source_handle=0x%lx, pNewHandle=%p", source_handle, pNewHandle);
*/
	tag = getHandleTag(source_handle); /* temp: after entry debug statement */
	*pNewHandle = PBAG_HANDLE_ILLEGAL;

	/* Locate a free Pbag. Don't allocate yet. */
	pNewPbag = locateFreePbag(tag);
	if (pNewPbag != XNULL)
	{
		/* Create a new handle to the Pbag. */
		*pNewHandle = createNewHandle(tag, pNewPbag);
		if (*pNewHandle != PBAG_HANDLE_ILLEGAL)
		{
			/* Allocate the located Pbag. */
			allocatePbag(pNewPbag);

			pFromPbag = getHandlePbagPtr(source_handle);

			copy_result = copyPbag(tag, pNewPbag, pFromPbag);

			/* If the copy fails... */
			if (copy_result != XTRUE)
			{
				deallocatePbag(pNewPbag);
				deallocateHandle(*pNewHandle);
				*pNewHandle = PBAG_HANDLE_ILLEGAL;
				stat = XSTATUS_ERROR;
			}
		} else {
			stat = XSTATUS_LIST_FULL;
		}
	} else {
		stat = XSTATUS_OVER_SIZE;
	}

	/* Return the new handle to the caller. If the process failed, this will be PBAG_HANDLE_ILLEGAL. */
	return stat;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void disassociateHandleFromPbag (unsigned int handle_index)
/*!<
  \Description:
		Destroy a handle's association with the Pbag, reducing the reference count
		on the associated Pbag. If the Pbag has no more references, destroy the Pbag.
		This function always succeeds (assuming the calling requirements are met.)

  \Caller requirements:
		The "handle_index" must refer to a valid, allocated pbag handle
		data structure. The handle data structure, in turn, must refer
		to an allocated Pbag. The Pbag Library Extension Destructor, if any,
		must never fail. The library must be in running state.

  \Parameters:
		handle_index - the handle storage array index.

  \Returns:	none
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("disassociateHandleFromPbag")
	PBAG_HEADER * pPbag;
	PBAG_TAG	  tag;

/*	XDEBUG_HIGH_REPORT_1(0u,"Started. handle_index=%u", handle_index);
*/

	/* Decrement the Pbag's handle count */
	pPbag = getHandlePbagPtrByIndex(handle_index);
	decrementReferenceCount(pPbag);

	/* If the number of handles to the bag reaches zero (0), "garbage collect" the Pbag. */

	if (hasZeroReferences(pPbag) == XTRUE)
	{
		tag = getHandleTagByIndex(handle_index);

		/* Call the pbag destructor. */
		callPbagDestructor(tag);

		/* Deallocate the Pbag. */
		deallocatePbag(pPbag);
	}
	setHandlePbagPtr(handle_index, XNULL);
	return;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL constructPbag(PBAG_TAG tag, void *pNewPbag)
/*!<
  \Description: Construct a Pbag.
  \Caller requirements:
		The Pbag pointer must point to a pbag from the same Pbag Library
		Extension, whose tag is indicated by the "tag" parameter, which must
		also be valid.

		The library must be in running state.

		The "pNewPbag" SHOULD refer to an allocated Pbag.

  \Parameters:
		tag - the tag type of the Pbags.
		pNewPbag - the Pbag address where construction is to take place.
  \Returns:
		XTRUE - if the construction is successful.
		XFALSE - if the construction fails.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("constructPbag")
	XBOOL constructor_success;

/*	XDEBUG_HIGH_REPORT_2(0u,"Started. tag=%d, pNewPbag=%p", tag, pNewPbag);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (isPbagFree(pNewPbag)) {
		XDEBUG_ERROR_2(0u,
			"Attempt to construct unallocated pBag: tag=%d, pNewPbag=%p",
			tag, pNewPbag);
		XDEBUG_ASSERT(0);
	}
#endif

	/* Call the Pbag constructor. */

	constructor_success = callPbagConstructor(tag, pNewPbag);

	if (constructor_success == XTRUE)
	{
		/* Initialize the Pbag header with a single reference. */
		initPbagHeader(pNewPbag, 1);
	}
	return constructor_success;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL copyPbag(PBAG_TAG tag, void *pNewPbag, void *pFromPbag)
/*!<
  \Description: Construct a copy of a Pbag.
  \Caller requirements:
		The Pbag pointers must point to pbags from the same Pbag Library
		Extension, whose tag is indicated by "tag" parameter.
		The library must be in running state.

		The pBag pointers SHOULD refer to allocated Pbags.

  \Parameters:
		tag - the tag type of the Pbags.
		pNewPbag - the destination Pbag for where the copy construction is to take place.
		pFromPbag - the source Pbag for the copy.
  \Returns:
		XTRUE - if the copy is successful.
		XFALSE - if the copy fails.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("copyPbag")
	XBOOL copy_success;

/*	XDEBUG_HIGH_REPORT_3(0u,"Started. tag=%d, pNewPbag=%p, pFromPbag=%p", tag, pNewPbag, pFromPbag);
*/
#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	{
		int isDestFree   = (isPbagFree(pNewPbag) == XTRUE);
		int isSourceFree = (isPbagFree(pFromPbag) == XTRUE);

		if (isDestFree || isSourceFree) {
			XDEBUG_ERROR_5(0u,
				"Attempt to copy %s unallocated pBag%s: tag=%d, pFromPbag=%p, pToPbag=%p",
				isDestFree ? (isSourceFree ? "TO and FROM" : "TO") : "FROM",
				(isDestFree && isSourceFree) ? "s" : "",
				tag, pFromPbag, pNewPbag);
			XDEBUG_ASSERT(0);
		}
	}
#endif

	/* Call the Pbag copy constructor. */
	copy_success = callPbagCopyConstructor(tag, pNewPbag, pFromPbag);

	if (copy_success == XTRUE)
	{
		/* Initialize the Pbag Header with a single reference. */
		initPbagHeader(pNewPbag, 1);
	}
	return copy_success;
}

/*-------------------------------------------------------------------------------*/

/* Header Operations */

PRVFUNC void setPbagId(void *pPbag, PBAG_ID pbag_id)
/*!<
  \Description: Set the pbag_id of the Pbag header.
  \Caller requirements:
		Pbag pointer must point to a Pbag.
		The library must be in running state.

		The pbag_id SHOULD be either PBAG_ID_ILLEGAL or a value
		within the range limits for PBAG_ID, defined by PBAG_ID_MAX.

  \Parameters:
		pPbag - the Pbag whose header is to be set.
		pbag_id - the ID to set in the Pbag.
  \Returns:
		none.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("setPbagId")
	PBAG_HEADER *pPbagHeader /* = getPbagHeaderPtrFromPbagPtr(pPbag) */;

/*	XDEBUG_HIGH_REPORT_2(0u,"Started. pPbag=%p, pbag_id=0x%lx", pPbag, pbag_id);
*/
	pPbagHeader = getPbagHeaderPtrFromPbagPtr(pPbag); /* temp: after debug stmt */
	if ((pbag_id != PBAG_ID_ILLEGAL) && (pbag_id > PBAG_ID_MAX)) {
		XDEBUG_ERROR_2(0u,
			"Inappropriate pbag_id: pPbag=%p, pbag_id=0x%lx", pPbag, pbag_id);
		XDEBUG_ASSERT(0);
	}

	pPbagHeader->pbag_id = pbag_id;
	return;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL isHandleFree(unsigned int handle_index)
/*!<
  \Description: Determine if the given Handle Structure is allocated or free.
  \Caller requirements:
		The library must be in running state.
		The handle_index SHOULD be valid.

  \Parameters:
		handle_index - index to the handle structure of interest
  \Returns:
		none.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("isHandleFree")

	REMOVE_UNUSED_FUNCTION_WARNING(isHandleFree);

#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (isValidHandleIndex(handle_index) == XFALSE)
	{
		XDEBUG_ERROR_2(0u,
			"Invalid handle_index: handle_index=%u, MAX=%d", handle_index, MAX_PBAG_HANDLES-1);
		XDEBUG_ASSERT(0);
	}
#endif

	if (Pbag_Handle_Store[handle_index].handle_id == PBAG_HANDLE_ID_ILLEGAL)
		return XTRUE;
	else
		return XFALSE;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL isPbagFree(void *pPbag)
/*!<
  \Description: Determine if the given Pbag is allocated or free.
  \Caller requirements:
		Pbag pointer must point to a Pbag.
		The library must be in running state.
		The Pointer to the pPbag SHOULD be non-null.

  \Parameters:
		pPbag - the Pbag
  \Returns:
		none.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("isPbagFree")
	PBAG_HEADER *pPbagHeader = getPbagHeaderPtrFromPbagPtr(pPbag);

#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (pPbag == XNULL)
	{
		XDEBUG_ERROR_1(0u,
			"Null pointer passed as pPbag: pPbag=%p", pPbag);
		XDEBUG_ASSERT(0);
	}
#endif

	if (pPbagHeader->pbag_id == PBAG_ID_ILLEGAL)
	{
		return XTRUE;
	}
	else
	{
		return XFALSE;
	}
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void initReferenceCount(void *pPbag, unsigned int ref_count)
/*!<
  \Description: Initialize the count of handles referring to a Pbag.
  \Caller requirements:
		Pbag pointer must point to a valid Pbag.
		The library must be in running state.
		The Pointer to the pPbag SHOULD be non-null and refer to an allocated Pbag.


  \Parameters:
		pPbag - the Pbag
		ref_count - the value to set as the reference count.
  \Returns:
		none.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("initReferenceCount")
	PBAG_HEADER *pPbagHeader = getPbagHeaderPtrFromPbagPtr(pPbag);

#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (pPbag == XNULL)
	{
		XDEBUG_ERROR_1(0u,
			"Null pointer passed as pPbag: pPbag=%p", pPbag);
		XDEBUG_ASSERT(0);
	}

	if (isPbagFree(pPbag))
	{
		XDEBUG_ERROR_1(0u,
			"Attempted to increment reference count on unallocated Pbag: pPbag=%p", pPbag);
		XDEBUG_ASSERT(0);
	}
#endif

	pPbagHeader->reference_count = ref_count;
	return;
}
/*-------------------------------------------------------------------------------*/

PRVFUNC void incrementReferenceCount(void *pPbag)
/*!<
  \Description: Increase the count of handles referring to a Pbag.
  \Caller requirements:
		Pbag pointer must point to a valid Pbag.
		The library must be in running state.
		The Pointer to the pPbag SHOULD be non-null and refer to an allocated Pbag.

  \Parameters:
		pPbag - the Pbag
  \Returns:
		none.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("incrementReferenceCount")
	PBAG_HEADER *pPbagHeader = getPbagHeaderPtrFromPbagPtr(pPbag);

#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (pPbag == XNULL)
	{
		XDEBUG_ERROR_1(0u,
			"Null pointer passed as pPbag: pPbag=%p", pPbag);
		XDEBUG_ASSERT(0);
	}

	if (isPbagFree(pPbag))
	{
		XDEBUG_ERROR_1(0u,
			"Attempted to increment reference count on unallocated Pbag: pPbag=%p", pPbag);
		XDEBUG_ASSERT(0);
	}
#endif

	pPbagHeader->reference_count++;
	return;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC void decrementReferenceCount(void *pPbag)
/*!<
  \Description: Reduce the count of handles referring to a Pbag.
  \Caller requirements:
		Pbag pointer must point to a valid Pbag.
		The library must be in running state.

		The Pointer to the pPbag SHOULD be non-null and refer to an allocated Pbag.
		The header reference_count SHOULD be non-zero when calling this function.

  \Parameters:
		pPbag - the Pbag
  \Returns:
		none.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("decrementReferenceCount")
	PBAG_HEADER *pPbagHeader = getPbagHeaderPtrFromPbagPtr(pPbag);

#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (pPbag == XNULL)
	{
		XDEBUG_ERROR_1(0u,
			"Null pointer passed as pPbag: pPbag=%p", pPbag);
		XDEBUG_ASSERT(0);
	}

	if (isPbagFree(pPbag))
	{
		XDEBUG_ERROR_1(0u,
			"Attempted to decrement reference count on unallocated Pbag: pPbag=%p", pPbag);
		XDEBUG_ASSERT(0);
	}

	if (pPbagHeader->reference_count == 0)
	{
		XDEBUG_ERROR_1(0u,
			"Attempted to decrement reference count below zero on Pbag: pPbag=%p", pPbag);
		XDEBUG_ASSERT(0);
	}

#endif

	if (pPbagHeader->reference_count > 0)
	{
		pPbagHeader->reference_count--;
	}
	return;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC XBOOL hasZeroReferences(void *pPbag)
/*!<
  \Description: Determine if a Pbag has any handles referring to it.
  \Caller requirements:
		Pbag pointer must point to a valid Pbag.
		The library must be in running state.
		The Pointer to the pPbag SHOULD be non-null and refer to an allocated Pbag.

  \Parameters:
		pPbag - the Pbag
  \Returns:
		XTRUE - if the Pbag has at least one handle referring to it.
		XFALSE - if the Pbag has no handles referring to it.
\*----------------------------------------------------------------------------*/{
	XDEBUG_DEFINE_FUNC("hasZeroReferences")
	PBAG_HEADER *pPbagHeader = getPbagHeaderPtrFromPbagPtr(pPbag);

#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (pPbag == XNULL)
	{
		XDEBUG_ERROR_1(0u,
			"Null pointer passed as pPbag: pPbag=%p", pPbag);
		XDEBUG_ASSERT(0);
	}

	if (isPbagFree(pPbag))
	{
		XDEBUG_ERROR_1(0u,
			"Attempted to check reference count on unallocated Pbag: pPbag=%p", pPbag);
		XDEBUG_ASSERT(0);
	}
#endif

	if (pPbagHeader->reference_count == 0)
		return XTRUE;
	else
		return XFALSE;
}

/*-------------------------------------------------------------------------------*/

PRVFUNC PBAG_HEADER *getPbagHeaderPtrFromPbagPtr(void *pPbag)
/*!<
  \Description: Retrieve the Pbag Header by way of the Pbag itself.
  \Caller requirements:
		Pbag pointer must point to a Pbag.
		The library must be in running state.


  \Parameters:
		pPbag - the Pbag
  \Returns:
		pointer to the PBAG Header from the Pbag.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("getPbagHeaderPtrFromPbagPtr")

#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (pPbag == XNULL)
	{
		XDEBUG_ERROR_1(0u,
			"Null pointer passed as pPbag: pPbag=%p", pPbag);
		XDEBUG_ASSERT(0);
	}
#endif

	return (PBAG_HEADER *) pPbag;
}			

/*-------------------------------------------------------------------------------*/

PRVFUNC PBAG_HEADER *getPbagHeaderPtrByHandle(PBAG_HANDLE handle)
/*!<
  \Description: Retrieve the Pbag Header by way of the Pbag Handle.
  \Caller requirements:
		"handle" must be fully validated before this call.
		The library must be in running state.
		The handle SHOULD be a valid handle.

  \Parameters:
		handle - the Pbag handle
  \Returns:
		pointer to the PBAG Header associated with the handle.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("getPbagHeaderPtrByHandle")
	REMOVE_UNUSED_FUNCTION_WARNING(getPbagHeaderPtrByHandle);

#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (isValidHandle(handle) == XFALSE) {
		XDEBUG_ERROR_1(0u,"Attemped to get the Pbag Header from an invalid handle. handle=0x%lx", handle);
		XDEBUG_ASSERT(0);
	}
#endif

	{
		PBAG_HEADER *pPbagHeader = getPbagHeaderPtrFromPbagPtr( getHandlePbagPtr(handle) );
		return pPbagHeader;
	}
}

/*-------------------------------------------------------------------------------*/

PRVFUNC unsigned int getRegistryIndex(PBAG_TAG tag)
/*!<
  \Description: Finds the Pbag Extension Registry index associated with the given Tag.
  \Caller Requirements:
		The tag SHOULD be a valid tag.

  \Parameters: none
  \Returns:
		the index in the Pbag Library Extension Registry (array) corresponding to the given Tag.
		PBAG_REGISTRY_SIZE - in case the tag is not found in the registry.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("getRegistryIndex")

#ifdef PBAG_LIB_DIAGNOSTIC_MODE
	if (isValidTag(tag) == XFALSE) {
		XDEBUG_ERROR_1(0u,"Attempted to find the registry entry for an invalid Pbag Tag. tag=%d", tag);
		XDEBUG_ASSERT(0);
	}
#endif

	/* The tag values are generated and correspond to the registry array index, offset   */
	/* by (PBAG_TAG_FIRST+1). See "common_h/pbag_tags.h" and "common_h/pbag_registry.h". */
	return tag - (PBAG_TAG_FIRST + 1);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PbagModuleLock(void)
/*!<
  \Description: Locks the pbag module internal data to avoid data corruption.
  \Caller Requirements: none
  \Parameters: none
  \Returns:
		X_OK - if the lock succeeded
		Othervalue - in case of error
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PbagModuleLock")
	XSTATUS	stat = X_OK;

	/* do the actual lock */
	if (stat == X_OK) {
        stat = PVR_Lock();
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"PbagModuleLock");
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PbagModuleUnlock(void)
/*!<
  \Description: Unlocks the pbag module internal data,
				to avoid data corruption.
  \Caller Requirements: none
  \Parameters: none
  \Returns:
		X_OK - if the unlock succeeded
		Other value - in case of error
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PbagModuleUnlock")

	XSTATUS	stat = X_OK;

	/* do the actual unlock */
	if (stat == X_OK) {
        stat = PVR_Unlock();
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"PbagUnlock");
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}
