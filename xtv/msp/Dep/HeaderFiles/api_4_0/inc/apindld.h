/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    API
*  Task/Module Name    :    APPLICATION-DOWNLOAD INTERFACE
*  File Name           :    APINDLD.H
*  Author              :    David Cox
*  Originated          :    
*
*  Description         :    Defines Application-Download Interface for 
*                      :    foreground download support
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   TAYLORST  $$Date:   May 19 2000 09:10:32  $
*
******************************************************************************/

#ifndef APINDLD_INCLUDED
#define APINDLD_INCLUDED

/*! \file apindld.h
 *  
 *  \brief API for Defines Application.
 *
 *  This file defines application for Download Interface for foreground download support.
 */

/**************
 *  Defines   *
 **************/

/*! \ingroup apindld_defines 
 * @{
 */
#define EV_NEW_FG_DLD_AVAILABLE       (0x00048001UL)
                                 /*!< Event for new foreground download available */
/*! @} */

/**************
*  typedefs  *
**************/

/*! \ingroup apindld_typedefs
 * @{
 */
/*! \brief  Payload for new foreground download available  */
typedef struct pl_new_fg_dld_available
{
        USHORT  sw_version;                  /*!< new software version */
} PL_NEW_FG_DLD_AVAILABLE;
/*! @} */

/**************
 *  Defines         *
 **************/

/*! \ingroup apindld_defines 
 * @{
 */
#define EV_FORCED_DOWNLOAD          (0x00048002UL)
                            /*!< Event for forced download  */
/*! @} */

/**************
*  typedefs  *
**************/

/*! \ingroup apindld_typedefs
 * @{
 */
/*! \brief   Payload for forced download */
typedef struct pl_forced_download
{
        USHORT delay;                       /*!<  time delay before reset */
} PL_FORCED_DOWNLOAD;
/*! @} */

/**************
 *  Defines         *
 **************/

/*! \ingroup apindld_defines 
 *  \brief  APIActivateFgDownload return values
 * @{
 */
#define SW_VERSION_RUNNING      (0x58f0)
                                /*!< Software version running */
#define SW_VERSION_UNAVAILABLE  (0x58f1)
                                /*!< Software version not available */
#define SW_TIMEOUT_INVALID      (0x58f2)
                                /*!< Software invalid timeout */
/*! @} */

/********************
 *  Function Prototypes   *
 ********************/
/*! \ingroup apindld_functions  
 * @{
 */

/****************************************************************************
 *
 *  Function Name : APIActivateFgDownload
 *
 ******************************************************************************/
/*!
 *  \brief           This function is not yet implemented.
 *
 *  \param[]     sw_version
 *
 *  \return         STATUS
 *    
 ******************************************************************************/
extern STATUS APIActivateFgDownload(USHORT sw_version);
/*! @} */

#endif /* #ifndef APINDLD_INCLUDED */
