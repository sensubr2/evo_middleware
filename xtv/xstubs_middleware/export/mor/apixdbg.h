/*****************************************************************************
*  Copyright (c) 2004  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Xdebug interface for application
*  File Name           :    apixdbg.h
*  Author              :    
*  Creation Date       :    17/10/08
*
*  Description         :    This header file contains severity levels and 
*                           functions prototypes 
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.1  $$Author:              $$Date:   oct 17 2008 13:00:00  $
*
******************************************************************************/
#ifndef APIXDBG_INCLUDED
#define APIXDBG_INCLUDED

/*! \file apixdbg.h
 *  \brief Interface to application for Xdebug.
 *
 *  This file contains the severity levels and funtion prototypes required 
 *  for application for Xdebug 
 *
 */

#ifndef APITYPE_H
typedef USHORT STATUS;
#endif

 /******************
 * Severity Levels *
 ******************/
 /*!  \ingroup apixdbg_severity_levels
 *  @{
 */
#define CORE_SEVERITY_NONE        ((ULONG)(0x0)) /* No severity is required */
#define CORE_SEVERITY_ENTRY       ((ULONG)(0x1)) /* Entry level */
#define CORE_SEVERITY_EXIT        ((ULONG)(0x2)) /* Exit level */
#define CORE_SEVERITY_HIGH_REPORT ((ULONG)(0x3)) /* For normal trace messages */
#define CORE_SEVERITY_LOW_REPORT  ((ULONG)(0x4)) /* For normal trace messages */
#define CORE_SEVERITY_MILESTONE   ((ULONG)(0x5)) /* To report major events in normal flow */
#define CORE_SEVERITY_CAUTION     ((ULONG)(0x6)) /* Should be used for any unexpected flow */
#define CORE_SEVERITY_WARNING     ((ULONG)(0x7)) /* Intended for errors from which the component can recover */
#define CORE_SEVERITY_CRITICAL    ((ULONG)(0x8)) /* Critical errors from which there is no recovery code */
#define CORE_SEVERITY_FATAL       ((ULONG)(0x9)) /* Anything from which the STB cannot recover */



 /*! @}  */

 /**********
 * defines *
 ***********/
 /*!  \ingroup apixdbg_defines
 *  @{
 */
#define INVALID_COMP_ID     (0xFF)
#define DBG_MSG_UNFORMATTED (0x80000000)

 /*! @}  */

 /*********
 * Protos *
 **********/
  /*! \ingroup apixdbg_functions
 * @{
 */
 
 /*****************************************************************************
 *
 *  Function Name : APIRegisterCompXDebug
 *
 *****************************************************************************/
 /*!
 * \brief              This is an interface API to register the components with
 *                     XDEBUG module for logging the debugs into HDD.
 *
 * \param[in]          comp_name         Name of the component to be registered
 * \param[out]         comp_id           Component ID(returned by XDEBUG module
 *                                       after registration)
 * \param[in]          enabled           The XDEBUG status of the  component
 * \param[in]          default_levels    The default severity level       
 * \param[in]          version_string    Reserved for future use       
 * \param[in]          unit_test_cb      Reserved for future use 
 * \todo               version_string and unit_test_cb
 *
 * \return             STATUS            OK - if component_id and component_name
 *                                                                  are not NULL
 *                                       INVALID_PARAMETER - if component_id and
 *                                                           component_name NULL 
 * \sa		    	   xdbg_if_severity_levels
 *
 ******************************************************************************/
 
STATUS APIRegisterCompXDebug(const char *comp_name, UBYTE *comp_id, UBYTE enabled, ULONG default_levels, const char *version_string, void *unit_test_cb);

 /*****************************************************************************
 *
 *  Function Name : APIDebug
 *
 *****************************************************************************/
 /*!
 * \brief              This API takes the debug information from application 
 *                     and logs the same onto RS232 or HDD.
 *
 * \param[in]          comp_id           The ID of the component which gives
 *                                       the log
 * \param[in]          file_name         Name of the file from where log is 
 *                                       captured
 * \param[in]          func_name         Name of the function from where log
 *                                       is captured
 * \param[in]          line              Line number of the debug statement
 * \param[in]          flags             Flag specifies the severity level and 
 *                                       the format info. Refer the Action
 *                                       below for more info.
 * \param[in]          format, …         Debug information.
 *
 * \return             STATUS            OK - if component_id valid
 *                                       INVALID_PARAMETER - If comp_id is INVALID_COMP_ID 
 * \sa		    	   xdbg_if_severity_levels and xdbg_if_defines
 *
 ******************************************************************************/
 
STATUS APIDebug(UBYTE comp_id, UBYTE * file_name, UBYTE * func_name, ULONG line, ULONG flags, const char *format, ...);

 /*! @}  */

#endif /* APIXDBG_INCLUDED */

