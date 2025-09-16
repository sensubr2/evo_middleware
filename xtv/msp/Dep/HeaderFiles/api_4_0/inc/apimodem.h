/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    INCLUDE
*  Task/Module Name    :    API HDI CORE and APPLICATIONS
*  File Name           :    apimodem.h
*  Author              :    Bernard Wozny
*  Originated          :
*
*  Description         :	definitions for application modem
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.2  $$Author:   aravindan  $$Date:   Feb 02 2007 23:05:24  $
*
******************************************************************************/

#ifndef API_MODEM_H_
#define API_MODEM_H_

/*! \file apimodem.h
 *  \brief API for Modulator and Demodulator(MODEM) module
 *
 *  The MODEM module provides functions for setting,getting the Modem Configuration and enabling or disabling Parallel Intrusion.
 *
 */

#ifndef DEVICE_H
#include "device.h"
/*
 * include this to enable Ikonic STB builds!
 * Ikonic app sources needlessly #include headers
 * when this app is PCLinted then remove this condition.
 * 
*/
#endif /* DEVICE_H */

/*! \ingroup apimodem_defines
 * @{
 */

#define PREFIX_NUMBER_SIZE          2           /*!< Size of Prefix number is set to 2 */
#define TELEPHONE_NUMBER_SIZE       20          /*!< Size of Telephone number is set to 20 */
#define CALL_WAIT_STRING_SIZE      (5U)         /*!< Size of Call waiting string is set to 20 */
/*! @}  */

/*! \ingroup apimodem_caller_id_flags_defines
 * @{
 */
/* Define possible values for the 'flags' field of API_PL_CALLER_ID_DETAILS */
#define NO_FLAGS                            (0x00U)          /*!<  Flag is set to zero */
#define CALLER_ID_NUMBER_PRIVATE_FLAG       (0x01U)
                       /*!< This value is used when the HDI Caller ID's message is marked as 'Private' */
#define CALLER_ID_NUMBER_OUT_OF_AREA_FLAG   (0x02U)
                       /*!< This value is used when the HDI Caller ID's message  is marked as 'Out Of Area' */
#define CALLER_ID_NAME_PRIVATE_FLAG         (0x04U)
                       /*!< This value is used when the HDI Caller ID's message  is marked as 'Private' */
#define CALLER_ID_NAME_OUT_OF_AREA_FLAG     (0x08U)
                       /*!< This value is used when the HDI Caller ID's message  is marked as 'Private'  */
#define CALLER_ID_MSG_WAITING_FLAG          (0x10U)
                       /*!< This value is used when the HDI Caller ID's message is on 'Waiting Indicator' states */
#define CALLER_ID_MSG_WAITING_ON_FLAG       (0x20U)
                       /*!< This value is used when the HDI Caller ID's message is on 'Waiting Indicator' states */
/*! @}  */

/*! \ingroup apimodem_caller_id_defines
 * @{
 */
/* when the Caller ID's number is marked as 'Private' or 'Out Of Area', then */
/* set the first byte of the name[] field of API_PL_CALLER_ID_DETAILS to one of these */
#define CALLER_ID_PRIVATE       (0xFEU)        /*!< First byte of Caller Id's number can be set to this */
#define CALLER_ID_OUT_OF_AREA   (0xFDU)        /*!< First byte of Caller Id's number can be set to this */
#define MAX_CALLER_ID_NAME_SIZE     (30U)      /*!< Maximum Size of Caller Id Name */
#define MAX_CALLER_ID_NUMBER_SIZE   (10U)      /*!< Maximum Size of Caller Id Number */
/*! @}  */

/*! \ingroup apimodem_caller_id_terminator_defines
 * @{
 */
/* terminator values for the name and number fields of API_PL_CALLER_ID_DETAILS */
#define NULL_CHAR_TERMINATOR     (0x00)        /*!< Caller Id's Name can be initialised to be empty */
#define NUMBER_TERMINATOR        (0x0FU)       /*!< \ref NUMBER_TERMINATOR_BYTE_WIDE use this value */
#define NUMBER_TERMINATOR_BYTE_WIDE   ((NUMBER_TERMINATOR << 4) + NUMBER_TERMINATOR)
                                               /*!< Caller Id's Number can be set to this default value */
/*! @}  */

/*! \ingroup apimodem_enums
 * @{
 */
/* the fields defined here should match those for */
/* LINE_STATE in hdimodem.h */
/*! \brief state of Modem line */
typedef enum modem_line_state
{
    MODEM_RING_TERMINATION      = 0,
    MODEM_INCOMING_RINGING      = 1,
    MODEM_LINE_ON_HOOK          = 2,
    MODEM_LINE_OFF_HOOK         = 3
} MODEM_LINE_STATE;
/*! @}  */

/*! \ingroup apimodem_typedefs
 * @{
 */
 /*! \brief Payload for Caller Id Details */
typedef struct 
{
    TAG             session_tag;
    NDS_TIME    message_time;
    UBYTE       name[MAX_CALLER_ID_NAME_SIZE];
    UBYTE       number[MAX_CALLER_ID_NUMBER_SIZE];
    UBYTE       flags;
} PL_CALLER_ID_DETAILS;

/* the fields defined here should match those for */
/* HDI_PL_MODEM_LINE_STATUS_CHANGE in hdievent.h */
/*! \brief Payload for Status change of Modem line */
typedef struct 
{
    MODEM_LINE_STATE    line_status;
    TAG                 session_tag;
} PL_MODEM_LINE_STATUS_CHANGE;

/*! \brief Specifies information of telephone numbers */
typedef struct telephone_numbers
{
    char    prefix_number[PREFIX_NUMBER_SIZE];
    char    dial_number[TELEPHONE_NUMBER_SIZE+1];
} TELEPHONE_NUMBERS;
/*! @}  */

/*! \ingroup apimodem_functions
 * @{
 */
 
 /*****************************************************************************
 *
 *  Function Name : APISetCaModemConfigure
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function will test the incoming modem
 *                          configuration and provided it is valid, store the
 *                          new config in NvRAM while also writing it to the modem.
 *
 *  \param[in,out]          *configuration      Pointer to the structure in which
 *                                              to retrieve and store the modem
 *                                              configuration parameters.
 *  \param[in]              *phone_nos          Pointer to the structure having 
 *                                              telephone prefix number and 
 *                                              telephone number to be set.
 *
 *  \return                 STATUS              OK or MODEM_INVALID_PARAMETER
 *
 ******************************************************************************/
STATUS APISetCaModemConfigure (MODEM_PARAMS *configuration, TELEPHONE_NUMBERS *phone_nos);
 /*****************************************************************************
 *
 *  Function Name : APIGetCaModemConfigure
 *
 ******************************************************************************/
 /*!
 *  \brief                  This function retrieves the modem configuration 
 *                          parameters and telephone numbers stored in NVRAM.
 *                          It also tests if the configuration retrieved from
 *                          the NVRAM is valid.
 *
 *  \param[out]             *configuration      Pointer to the structure in which
 *                                              to store the modem configuration
 *                                              parameters.
 *  \param[out]             *phone_nos          Pointer to the structure in which
 *                                              to store the telephone prefix number
 *                                              and telephone number.
 *
 *  \return                 STATUS              OK, FEATURE_NOT_SUPPORTED,
 *                                              MODEM_INVALID_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetCaModemConfigure (MODEM_PARAMS *configuration, TELEPHONE_NUMBERS *phone_nos);
 /*****************************************************************************
 *
 *  Function Name : APIDisableOffHookDetection
 *
 ******************************************************************************/
 /*!
 *  \brief                  This API can be used to is enable or disable detection
 *                          of STB user's call while modem is using the line
 *                          ( i.e. Parallel intrusion).
 *
 *  \param[in]              disabled       FALSE  Parallel intrusion is enabled,
 *                                         TRUE   Parallel intrusion is disabled
 *
 *  \return                 STATUS         OK  - Successful
 *
 ******************************************************************************/
STATUS APIDisableOffHookDetection(BOOLEAN disabled);
/*! @}  */

#endif /* API_MODEM_H_ */

