/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 4
*/

/*
FOS header file for the serial interface helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XSERIAL_H__
#define __NDS_OSI_XSERIAL_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <common.h>

/* Definitions and types. */
/* Flow Control definitions. */
#define XSERIAL_FLOW_CONTROL_NONE        (0x01U)
#define XSERIAL_FLOW_CONTROL_XON_XOFF    (0x02U)
#define XSERIAL_FLOW_CONTROL_RTS_CTS     (0x04U)
#define XSERIAL_FLOW_CONTROL_DSR_DTR     (0x08U)

/* Stop Bits definitions. */
#define XSERIAL_STOP_BITS_0_5    (0x01U)
#define XSERIAL_STOP_BITS_1      (0x02U)
#define XSERIAL_STOP_BITS_1_5    (0x04U)
#define XSERIAL_STOP_BITS_2      (0x08U)

/* Parity definitions. */
#define XSERIAL_PARITY_NONE    (0x01U)
#define XSERIAL_PARITY_ODD     (0x02U)
#define XSERIAL_PARITY_EVEN    (0x04U)

/* Data Bits definitions. */
#define XSERIAL_DATA_BITS_7    (0x01U)
#define XSERIAL_DATA_BITS_8    (0x02U)

/* Baud Rate definitions. */
#define XSERIAL_BAUD_RATE_110       (0x0001U)
#define XSERIAL_BAUD_RATE_300       (0x0002U)
#define XSERIAL_BAUD_RATE_600       (0x0004U)
#define XSERIAL_BAUD_RATE_1200      (0x0008U)
#define XSERIAL_BAUD_RATE_2400      (0x0010U)
#define XSERIAL_BAUD_RATE_4800      (0x0020U)
#define XSERIAL_BAUD_RATE_9600      (0x0040U)
#define XSERIAL_BAUD_RATE_19200     (0x0080U)
#define XSERIAL_BAUD_RATE_38400     (0x0100U)
#define XSERIAL_BAUD_RATE_57600     (0x0200U)
#define XSERIAL_BAUD_RATE_115200    (0x0400U)
#define XSERIAL_BAUD_RATE_230400    (0x0800U)
#define XSERIAL_BAUD_RATE_460800    (0x1000U)

/* Serial Line definitions. */
#define XSERIAL_LINE_DSR    (0x01U)
#define XSERIAL_LINE_DTR    (0x02U)
#define XSERIAL_LINE_RTS    (0x04U)
#define XSERIAL_LINE_CTS    (0x08U)

/* XSerialDeviceInfo structure */
typedef struct XSerialDeviceInfo_cdi
{
    DeviceName  device;
    uint8_t     stopBits;
    uint8_t     parities;
    uint8_t     dataBits;
    uint8_t     flowControls;
    uint16_t    baudRates;
    uint8_t     readableLines;
    uint8_t     writeableLines;
} XSerialDeviceInfo;

int32_t xserial_initialise(const int priority);

void xserial_terminate(void);

int32_t xserial_get_num_devices(uint32_t * const numDevices);

int32_t xserial_get_device_info_by_num(const uint32_t index,
                                       XSerialDeviceInfo * const serialDeviceInfo);

int32_t xserial_get_device_info_by_name(const DeviceName * const device,
                                        XSerialDeviceInfo * const serialDeviceInfo);

int xserial_open(const DeviceName * const device);

void xserial_close(const int fd);

/* XSerialConfiguration structure */
typedef struct XSerialConfiguration_cdi
{
    uint8_t   stopBits;
    uint8_t   parity;
    uint8_t   dataBits;
    uint8_t   flowControl;
    uint16_t  baudRate;
} XSerialConfiguration;

int32_t xserial_configure_device(const int fd,
                                 const XSerialConfiguration * const serialConfig);

int32_t xserial_get_lines(const int fd,
                          uint8_t * const lines);

int32_t xserial_set_lines(const int fd,
                          const uint8_t * const lines);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XSERIAL_H__ */
/* End of File. */
