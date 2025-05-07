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
typedef USHORT STATUS;	/* included, if not available */
#endif
/*! @}  */

/*! \ingroup apinvram_enums
 * @{
 */
/*! \brief  This enumerated data type lists the NVRAM Area types supported */
typedef enum
{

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

   SPARE1_AREA_NVRAM    = 6,
/*CASM area renamed to use it as Statistics Engine area as this area is unused as of now and this should be reverted back as 
soon as proper implementation for Statistics engine NURAM area is done*/
   SE_AREA_NVRAM		= 7,
   PSC_AREA_NVRAM		= 8,
   CI_CASM_AREA_NVRAM	= 9,
   EPG_AREA_NVRAM		= 10

} NVRAM_AREA_TYPE;
/*! @}  */

/*! \ingroup apinvram_defines
 * @{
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
