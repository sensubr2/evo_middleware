/**
* @file serial_helper.c
*
* Copyright (c) NDS Limited 2009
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
*/

#ifdef FUSION_SERIAL_SUPPORTED

/**----------------------------------------------------------------------
 * Definitions and Macros
 *-----------------------------------------------------------------------*/
#define DEVICE_NOT_OPENED -1
#define SERIAL_OPEN    open
#define SERIAL_CLOSE(x) { close(x); x=DEVICE_NOT_OPENED; }
#define SERIAL_MALLOC malloc
#define SERIAL_FREE   free

enum SERIAL_DEVICE_TYPE
{
    INTERNAL_SERIAL_RS232=1,
    USB_SERIAL_DEVICE,
    CDI_SERIAL_DEVICE,
    INVALID_DEVICE_TYPE
};

typedef struct device_list_s
{
    char *deviceName;
    enum SERIAL_DEVICE_TYPE deviceType;
}device_list_t;

/**
* @brief Static device list maintained by Serial Helper
*/
device_list_t devList[]= {
#ifdef INTERNAL_SERIAL_DEVICES_SUPPORTED
    {"/dev/ttyS0",INTERNAL_SERIAL_RS232},
    {"/dev/ttyS1",INTERNAL_SERIAL_RS232},
    {"/dev/ttyS2",INTERNAL_SERIAL_RS232},
#endif
#ifdef USB_SERIAL_DEVICES_SUPPORTED
    {"/dev/ttyUSB0",USB_SERIAL_DEVICE},
    {"/dev/ttyUSB1",USB_SERIAL_DEVICE},
    {"/dev/ttyUSB2",USB_SERIAL_DEVICE},
#endif
#ifdef CDI_SERIAL_DEVICES_SUPPORTED
    {"/dev/nds/serial0",CDI_SERIAL_DEVICE},
    {"/dev/nds/serial1",CDI_SERIAL_DEVICE},
#endif
    {NULL,INVALID_DEVICE_TYPE}
};

/**
* @brief Internal structure used to store the serial device information
*/
typedef struct serial_device_info_int_s
{
   int deviceFD;
   struct termios originalConfiguration;
   XSerialDeviceInfo        deviceInfo;
   XSerialConfiguration    deviceConfiguration;
   enum SERIAL_DEVICE_TYPE deviceType;
   struct serial_device_info_int_s *next;
}serial_device_info_int_t;

#ifdef SERIAL_HELPER_DEBUG
#define SERIAL_INFO(fmt) \
    do { \
        printf("SERIAL_HELPER: info: %s(%d): ", __FUNCTION__, __LINE__); \
        printf fmt; \
        printf ("\n"); \
    } while(0)

#define SERIAL_ERROR(fmt) \
        do { \
            printf("SERIAL_HELPER_ERROR: info: %s(%d): ", __FUNCTION__, __LINE__); \
            printf fmt; \
            printf ("\n"); \
        } while(0)

#else
#define SERIAL_INFO(fmt)
#define SERIAL_ERROR(fmt)
#endif

#define SERIAL_HELPER_ENTER(a) SERIAL_INFO(("> enter"))
#define SERIAL_HELPER_EXIT(retStat) SERIAL_INFO(("< exit. return value=%d (%s)", retStat,(retStat==-1)?"FAILURE":"SUCCESS"))

/**----------------------------------------------------------------------
 * Function Prototypes
 *-----------------------------------------------------------------------*/
static int serial_map_stopbits(uint8_t stopBits);
static int serial_map_databits(uint8_t dataBits);
static int serial_map_baudrate(uint16_t baudRate);
static int32_t serial_get_device_info(serial_device_info_int_t *list, int serialFD);
static int32_t serial_configure_device(serial_device_info_int_t *list, const XSerialConfiguration * const serialConfig);
static int32_t serial_is_device_present(serial_device_info_int_t *list);
static serial_device_info_int_t * serial_get_device_info_by_name(DeviceName  *device);
static serial_device_info_int_t* serial_get_device_info_by_fd(int fd);
static int32_t serial_add_device_to_list(serial_device_info_int_t *list);

#endif

