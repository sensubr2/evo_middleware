/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_cmdc_memdbg.c
 *  \brief Contains debug functions which tracks memory allocations done by DBO
 *         CMDC component during run-time.
 *
 *  This file contains debug functions to track the memory allocatione done by
 *  DBO CMDC Component. Memory allocation include SYSTEMSTRING, SYSTEMLOCATORS
 *  and memory allocated with in component pool.
 *  \author Nagarjuna Emani
 *
 */
#ifdef ENABLE_DBO_CMDC_MEM_DBGS

/**
 * Header file inclusions
 */
#include "system_common.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "cmdc_api_pb.h"
#include "dbo_cmdc_memdbg.h"


/**
 * #defines
 */
#define DBO_CMDC_MEMDBG_LOG(log)    printf log; printf("\n")

/* SystemString related */
#undef SYSTEMSTRING_Create
#undef SYSTEMSTRING_CreateLong
#undef CMDC_API_Create_PropertyString
#undef SYSTEMSTRING_Destroy
/* SystemLocator related */
#undef SYSTEMLOCATOR_CreateEmpty
#undef CMDC_API_Create_PropertyLocator
#undef SYSTEMLOCATOR_Delete


/**
 * Function definitions
 */
/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_MEMDBG_SYSTEMSTRING_Create
 *  Description   : This is a debug function that will be hooked only when
 *                  component is built with debug prints for memory is enabled.
 *                  This function is just wrapper around SYSTEMSTRING_Create
 *                  and prints a debug when systemstring creation is succeded.
 *  Parameters    : Same as SYSTEMSTRING_Create function except it accepts
 *                  funcation name and line number as arguments.
 *  Changes       :
 *  Returns       : Same as SYSTEMSTRING_Create function.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_MEMDBG_SYSTEMSTRING_Create(
                                        const uint8_t           *encodedString,
                                        uint8_t                 byteLength,
                                        SYSTEMSTRING_Encoding   encoding,
                                        SYSTEMLANG_ISO639       language,
                                        bool                    clonable,
                                        SYSTEMSTRING_Handle     *handle,
                                        const char              *funcName,
                                        uint32_t                lineNum
                                       )
{
    SYSTEM_STATUS   ret_status = SYSTEMSTRING_STATUS_FAILED;

    ret_status = SYSTEMSTRING_Create(encodedString,
                                     byteLength,
                                     encoding,
                                     language,
                                     clonable,
                                     handle
                                    );
    if(SYSTEMSTRING_STATUS_OK == ret_status)
    {
        DBO_CMDC_MEMDBG_LOG(("F:%s L:%u MEMDBG SystemString Alloc Handle= 0x%X",
                             funcName, lineNum, *handle));
    }

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_MEMDBG_SYSTEMSTRING_CreateLong
 *  Description   : This is a debug function that will be hooked only when
 *                  component is built with debug prints for memory is enabled.
 *                  This function is just wrapper around SYSTEMSTRING_CreateLong
 *                  and prints a debug when systemstring creation is succeded.
 *  Parameters    : Same as SYSTEMSTRING_CreateLong function except it accepts
 *                  funcation name and line number as arguments.
 *  Changes       :
 *  Returns       : Same as SYSTEMSTRING_CreateLong function.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_MEMDBG_SYSTEMSTRING_CreateLong(
                                        const uint8_t           *encoded_string,
                                        uint16_t                byte_length,
                                        SYSTEMSTRING_Encoding   encoding,
                                        SYSTEMLANG_ISO639       language,
                                        bool                    clonable,
                                        SYSTEMSTRING_Handle     *handle,
                                        const char              *func_name,
                                        uint32_t                line_num
                                       )
{
    SYSTEM_STATUS   ret_status = SYSTEMSTRING_STATUS_FAILED;

    ret_status = SYSTEMSTRING_CreateLong(encoded_string,
                                         byte_length,
                                         encoding,
                                         language,
                                         clonable,
                                         handle
                                        );
    if(SYSTEMSTRING_STATUS_OK == ret_status)
    {
        DBO_CMDC_MEMDBG_LOG(("F:%s L:%u MEMDBG SystemString Alloc Handle= 0x%X",
                             func_name, line_num, *handle));
    }

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_MEMDBG_CMDC_API_Create_PropertyString
 *  Description   : This is a debug function that will be hooked only when
 *                  component is built with debug prints for memory is enabled.
 *                  This function is just wrapper around CMDC_API_Create_PropertyString
 *                  and prints a debug when systemstring creation is succeded.
 *  Parameters    : Same as CMDC_API_Create_PropertyString function except it
 *                  accepts funcation name and line number as arguments.
 *  Changes       :
 *  Returns       : Same as CMDC_API_Create_PropertyString function.
 *  Note          : CMDC_API_Create_PropertyString() function doesn't create
 *                  systemstring property as such, but it clones the systemstring
 *                  value and gives the cloned handle to client. Debug prints
 *                  added for cloning or creation are same.
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_MEMDBG_CMDC_API_Create_PropertyString(
                                        CMDC_API_Object_Handle  object_handle,
                                        uint32_t                property_id,
                                        uint32_t                lIndex,
                                        uint32_t                *numElmts,
                                        SYSTEMSTRING_Handle     *values,
                                        const char              *funcName,
                                        uint32_t                lineNum
                                       )
{
    uint32_t        indx = 0U;
    SYSTEM_STATUS   ret_status = CMDC_API_STATUS_FAILED;

    ret_status = CMDC_API_Create_PropertyString(object_handle,
                                                property_id,
                                                lIndex,
                                                numElmts,
                                                values
                                               );
    if(CMDC_API_STATUS_OK == ret_status)
    {
        for(indx = 0U; indx < *numElmts; ++indx)
        {
            DBO_CMDC_MEMDBG_LOG(("F:%s L:%u MEMDBG SystemString Alloc Handle= 0x%X", 
                                 funcName, lineNum, values[indx]));
        }
    }

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_MEMDBG_SYSTEMSTRING_Destroy
 *  Description   : This is a debug function that will be hooked only when
 *                  component is built with debug prints for memory is enabled.
 *                  This function is just wrapper around SYSTEMSTRING_Destroy
 *                  and prints a debug when systemstring destruction is succeded.
 *  Parameters    : Same as SYSTEMSTRING_Destroy function except it accepts
 *                  funcation name and line number as arguments.
 *  Changes       :
 *  Returns       : Same as SYSTEMSTRING_Destroy function.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_MEMDBG_SYSTEMSTRING_Destroy(
                                            SYSTEMSTRING_Handle handle,
                                            const char          *funcName,
                                            uint32_t            lineNum
                                           )
{
    SYSTEM_STATUS   ret_status = SYSTEMSTRING_STATUS_FAILED;

    ret_status = SYSTEMSTRING_Destroy(handle);
    if(SYSTEMSTRING_STATUS_OK == ret_status)
    {
        DBO_CMDC_MEMDBG_LOG(("F:%s L:%u MEMDBG SystemString Free Handle= 0x%X",
                             funcName, lineNum, handle));
    }

    return ret_status;
}


/* SYSTEMLOCATOR related debug functions */
/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_MEMDBG_SYSTEMLOCATOR_CreateEmpty
 *  Description   : This is a debug function that will be hooked only when
 *                  component is built with debug prints for memory is enabled.
 *                  This function is just wrapper around SYSTEMLOCATOR_CreateEmpty
 *                  and prints a debug when systemlocator creation is succeded.
 *  Parameters    : Same as SYSTEMLOCATOR_CreateEmpty function except it accepts
 *                  funcation name and line number as arguments.
 *  Changes       :
 *  Returns       : Same as SYSTEMLOCATOR_CreateEmpty function.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_MEMDBG_SYSTEMLOCATOR_CreateEmpty(
                                        SYSTEMLOCATOR_Protocol  protocolType,
                                        SYSTEMLOCATOR_Type      objectType,
                                        SYSTEMLOCATOR_Handle    *handlePtr,
                                        const char              *funcName,
                                        uint32_t                lineNum
                                       )
{
    SYSTEM_STATUS   ret_status = SYSTEMLOCATOR_STATUS_FAILED;

    ret_status = SYSTEMLOCATOR_CreateEmpty(protocolType,
                                           objectType,
                                           handlePtr
                                          );
    if((SYSTEMLOCATOR_STATUS_OK == ret_status) &&
       (SYSTEMLOCATOR_ILLEGAL_HANDLE != *handlePtr) &&
       (SYSTEMLOCATOR_NULL_HANDLE != *handlePtr)
       )
    {
        DBO_CMDC_MEMDBG_LOG(("F:%s L:%u MEMDBG SystemLocator Alloc Handle= 0x%X",
                             funcName, lineNum, *handlePtr));
    }

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_MEMDBG_CMDC_API_Create_PropertyLocator
 *  Description   : This is a debug function that will be hooked only when
 *                  component is built with debug prints for memory is enabled.
 *                  This function is just wrapper around CMDC_API_Create_PropertyLocator
 *                  and prints a debug when systemlocator creation is succeded.
 *  Parameters    : Same as CMDC_API_Create_PropertyLocator function except it
 *                  accepts funcation name and line number as arguments.
 *  Changes       :
 *  Returns       : Same as CMDC_API_Create_PropertyLocator function.
 *  Note          : CMDC_API_Create_PropertyLocator() function doesn't create
 *                  systemlocator property as such, but it clones the systemlocator
 *                  value and gives the cloned handle to client. Debug prints
 *                  added for cloning or creation are same.
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_MEMDBG_CMDC_API_Create_PropertyLocator(
                                    CMDC_API_Object_Handle  object_handle,
                                    uint32_t                property_id,
                                    uint32_t                index,
                                    uint32_t                *numElmts,
                                    SYSTEMLOCATOR_Handle    *values,
                                    const char              *funcName,
                                    uint32_t                lineNum
                                   )
{
    uint32_t        indx = 0U;
    SYSTEM_STATUS   ret_status = CMDC_API_STATUS_FAILED;

    ret_status = CMDC_API_Create_PropertyLocator(object_handle,
                                                 property_id,
                                                 index,
                                                 numElmts,
                                                 values
                                                );
    if(CMDC_API_STATUS_OK == ret_status)
    {
        for(indx = 0U; indx < *numElmts; ++indx)
        {
            DBO_CMDC_MEMDBG_LOG(("F:%s L:%u MEMDBG SystemLocator Alloc Handle= 0x%X",
                                 funcName, lineNum, values[indx]));
        }
    }

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_MEMDBG_SYSTEMLOCATOR_Delete
 *  Description   : This is a debug function that will be hooked only when
 *                  component is built with debug prints for memory is enabled.
 *                  This function is just wrapper around SYSTEMLOCATOR_Delete
 *                  and prints a debug when systemlocator destruction is succeded.
 *  Parameters    : Same as SYSTEMLOCATOR_Delete function except it accepts
 *                  funcation name and line number as arguments.
 *  Changes       :
 *  Returns       : Same as SYSTEMLOCATOR_Delete function.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_MEMDBG_SYSTEMLOCATOR_Delete(
                                            SYSTEMLOCATOR_Handle    handle,
                                            const char              *funcName,
                                            uint32_t                lineNum
                                           )
{
    SYSTEM_STATUS   ret_status = SYSTEMLOCATOR_STATUS_FAILED;

    ret_status = SYSTEMLOCATOR_Delete(handle);
    if(SYSTEMLOCATOR_STATUS_OK == ret_status)
    {
        DBO_CMDC_MEMDBG_LOG(("F:%s L:%u MEMDBG SystemLocator Free Handle= 0x%X",
                             funcName, lineNum, handle));
    }

    return ret_status;
}


/*******************************************************************************
 ********************* FINDING MEMORY LEAK OR DOUBLE FREE **********************
 *******************************************************************************
 *
 * 1) Capture the log with ENABLE_DBO_CMDC_MEM_DBGS enabled. Assume log file as log.txt
 *    Please don't modify the format of the debug prints. Below metioned script
 *    commands needs modification if changed the format of the debug.
 * 2) Suppose if you want to findout the memory leaks caused in SYSTEMSTRING
 *    module by this component, run the following command on linux PC
 *    'cat log.txt | grep -i "SystemString" | grep -v "Free" | awk '{print $7}' | sort -n > ./Allocated.txt'
 *    This command separates all the pointers allocated in sorted order into a file.
 * 3) Now run the following command to separate freed pointers
 *    'cat log.txt | grep -i "SystemString" | grep -i "Free" | awk '{print $7}' | sort -n > ./Free.txt'
 * 4) Now compare both the files Allocated.txt and Free.txt using some diff tool
 *    (i)Extra entries in Allocated.txt gives the pointers that are allocated
 *       but not freed. Search for the pointer in original log file to find the
 *       function and line at which the pointer is created.
 *    (ii)Extra entries in Free.txt gives the pointers that are double-freed.
 *        Search for the pointer in original log file to find the function and
 *        line at which the pointer is freed.
 *
 * 5) The same process can be used to findout any leaks in SYSTEMLOCATOR. String
 *    that needs to be grep'd is SystemLocator.
 *
 * 6) If you want to perform this operation in one go for both SYSTEMSTRING and
 *    SYSTEMLOCATOR, string that needes to be grep'd is MEMDBG
 *
 */

#endif  /* ENABLE_DBO_CMDC_MEM_DBGS */

