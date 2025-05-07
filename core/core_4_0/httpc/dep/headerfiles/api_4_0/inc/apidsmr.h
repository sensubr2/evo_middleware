
/*****************************************************************************
*  Copyright (c) 1997  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    API 2.5
*  Task/Module Name    :    DSMCC
*  File Name           :    apidsmR.h
*  Author              :    N.Howroyd
*  Originated          :
*
*  Description         :	  API functions for DSM Referernce Eng
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.0  $$Author:   TAYLORST  $$Date:   May 19 2000 09:10:34  $
*
******************************************************************************/
#ifndef APIDSMR_HEADER_INC
#define APIDSMR_HEADER_INC

/*! \file apidsmR.h
 *  
 * \brief API for DSM Referernce Eng.
 */


/**************
 *  Defines   *
 **************/

/*! \ingroup apidsmr_return_status
 * @{
 */
#define ERR_DSM_INVALID_OBJECT_NAME   (0x0100)
								/*!< Error due to Invalid object name of Data storage media(DSM) */
#define ERR_DSM_STARTUP_NOT_COMPLETE  (0x0101)
								/*!< Error due to incomplete Data storage media(DSM) start-up  */
#define ERR_DSM_INVALID_OBJ_REF       (0x0102)
								/*!< Error due to invalid object reference */
#define ERR_DSM_BUFFER_TOO_SMALL      (0x0103)
								/*!< Error due to small size  of DSM  */
#define ERR_DSM_AWAITING_OBJ_ACQ      (0x0104)
								/*!<  Error due to DSM object acquisition awaiting */

/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup apiofs_typedefs
 * @{
 */
/*! \brief   Object tags*/
typedef ULONG OBJ_TAG;
/*! @} */

/**************
 *  structs  *
 **************/
/*! \ingroup apidsmr_structs  
 * @{
 */
/*! \brief   payload associated with EV_DSM_OBJECT_ACQUIRED msg */
typedef struct pl_dsm_object_acquired
{
  OBJ_TAG object_tag;
  ULONG object_size;
  USHORT service_id;

}PL_DSM_OBJECT_ACQUIRED;
/*! @} */

/********************
 *  Function Prototypes   *
 ********************/
/*! \ingroup apidsmr_functions 
 * @{
 */

/****************************************************************************
 *
 *  Function Name : APIRequestDsmccObject
 *
 ******************************************************************************/
/*!
 *  \brief             This function is not yet implemented.
 *
 *  \param[]      *object_tag
 *  \param[]      *object_name
 *  \param[]      object_name_len
 *s
 *  \return         STATUS
 *    
 ******************************************************************************/
STATUS APIRequestDsmccObject(OBJ_TAG *object_tag, UBYTE *object_name, UBYTE object_name_len);
/****************************************************************************
 *
 *  Function Name : APIReadDsmccObject
 *
 ******************************************************************************/
/*!
 *  \brief             This function is not yet implemented.
 *
 *  \param[]      object_tag
 *  \param[]      *buffer
 *  \param[]      buffer_size
 *
 *  \return         STATUS
 *    
 ******************************************************************************/
STATUS APIReadDsmccObject(OBJ_TAG object_tag, UBYTE *buffer, ULONG buffer_size);
/*! @} */

#endif /* APIDSMR_HEADER_INC */


