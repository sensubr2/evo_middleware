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
CDI Issue 25
*/

/*
CDI header file for the serial device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_SERIAL_H__
#define __NDS_CDI_SERIAL_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Serial StopBits definitions. */
#define SERIAL_STOP_BITS_0_5    (0x01U)
#define SERIAL_STOP_BITS_1      (0x02U)
#define SERIAL_STOP_BITS_1_5    (0x04U)
#define SERIAL_STOP_BITS_2      (0x08U)

/* Serial Parity definitions. */
#define SERIAL_PARITY_NONE    (0x01U)
#define SERIAL_PARITY_ODD     (0x02U)
#define SERIAL_PARITY_EVEN    (0x04U)

/* Serial DataBits definitions. */
#define SERIAL_DATA_BITS_7    (0x01U)
#define SERIAL_DATA_BITS_8    (0x02U)

/* Serial FlowControl definitions. */
#define SERIAL_FLOW_CONTROL_NONE        (0x01U)
#define SERIAL_FLOW_CONTROL_XON_XOFF    (0x02U)
#define SERIAL_FLOW_CONTROL_RTS_CTS     (0x04U)
#define SERIAL_FLOW_CONTROL_DSR_DTR     (0x08U)

/* Serial BaudRate definitions. */
#define SERIAL_BAUD_RATE_110       (0x0001U)
#define SERIAL_BAUD_RATE_300       (0x0002U)
#define SERIAL_BAUD_RATE_600       (0x0004U)
#define SERIAL_BAUD_RATE_1200      (0x0008U)
#define SERIAL_BAUD_RATE_2400      (0x0010U)
#define SERIAL_BAUD_RATE_4800      (0x0020U)
#define SERIAL_BAUD_RATE_9600      (0x0040U)
#define SERIAL_BAUD_RATE_19200     (0x0080U)
#define SERIAL_BAUD_RATE_38400     (0x0100U)
#define SERIAL_BAUD_RATE_57600     (0x0200U)
#define SERIAL_BAUD_RATE_115200    (0x0400U)
#define SERIAL_BAUD_RATE_230400    (0x0800U)
#define SERIAL_BAUD_RATE_460800    (0x1000U)

/* Serial Line definitions. */
#define SERIAL_LINE_DSR                   (0x01U)
#define SERIAL_LINE_DTR                   (0x02U)
#define SERIAL_LINE_RTS                   (0x04U)
#define SERIAL_LINE_CTS                   (0x08U)
#define SERIAL_LINE_DCD                   (0x10U)
#define SERIAL_LINE_RI                    (0x20U)
#define SERIAL_LINE_PARALLEL_INTRUSION    (0x80U)
/* Obsolete:
	The following definition for SERIAL_LINE_CD is obsolete
	as of CDI [version 2] Issue 6.
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define SERIAL_LINE_CD                    (SERIAL_LINE_DCD)

/* SerialCaps structure */
typedef struct SerialCaps_cdi
{
    uint8_t   stopBits;
    uint8_t   parities;
    uint8_t   dataBits;
    uint8_t   flowControls;
    uint16_t  baudRates;
    uint8_t   readableLines;
    uint8_t   writeableLines;
} SerialCaps;

/* SerialConfiguration structure */
typedef struct SerialConfiguration_cdi
{
    uint8_t   stopBits;
    uint8_t   parity;
    uint8_t   dataBits;
    uint8_t   flowControl;
    uint16_t  baudRate;
} SerialConfiguration;

/* Connection Status Definitions definitions. */
#define SERIAL_CONNECTION_STATUS_NOT_CONNECTED    (0x01U)
#define SERIAL_CONNECTION_STATUS_BUSY             (0x02U)
#define SERIAL_CONNECTION_STATUS_IDLE             (0x03U)


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == SERIAL_GET_CAPS,
             SerialCaps *caps);
*/
#define SERIAL_GET_CAPS                         (int)CDI_IOR_T(CDI_COMMS_ID, (CDI_DEV_SERIAL_BASE+0U), SerialCaps)

/* int ioctl(int fd,
             int request == SERIAL_CONFIGURE,
             SerialConfiguration *config);
*/
#define SERIAL_CONFIGURE                        (int)CDI_IOW_T(CDI_COMMS_ID, (CDI_DEV_SERIAL_BASE+1U), SerialConfiguration)

/* int ioctl(int fd,
             int request == SERIAL_GET_LINES,
             uint8_t *lines);
*/
#define SERIAL_GET_LINES                        (int)CDI_IOR_T(CDI_COMMS_ID, (CDI_DEV_SERIAL_BASE+2U), uint8_t)

/* int ioctl(int fd,
             int request == SERIAL_SET_LINES,
             uint8_t *lines);
*/
#define SERIAL_SET_LINES                        (int)CDI_IOW_T(CDI_COMMS_ID, (CDI_DEV_SERIAL_BASE+3U), uint8_t)

/* int ioctl(int fd,
             int request == SERIAL_INTRUSION_DETECT_CONTROL,
             int control);
*/
#define SERIAL_INTRUSION_DETECT_CONTROL         (int)CDI_IOW_I(CDI_COMMS_ID, (CDI_DEV_SERIAL_BASE+4U))

/* int ioctl(int fd,
             int request == SERIAL_GET_CONNECTION_STATUS,
             uint8_t *status);
*/
#define SERIAL_GET_CONNECTION_STATUS            (int)CDI_IOR_T(CDI_COMMS_ID, (CDI_DEV_SERIAL_BASE+5U), uint8_t)

#endif
/* End of File. */
