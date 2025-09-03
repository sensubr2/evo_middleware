/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_rs232.c
*  Author              :  Jeremy Samways
*  Originated          :  21/01/05
*
*  Description         :  Source file for RS232 HDI and Initialization 
*                      :  functions
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Jul 24 2006 14:13:58  $
*
******************************************************************************/
/*
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_272
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_276
CQ=>Ulive01462600 - ABSS Tuner support to CHINA DTH, vCI_277
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_287
*/

#include <stdio.h>     /* for CDI debugging */
#include <string.h>    /* strcpy() */
#include <errno.h>     /* allow access to the errno variable */
#include <fcntl.h>     /* open() O_RDONLY etc */
#include <unistd.h>    /* close() */
#include <sys/mman.h>  /* mmap() msync() */
#include <stdint.h>    /* uint32_t typedefs etc */
#include <stdbool.h>   /* bool */
#include <pthread.h>
#include <poll.h>



/*******************
* HDI include files 
********************/
#include "type.h"
#include "hditype.h"
#include "hdirs232.h"
#include "ucos.h"
#include "hdievent.h"
#include "hdicore.h" /* driver_sync_sem */
#include "shim_buffer_manager.h"

/*************
* CDI Includes
**************/
#include "common.h"
#include "serial.h"
#include "nds/xserial.h"
#include "relays.h"

/****************************
* HDI2CDI shim include files 
*****************************/
#include "shim_debug.h"
#include "osw_serial.h"
#include "shim_relay.h"

/**************
* Local Macros
***************/

#define CDI_DEV_NUM (0)
#define S_MAX       255   

/* Don't make this larger than 255 bytes, it will cause a problem with 
   CORERequestRS232RxDataBuffer() as the length argument is a UBYTE  */
   
#define RS232_READ_BUFF_SIZE 16
#define RS232_MAX_CONCURRENT_BUFFERS 8
#define RS232_BUFF_UNUSED 0
#define RS232_BUFF_IN_USE 1

#define RS232_DBG           SYSTEM_DBG

#define RS232_NTRY          LOG_FUNCTION_ENTRY
#define RS232_XIT           LOG_FUNCTION_EXIT
#define RS232_MSG           LOG_DEBUG_MSG
#define RS232_ERR           LOG_ERROR

#define RS232_OPEN          open
#define RS232_CLOSE         close
#define RS232_READ          read
#define RS232_IOCTL         ioctl

#define RS232_PRIORITY      (237)
#define RS232_STACK_SIZE    (2*1024)

#define DRIVER_BASE             "/dev/nds/"
#define SERIAL_DEVICE_X         DRIVER_BASE"serial"
#define SHIM_RS232_DEVICE_SEPERATOR  "RS232 DEVICE"


#define SHIM_POLL_PERIOD_FOR_SERIAL_DEVICE  (-1)  /* infinite poll duration */
#define SHIM_MAX_DEVICE_NAME_LENGTH                (50)

#define SHIM_WAKEUP_RS232_POLL(idx)    write(rs232_device.rs232_config[idx].write_fd,"a",1)
#define SHIM_CLEAR_RS232_POLL(idx,data)  read(rs232_device.rs232_config[idx].read_fd,&data,1)

#define SHIM_ACQUIRE_RS232_LOCK(idx,os_err)    OSSemPend(rs232_device.rs232_config[idx].rs232_sem,-1, &os_err)
#define SHIM_RELEASE_RS232_LOCK(idx)     OSSemPost(rs232_device.rs232_config[idx].rs232_sem)
#define SHIM_RS232_CONFIG_FILE            "modem.cfg"

#define RS232_CMD_STR_LEN                      	40
#define SHIM_MAX_RS232_CONFIG_ITEMS          	10
#define SHIM_MAX_BAUDRATES 			BAUD_115200+2
#define SHIM_MAX_FLOW_CONTROL 			3
#define SHIM_MAX_RS232_CONFIG_LEN		80
#define RS232_LINE_LENGTH			80


/*********************
* Function Prototypes
**********************/
#ifdef TESTING_RS232_HDI2CDI
static void *RS232TestThread     (void *arg);
#endif
HDI_STATUS RS232Init(void);
#ifdef SHIM_CONFIG_RS232_SUPPORTED
static void RS232DoTx(uint32_t rs232_idx);
static void  RS232DoRx           (uint32_t rs232_idx);
static void  RS232PollThread     (void *pdata);
#endif
static int RS232AddTxRequest(uint32_t rs232_index,UBYTE *buff, USHORT num_bytes, TAG request_tag, 
                                      UBYTE event_qualifier);
HDI_STATUS SHIM_SetRS232BaudRate (uint32_t rs232_index,LOW_SPEED_BAUD_RATES baud_rate);
HDI_STATUS SHIM_SetRS232FlowControl(uint32_t rs232_index, FLOW_CONTROL_METHODS flow_control);
HDI_STATUS SHIM_RequestRS232Tx (uint32_t rs232_index, UBYTE  *buffer_p, USHORT num_bytes, TAG request_tag, UBYTE  event_qualifier);
HDI_STATUS SHIM_CancelRS232Tx(uint32_t rs232_idx);

//static ULONG TaskRS232Stack[RS232_STACK_SIZE / 4];/*for  future use */

#if defined(SHIM_CONFIG_RS232_SUPPORTED) && !defined(SHIM_USE_CDI_SERIAL_DEVICE)
extern SHIM_SERIAL_CFG gstSerialCfg;
#endif

/******************
* Type Definitions
*******************/
typedef struct RS232_COMMAND_CONFIG
{ 
  char token[RS232_CMD_STR_LEN];   /* HDI Tokens */
  char cmd[RS232_CMD_STR_LEN];
}Rs232_Command_Config;
typedef struct rs232_configuration 
{
    int                 		fd;  /* Fd of the serial device */
    int                 		read_fd;  /* FIFO's read fd */
    int                 		write_fd; /* FIFO's write fd */
    OS_EVENT    			   *rs232_sem; /* Semaphore for this device */
#ifdef SHIM_USE_CDI_SERIAL_DEVICE
    char              		   name[NDS_MAX_DEV_LENGTH];  /* name of the device */
    SerialCaps                 caps;
    SerialConfiguration        config;
#else
    char	                      device_name[SHIM_MAX_DEVICE_NAME_LENGTH]; /* name of the device */
    OSW_PNP_SERIAL_DEVICE_INFO    caps;
    OSW_PNP_SERIAL_DEVICE_CONFIG  config;
#endif
} RS232_T;

typedef struct rs232_buffers
{
    uint8_t     in_use;
    UBYTE      *p_buff;
    USHORT      num_bytes;
    TAG         request_tag;
    UBYTE       event_qualifier;

} RS232_BUFFERS_T;

typedef struct rs232_buffer_management
{
    RS232_BUFFERS_T     tx_rs232_buffers[RS232_MAX_CONCURRENT_BUFFERS];
    uint8_t             tx_free_pos;
    uint8_t             tx_next_to_be_tx;
    volatile uint8_t    tx_num_requests;

} RS232_BUFFER_MANAGEMENT_T;

typedef struct shim_rs232_device
{
    RS232_T                    *rs232_config;
    int32_t                    rs232_dev_count;
    RS232_BUFFER_MANAGEMENT_T  *rs232_buffer_mgmt;
    bool                       rs232_init_complete;
    Rs232_Command_Config       rs232_file_config[SHIM_MAX_RS232_CONFIG_ITEMS];
    uint32_t rs232_file_config_length;
}SHIM_RS232_DEV;


/******************
* Global Variables
*******************/
static SHIM_RS232_DEV   rs232_device;


#ifdef SHIM_CONFIG_RS232_SUPPORTED
#ifndef SHIM_USE_CDI_SERIAL_DEVICE
static uint32_t  gshim_cdi_baudrates[SHIM_MAX_BAUDRATES] =
{
    XSERIAL_BAUD_RATE_110,
    XSERIAL_BAUD_RATE_300,
    XSERIAL_BAUD_RATE_600,
    XSERIAL_BAUD_RATE_1200,
    0,
    XSERIAL_BAUD_RATE_2400,
    0,

    XSERIAL_BAUD_RATE_4800,
    0,
    XSERIAL_BAUD_RATE_9600,
    0,
    XSERIAL_BAUD_RATE_19200,
    0,
    XSERIAL_BAUD_RATE_38400,
    0,
    XSERIAL_BAUD_RATE_57600,
    0,
    XSERIAL_BAUD_RATE_115200
};
static uint32_t gshim_flowcontrol[SHIM_MAX_FLOW_CONTROL] = 
{
XSERIAL_FLOW_CONTROL_NONE,
XSERIAL_FLOW_CONTROL_XON_XOFF,
XSERIAL_FLOW_CONTROL_RTS_CTS
};

#else


static uint32_t  gshim_cdi_baudrates[SHIM_MAX_BAUDRATES] =
{
    SERIAL_BAUD_RATE_110,
    SERIAL_BAUD_RATE_300,
    SERIAL_BAUD_RATE_600,
    SERIAL_BAUD_RATE_1200,
    0,
    SERIAL_BAUD_RATE_2400,
    0,

    SERIAL_BAUD_RATE_4800,
    0,
    SERIAL_BAUD_RATE_9600,
    0,
    SERIAL_BAUD_RATE_19200,
    0,
    SERIAL_BAUD_RATE_38400,
    0,
    SERIAL_BAUD_RATE_57600,
    0,
    SERIAL_BAUD_RATE_115200
};

static uint32_t gshim_flowcontrol[SHIM_MAX_FLOW_CONTROL] = 
{
SERIAL_FLOW_CONTROL_NONE,
SERIAL_FLOW_CONTROL_XON_XOFF,
SERIAL_FLOW_CONTROL_RTS_CTS
};

#endif
#endif

#ifdef  SHIM_USE_CDI_SERIAL_DEVICE
static HDI_STATUS RS232ReOpen(int cdiNum)
{
    HDI_STATUS retval = OK;

    RS232_DBG(ALL_FEATURES,RS232_NTRY, "cdiNum = %d\n", cdiNum);
    
    if(rs232_device.rs232_config->fd >= 0)
    {
        RS232_CLOSE(rs232_device.rs232_config->fd);
    }
    
    sprintf(rs232_device.rs232_config->name, "%s%u", SERIAL_DEVICE_X, cdiNum);
    rs232_device.rs232_config->fd = RS232_OPEN(rs232_device.rs232_config->name, O_RDWR | O_NONBLOCK);
    if(rs232_device.rs232_config->fd == -1)
    {
        RS232_DBG(ALL_FEATURES,RS232_ERR, "RS232ReOpen: Can't open %s Device, errno = %u\n", rs232_device.rs232_config->name, errno);
        retval = NOT_OK;
    }

    RS232_DBG(ALL_FEATURES,RS232_XIT, "retval = %d\n", retval);
    return retval;
}

static HDI_STATUS RS232Configure(uint16_t baudRate, uint8_t flowControl)
{
    int         rval;
    HDI_STATUS  retval = OK;

    RS232_DBG(ALL_FEATURES,RS232_NTRY, "baudRate = %d, flowControl = %d\n", 
                    baudRate, flowControl);
    
    rs232_device.rs232_config->config.baudRate    = SERIAL_BAUD_RATE_9600;
    rs232_device.rs232_config->config.dataBits    = SERIAL_DATA_BITS_8;
    rs232_device.rs232_config->config.parity      = SERIAL_PARITY_NONE;
    rs232_device.rs232_config->config.stopBits    = SERIAL_STOP_BITS_1;
    rs232_device.rs232_config->config.flowControl = SERIAL_FLOW_CONTROL_NONE;
    rval = RS232_IOCTL(rs232_device.rs232_config->fd, SERIAL_CONFIGURE, &rs232_device.rs232_config->config);

    RS232_DBG(ALL_FEATURES,RS232_MSG, "RS232Init : Initial config baud :%d\n", rs232_device.rs232_config->config.baudRate);
    if(rval != 0)
    {
        RS232_DBG(ALL_FEATURES,RS232_ERR, "RS232Init : Unable to set initial configuration\n");
        retval = NOT_OK;
    }

    RS232_DBG(ALL_FEATURES,RS232_XIT, "retval = %d\n", retval);
    return retval;
}


#endif


#ifndef SHIM_USE_CDI_SERIAL_DEVICE
void SHIM_GstSerialConfigData(RS232_T *rs232_config, int devno);
#endif



#ifdef SHIM_CONFIG_RS232_SUPPORTED
/****************************************************************************
 *
 *  Function Name : RS232Init
 *  Description   : Initialises the RS232 hdi2cdi shim
 *
 *
 *  Arguments In  : None
 *                  
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *    
 ******************************************************************************/
HDI_STATUS RS232Init(void)
{
    int         rval  = -1;
    HDI_STATUS  retval   = NOT_OK;
    OS_STATUS   os_err;

    
    
#ifndef SHIM_USE_CDI_SERIAL_DEVICE
    ULONG num_devices = 0;
    char fifo_name[32];
    int devno = gstSerialCfg.NumOfDevices;
    uint32_t idx = 0;
#endif


#ifdef TESTING_RS232_HDI2CDI
    pthread_t   pRS232TestThreadId; 
#endif

    RS232_DBG(ALL_FEATURES,RS232_NTRY, "");
    do
    {
        if(!rs232_device.rs232_init_complete)
        {

#ifndef SHIM_USE_CDI_SERIAL_DEVICE

            if (SHIM_InitialiseSerialDevices() != OK)
            {
                RS232_DBG(ALL_FEATURES,RS232_ERR, "Unable to initialise the serial helper ");
                retval = NOT_OK;
                break;
            }

            if (SHIM_SerialGetNumberOfDevices(&num_devices)  != OK)
            {
                RS232_DBG(ALL_FEATURES,RS232_ERR, "Unable to read the number of serial devices ");
                retval = NOT_OK;
                break;
            }

            if (num_devices == 0)
            {
                RS232_DBG(ALL_FEATURES,RS232_ERR, "SERIAL: number of serial devices is  0");
                retval = NOT_OK;
                break;
            }

            RS232_DBG(ALL_FEATURES,LOG_DEBUG_MSG, "SERIAL (DATA): number of serial devices is  %d",num_devices);

            if(gstSerialCfg.NumOfDevices > num_devices)
            {
                break;
            }

            rs232_device.rs232_buffer_mgmt = malloc(sizeof (RS232_BUFFER_MANAGEMENT_T) * gstSerialCfg.NumOfDevices);
            if (rs232_device.rs232_buffer_mgmt == NULL)
            {
                RS232_DBG(ALL_FEATURES,RS232_ERR, "Could not allocate memory");
                retval = NOT_OK;
                break;
            }
            /* Initialise circular buffers */
            memset(rs232_device.rs232_buffer_mgmt, 0, sizeof(RS232_BUFFER_MANAGEMENT_T)); 

            
            rs232_device.rs232_config = malloc(sizeof (RS232_T) * (gstSerialCfg.NumOfDevices));
            if (rs232_device.rs232_config == NULL)
            {
                RS232_DBG(ALL_FEATURES,RS232_ERR, "Could not allocate memory");
                retval = NOT_OK;
                break;
            }

			for(devno = 0; devno < gstSerialCfg.NumOfDevices; devno++)
            {
                rs232_device.rs232_config[rs232_device.rs232_dev_count].rs232_sem = OSSemCreate(1);

                if (NULL == rs232_device.rs232_config[rs232_device.rs232_dev_count].rs232_sem)
                {
                    RS232_DBG(ALL_FEATURES,RS232_ERR, "Unable to create the rs232_sem  ");
                    retval = NOT_OK;
                    break;
                }

                rs232_device.rs232_config[rs232_device.rs232_dev_count].caps.device.name = (char *)malloc(NDS_MAX_DEV_LENGTH); 
                
                sprintf(fifo_name,"/fifo/rs232_%d",rs232_device.rs232_dev_count);

                if (shim_create_fifo(fifo_name,&((rs232_device.rs232_config)->read_fd),&((rs232_device.rs232_config)->write_fd)) < 0)
                {
                    RS232_DBG(ALL_FEATURES,RS232_ERR, "Unable to open the fifo's ");
                    retval = NOT_OK;
                    break;
                }

		SHIM_GstSerialConfigData(&rs232_device.rs232_config[rs232_device.rs232_dev_count], devno);

		for (idx=0;idx<num_devices;idx++)
                {
		    if (SHIM_SerialGetDeviceInfoByNumber(idx,&rs232_device.rs232_config[rs232_device.rs232_dev_count].caps) != OK)
                    {
                        RS232_DBG(ALL_FEATURES,RS232_ERR, "Unable to get device info");
                        retval = NOT_OK;
                        continue;
                    }

                    RS232_DBG(ALL_FEATURES,RS232_MSG, "rs232_device.rs232_config.caps.Devicename = %s \n \
                                                       rs232_device.rs232_config.caps.stopBits = %u \n \
                                                       rs232_device.rs232_config.caps.parities = %u \n \
                                                       rs232_device.rs232_config.caps.dataBits = %u \n \
                                                       rs232_device.rs232_config.caps.flowControls = %u \n \
                                                       rs232_device.rs232_config.caps.baudRates = %u \n \
                                                       rs232_device.rs232_config.caps.readableLines = %u \n \
                                                       rs232_device.rs232_config.caps.writeableLines = %u \n", 
                        rs232_device.rs232_config[rs232_device.rs232_dev_count].caps.device.name,
                        rs232_device.rs232_config[rs232_device.rs232_dev_count].caps.stopBits,
                        rs232_device.rs232_config[rs232_device.rs232_dev_count].caps.parities,
                        rs232_device.rs232_config[rs232_device.rs232_dev_count].caps.dataBits,
                        rs232_device.rs232_config[rs232_device.rs232_dev_count].caps.flowControls,
                        rs232_device.rs232_config[rs232_device.rs232_dev_count].caps.baudRates,
                        rs232_device.rs232_config[rs232_device.rs232_dev_count].caps.readableLines,
                        rs232_device.rs232_config[rs232_device.rs232_dev_count].caps.writeableLines);



                    if (strcmp(rs232_device.rs232_config[rs232_device.rs232_dev_count].caps.device.name,rs232_device.rs232_config[rs232_device.rs232_dev_count].device_name) == 0)
                    {
                        RS232_DBG(ALL_FEATURES,RS232_MSG,"Expected device name found %s",rs232_device.rs232_config[rs232_device.rs232_dev_count].device_name);
                        retval = OK;
                        break;
                    }

                }

                if (idx == num_devices)
                {
                    RS232_DBG(ALL_FEATURES,RS232_ERR,"Not able to find any serial device with name : %s",rs232_device.rs232_config[rs232_device.rs232_dev_count].device_name);
                    retval = NOT_OK;
                  break;
                }


                if (SHIM_SerialOpenDevice(rs232_device.rs232_config[rs232_device.rs232_dev_count].caps.device,&rs232_device.rs232_config[rs232_device.rs232_dev_count].fd) != OK)
                {
                    RS232_DBG(ALL_FEATURES,RS232_ERR, "Unable to open serial device ");
                    retval = NOT_OK;
                    break;
                }

                if (SHIM_SerialConfigureDevice(rs232_device.rs232_config[rs232_device.rs232_dev_count].fd, &rs232_device.rs232_config[rs232_device.rs232_dev_count].config) != OK)
                {
                    RS232_DBG(ALL_FEATURES,RS232_ERR, "Unable to configure serial device ");
                    retval = NOT_OK;
                    break;
                }

                rs232_device.rs232_dev_count++;
			}
            
#else

            rs232_device.rs232_buffer_mgmt = malloc(sizeof (RS232_BUFFER_MANAGEMENT_T));
            if (rs232_device.rs232_buffer_mgmt == NULL)
            {
                RS232_DBG(ALL_FEATURES,RS232_ERR, "Could not allocate memory");
                break;
            }
            memset(rs232_device.rs232_buffer_mgmt, 0, sizeof(RS232_BUFFER_MANAGEMENT_T)); 

            rs232_device.rs232_config = malloc(sizeof (RS232_T));
            if (rs232_device.rs232_config == NULL)
            {
                RS232_DBG(ALL_FEATURES,RS232_ERR, "Could not allocate memory");
                break;
            }
            
            retval = RS232ReOpen(CDI_DEV_NUM);
            if(retval != OK)
            {
                RS232_DBG(ALL_FEATURES,RS232_ERR, "RS232Init : RS232ReOpen returned %u\n", retval);
                break;
            }

            rval = RS232_IOCTL(rs232_device.rs232_config->fd, SERIAL_GET_CAPS, &rs232_device.rs232_config->caps);
            if(rval == -1)
            {
                RS232_DBG(ALL_FEATURES,RS232_ERR, "RS232Init : Unable to get RS232 capabilities\n");
                retval = NOT_OK;
                break;
            }

            RS232_DBG(ALL_FEATURES,RS232_MSG, "rs232_device.rs232_config.caps.stopBits = %u\n", 
                rs232_device.rs232_config->caps.stopBits);
            RS232_DBG(ALL_FEATURES,RS232_MSG, "rs232_device.rs232_config.caps.parities = %u\n", 
                rs232_device.rs232_config->caps.parities);
            RS232_DBG(ALL_FEATURES,RS232_MSG, "rs232_device.rs232_config.caps.dataBits = %u\n", 
                rs232_device.rs232_config->caps.dataBits);
            RS232_DBG(ALL_FEATURES,RS232_MSG, "rs232_device.rs232_config.caps.flowControls = %u\n", 
                rs232_device.rs232_config->caps.flowControls);
            RS232_DBG(ALL_FEATURES,RS232_MSG, "rs232_device.rs232_config.caps.baudRates = %u\n",
                rs232_device.rs232_config->caps.baudRates);
            RS232_DBG(ALL_FEATURES,RS232_MSG, "rs232_device.rs232_config.caps.readableLines = %u\n", 
                rs232_device.rs232_config->caps.readableLines);
            RS232_DBG(ALL_FEATURES,RS232_MSG, "rs232_device.rs232_config.caps.writeableLines = %u\n", 
                rs232_device.rs232_config->caps.writeableLines);

            retval = RS232Configure(SERIAL_BAUD_RATE_9600, SERIAL_FLOW_CONTROL_NONE);
            if(retval != OK)
            {
                RS232_DBG(ALL_FEATURES,RS232_ERR, "RS232Init : RS232Configure failed, returned %u\n", retval);
                break;
            }
#endif  /* #ifndef SHIM_USE_CDI_SERIAL_DEVICE */
           /**********************************************
            * Create task to monitor RS232
            **********************************************/

            os_err = OSAddTask(RS232PollThread, RS232_PRIORITY, NULL, 0);
            if(os_err != OS_NO_ERR)
            {
                RS232_DBG(ALL_FEATURES,RS232_ERR, "SFE - can't create SatFrontEndTask thread os_err = %d\n", os_err);
            }
            else
            {
                RS232_DBG(ALL_FEATURES,RS232_MSG, "RS232Init : RS232 task created sucessfully\n");
                retval = OK;
            }

#ifdef TESTING_RS232_HDI2CDI
            if(retval == OK)
            {
                rval = pthread_create(&pRS232TestThreadId, NULL, RS232TestThread, NULL);
            }
#endif
            rs232_device.rs232_init_complete = TRUE;
        }
    }while (0);

    RS232_DBG(ALL_FEATURES,RS232_XIT, "retval = %d\n", retval);
    return(retval);
}
#endif

#if defined(SHIM_CONFIG_RS232_SUPPORTED) && !defined(SHIM_USE_CDI_SERIAL_DEVICE)
void SHIM_GstSerialConfigData(RS232_T  *rs232_config, int devno)
{

	strncpy(rs232_config->device_name,gstSerialCfg.pstSerialConfig[devno].deviceName, (sizeof(rs232_config->device_name)));
	rs232_config->config.stopBits = gstSerialCfg.pstSerialConfig[devno].serialConfig.stopBits;
	rs232_config->config.parity = gstSerialCfg.pstSerialConfig[devno].serialConfig.parities;
	rs232_config->config.dataBits = gstSerialCfg.pstSerialConfig[devno].serialConfig.dataBits;
	rs232_config->config.baudRate = gstSerialCfg.pstSerialConfig[devno].serialConfig.baudRates;
	rs232_config->config.flowControl = gstSerialCfg.pstSerialConfig[devno].serialConfig.flowControls;
/*
	strncpy(rs232_config->device_name,"/dev/ttyS1", (sizeof(rs232_config->device_name)));
	rs232_config->config.baudRate = SERIAL_BAUD_RATE_9600;
	rs232_config->config.dataBits = SERIAL_DATA_BITS_8;
	rs232_config->config.parity = SERIAL_PARITY_NONE;
	rs232_config->config.stopBits = SERIAL_STOP_BITS_1;
	rs232_config->config.flowControl = SERIAL_FLOW_CONTROL_NONE;
*/
}
#endif
    
/****************************************************************************
 *
 *  Function Name : HDISetRS232BaudRate
 *  Description   : Allows the core to control the baud rate of the RS232 port
 *
 *  Arguments In  : baud_rate           Baud rate to be set
 *                  
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *    
 ******************************************************************************/
HDI_STATUS HDISetRS232BaudRate (LOW_SPEED_BAUD_RATES baud_rate)
{
   
    HDI_STATUS  retval      = FEATURE_NOT_SUPPORTED;
    
#ifdef SHIM_CONFIG_RS232_SUPPORTED
    retval = SHIM_SetRS232BaudRate(0, baud_rate);
#endif
    return retval;
}

#ifdef SHIM_CONFIG_RS232_SUPPORTED
HDI_STATUS SHIM_SetRS232BaudRate (uint32_t rs232_index,LOW_SPEED_BAUD_RATES baud_rate)
{

    HDI_STATUS status = OK;

#ifndef SHIM_USE_CDI_SERIAL_DEVICE
    uint32_t prev_baud_rate;
#endif

    RS232_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "baud_rate= %d", baud_rate);

    do
    {
        if (rs232_index >= rs232_device.rs232_dev_count)
        {
            status = PARAMETER_ERROR;
            RS232_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "PARAMETER_ERROR : %d", baud_rate);
            break;
        }
        
        /* do parameter checking here */
        if((baud_rate < BAUD_110) || (baud_rate > BAUD_115200))
        {
            status = PARAMETER_ERROR;
            RS232_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "PARAMETER_ERROR : %d", baud_rate);
            break;
        }

        if ((rs232_device.rs232_config[rs232_index].caps.baudRates & gshim_cdi_baudrates[baud_rate]) == 0)
        {
            RS232_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Non supported baud rate, Capability : %#x , required: %#x",
                rs232_device.rs232_config[rs232_index].caps.baudRates,gshim_cdi_baudrates[baud_rate]);
            status = NOT_OK;
            break;
        }
    
#ifndef SHIM_USE_CDI_SERIAL_DEVICE

        prev_baud_rate = rs232_device.rs232_config[rs232_index].config.baudRate;
        rs232_device.rs232_config[rs232_index].config.baudRate = gshim_cdi_baudrates[baud_rate];

        if (SHIM_SerialConfigureDevice(rs232_device.rs232_config[rs232_index].fd, &rs232_device.rs232_config[rs232_index].config) != OK)
        {
            RS232_DBG(ALL_FEATURES,RS232_ERR, "Unable to configure serial device ");
            rs232_device.rs232_config[rs232_index].config.baudRate = prev_baud_rate;
            status = NOT_OK;
            break;
        }  
#else

        /* Must reopen the device as SERIAL_CONFIGURE cannot
           be called on an already configured device */
        status = RS232ReOpen(CDI_DEV_NUM);
        if(status != OK)
        {
            status = RS232Configure(baud_rate, rs232_device.rs232_config[rs232_index].config.flowControl);
        }
#endif
    }while(0);

    return status;
}
#endif


/****************************************************************************
 *
 *  Function Name : HDISetRS232FlowControl
 *  Description   : Sets the flow control method for the RS232 port
 *
 *  Arguments In  : flow_control = Flow control method to be used
 *                  
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *    
 ******************************************************************************/
HDI_STATUS HDISetRS232FlowControl (FLOW_CONTROL_METHODS flow_control)
{

    HDI_STATUS  retval      = FEATURE_NOT_SUPPORTED;
    
#ifdef SHIM_CONFIG_RS232_SUPPORTED
    retval = SHIM_SetRS232FlowControl(0,flow_control);
#endif
    return retval;
}

#ifdef SHIM_CONFIG_RS232_SUPPORTED
HDI_STATUS SHIM_SetRS232FlowControl(uint32_t rs232_index, FLOW_CONTROL_METHODS flow_control)
{

    HDI_STATUS status = OK;
    uint32_t prev_flow_control;

    RS232_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "flow_control = %d", flow_control);

    do
    {
        if (rs232_index >= rs232_device.rs232_dev_count)
        {
            status = PARAMETER_ERROR;
            RS232_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "PARAMETER_ERROR : %d", flow_control);
            break;
        }
        
        /* do parameter checking here */
        if((flow_control < NO_FLOW_CONTROL) || (flow_control > HW_FLOW_CONTROL))
        {
            status = PARAMETER_ERROR;
            RS232_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "PARAMETER_ERROR : %d", flow_control);
            break;
        }

        if ((rs232_device.rs232_config[rs232_index].caps.flowControls & gshim_flowcontrol [flow_control]) == 0)
        {
            RS232_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Non supported flow control, Capability : %#x , required: %#x",
                rs232_device.rs232_config[rs232_index].caps.flowControls,gshim_flowcontrol [flow_control]);
            status = NOT_OK;
            break;
        }
    
#ifndef SHIM_USE_CDI_SERIAL_DEVICE

        prev_flow_control = rs232_device.rs232_config[rs232_index].config.flowControl;
        rs232_device.rs232_config[rs232_index].config.flowControl = gshim_flowcontrol [flow_control];

        if (SHIM_SerialConfigureDevice(rs232_device.rs232_config[rs232_index].fd, &rs232_device.rs232_config[rs232_index].config) != OK)
        {
            RS232_DBG(ALL_FEATURES,RS232_ERR, "Unable to configure serial device ");
            rs232_device.rs232_config[rs232_index].config.flowControl = prev_flow_control;
            status = NOT_OK;
            break;
        }  
#else
        RS232_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "flow_control = %d, Feature Not Suppported", flow_control);
        /* Must reopen the device as SERIAL_CONFIGURE cannot
           be called on an already configured device 
         */
        status = RS232ReOpen(CDI_DEV_NUM);
        if(status != OK)
        {
            status = RS232Configure(rs232_device.rs232_config->config.baudRate, gshim_flowcontrol [flow_control]);
        }

#endif



    }while(0);
    RS232_DBG(ALL_FEATURES,RS232_XIT, "status = %d\n", status);
    return (status);
}
#endif



/****************************************************************************
 *
 *  Function Name : HDIRequestRS232Tx
 *  Description   : Requests transmission of data via the RS232 port
 *
 *  Arguments In  : buffer_p = Pointer to the start of the data to be transmitted
 *                  num_bytes = Number of bytes to be transferred
 *                  request_tag = Request tag identifying this request
 *                  event_qualifier = Event qualifier for this request
 *                  
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *    
 ******************************************************************************/
HDI_STATUS HDIRequestRS232Tx (UBYTE  *buffer_p,
                              USHORT num_bytes,
                              TAG    request_tag,
                              UBYTE  event_qualifier)
{
    HDI_STATUS ret_value = FEATURE_NOT_SUPPORTED;

#ifdef SHIM_CONFIG_RS232_SUPPORTED

     ret_value = SHIM_RequestRS232Tx(0,buffer_p,num_bytes,
                                        request_tag,  event_qualifier);

#endif
    return ret_value;
}


HDI_STATUS SHIM_RequestRS232Tx (uint32_t rs232_index,
                               UBYTE  *buffer_p,
                              USHORT num_bytes,
                              TAG    request_tag,
                              UBYTE  event_qualifier)
{
    HDI_STATUS ret_value = NOT_OK;

    RS232_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "rs232_index : %d\n buffer_p     = %p\n"
                          "num_bytes    = %d\n"
                          "event_qual   = %d\n", 
                          rs232_index,buffer_p, num_bytes, event_qualifier);
    


/* do parameter checking here */
    if ((buffer_p == NULL) || (request_tag == NULL) || !num_bytes)
    {
        ret_value = PARAMETER_ERROR;
    }
    else if(rs232_device.rs232_init_complete) /* Check buffer management is initialised */
    {
        if(RS232AddTxRequest(rs232_index,buffer_p, num_bytes, request_tag, event_qualifier) == 0)
        {
            ret_value = OK;
        }
        else
        {
            /* No space */
            ret_value = RS232_TX_REQUEST_OVERFLOW;
        }
    }

    RS232_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "retval = %d\n", ret_value);
    return(ret_value); 
}

/****************************************************************************
 *
 *  Function Name : HDICancelRS232Tx
 *  Description   : Cancels all outstanding RS232 transimiision requests
 *
 *  Arguments In  : None
 *                  
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *    
 ******************************************************************************/
HDI_STATUS HDICancelRS232Tx (void)
{

    HDI_STATUS ret_value = FEATURE_NOT_SUPPORTED;

#ifdef SHIM_CONFIG_RS232_SUPPORTED
    ret_value = SHIM_CancelRS232Tx(0);
#endif

    return ret_value;

}

HDI_STATUS SHIM_CancelRS232Tx(uint32_t rs232_idx)
{
	UBYTE os_err = OS_SEM_ERR;
    char clear_data;
	
	RS232_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "rs232_idx : %d",rs232_idx);

    do
    {
        SHIM_ACQUIRE_RS232_LOCK(rs232_idx,os_err);
        if (os_err != OS_NO_ERR)
        {
            RS232_DBG(ALL_FEATURES,RS232_ERR, "Unable to acquire lock ");
            break;
        }

        /* reset the buffer management */
        memset(&rs232_device.rs232_buffer_mgmt[rs232_idx], 0, sizeof(RS232_BUFFER_MANAGEMENT_T)); 

        /* Clear any pending wakeup of poll */
        while (SHIM_CLEAR_RS232_POLL(rs232_idx,clear_data) > 0);


        SHIM_RELEASE_RS232_LOCK(rs232_idx);

    }while(0);

    RS232_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "retval = %d\n", OK);
    return OK;

}


#ifdef SHIM_CONFIG_RS232_SUPPORTED
/****************************************************************************
 *
 *  Function Name : RS232PollThread
 *  Description   : Task for polling RS232 reads and writes
 *
 *  Arguments In  : arg - thread arguments, unused
 *                  
 *  Modifies      : N/A
 *  Returns       : Thread return status, always NULL
 *    
 ******************************************************************************/
static void RS232PollThread(void *pdata)
{
    UBYTE os_err;
    struct   pollfd pollfds[2];
    int poll_rval = 0;
    int num_pollfds = 0;
    uint32_t idx;

    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(driver_sync_sem);

    for (num_pollfds=0;num_pollfds < 2* rs232_device.rs232_dev_count;num_pollfds+=2)
    {

        pollfds[num_pollfds].fd = rs232_device.rs232_config[num_pollfds>>1].fd;
        pollfds[num_pollfds].events=POLLIN;

        pollfds[num_pollfds +1].fd = rs232_device.rs232_config[num_pollfds>>1].read_fd;
        pollfds[num_pollfds +1].events=POLLIN;
    }
    
    while(1)
    {

        poll_rval = poll(pollfds,num_pollfds,SHIM_POLL_PERIOD_FOR_SERIAL_DEVICE);

        if (poll_rval > 0)
        {

            for (idx = 0; idx< num_pollfds;idx+=2)
            {

                if (pollfds[idx].revents & POLLIN)
                {
                    RS232DoRx(idx >> 1);   /* Receive some data  */
                    pollfds[idx].revents = 0;
                }
                
                if (pollfds[idx + 1].revents & POLLIN)
                {
                    RS232DoTx(idx >> 1);    /* Transmit some data */
                    pollfds[idx + 1].revents = 0;
                }
                

            }
        }
    }
}
#endif

#ifdef SHIM_CONFIG_RS232_SUPPORTED
/****************************************************************************
 *
 *  Function Name : Rs232DoTx
 *  Description   : Transmit 1 buffers worth of queued data
 *
 *  Arguments In  : None
 *                  
 *  Modifies      : N/A
 *  Returns       : N/A void
 *    
 ******************************************************************************/
static void RS232DoTx(uint32_t rs232_idx)
{
    int                      next;
    HDI_PL_RS232_TX_COMPLETE rs232_payload;
    ULONG                    *payload;
    char                   clear_poll;
    UBYTE os_err = OS_SEM_ERR;
    RS232_DBG(ALL_FEATURES,RS232_NTRY, "");   

    do
    {
        SHIM_ACQUIRE_RS232_LOCK(rs232_idx,os_err);
        if (os_err != OS_NO_ERR)
        {
            RS232_DBG(ALL_FEATURES,RS232_ERR, "Unable to acquire lock ");
            break;
        }


        if(rs232_device.rs232_config[rs232_idx].fd != -1)
        {
            /* Find the next buffer to be transmitted */
            next = rs232_device.rs232_buffer_mgmt[rs232_idx].tx_next_to_be_tx;
            if(rs232_device.rs232_buffer_mgmt[rs232_idx].tx_rs232_buffers[next].in_use == RS232_BUFF_IN_USE)
            {
                /* X-mit now ! */
                if(write(rs232_device.rs232_config[rs232_idx].fd, 
                            rs232_device.rs232_buffer_mgmt[rs232_idx].tx_rs232_buffers[next].p_buff, 
                            rs232_device.rs232_buffer_mgmt[rs232_idx].tx_rs232_buffers[next].num_bytes) > 0)
                {
                    /* POST to CORE */
                    RS232_DBG(ALL_FEATURES,RS232_MSG, "write() event_qualifer = %d, buffer#%d\n",
                                                    rs232_device.rs232_buffer_mgmt[rs232_idx].tx_rs232_buffers[next].event_qualifier, next); 
                    RS232_DBG(ALL_FEATURES,RS232_MSG, "rs232_device.rs232_buffer_mgmt.tx_next_to_be_tx =%d\n", 
                                                    rs232_device.rs232_buffer_mgmt[rs232_idx].tx_next_to_be_tx);
                    rs232_payload.event_qualifier = rs232_device.rs232_buffer_mgmt[rs232_idx].tx_rs232_buffers[next].event_qualifier;
                    rs232_payload.request_tag     = rs232_device.rs232_buffer_mgmt[rs232_idx].tx_rs232_buffers[next].request_tag;
                    payload = (ULONG*)&rs232_payload;

                    OSQPostToCore(HDI_EV_RS232_TX_COMPLETE, &rs232_payload, 
                                      (USHORT)sizeof(HDI_PL_RS232_TX_COMPLETE));
                    RS232_DBG(ALL_FEATURES,RS232_MSG, "RS232DoTx : OSQPostToCore() called\n");
                    /* Mark buffer slot as no longer in use */
                    rs232_device.rs232_buffer_mgmt[rs232_idx].tx_rs232_buffers[next].in_use = RS232_BUFF_UNUSED;
                    /* Move next counter to point at the next slot */
                    next++;
                    rs232_device.rs232_buffer_mgmt[rs232_idx].tx_next_to_be_tx = next % RS232_MAX_CONCURRENT_BUFFERS;
                    /* Update the number of requests currently in progress - this probably needs semaphore protection */
                    rs232_device.rs232_buffer_mgmt[rs232_idx].tx_num_requests--;
                }

                SHIM_CLEAR_RS232_POLL(rs232_idx,clear_poll);
            }
        }

        SHIM_RELEASE_RS232_LOCK(rs232_idx);
    }while(0);
    RS232_DBG(ALL_FEATURES,RS232_XIT, " ");    
}
/****************************************************************************
 *
 *  Function Name : RS232DoRx
 *  Description   : Receive 1 buffers worth of queued data
 *
 *  Arguments In  : None
 *                  
 *  Modifies      : N/A
 *  Returns       : N/A void
 *    
 ******************************************************************************/
static void RS232DoRx(uint32_t rs232_idx)
{
    char                            buff[RS232_READ_BUFF_SIZE];
    int                         count;
    PACKET_TRANSFER_PARAMS  packet_params;
    HDI_STATUS                  ret_value;

    RS232_DBG(ALL_FEATURES,RS232_NTRY, "rs232_idx : %d",rs232_idx);   

    /* Semaphore shall not be required untill we close and open the fd */
    
    if(rs232_device.rs232_config[rs232_idx].fd != -1)
    {
        /***************************************************************************
          The Core has a circular buffer into which Rx data is placed. There are two
          cases. 

            1) Data is transferred to the start or middle of the circular buffer. This
               is simple as the data is just memcpy'd into the Cores circular buffer 
                at the location indicated by the core.
            2) Data is transferred at the end of the circular buffer and 'wraps' 
               back round to the start of the circular buffer. 

                    +--------------------------------------+ buffer_start_p
                    |  Wrapped around data                 |
                    +--------------------------------------+ additional_transfer_size
                    |                                      |
                    |                                      |
                    |                                      |
                    +--------------------------------------+ write_p
                    |  First chunk of data                 |
                    +--------------------------------------+ main_transfer_size


          The drivers request some space in the circular buffer by calling 
                CORERequestRS232RxDataBuffer()
          On return the Core gives the driver the following information :
            packet_params.write_p                       - Pointer to address to start 
                                                     writing data
            packet_params.main_transfer_size            - Size of the first chunk of data
            packet_params.additional_transfer_size  - Size of any additional data to 
                                                                  write at the start of the buffer
            packet_params.buffer_start_p                - Pointer to start of buffer
                


        ***************************************************************************/
        
        /* At the moment, because poll() & select() do not work for this device with 
           win32 we have no option but just to discard data if NO_SPACE is returned 
         */
        count = read(rs232_device.rs232_config[rs232_idx].fd, buff, RS232_READ_BUFF_SIZE);
        /* If some data was received */
        if(count)
        {
            buff[count] = 0;
            RS232_DBG(ALL_FEATURES,RS232_MSG, " read(%s) received some data\n", buff);
            /* Request a buffer */
            RS232_DBG(ALL_FEATURES,RS232_MSG, "CORERequestRS232RxDataBuffer(%d, packet_params\n", count);

            /* TBD - Future enhancement - This CORE interface needs to be enhanced whenever rs232_idx is > 0 */
            ret_value = CORERequestRS232RxDataBuffer ((UBYTE)count, &packet_params);
            if(ret_value == OK)
            {
                /* Copy the main transfer buffer chunk */
                memcpy(packet_params.write_p, buff, packet_params.main_transfer_size);
                packet_params.write_p+=packet_params.main_transfer_size;
                /* Now deal with the last chunk that goes at the start of the circular buffer */
                if(packet_params.additional_transfer_size > 0)
                {
                    memcpy(packet_params.buffer_start_p,                /* Start copying to the start of the circular buffer */
                             buff+packet_params.main_transfer_size,   /* From the start of our buff + number of bytes already copied */
                             packet_params.additional_transfer_size); /* Copy the remaining number of bytes */
                }
                /* Tell the core we've finished - Note the length argument differs
                   in size between the two CORE functions. Daft huh ? */
                RS232_DBG(ALL_FEATURES,RS232_MSG, "CORERS232RxDataTransferred(%d)\n", count);

                /* TBD - Future enhancement - This CORE interface needs to be enhanced whenever rs232_idx is > 0 */
                CORERS232RxDataTransferred((USHORT)count);
            }
        }
    }
    RS232_DBG(ALL_FEATURES,RS232_XIT, " ");    
}
#endif

/****************************************************************************
 *
 *  Function Name : RS232AddTxRequest
 *  Description   : Allocates a slot in the circular buffer for a TX request
 *
 *  Arguments In  : buff         - Buffer containing the data
 *                  num_bytes   - The number of bytes to be Tx'd 
 *                  request_tag - Id tag associated with this Tx request
 *                  ev._qual.   - Unique Id for this Tx request
 *                  
 *  Modifies      : N/A
 *  Returns       : 0 - if Ok, -1 on error (No Space left in buffs!)
 *    
 ******************************************************************************/
 
static int RS232AddTxRequest(uint32_t rs232_index,UBYTE *buff, USHORT num_bytes, TAG request_tag, 
                                      UBYTE event_qualifier)
{
    uint8_t fp;
    int ret_value = -1;
    UBYTE os_err;

    RS232_DBG(ALL_FEATURES,RS232_NTRY, "rs232_index: %d\nbuff         = %p\n"
                          "num_bytes    = %d\n"
                          "event_qual   = %d\n",
                          rs232_index,buff, num_bytes, event_qualifier);


    do
    {
        SHIM_ACQUIRE_RS232_LOCK(rs232_index,os_err);
        if (os_err != OS_NO_ERR)
        {
            RS232_DBG(ALL_FEATURES,RS232_ERR, "Unable to acquire lock ");
            break;
        }
        
        fp = rs232_device.rs232_buffer_mgmt[rs232_index].tx_free_pos;

        /* If the next buffer slot is available then allocate it for this request */
        if(!rs232_device.rs232_buffer_mgmt[rs232_index].tx_rs232_buffers[fp].in_use)
        {
            rs232_device.rs232_buffer_mgmt[rs232_index].tx_num_requests++;
            /* Record the details of the Tx request in the buffer mgmt structure*/
           rs232_device.rs232_buffer_mgmt[rs232_index].tx_rs232_buffers[fp].in_use            = RS232_BUFF_IN_USE;
            rs232_device.rs232_buffer_mgmt[rs232_index].tx_rs232_buffers[fp].p_buff            = buff;
            rs232_device.rs232_buffer_mgmt[rs232_index].tx_rs232_buffers[fp].num_bytes         = num_bytes;
            rs232_device.rs232_buffer_mgmt[rs232_index].tx_rs232_buffers[fp].request_tag     = request_tag;
            rs232_device.rs232_buffer_mgmt[rs232_index].tx_rs232_buffers[fp].event_qualifier = event_qualifier;
            /* Increment the free position counter (and wrap around to start of
               the circular buffers if needed) */
           fp++;
            rs232_device.rs232_buffer_mgmt[rs232_index].tx_free_pos = fp % (RS232_MAX_CONCURRENT_BUFFERS);
            /* Success */
            ret_value = 0;

            SHIM_WAKEUP_RS232_POLL(rs232_index);
        }
        else
        {
            RS232_DBG(ALL_FEATURES,RS232_MSG, "AddTxBuffer : No more space in the circular buffer\n");
        }

        SHIM_RELEASE_RS232_LOCK(rs232_index);

    }while(0);

    RS232_DBG(ALL_FEATURES,RS232_XIT, "retval = %d\n", ret_value);
    return(ret_value);
}

 	

#ifdef TESTING_RS232_HDI2CDI

/****************************************************************************
 *
 *  Function Name : RS232TestThread
 *  Description   : Tests RS232 Tx for the hdi2cdi glue shim layer. Not to be
 *                  compiled into the real McCoy code.
 *
 *  Arguments In  : arg      - Arguments passed to thread 
 *                  
 *  Modifies      : N/A
 *  Returns       : N/A
 *    
 ******************************************************************************/
static void *RS232TestThread(void *arg)
{

/*    char test[] =   "JABBERWOCKY\r\nby Lewis Carroll\r\n.Twas brillig, and the slithy toves\r\n" \
                    "Did gyre and gimble in the wabe:\r\nAll mimsy were the borogoves,\r\n" \
                    "And the mome raths outgrabe.\r\nBeware the Jabberwock, my son!\r\n" \
                    "The jaws that bite, the claws that catch!\r\nBeware the Jubjub bird, and shun\r\n" \
                    "The frumious Bandersnatch!\r\n\r\n" \
                    "He took his vorpal sword in hand:\r\nLong time the manxome foe he sought.\r\n" \
                    "So rested he by the Tumtum tree,\r\nAnd stood awhile in thought.\r\n\r\n"
                    "And, as in uffish thought he stood,\r\nThe Jabberwock, with eyes of flame,\r\n" \
                    "Came whiffling through the tulgey wood,\r\nAnd burbled as it came!\r\n\r\n" \
                    "One, two! One, two! And through and through\r\nThe vorpal blade went snicker-snack!\r\n" \
                    "He left it dead, and with its head\r\nHe went galumphing back.\r\n\r\n" \
                    "And, hast thou slain the Jabberwock?\r\nCome to my arms, my beamish boy!\r\n "\
                    "O frabjous day! Callooh! Callay!\r\nHe chortled in his joy.\r\n\r\n" \
                    ".Twas brillig, and the slithy toves\r\nDid gyre and gimble in the wabe:\r\n" \
                    "All mimsy were the borogoves,\r\nAnd the mome raths outgrabe.\r\n\r\n";
*/
  
    char test[] = "ATE1\r";
    TAG         request_tag;
    UBYTE       event_qualifier;
    HDI_STATUS  status;
    USHORT      count, len, txsize;
int res =-1;
	int bufferSize =300;
	char buffer[300] = {0};
int FD = rs232_device.rs232_config[0].fd;
    RS232_DBG(ALL_FEATURES,RS232_NTRY,"-----RS232 Test task created-----\n"
                         "-----RS232 Test task created-----\n"
                         "-----RS232 Test task created-----\n"
                         "----_RS232 Test task created-----\n"); 
    usleep(3);
    RS232_DBG(ALL_FEATURES,RS232_MSG, "-----RS232 Test task starting-----\n"
                         "-----RS232 Test task starting-----\n"
                         "-----RS232 Test task starting-----\n"
                         "----_RS232 Test task starting-----\n");
    len = strlen(test);
    txsize = strlen("ATE1\r");
    request_tag = (void*)0x11223344; 
    event_qualifier = 0x01;
	sleep(5);
#ifdef SHIM_CONFIG_RELAY_SUPPORT
    HDISHIM_ControlGPIODevice(GPRS_RESET_GPIO, GPIO_HIGH);
#endif
    sleep(5);
            res = write(FD, "ATE1\r",strlen("ATE1\r"));
		    printf("Write ATE1\r\n");
		    sleep(1);
		    memset(buffer, 0x0, bufferSize);
	    	res = read(FD,buffer,300);
    		sleep(1);
            printf("Modem read buffer = %s\n and the result from Read Attempt = %d\n",buffer, res);
    
            res = write(FD, "ATE0\r",strlen("ATE0\r"));
            printf("Write ATE0\r\n");
            sleep(1);
            memset(buffer, 0x0, bufferSize);
            res = read(FD,buffer,300);
            sleep(1);
            printf("Modem read buffer = %s\n and the result from Read Attempt = %d\n",buffer, res);
    
            res = write(FD, "AT+CPIN?\r",strlen("AT+CPIN?\r"));
            printf("Write AT+CPIN?\r\n");
            sleep(1);
            memset(buffer, 0x0, bufferSize);
            res = read(FD,buffer,300);
            sleep(1);
            printf("modem read buffer = %s\n and the result from Read Attempt = %d\n",buffer, res);
    
            res = write(FD, "AT+GSMSTATUS\r",strlen("AT+GSMSTATUS\r"));
            printf("Write AT+GSMSTATUS\r\n");               
            sleep(1);
            memset(buffer, 0x0, bufferSize);
            res = read(FD,buffer,300);
            sleep(1);
            printf("modem read buffer = %s\n and the result from Read Attempt = %d\n",buffer, res);

//sleep(50);
    count = 0;
while(1)
{
    status = HDIRequestRS232Tx ((UBYTE*)(test+count), 
                                                      txsize,
                                                      request_tag, 
                                                      event_qualifier);

    while(0)
    {
        count = 0;
        while(count < (len - txsize))
        {
            while(rs232_device.rs232_buffer_mgmt->tx_num_requests >= (RS232_MAX_CONCURRENT_BUFFERS))
            {
                RS232_DBG(ALL_FEATURES,RS232_MSG, "RS232TestThread : *****Sleeping  8 requests in progress *******\n\n");
                usleep(500000);     
            }
                    sleep(5);
            status = HDIRequestRS232Tx ((UBYTE*)(test+count), 
                                                    txsize,
                                                    request_tag, 
                                                    event_qualifier);
            count+=txsize;
            event_qualifier++;
        }
        while(rs232_device.rs232_buffer_mgmt->tx_num_requests >= (RS232_MAX_CONCURRENT_BUFFERS))
        {
            RS232_DBG(ALL_FEATURES,RS232_MSG, "RS232TestThread : *****Sleeping  8 requests in progress *******\n\n");
            usleep(500000);     
        }
        sleep(5);
        status = HDIRequestRS232Tx ((UBYTE*)(test+count),
                                                (USHORT)(len-count),
                                                request_tag, 
                                                event_qualifier);
        event_qualifier++;
        sleep(5);

    }
sleep(10);
}
    RS232_DBG(ALL_FEATURES,RS232_XIT, "retval = NULL\n");
    return NULL;
}
#endif


