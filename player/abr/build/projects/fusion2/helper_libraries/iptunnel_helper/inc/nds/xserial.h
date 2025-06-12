/**
 ******************************************************************
 *
 * @file xserial.h
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * 22nd October 2010 - Some return types amended as per discussion
 *                     with Sridhar.
 ******************************************************************
 */

#ifndef _XSERIAL_H_
#define _XSERIAL_H_

/*****************************************************************************\
  Include dependencies - Version 1.
\*****************************************************************************/

/* Posix headers */
#include <stdint.h>

/* CDI headers */
#include "common.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* Serial Flow Control definitions. */
#define XSERIAL_FLOW_CONTROL_NONE           (0x01U)
#define XSERIAL_FLOW_CONTROL_XON_XOFF       (0x02U)
#define XSERIAL_FLOW_CONTROL_RTS_CTS        (0x04U)
#define XSERIAL_FLOW_CONTROL_DSR_DTR        (0x08U)

/* Serial StopBits definitions. */
#define XSERIAL_STOP_BITS_0_5    (0x01U)
#define XSERIAL_STOP_BITS_1      (0x02U)
#define XSERIAL_STOP_BITS_1_5    (0x04U)
#define XSERIAL_STOP_BITS_2      (0x08U)

/* Serial Parity definitions. */
#define XSERIAL_PARITY_NONE    (0x01U)
#define XSERIAL_PARITY_ODD     (0x02U)
#define XSERIAL_PARITY_EVEN    (0x04U)

/* Serial DataBits definitions. */
#define XSERIAL_DATA_BITS_7    (0x01U)
#define XSERIAL_DATA_BITS_8    (0x02U)

/* Serial BaudRate definitions. */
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
#define XSERIAL_LINE_DSR                   (0x01U)
#define XSERIAL_LINE_DTR                   (0x02U)
#define XSERIAL_LINE_RTS                   (0x04U)
#define XSERIAL_LINE_CTS                   (0x08U)

/* XSerialDeviceInfo structure */
typedef struct
{
    DeviceName  device;      /* The serial device name */
    uint8_t   stopBits;      /* One or more of XSERIAL_STOP_BITS_* constants */
    uint8_t   parities;      /* One or more of XSERIAL_PARITY_* constants */
    uint8_t   dataBits;      /* One or more of XSERIAL_DATA_BITS_* constants */
    uint8_t   flowControls;  /* One or more of XSERIAL_FLOW_CONTROL_* constants */
    uint16_t  baudRates;     /* One or more of XSERIAL_BAUD_RATE_* constants */
    uint8_t   readableLines; /* One or more of XSERIAL_LINE_* constants indicating set of serial lines whose values can be read */
    uint8_t   writeableLines;/* One or more of XSERIAL_LINE_* constants indicating set of serial lines whose values can be set */
} XSerialDeviceInfo;

/* XSerialConfiguration structure */
typedef struct
{
    uint8_t   stopBits;    /* One of the XSERIAL_STOP_BITS_* constants supported by the device */
    uint8_t   parity;      /* One of the XSERIAL_PARITY_* constants supported by the device */
    uint8_t   dataBits;    /* One of the XSERIAL_DATA_BITS_* constants supported by the device */
    uint8_t   flowControl; /* One of the XSERIAL_FLOW_CONTROL_* constants supported by the device */
    uint16_t  baudRate;    /* One of the XSERIAL_BAUD_RATE_* constants supported by the device */
} XSerialConfiguration;

/* General */
/*---------------------------------------------------------------------------------
 * @brief Initialises the Serial API Library.
 * Prerequisites: The API library has not previously been initialised, or the API
 * library has been terminated prior to being initialised again.
 * Definitions and types: No further definitions or types for this function
 * @param [In] priority - The priority to be used by serial helper for any internal threads.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENOMEM: Insufficient memory to complete the operation
 *-------------------------------------------------------------------------------*/
extern int32_t xserial_initialise(const int priority);

/*---------------------------------------------------------------------------------
 * @brief Terminate the Serial API Library.
 * Prerequisites: The API library has been previously initialised and not been
 * terminated by a call to this function.
 * Definitions and types: No further definitions or types for this function
 * Return values and error checking:
 *    None
 *-------------------------------------------------------------------------------*/
extern void xserial_terminate(void);

/* Device Discovery */
/*---------------------------------------------------------------------------------
 * @brief Return the number of serial devices attached to the system.
 * Prerequisites: The API library is initialised
 * Definitions and types: No further definitions or types for this function
 * @param [Out] *numDevices - The number of serial devices attached to the STB.
 * Action: If any removable serial device is connected or disconnected during the
 * call, the function shall return -1 with errno set to ENODEV.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENODEV: A device is connected or disconnected during the call.
 *    ENOMEM: Insufficient memory to complete the operation
 *-------------------------------------------------------------------------------*/
extern int32_t xserial_get_num_devices(uint32_t * const numDevices);

/*---------------------------------------------------------------------------------
 * @brief Return the details associated with a particular serial device, specified
 * by a device index number.
 * Prerequisites: The number of attached devices is known via a call to
 * xserial_get_num_devices
 * Definitions and types: No further definitions or types for this function
 * @param [In] deviceNumber - The index number of serial device whose details are to
 *                    be returned.
 * @param [Out] deviceInfo  - Pointer to the structure containing the information
 *                about the specified serial device.
 * Action: If any removable serial device is connected or disconnected during the
 * call, the function shall return -1 with errno set to ENODEV.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENODEV: No such device.
 *-------------------------------------------------------------------------------*/
extern int32_t xserial_get_device_info_by_num(const uint32_t deviceNumber, XSerialDeviceInfo * const deviceInfo);


/*---------------------------------------------------------------------------------
 * @brief Return the details associated with a particular serial device, specified
 * by a device name.
 * Prerequisites: The API library is initialised.
 * Definitions and types: No further definitions or types for this function
 * @param [In] device - The serial device whose details are to be returned.
 * @param [Out] deviceInfo  - Pointer to the structure containing the information
 *                about the specified serial device.
 * Action: If any removable serial device is connected or disconnected during the
 * call, the function shall return -1 with errno set to ENODEV.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENODEV: No such device.
 *-------------------------------------------------------------------------------*/
extern int32_t xserial_get_device_info_by_name(const DeviceName * const device, XSerialDeviceInfo * const serialDeviceInfo);

/* Device Management */
/*---------------------------------------------------------------------------------
 * @brief Open the serial device and return the file descriptor to the client.
 * Prerequisites: The API library is initialised.
 * Definitions and types: No further definitions or types for this function
 * @param [In] device - The serial device which has to be opened.
 * Action: If the removable serial device is disconnected during the call, the
 * function shall return -1 with errno set to ENODEV.
 * Open the serial device and return a file descriptor to the client. The file
 * descriptor can be used for reading/writing/polling on the serial device.
 * The API library should take care of setting the appropriate flags while opening the device.
 * Ex: O_NOCTTY, O_NDELAY etc.
 * Return values and error checking:
 *    Return a non-negative file descriptor to indicate SUCCESS or -1 to indicate an error,
 *    with errno set to one of the following error conditions.
 *    ENODEV: No such device.
 *    EIO: I/O error.
 *    ENOMEM: Insufficient memory to complete the operation
 *-------------------------------------------------------------------------------*/
extern int xserial_open(const DeviceName * const device);

/*---------------------------------------------------------------------------------
 * @brief Close the previously opened serial device.
 * Prerequisites: The API library is initialised.
 *                The fd corresponds to a previously opened serial device using the
 *                api xserial_open.
 * Definitions and types: No further definitions or types for this function
 * @param [In] fd  - The file descriptor associated with the serial device.
 * Action: Close the file descriptor obtained from a previous call to xserial_open
 * Return values and error checking:
 *    None.
 *-------------------------------------------------------------------------------*/
extern void xserial_close(const int fd);
/*  extern int32_t xserial_close(const int fd);   */

/*---------------------------------------------------------------------------------
 * @brief Configure the serial device with the supplied params.
 * Prerequisites: The API library is initialised.
 *                The fd corresponds to the file descriptor returned in a call to
 *                the api xserial_open.
 *                The configuration parameters are queried previously in a call to
 *                xserial_get_device_info_by_num or xserial_get_device_info_by_name
 *                and only supported values are used.
 * Definitions and types: No further definitions or types for this function
 * @param [In] fd  - The file descriptor associated with the serial device.
 * @param [In] serialConfig - Pointer to the structure containing the configuration info.
 * Action: Configure the serial device with the supplied parameters.
 * If the serial device is disconnected during the call, the function shall
 * return -1 with errno set to ENODEV.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENODEV: No such device.
 *    EIO: I/O error.
 *    ENOMEM: Insufficient memory to complete the operation
 *-------------------------------------------------------------------------------*/
extern int32_t xserial_configure_device(const int fd, const XSerialConfiguration * const serialConfig);

/*---------------------------------------------------------------------------------
 * @brief Queries the state of serial port lines.
 * Prerequisites: The API library is initialised.
 *                The device is opened.
 * Definitions and types: No further definitions or types for this function
 * @param [In] fd  - The file descriptor associated with the serial device.
 * @param [Out] lines  - The status of the different serial lines.
 *                       Only those lines which are reported in device capabilities
 *                       as readable are valid.
 * Action: Returns the status of the Serial lines.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENODEV: No such device.
 *    EIO: I/O error.
 *    ENOMEM: Insufficient memory to complete the operation
-------------------------------------------------------------------------------*/
extern int32_t xserial_get_lines(const int fd, uint8_t * const lines);
/*   extern void xserial_get_lines(const int fd, uint8_t * const lines);    */

/*---------------------------------------------------------------------------------
 * @brief Sets the state of serial port lines.
 * Prerequisites: The API library is initialised.
 *                The device is opened and configured using the call xserial_configure_device.
 * Definitions and types: No further definitions or types for this function
 * @param [In] fd  - The file descriptor associated with the serial device.
 * @param [Out] lines  - Pointer to the required line values. This shall be a
 *                       combination of XSERIAL_LINE_* constants.
 *                       Only those lines which are reported in the device capabilities as
 *                       writable are valid.
 * Action: Set the status of the Serial lines.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENODEV: No such device.
 *    EIO: I/O error.
 *    ENOMEM: Insufficient memory to complete the operation
 *-------------------------------------------------------------------------------*/
extern int32_t xserial_set_lines(const int fd, const uint8_t * const lines);
/*  extern void xserial_set_lines(const int fd, const uint8_t * const lines);  */

/* Clients can use the POSIX API's read/write/poll to communicate with the serial device */

#ifdef __cplusplus
};
#endif

#endif /* _X_SERIAL_H_ */

