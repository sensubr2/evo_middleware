/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_cmdc_memdbg.h
 *  \brief Contains debug functions which tracks memory allocations done by DBO
 *         CMDC component during run-time.
 *
 *  This file contains debug functions to track the memory allocatione done by
 *  DBO CMDC Component. Memory allocation include SYSTEMSTRING, SYSTEMLOCATORS
 *  and memory allocated with in component pool.
 *  \author Nagarjuna Emani
 *
 */
#ifndef _DBO_CMDC_MEMDBG_H_
#define _DBO_CMDC_MEMDBG_H_

#ifdef ENABLE_DBO_CMDC_MEM_DBGS

/**
 * external functions
 */
extern SYSTEM_STATUS DBO_CMDC_MEMDBG_SYSTEMSTRING_Create(
                                        const uint8_t           *encodedString,
                                        uint8_t                 byteLength,
                                        SYSTEMSTRING_Encoding   encoding,
                                        SYSTEMLANG_ISO639       language,
                                        bool                    clonable,
                                        SYSTEMSTRING_Handle     *handle,
                                        const char              *funcName,
                                        uint32_t                lineNum
                                       );

extern SYSTEM_STATUS DBO_CMDC_MEMDBG_SYSTEMSTRING_CreateLong(
                                        const uint8_t           *encoded_string,
                                        uint16_t                byte_length,
                                        SYSTEMSTRING_Encoding   encoding,
                                        SYSTEMLANG_ISO639       language,
                                        bool                    clonable,
                                        SYSTEMSTRING_Handle     *handle,
                                        const char              *func_name,
                                        uint32_t                line_num
                                       );

extern SYSTEM_STATUS DBO_CMDC_MEMDBG_CMDC_API_Create_PropertyString(
                                        CMDC_API_Object_Handle  object_handle,
                                        uint32_t                property_id,
                                        uint32_t                lIndex,
                                        uint32_t                *numElmts,
                                        SYSTEMSTRING_Handle     *values,
                                        const char              *funcName,
                                        uint32_t                lineNum
                                       );

extern SYSTEM_STATUS DBO_CMDC_MEMDBG_SYSTEMSTRING_Destroy(
                                            SYSTEMSTRING_Handle handle,
                                            const char          *funcName,
                                            uint32_t            lineNum
                                           );

extern SYSTEM_STATUS DBO_CMDC_MEMDBG_SYSTEMLOCATOR_CreateEmpty(
                                        SYSTEMLOCATOR_Protocol  protocolType,
                                        SYSTEMLOCATOR_Type      objectType,
                                        SYSTEMLOCATOR_Handle    *handlePtr,
                                        const char              *funcName,
                                        uint32_t                lineNum
                                       );

extern SYSTEM_STATUS DBO_CMDC_MEMDBG_CMDC_API_Create_PropertyLocator(
                                    CMDC_API_Object_Handle  object_handle,
                                    uint32_t                property_id,
                                    uint32_t                index,
                                    uint32_t                *numElmts,
                                    SYSTEMLOCATOR_Handle    *values,
                                    const char              *funcName,
                                    uint32_t                lineNum
                                   );

extern SYSTEM_STATUS DBO_CMDC_MEMDBG_SYSTEMLOCATOR_Delete(
                                            SYSTEMLOCATOR_Handle    handle,
                                            const char              *funcName,
                                            uint32_t                lineNum
                                           );


/**
 * #defines
 */
#define SYSTEMSTRING_Create(STR,LEN,ENC,LNG,CLN,HDL)    DBO_CMDC_MEMDBG_SYSTEMSTRING_Create(STR,LEN,ENC,LNG,CLN,HDL,__func__,__LINE__)
#define SYSTEMSTRING_CreateLong(STR,LEN,ENC,LNG,CLN,HDL)    DBO_CMDC_MEMDBG_SYSTEMSTRING_CreateLong(STR,LEN,ENC,LNG,CLN,HDL,__func__,__LINE__)
#define CMDC_API_Create_PropertyString(OBJ,PROP,INDX,NUM,VAL)   DBO_CMDC_MEMDBG_CMDC_API_Create_PropertyString(OBJ,PROP,INDX,NUM,VAL,__func__,__LINE__)
#define SYSTEMSTRING_Destroy(HDL)   DBO_CMDC_MEMDBG_SYSTEMSTRING_Destroy(HDL,__func__,__LINE__)

#define SYSTEMLOCATOR_CreateEmpty(PRO,TYP,HDL)  DBO_CMDC_MEMDBG_SYSTEMLOCATOR_CreateEmpty(PRO,TYP,HDL,__func__,__LINE__)
#define CMDC_API_Create_PropertyLocator(OBJ,PROP,INDX,NUM,VAL)  DBO_CMDC_MEMDBG_CMDC_API_Create_PropertyLocator(OBJ,PROP,INDX,NUM,VAL,__func__,__LINE__)
#define SYSTEMLOCATOR_Delete(HDL)   DBO_CMDC_MEMDBG_SYSTEMLOCATOR_Delete(HDL,__func__,__LINE__)

#endif  /* ENABLE_DBO_CMDC_MEM_DBGS */

#endif  /* _DBO_CMDC_MEMDBG_H_ */

