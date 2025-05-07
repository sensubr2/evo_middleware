/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV - API 4
*  Task/Module Name    :  API SECTION FILTER
*  File Name           :  apisectn.h
*  Author              :  Jason Cui
*  Originated          :  24-Jun-2013
*
*  Description         :
*                      :
*
******************************************************************************/

#ifndef _API_SECTN_INCLUDED_
#define _API_SECTN_INCLUDED_


/*! \file apisectn.h
 *  \brief  Header file for the API functions related to the section filter feature
 *          implemented in Core.
 *
 * 1. All the requests via this API shall be always allocated a section filter
 *    at SYSTEM_PRIORITY in DBMAN.
 *
 * 2. This API shall be used by the application with caution;
 *    only when absolutely necessary. 
 * 
 * 3. As per the current implementation Application SHALL NOT USE this 
 *    API to request for DVB standard tables. IT SHALL BE MANAGED INTERNALLY BY CORE.
 * 
 * 4. This whole feature is under a feature diversity with corresponding change in DBMAN
 *    also implemented in new files. Changes in existing files are only related to
 *    addition, initialisation & access of tables using the existing generic calls.
 */

/**************
 *  Defines   *
 **************/

/*! \ingroup apisectn_limit_value_defines
 * @{
 */

/*! \brief Maximum number of sections that shall be handled per request. */
#define MAX_NUM_SECTIONS_PER_REQUEST ( 20 )

/*! \brief Maximum number of simulataneous requests that shall be handled in Core
 * 
 * IMPORTANT NOTE OF CAUTION!!!!!
 * 
 * There are limited number of section filter in the system, So it is HIGHLY 
 * RECOMMENDED not to  configure this value without the knowledge of 
 * Core team developers. 
 *
 */
#ifndef MAX_NUM_SECTION_REQUESTS 
#define MAX_NUM_SECTION_REQUESTS     ( 5 )
#endif 

/*! @} */

/**************
 *  structs   *
 **************/

/*! \ingroup apisectn_struct_enum
 * @{
 */

/*! \brief The filter type for a filter request;used in #APIStartSectionFiltering */
typedef enum _FILTER_TYPE_
{
    FILTER_TYPE_SIMPLE,
    FILTER_TYPE_RING,
    FILTER_TYPE_TABLE
}FILTER_TYPE;

/*! \brief The status returned to caller for a section request;used in #REQUEST_NOTIFICATION */
typedef enum _FILTER_STATUS_
{
    FILTER_STATUS_SECTION_ACQUIRED      = 0x01,
    FILTER_STATUS_TIMED_OUT             = 0x02,
    FILTER_STATUS_END_OF_ACQUISITION    = 0x03,
    FILTER_STATUS_INVALID               = 0x04
}FILTER_STATUS;

/*! \brief The input parameter structure for a filter request;used in #APIStartSectionFiltering */
typedef struct _FILTER_PARAMS_
{
    UBYTE value[12];
    UBYTE mask[12];
    UBYTE mode[12];
    ULONG timeout;
    USHORT pid;
    USHORT num_of_sections; /* 1-Simple Filter; n-Ring Filter */
}FILTER_PARAMS;

/*! \brief The callback function type to be registered by the user;used in #APIStartSectionFiltering */
typedef void (*REQUEST_NOTIFICATION)(TAG tag, USHORT slot_number, FILTER_STATUS status, USHORT size);

/*! @} */

/**************
 *  Protos    *
 **************/
/************************************************************************
* API SECTN FUNCTION PROTOTYPES
************************************************************************/
/*! \ingroup apisectn_functions
 * @{
 */

/*********************************************************************
 * Function: APIStartSectionFiltering

 ************************************************************************/
 /*!
 *
 * \brief      This API is called by the application to start a section
 *             filtering. 
 *
 * \param[in]  FILTER_PARAMS        Filter parameters to acquire the required
 *                                  section(s). Refer to #FILTER_PARAMS
 *             FILTER_TYPE          type of filtering. refer to #FILTER_TYPE
 *             REQUEST_NOTIFICATION callback function for notifications.
 *
 * \param[out] TAG Handle for all future references 
 *
 * \return     ILLEGAL_PARAMETER = one or more params are invalid
 *             OK                = when the request is successful.
 *             ERROR             = some error occured, request failed
 *
 *********************************************************************/
STATUS APIStartSectionFiltering(TAG *tag, FILTER_PARAMS *filter_params, FILTER_TYPE type, REQUEST_NOTIFICATION cb_fn);

/*********************************************************************
 * Function: APIStopSectionFiltering

 ************************************************************************/
 /*!
 *
 * \brief      This API is called by the application to start a section
 *             filtering.
 *
 * \param[in]  TAG To uniquely identify the request

 * \param[out] None
 *
 * \return     OK     = request success
 *             ERROR  = something is wrong
 *
 *********************************************************************/
STATUS APIStopSectionFiltering(TAG tag);

/*********************************************************************
 * Function: APIGetSectionLength

 ************************************************************************/
 /*!
 *
 * \brief      To Get the section length for a given section.
 *
 * \param[in]  TAG      To identify the unique request
 *             USHORT   To identify the section of interest
 * 
 * \param[out] USHORT   Returns the size of the corresponding section
 *
 * \return     OK      = success
 *             NOT_OK  = some parameter is invalid or something went wrong
 *
 *********************************************************************/
STATUS APIGetSectionLength(TAG tag, USHORT section_number, USHORT* size);

/*********************************************************************
 * Function: APIGetSectionData

 ************************************************************************/
 /*!
 *
 * \brief      To Get the section length for a given section.
 *
 * \param[in]  TAG      To identify the unique request
 *             USHORT   To identify the section of interest
 * 
 * \param[out] UBYTE*   Fill the section data to the pointer; memory shall be
 *                      allocated by the caler, not Core
 * \param[in/out] USHORT* Application passes the size of the allocated buffer
 *                        Core shall return the actual size of data copied
 *
 * \return     OK      = success
 *             NOT_OK  = some parameter is invalid or something went wrong
 *
 *********************************************************************/
STATUS APIGetSectionData(TAG tag, USHORT section_number, UBYTE* section, USHORT* size);

/*********************************************************************
 * Function: APIFreeSections

 ************************************************************************/
 /*!
 *
 * \brief      Application calls this API to free all the sections
 *             corresponding to the given tag.
 *
 * \param[in]  TAG   To uniquely identify the request.
 * 
 * \param[out] None
 *
 * \return     OK    = success
 *             ERROR = something went wrong
 *
 *********************************************************************/
STATUS APIFreeSections(TAG tag);

/*********************************************************************
 * Function: APIGetTableIDFromSection

 ************************************************************************/
 /*!
 *
 * \brief      To Get the table id for a given section.
 *
 * \param[in]  TAG      To identify the unique request
 *             USHORT   To identify the section of interest
 * 
 * \param[out] UBYTE table id for the requested section
 *
 * \return     OK      = success
 *             NOT_OK  = some parameter is invalid or something went wrong
 *
 *********************************************************************/
STATUS APIGetTableIDFromSection(TAG tag, USHORT section_number, UBYTE* table_id);

/*********************************************************************
 * Function: APIFreeSectionInSlot

 ************************************************************************/
 /*!
 *
 * \brief      To free a particular section within a single request handle
 *
 * \param[in]  TAG      To identify the unique request
 *             USHORT   To identify the section of interest
 * 
 * \param[out] None
 *
 *
 * \return     OK      = success
 *             NOT_OK  = some parameter is invalid or something went wrong
 *
 *********************************************************************/
STATUS APIFreeSectionInSlot(TAG tag, USHORT slot_number);

/*********************************************************************
 * Function: APIValidSectionInSlot

 ************************************************************************/
/*!
*
* \brief      To free a particular section within a single request handle
*
* \param[in]  TAG      To identify the unique request
*             USHORT   To identify the section of interest
* 
* \param[out] BOOLEAN TRUE - if a valid section is present, else FALSE
*
*
* \return     OK      = success
*             NOT_OK  = some parameter is invalid or something went wrong
*
*********************************************************************/
STATUS APIValidSectionInSlot(TAG tag, USHORT slot_number, BOOLEAN *is_valid_section_present);

/*! @} */

#endif

