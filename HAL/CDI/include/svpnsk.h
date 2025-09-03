/*
Copyright ((c)) NDS Limited 2005-2020

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
CDI Issue 5
*/

/*
CDI header file for the nsk device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_SVPNSK_H__
#define __NDS_CDI_SVPNSK_H__

/* Include the platform-specific IOCTL macros. */
#include <svp_ioctl.h>
#include <cdi_stdint.h>
#include <cdi_sys_types.h>

/* Definitions and types. */
/* NSK Event definitions. */
#define NSK_EVENT_CMD_COMPLETE_OCCURED             (0x00000004U)
#define NSK_EVENT_SECTION_TO_SVP_MODE              (0x00000001U)
#define NSK_EVENT_LKGI_UPDATED_FROM_CRL_SECTION    (0x00000200U)
#define NSK_EVENT_ABSOLUTE_TIME_OVERFLOW           (0x00000400U)
#define NSK_EVENT_CRL_GRACE_PERIOD                 (0x00000800U)
#define NSK_EVENT_ASYNC_TQ_DECREASE                (0x00001000U)
#define NSK_EVENT_PERIOD_KEY_GENERATION            (0x00002000U)

/* Structure Constant definitions. */
#define NSK_INFO_REG_ERROR_SIZE     (2U)
#define NSK_INFO_REG_STATUS_SIZE    (7U)

/* NskInfoRegisters structure */
typedef struct NskInfoRegisters_cdi
{
    uint32_t  errorMap[NSK_INFO_REG_ERROR_SIZE];
    uint32_t  warning;
    uint32_t  status[NSK_INFO_REG_STATUS_SIZE];
    uint32_t  controlOut;
} NskInfoRegisters;

/* NskCommandBlock structure */
typedef struct NskCommandBlock_cdi
{
    uint32_t  command;
    uint32_t  control;
    uint8_t   *data;
    size_t    length;
    uint8_t   direction;
} NskCommandBlock;

/* NskPipelineCommands structure */
typedef struct NskPipelineCommands_cdi
{
    NskCommandBlock  *commands;
    uint8_t          numCommands;
    uint8_t          errorInCommand;
    uint32_t         completeStatus;
} NskPipelineCommands;

/* NskCommandStatus structure */
typedef struct NskCommandStatus_cdi
{
    NskInfoRegisters  infoRegisters;
    uint32_t          completeStatus;
} NskCommandStatus;

/* NskSerialData structure */
typedef struct NskSerialData_cdi
{
    uint32_t  offset;
    uint32_t  length;
    uint8_t   *data;
} NskSerialData;

/* NskReadData structure */
typedef struct NskReadData_cdi
{
    uint8_t   *data;
    uint32_t  length;
} NskReadData;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == NSK_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define NSK_SUBSCRIBE_EVENTS                (int)CDI_IOW_I(CDI_SVP_ID, (CDI_DEV_NSK_BASE+0U))

/* int ioctl(int fd,
             int request == NSK_GET_EVENTS,
             int *events);
*/
#define NSK_GET_EVENTS                      (int)CDI_IOR_I(CDI_SVP_ID, (CDI_DEV_NSK_BASE+1U))

/* int ioctl(int fd,
             int request == NSK_EXECUTE_COMMAND,
             NskCommandBlock *commandBlock);
*/
#define NSK_EXECUTE_COMMAND                 (int)CDI_IORW_T(CDI_SVP_ID, (CDI_DEV_NSK_BASE+2U), NskCommandBlock)

/* int ioctl(int fd,
             int request == NSK_PIPELINE_COMMANDS,
             NskPipelineCommands *commandBlocks);
*/
#define NSK_PIPELINE_COMMANDS               (int)CDI_IORW_T(CDI_SVP_ID, (CDI_DEV_NSK_BASE+3U), NskPipelineCommands)

/* int ioctl(int fd,
             int request == NSK_GET_STATUS,
             NskInfoRegisters *infoRegisters);
*/
#define NSK_GET_STATUS                      (int)CDI_IOR_T(CDI_SVP_ID, (CDI_DEV_NSK_BASE+4U), NskInfoRegisters)

/* int ioctl(int fd,
             int request == NSK_GET_LAST_COMMAND_STATUS,
             NskCommandStatus *commandStatus);
*/
#define NSK_GET_LAST_COMMAND_STATUS         (int)CDI_IOR_T(CDI_SVP_ID, (CDI_DEV_NSK_BASE+5U), NskCommandStatus)

/* int ioctl(int fd,
             int request == NSK_READ_SERIAL_DATA,
             NskSerialData *arg);
*/
#define NSK_READ_SERIAL_DATA                (int)CDI_IORW_T(CDI_SVP_ID, (CDI_DEV_NSK_BASE+6U), NskSerialData)

/* int ioctl(int fd,
             int request == NSK_READ_NSK_DATA,
             NskReadData *arg);
*/
#define NSK_READ_NSK_DATA                   (int)CDI_IORW_T(CDI_SVP_ID, (CDI_DEV_NSK_BASE+7U), NskReadData)

#endif
/* End of File. */
