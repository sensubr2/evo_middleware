/*****************************************************************************
*  Copyright (c) 1997  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Phase One API
*  Task/Module Name    :
*  File Name           :    APINVRAM.H
*  Author              :    David Cox
*  Originated          :
*
*  Description         :    API calls for NVRAM
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   bharathirajak  $$Date:   Jan 29 2007 17:15:02  $
*
******************************************************************************/

#ifndef APINVRAM_INCLUDED
#define APINVRAM_INCLUDED

/*! \file apinvram.h
 *  \brief API for NVRAM module
 *
 *  This NVRAM module Provides interfaces for the NVRAM operations to the Application .
 *
 */

#ifdef NVRAM_MANAGER_SUPPORTED

/*! \ingroup apinvram_typedefs
 * @{
 */
/*! \brief  Type of return Status if not defined anywhere else */
#if !defined(APITYPE_H)&& !defined(CAHDIVER_HEADER) && !defined(DEBUGLOG_HEADER)
typedef USHORT STATUS;  /* included, if not available */
#endif
/*! @}  */

/*! \ingroup apinvram_enums
 * @{
 */
/*! \brief  This enumerated data type lists the NVRAM Area types supported */
typedef enum
{

#ifndef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT

#ifndef CA_AREA_NVRAM
   CA_AREA_NVRAM        = 1,
#endif

   MIN_NVRAM_AREA_TYPE   = CA_AREA_NVRAM,   /*!< Minimum NVRAM area type is set to CA NVRAM area */

#ifndef EMAIL_AREA_NVRAM
   EMAIL_AREA_NVRAM     = 2,
#endif

#ifndef CHAINING_AREA_NVRAM
   CHAINING_AREA_NVRAM  = 3,
#endif

#ifndef IVG_AREA_NVRAM
   IVG_AREA_NVRAM       = 4,
#endif

#ifndef XTV_AREA_NVRAM
   XTV_AREA_NVRAM       = 5,
#endif
   HOST_CFG_AREA_NVRAM  = 6,
   SE_AREA_NVRAM        = 7,
   DRM_AREA_NVRAM       = 8,
   CI_CASM_AREA_NVRAM   = 9,
   EPG_AREA_NVRAM       = 10,
   /* Added newly to support more number of component area(>10) */
   CASM_AREA_NVRAM      = 11,
   VGS_AREA_NVRAM       = 12,
   AREA_RESERVED_2      = 13,
   AREA_RESERVED_3      = 14,
   AREA_RESERVED_4      = 15,
   AREA_RESERVED_5      = 16,
   AREA_RESERVED_6      = 17,
   AREA_RESERVED_7      = 18,
   AREA_RESERVED_8      = 19,
   AREA_RESERVED_9      = 20,
   AREA_RESERVED_10     = 21,
   AREA_RESERVED_11     = 22,
#else
   AREA_RESERVED_1      = 1,
   MIN_NVRAM_AREA_TYPE  = AREA_RESERVED_1,   /*!< Minimum NVRAM area type is set to AREA_RESERVED_1 */
   AREA_RESERVED_2      = 2,
   AREA_RESERVED_3      = 3,
   AREA_RESERVED_4      = 4,
   AREA_RESERVED_5      = 5,
   HOST_CFG_AREA_NVRAM  = 6,
   SE_AREA_NVRAM        = 7,
   DRM_AREA_NVRAM       = 8,
   CI_CASM_AREA_NVRAM   = 9,
   EPG_AREA_NVRAM       = 10,
   /* Added newly to support more number of component area(>10) */
   CASM_AREA_NVRAM      = 11,
   VGS_AREA_NVRAM       = 12,
   AREA_RESERVED_7      = 13,
   AREA_RESERVED_8      = 14,
   AREA_RESERVED_9      = 15,
   AREA_RESERVED_10     = 16,
   AREA_RESERVED_11     = 17,
   /* Area types 18 to 22 are reserved for verifier components and shall not be used by any component */
   VERIFIER_STATIC_SLOT_IDX_START_OFFSET = AREA_RESERVED_11,
#ifdef CA_AREA_NVRAM
    #undef CA_AREA_NVRAM
#endif

#ifdef EMAIL_AREA_NVRAM
    #undef EMAIL_AREA_NVRAM
#endif

#ifdef CHAINING_AREA_NVRAM
    #undef CHAINING_AREA_NVRAM
#endif

#ifdef IVG_AREA_NVRAM
    #undef IVG_AREA_NVRAM
#endif

#ifdef XTV_AREA_NVRAM
    #undef XTV_AREA_NVRAM
#endif
   CA_AREA_NVRAM               = 18,
   MAX_DYNAMIC_NVRAM_AREA_TYPE = CA_AREA_NVRAM,
   MIN_STATIC_AREA_TYPE        = CA_AREA_NVRAM,
   EMAIL_AREA_NVRAM            = 19,
   CHAINING_AREA_NVRAM         = 20,
   IVG_AREA_NVRAM              = 21,
   XTV_AREA_NVRAM              = 22,
#endif

   MAX_NVRAM_AREA_TYPE  = 23
} NVRAM_AREA_TYPE;
/*! @}  */

#ifdef ENABLE_NVM_DEBUG_PROFILE
    #define NVRAM_EPG_FIELD_NAME_MAX_CHAR 40
#endif

/*! \ingroup apinvram_defines
 * @{
 */
/* Initial version of NVM manager can support only 10 component areas, due to limitation
* in its structure. if we add component area's more than 10, then it will overwrite f_nvm_used
* value and etc., Which finally results in failure to retreive the data correctly.
*/
#define MAX_NVRAM_AREAS    (10)         /*!< A maximum of 10 NVRAM areas are supported */
/*! @}  */

/*! \ingroup apinvram_manager_functions
 * @{
 */

 /*****************************************************************************
 *
 *  Function Name : APIRequestNVRAM
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function will request a block of NVRAM memory.
 *
 *  \param[in]              nvram_area_type     Unique ID for NVRAM area type
 *  \param[in]              number_bytes        NVRAM size to be allocated
 *
 *  \return                 STATUS              OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/
 STATUS APIRequestNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT number_bytes);

 /*****************************************************************************
 *
 *  Function Name : APIResizeNVRAM
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function will resize ( increase / decrease) an
 *                          existing block of NVRAM memory.
 *
 *  \param[in]              nvram_area_type     Unique ID for NVRAM area type
 *  \param[in]              number_bytes        New NVRAM size for which the
 *                                              existing block should be altered
 *
 *  \return                 STATUS              OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/
 STATUS APIResizeNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT number_bytes);
 
 /*****************************************************************************
 *
 *  Function Name : APIReadNVRAM
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function reads data from an area of NVRAM that has been reserved using the function InitRequestNVRAM.
 *
 *  \param[in]              nvram_area_type     Unique ID for NVRAM area type
 *  \param[in]              addr                Offset from the start of the reserved area of NVRAM to start reading from.
 *  \param[in]              data_length         Number of bytes to read
 *  \param[out]             *data_addr          Pointer to the memory buffer to which read data is to be copied.
 *
 *  \return                 STATUS              OK, ERROR, PARAMETER_ERROR
 *
 ******************************************************************************/
 STATUS APIReadNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr);
 
 /*****************************************************************************
 *
 *  Function Name : APIWriteNVRAM
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function writes data to an area of NVRAM that
 *                          has been reserved using the function InitRequestNVRAM.
 *
 *  \param[in]              nvram_area_type     Unique ID for NVRAM area type Offset
 *  \param[in]              addr                from the start of the reserved area
 *                                              of NVRAM to start writing from.
 *  \param[in]              data_length         Number of bytes to write.
 *  \param[in]              *data_addr          Pointer to the memory buffer to
 *                                              which read data is to be copied.
 *
 *  \return                 STATUS              OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/
 STATUS APIWriteNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr);

#ifdef ENABLE_NVM_DEBUG_PROFILE

 /*****************************************************************************
 *
 *  Function Name : APIReadNVRAM_Debug
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function is same as APIReadNVRAM except that the EPG field(area) name is also passed as a char pointer. This is used for NVRAM profiling
 *
 *  \param[in]              nvram_area_type     Unique ID for NVRAM area type
 *  \param[in]              addr                Offset from the start of the reserved area of NVRAM to start reading from.
 *  \param[in]              data_length         Number of bytes to read
  * \param[in]              field_name         Char pointer to the EPG field(area)name
 *  \param[out]             *data_addr          Pointer to the memory buffer to which read data is to be copied.
 *
 *  \return                 STATUS              OK, ERROR, PARAMETER_ERROR
 *
 ******************************************************************************/
 STATUS APIReadNVRAM_Debug(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr, const UBYTE * field_name);

 
 /*****************************************************************************
 *
 *  Function Name : APIWriteNVRAM_Debug
 *
 ******************************************************************************/ 
 /*!
 *  \brief                  This function is same as APIWriteNVRAM except that the EPG field(area) name is also passed as a char pointer. This is used for NVRAM profiling
 *
 *  \param[in]              nvram_area_type     Unique ID for NVRAM area type Offset
 *  \param[in]              addr                from the start of the reserved area
 *                                              of NVRAM to start writing from.
 *  \param[in]              data_length         Number of bytes to write.
 *  \param[in]              *data_addr          Pointer to the memory buffer to
 *                                              which read data is to be copied.
 *  \param[in]              field_name          Char pointer to the EPG field(area)name
 *
 *  \return                 STATUS              OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/
 STATUS APIWriteNVRAM_Debug(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr, const UBYTE * field_name);

#endif

 /*****************************************************************************
 *
 *  Function Name : APICalculateNVRAMAreaChecksum
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function calculates the checksum for the
 *                          reserved NVRAM area of given type.
 *
 *  \param[in]              nvram_area_type     Unique ID for NVRAM area type
 *
 *  \return                 checksum of nvram_area_type area
 *
 ******************************************************************************/
ULONG APICalculateNVRAMAreaChecksum(NVRAM_AREA_TYPE nvram_area_type);

 /*****************************************************************************
 *
 *  Function Name : APICalculateNVRAMBlockChecksum
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function calculates the checksum for the
 *                          reserved NVRAM area of given type.
 *
 *  \param[in]              nvram_area_type     Unique ID for NVRAM area type
 *  \param[in]              addr                Offset from the start of the reserved
 *                                              area of NVRAM to start reading from.
 *  \param[in]              length              Number of NVRAM bytes to be read
 *
 *  \return                 checksum of nvram_area_type area block
 *
 ******************************************************************************/
ULONG APICalculateNVRAMBlockChecksum(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT length);

 /*****************************************************************************
 *
 *  Function Name : APIGetNVRAMSize
 *
 ******************************************************************************/
 /*!
 *  \brief                  This API will be used by Application to get the NVRAM
 *                          size of the given area type.It is defined only for
 *                          Core 4.0 with NVRAM_MANAGER_SUPPORTED feature.
 *
 *  \param[in]              area_type           Specifies the NVRAM area type for
 *                                              which the NVRAM size is required.
 *  \param[out]             *size               Core fills this parameter with
 *                                              size of NVRAM for given area type.
 *                                              It will be updated only if API
 *                                              return status is OK.
 *
 *  \return                 STATUS              OK     - If the size for the given
 *                                                       area type is found and is
 *                                                       set in size parameter.
 *                                              NOT_OK - If there was
 *                                                       invalid parameter.
 *
 ******************************************************************************/
STATUS APIGetNVRAMSize(NVRAM_AREA_TYPE area_type, USHORT *size);

 /*****************************************************************************
 *
 *  Function Name : APIRequestNVRAMEx
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function is called to reserve chunk of
 *                          NVRAM area for a specified component.
 *
 *  \param[in]              nvram_area_type     Unique ID for NVRAM area type
 *                          number_bytes        number of bytes to be reserved
 *
 *  \return                 OK success.
 *                          ERROR failure.
 *                          ILLEGAL_PARAMETER if the input arguments wrong.
 *
 ******************************************************************************/
 STATUS APIRequestNVRAMEx(NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes);

 /*****************************************************************************
 *
 *  Function Name : APIReadNVRAMEx
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function reads chunk of data to NVRAM
 *                          for a specified area
 *
 *  \param[in]              nvram_area_type     Unique ID for NVRAM area type
 *                          addr - offset from in which to read
 *                          data_length - the size to be read
 *                          data_addr - pointer to the user buffer from which data to be copied from NVRAM.
 *
 *  \return                 OK success.
 *                          ERROR failure.
 *                          ILLEGAL_PARAMETER if the input arguments wrong.
 *
 ******************************************************************************/
 STATUS APIReadNVRAMEx(NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length, void *data_addr);

 /*****************************************************************************
 *
 *  Function Name : APIWriteNVRAMEx
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function writes chunk of data to NVRAM
 *                          for a specified area
 *
 *  \param[in]              nvram_area_type     Unique ID for NVRAM area type
 *                          addr - offset from in which to write
 *                          data_length - the size to be write
 *                          data_addr - pointer to the user buffer from which data to be written to NVRAM.
 *
 *  \return                 OK success.
 *                          ERROR failure.
 *                          ILLEGAL_PARAMETER if the input arguments wrong.
 *
 ******************************************************************************/
 STATUS APIWriteNVRAMEx(NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length, void *data_addr);

 /*****************************************************************************
 *
 *  Function Name : APIResizeNVRAMEx
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function may be called when a further request
 *                          for an NVRAM area fails, eg a request to increase
 *                          the allocation. This functions would resize the
 *                          area in question and rearrange the existing
 *                          physical allocations
 *
 *  \param[in]              nvram_area_type     unique ID for NVRAM area type
 *                          number_bytes        the new size required
 *
 *  \return                 OK success.
 *                          ERROR failure.
 *                          ILLEGAL_PARAMETER if the input arguments wrong.
 *
 ******************************************************************************/
 STATUS APIResizeNVRAMEx(NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes);

 /*****************************************************************************
 *
 *  Function Name : APICalculateNVRAMAreaChecksumEx
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function calculates the checksum for specified area.
 *
 *  \param[in]              nvram_area_type     Unique ID for NVRAM area type
 *
 *  \return                 checksum of nvram_area_type area
 *
 ******************************************************************************/
 ULONG APICalculateNVRAMAreaChecksumEx(NVRAM_AREA_TYPE nvram_area_type);

 /*****************************************************************************
 *
 *  Function Name : APICalculateNVRAMBlockChecksumEx
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function calculates the checksum for the
 *                          specified region with in area.
 *
 *  \param[in]              nvram_area_type     Unique ID for NVRAM area type
 *                          addr - start of the block to be calculated with in the area specified.
 *                          length - size of the block to be calculated
 *
 *  \return                 checksum of nvram_area_type area
 *
 ******************************************************************************/
 ULONG APICalculateNVRAMBlockChecksumEx(NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG length);

 /*****************************************************************************
 *
 *  Function Name : APIGetNVRAMSizeEx
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function  gets the NVRAM size of the requested area.
  *
 *  \param[in]              nvram_area_type - Unique ID for NVRAM area type
 *  \param[out]             *size - NVRAM size for the given area type.
 *
 *  \return                 OK - If the area type was found.
 *                          NOT_OK - If the invalid parameters.
 *                          FEATURE_NOT_SUPPORTED - if this feature is not supported
 *
 ******************************************************************************/
 STATUS APIGetNVRAMSizeEx(NVRAM_AREA_TYPE area_type, ULONG *size);

 /*****************************************************************************
 *
 *  Function Name : APIGetNvmManagerCorruptionStatus
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function reads the corruption status of given type.
 *
 *  \param[in]              area_type           Unique ID for NVRAM area type
 *  \param[out]             *corruption_status  Pointer to corruption status
 *
 *  \return                 STATUS              OK, NOT_OK
 *
 ******************************************************************************/
 STATUS APIGetNvmManagerCorruptionStatus(NVRAM_AREA_TYPE area_type, BOOLEAN *corruption_status);

 /*****************************************************************************
 *
 *  Function Name : APIEraseNvramComponentArea
 *
 ******************************************************************************/
 /*!
 *  \brief                  This API is used to erase the Core (CI and Host Config), 
 *							Verifier (CASM, IVG, Bmail and Chaining) and DRM nvram 
 *							component area. This function return the nvram component
 *							area erase status.
 *
 *  \param[in]              nvram_area_type     Unique ID for NVRAM area type
 *
 *  \return                 STATUS      OK				 : Erase is SUCCESS
 *										NOT_OK			 : Erase is Not successful
 *										ILLEGAL_PARAMETER: One or more parameters is erroneous
 *
 ******************************************************************************/
 STATUS APIEraseNvramComponentArea(NVRAM_AREA_TYPE nvram_area_type);

 /*****************************************************************************
 *
 *  Function Name : APIResetNvmManagerCorruptionStatus
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function resets the corruption status of given type.
 *
 *  \param[in]              area_type     Unique ID for NVRAM area type
 *
 *  \return                 STATUS              OK, NOT_OK
 *
 ******************************************************************************/
 STATUS APIResetNvmManagerCorruptionStatus(NVRAM_AREA_TYPE area_type);

/*! @}  */
#else /* !NVRAM_MANAGER_SUPPORTED */

/*! \ingroup apinvram_functions
 * @{
 */

 /*****************************************************************************
 *
 *  Function Name : APIReadNVRAM
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function reads data from an area of NVRAM that
 *                          has been reserved using the function InitRequestNVRAM.
 *
 *  \param[in]              addr                Offset from the start of the
 *                                              reserved area of NVRAM to start
 *                                              reading from.
 *  \param[in]              data_length         Number of bytes to read
 *  \param[out]             *data_addr          Pointer to the memory buffer to
 *                                              which read data is to be copied.
 *
 *  \return                 STATUS              OK, ERROR, PARAMETER_ERROR
 *
 ******************************************************************************/
extern STATUS APIReadNVRAM (USHORT addr, USHORT data_length, void *data_addr);

 /*****************************************************************************
 *
 *  Function Name : APIWriteNVRAM
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function writes data to an area of NVRAM that
 *                          has been reserved using the function InitRequestNVRAM.
 *
 *  \param[in]              addr                Offset from the start of the
 *                                              reserved area of NVRAM to start
 *                                              writing from.
 *  \param[in]              data_length         Number of bytes to write.
 *  \param[in]              *data_addr          Pointer to the memory buffer to
 *                                              which read data is to be copied.
 *
 *  \return                 STATUS              OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/
extern STATUS APIWriteNVRAM (USHORT addr, USHORT data_length, void *data_addr);
/*! @}  */

#endif /* NVRAM_MANAGER_SUPPORTED */

#endif /* #ifndef APINVRAM_INCLUDED */
