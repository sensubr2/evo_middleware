/*
    Copyright (c) BSKYB Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    BSKYB Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with BSKYB Limited.
    Use of this material without an express licence from BSKYB Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/**
 * @mainpage PPPD - point to point protocol development
 *
 * pppd_mmInterface
 * This file defines the functions related to Modem device operations
 *
 * @author Karim sayed
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author
 * @version
 * @date
 */

#include <stdbool.h>
#include <pppd_api.h>
#include <pppd_common.h>
#include <pppd_messages.h>
#include <memman_api.h>
#include <diag_log.h>
#include <string.h>
#include <pppd_server.h>
#include <pppd_log.h>
#include <pppd_memman.h>
#include <nds/xnet.h>
#include <nds/xiptun.h>
#include <nds/serial.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <layer.h>
#include <defs.h>
#include <mbuf.h>
#include <timer.h>
#include <fsm.h>
#include <ip.h>
#include <ipcp.h>
#include <descriptor.h>
#include <lcp.h>
#include <ccp.h>
#include <link.h>
#include <ncp.h>
#include <bundle.h>
#include <async.h>
#include <physical.h>
#include <auth.h>
#include <proto.h>
#include <chap.h>
#include <sig.h>
#include <datalink.h>
#include <stdlib.h>
#include <sys/time.h>
#include <semaphore.h>
#include <time.h>
#include <errno.h>
//mm files
#include "modem_api.h"
#include <modem_data.h>
#include <unistd.h>
#include <fcntl.h>

extern bool g_debug_pppd_enabled; /* PPPD debug feature */

/** @brief buffer to read data from modem device */ 
static uint8_t  modem_data[IPDATA_LENGTH];
/** @brief extern variable mainly used for release callback */
extern PPPD_SERVER_Info* server_info;

/** @brief Defines the value set for the SET_LINES ioctl of modem device */
#define SET_SERIAL_DATA SERIAL_LINE_DSR | SERIAL_LINE_DCD | SERIAL_LINE_RI
/** @brief Defines the buffer size for receiving the response for AT Command Execution on the modem device */ 
#define COMMAND_RESPONSE_SIZE 500
/** @brief Defines the complete control flag to be set to MM for the modem device */
#define COMPLETE_CONTROL true
/** @brief Defines the buffer size for the AT Command to be executed on the modem device */ 
#define COMMAND_ISSUE_BUFFER_SIZE	50
/** @brief Defines the max number of retry for the AT commands */
#define MAX_RETRY_LIMIT	30 /* total wait time MAX_RETRY_LIMIT * select timeout (~2 Sec)	*/

/** @brief Defines max response time for the dial 30*2sec = 60sec */ 
#define MAX_DIAL_RES_TIME 30 

/** @brief PPPD Sleep Macros in micro sec to be used appropriately in code execution */
#define PPPD_MM_SLEEP_100000		100000
#define PPPD_MM_SLEEP_300000		300000
#define PPPD_MM_SLEEP_1100000		1100000
/** @brief PPPD Sleep Macro in milli sec to be used appropriately in code execution */
#define PPPD_MM_SLEEP_2000			2000
/** @brief macro for semaphore waiting time in sec  */
#define SEM_WAIT_TIME 5

/** @brief Macro defines V90 Protocol for AT&Hn Command - DCE-DCE Rate */
#define PPPD_V90_ONLY_MODE			1
/** @brief Macro defines the 9600bps value for AT&Gn Command - DCE-DCE Rate */
#define PPPD_LINE_9600_RATE			7
/** @brief Macro defines the 19200bps value for AT&Gn Command - DCE-DCE Rate */
#define PPPD_LINE_19200_RATE		11


/** @brief Macro defines the maximum number of modem settings to be done */ 
#define PPPD_MAX_INIT_MODEM_CMDS			9

/** @brief Function Declarations */
static int PPP_MM_getSerialDataBits(PPPD_DataBits ppdDataBits);
static int PPP_MM_getSerialParityBits(PPPD_Parity ppdParityBits);
static int PPP_MM_getSerialStopBits(PPPD_StopBits ppdStopBits);

/** @brief Defines the AT Command response data structure */ 
typedef struct {
	PPPD_MessageId eId;
	char *pResponse;
} PPPD_Response_t ;



/******************************************************************************************/
/**  @brief PPP_MM_getSerialStopBits
 *
 *  This function is to retrieve the stop bits in terms of the MM values
 *  from the user specified value.
 *
 *  @param[in] ppdStopBits	the user specified stop bits value
 *
 *  @return integer value of mm stop bits
 */
/******************************************************************************************/
static int PPP_MM_getSerialStopBits(PPPD_StopBits ppdStopBits)
{
	int nStopBits= 0;

	switch (ppdStopBits)
	{
		case PPPD_STOP_BITS_0_5 :
			nStopBits  = MODEM_DATA_StopBits_0_5;
			break;
		case PPPD_STOP_BITS_1 :
			nStopBits  = MODEM_DATA_StopBits_1;
			break;
		case PPPD_STOP_BITS_1_5 :
			nStopBits  = MODEM_DATA_StopBits_1_5;
			break;
		case PPPD_STOP_BITS_2 :
			nStopBits  = MODEM_DATA_StopBits_2;
			break;
		default :
			nStopBits  = 0x0;
			break;
	}
	return nStopBits;
}

/******************************************************************************************/
/**  @brief PPP_MM_getSerialParityBits
 *
 *  This function is to retrieve the parity bits in terms of the MM values
 *  from the user specified value.
 *
 *  @param[in] ppdParityBits	the user specified Parity bits value
 *
 *  @return integer value of parity bits in terms of serial driver values
 */
/******************************************************************************************/
static int PPP_MM_getSerialParityBits(PPPD_Parity ppdParityBits)
{
	int nParityBits= 0;

	switch (ppdParityBits)
	{
		case PPPD_PARITY_NONE :
			nParityBits  = MODEM_DATA_ParityBits_None;
			break;
		case PPPD_PARITY_ODD :
			nParityBits  = MODEM_DATA_ParityBits_Odd;
			break;
		case PPPD_PARITY_EVEN :
			nParityBits  = MODEM_DATA_ParityBits_Even;
			break;
		default :
			nParityBits  = 0x0;
			break;
	}

	return nParityBits;
}

/******************************************************************************************/
/**  @brief PPP_MM_getSerialDataBits
 *
 *  This function is to retrieve the Data bits in terms of the MM values
 *  from the user specified value.
 *
 *  @param[in] ppdDataBits	the user specified Data bits value
 *
 *  @return integer value of Data bits in terms of serial driver values
 */
/******************************************************************************************/
static int PPP_MM_getSerialDataBits(PPPD_DataBits ppdDataBits)
{
	int nDataBits= 0;

	switch (ppdDataBits)
	{
		case PPPD_DATA_BITS_7 :
			nDataBits = MODEM_DATA_DataBits_7;
			break;
		case PPPD_DATA_BITS_8 :
			nDataBits = MODEM_DATA_DataBits_8;
			break;
		default :
			nDataBits  = 0x0;
			break;
	}
	return nDataBits;
}



/******************************************************************************************/
/**  @brief PPP_MM_getModemBaudRate
 *
 *  This function is to retrieve the Baud rate in terms of MODEM MODULE values
 *  from the user specified value.
 *
 *  @param[in] baudrate	the user specified baudrate value
 *
 *  @return integer value of Baudrate in terms of MODEM MODULE values
 */
/******************************************************************************************/
static int PPP_MM_getModemBaudRate(PPPD_Baudrate baudrate)
{
	int nBaudRate = 0;

	switch (baudrate)
	{
		case    PPPD_BAUDRATE_DON_T_CARE:
			nBaudRate = MODEM_DATA_BaudrateDontCare;
			break;
		case    PPPD_BAUDRATE_100:
			nBaudRate = MODEM_DATA_Baudrate_110;
			break;
		case 	PPPD_BAUDRATE_300:
			nBaudRate = MODEM_DATA_Baudrate_300;
			break;
		case    PPPD_BAUDRATE_600:
			nBaudRate = MODEM_DATA_Baudrate_600;
			break;
		case 	PPPD_BAUDRATE_1200:
			nBaudRate = MODEM_DATA_Baudrate_1200;
			break;
		case 	PPPD_BAUDRATE_2400:
			nBaudRate = MODEM_DATA_Baudrate_2400;
			break;
		case 	PPPD_BAUDRATE_4800:
			nBaudRate = MODEM_DATA_Baudrate_4800;
			break;
		case 	PPPD_BAUDRATE_9600:
			nBaudRate = MODEM_DATA_Baudrate_9600;
			break;
		case 	PPPD_BAUDRATE_19200:
			nBaudRate = MODEM_DATA_Baudrate_19200;
			break;
		case 	PPPD_BAUDRATE_38400:
			nBaudRate = MODEM_DATA_Baudrate_38400;
			break;
		case 	PPPD_BAUDRATE_57600:
			nBaudRate = MODEM_DATA_Baudrate_57600;
			break;
		case 	PPPD_BAUDRATE_115200:
			nBaudRate = MODEM_DATA_Baudrate_115200;
			break;
		case 	PPPD_BAUDRATE_230400:
			nBaudRate = MODEM_DATA_Baudrate_230400;
			break;
		case 	PPPD_BAUDRATE_460800:
			nBaudRate = MODEM_DATA_Baudrate_460800;
			break;
		default :
			nBaudRate = MODEM_DATA_Baudrate_460800;
			break;
	}
	return nBaudRate;
}
/******************************************************************************************/
/**  @brief PPPD_ModemErrorMap
 *
 *  This function maps the Error number returned by ModemManager to the corresponding 
 *  Error number maintained by PPPD.
 *
 *  @param[in] nErrorStatus	Error number returned by ModemManager
 *
 *  @return Corresponding Error number of PPPD.
 */
/******************************************************************************************/
SYSTEM_STATUS PPPD_ModemErrorMap(SYSTEM_STATUS nErrorStatus)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	SYSTEM_STATUS ret_status; 
	switch (nErrorStatus) 
		{
		case MODEM_DATA_STATUS_OPEN_ABORTED:
			PPPD_LOG_ERROR((" MODEM_DATA_STATUS_OPEN_ABORTED\n"));
			ret_status = PPPD_STATUS_OPEN_ABORTED;
				break;
		case MODEM_DATA_STATUS_NUMBER_BUSY:
			PPPD_LOG_ERROR((" MODEM_DATA_STATUS_NUMBER_BUSY\n"));
			ret_status = PPPD_STATUS_BUSY_TONE;
				break;
		case MODEM_DATA_STATUS_NO_ANSWER:
			PPPD_LOG_ERROR((" MODEM_DATA_STATUS_NO_ANSWER\n"));
			ret_status = PPPD_STATUS_NO_ANSWER;
				break;
		case MODEM_DATA_STATUS_NUMBER_UNOBTAINABLE:
			PPPD_LOG_ERROR((" MODEM_DATA_STATUS_NUMBER_UNOBTAINABLE\n"));
			ret_status = PPPD_STATUS_NO_ANSWER;
				break;

		case MODEM_DATA_STATUS_INVALID_PARAMETER:
			PPPD_LOG_ERROR(("MODEM_DATA_STATUS_INVALID_PARAMETER\n"));
			ret_status =  PPPD_STATUS_INVALID_OPTIONS;
				break;
		case MODEM_DATA_STATUS_LOCKED:
			PPPD_LOG_ERROR((" MODEM_DATA_STATUS_LOCKED\n"));
			ret_status = PPPD_STATUS_TTY_LOCKED;
				break;
		case MODEM_DATA_STATUS_NOT_CONNECTED:
			PPPD_LOG_ERROR((" MODEM_DATA_STATUS_NOT_CONNECTED\n"));
			ret_status = PPPD_STATUS_LINE_ERROR;
				break;
		case MODEM_DATA_STATUS_LINE_IN_USE:
			PPPD_LOG_ERROR((" MODEM_DATA_STATUS_LINE_IN_USE\n"));
			ret_status = PPPD_STATUS_PHONE_HUNG_UP;
				break;
		case MODEM_DATA_STATUS_NO_CARRIER:
			PPPD_LOG_ERROR((" MODEM_DATA_STATUS_NO_CARRIER\n"));
			PPPD_LOG_ERROR((" MODEM_DATA_STATUS_NO_CARRIER to  PPPD_STATUS_NO_ANSWER\n"));
		
			ret_status = PPPD_STATUS_NO_ANSWER; 
				break;
		case MODEM_DATA_STATUS_PHONE_LINE_NOT_CONNECTED:
			PPPD_LOG_ERROR((" MODEM_DATA_STATUS_PHONE_LINE_NOT_CONNECTED\n"));
			ret_status = PPPD_STATUS_LINE_ERROR;
			break;
		case MODEM_DATA_STATUS_LINE_ERROR:       
			PPPD_LOG_ERROR((" MODEM_DATA_STATUS_LINE_ERROR\n"));
			ret_status = PPPD_STATUS_LINE_ERROR;
			break;

		case MODEM_DATA_STATUS_INTRUSION:
			PPPD_LOG_ERROR((" MODEM_DATA_STATUS_INTRUSION\n"));
			ret_status = PPPD_STATUS_LINE_ERROR;
			break;

		case MODEM_DATA_STATUS_NO_DIAL_TONE:
			PPPD_LOG_ERROR((" MODEM_DATA_STATUS_NO_DIAL_TONE\n"));
			ret_status = PPPD_STATUS_NO_DIAL_TONE;
			break;

			
		case MODEM_DATA_STATUS_TIMEOUT:
			PPPD_LOG_ERROR((" MODEM_DATA_STATUS_TIMEOUT\n"));
			ret_status = PPPD_STATUS_TIMEOUT;
			break;

		default:
			PPPD_LOG_ERROR((" Modem Status failure=%d\n",nErrorStatus));
			ret_status = PPPD_STATUS_FAILURE;
			break;
	}

	return ret_status;
}
/******************************************************************************************/
/**  @brief open_modem
 *
 *  This function is to Initialize the Modem Manager, open the modem device, 
 *  set the serial line configuration and check whether the device responds to "AT" command.
 *
 *  @param[in] itc_msg	pointer to the message structure received as part of ITC
 *  @param[out] modemFd	modem device file descriptor returned after opening the device
 *
 *  @return PPPD_STATUS_OK in case of success 
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
SYSTEM_STATUS open_modem(PPPD_ITCMsg* itc_msg, uint32_t* modemFd )
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_CLIENT_Msg* client_msg = itc_msg->recv_msg;
	SYSTEM_STATUS ret_status= PPPD_STATUS_OK;

	PPPD_IfName ifname;
	strcpy(ifname, client_msg->ClientOpenMsg.interfaceName);

	MODEM_DATA_OpenParams openModem;
	int nErrorStatus;
	char modemDeviceName[TTY_NAMESIZE];
	PPPD_TTYConfiguration* ptTTYConf = &client_msg->ClientOpenMsg.ptTTYConf;
	MODEM_DATA_Baudrate maxBaudRate = PPP_MM_getModemBaudRate(client_msg->ClientOpenMsg.maxBaudRate);
	MODEM_DATA_Baudrate minBaudRate = PPP_MM_getModemBaudRate(client_msg->ClientOpenMsg.minBaudRate);

	memset(&modemDeviceName,0,TTY_NAMESIZE);
	memset(&openModem,0,sizeof(MODEM_DATA_OpenParams));

	strcpy(modemDeviceName, client_msg->ClientOpenMsg.TTYName);

	/* Initialize the Modem Manager Component */
	{
		uint8_t phonecnt = 0;
		uint8_t phno[MAX_STRING_SIZE];
		PPPD_DialType pppDialType;
			openModem.min_baudrate = minBaudRate;
			openModem.max_baudrate = maxBaudRate;
		openModem.stopBits = PPP_MM_getSerialStopBits(ptTTYConf->StopBits);
		openModem.parity = PPP_MM_getSerialParityBits(ptTTYConf->Parity);
		openModem.dataBits = PPP_MM_getSerialDataBits(ptTTYConf->DataBits);
		for(phonecnt=0; phonecnt <  client_msg->ClientOpenMsg.NumList.NbPhoneNumbers; phonecnt++) 
		{
			pppDialType = client_msg->ClientOpenMsg.NumList.DialType;
	                if(pppDialType == PPPD_DIAL_TYPE_PULSE)
        	                openModem.modemOptions = MODEM_DATA_OPTION_PULSE_DIAL;
                	else
                        	openModem.modemOptions = MODEM_DATA_OPTION_TONE_DIAL;

			openModem.modemOptions |= MODEM_DATA_OPTION_INTRUSION_ENABLE;
			memcpy(phno,client_msg->ClientOpenMsg.NumList.PhoneNumber[phonecnt],
					MAX_STRING_SIZE);
			openModem.phone_number = phno;

			PPPD_LOG_INFO((" Before MODEM_OpenModem() with PH:%s\n",phno));
			PPPD_LOG_INFO((" min_br=%d max_br=%d stopBits=%d parity=%d databits=%d\n",
						openModem.min_baudrate,openModem.max_baudrate,openModem.stopBits,
						openModem.parity,openModem.dataBits));
			nErrorStatus = MODEM_DATA_OpenModem(openModem, (int *)modemFd);
			if(nErrorStatus != MODEM_DATA_STATUS_OK)
		{
				PPPD_LOG_ERROR(("MODEM_DATA_OpenModem() returned Error:%d  itc_msg->ConnHandle %x\n",nErrorStatus,itc_msg->ConnHandle));
				PPPD_SERVER_Msg srv_response;
				srv_response.ServerOpenMsg.type = PPPD_OPEN;
				ret_status = PPPD_ModemErrorMap(nErrorStatus);
				SYSTEM_STATUS lret;
				REPORT_ASYNC_ERROR(itc_msg->ConnHandle, ifname, ret_status);

				/* In case of phone number issues, then you might want to call second 
				 * phone number. So return only if there is line errors*/

				if((ret_status == PPPD_STATUS_BUSY_TONE) ||
					(ret_status == PPPD_STATUS_NO_ANSWER) || 
					(ret_status == PPPD_STATUS_LINE_ERROR))
	{
					continue;
	}
	else
	{
					return ret_status;
	}
	}
	else
	{
				PPPD_LOG_INFO((" MODEM_Open success"));
				#if LOCAL_SERVER
				SYSTEM_STATUS lret;	
				lret = MODEM_DATA_RequestTx("/AutoPPP/\r", strlen("/AutoPPP/\r"));
				if(lret != MODEM_DATA_STATUS_OK)
		{
					PPPD_LOG_ERROR((" Failed to write on to the device\n"));
				return PPPD_STATUS_FAILURE;
			}
				PPPD_LOG_INFO(("\n Calling RequestRx and expecting echo of /AutoPPP/\r \n"));
				#endif
				/* This is required in case of multiple phone list and first failed */
				ret_status = PPPD_STATUS_OK;
				break;
			}
	}
	}
	PPPD_LOG_INFO((" MODEM_Open success fd [%d]",*modemFd));
	return ret_status;

}
/******************************************************************************************/
/**  @brief open_tunnel
 *
 *  This function is to initialize the xnet library, open the tunnel device for the 
 *  communication with TCP/IP Stack
 *
 *  @param[out] TunnelFd pointer to the tunnel device file descriptor obtained after
 *						 opening
 *  @param[out] ifname	 tunnel device interface name 
 *
 *  @return PPPD_STATUS_OK in case of success 
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
SYSTEM_STATUS open_tunnel(int* TunnelFd, PPPD_IfName* ifname)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	int nErrorStatus;
	#define PRIORITY 	5  	/* Need to get int from config file */
#if 0
	/* Initialize the XNET library */
	nErrorStatus =  xnet_initialise_ex( PRIORITY );
	if ( nErrorStatus < 0 )
	{
		PPPD_LOG_ERROR((" xnet_initialise = %d \n" , nErrorStatus));
		return PPPD_STATUS_FAILURE;
	}
#endif
	/* Open the Tunnel device */
	*TunnelFd = xnet_ipdatagram_tunnel_open();
	if( *TunnelFd < 0 )
	{
		PPPD_LOG_ERROR(("Failed to opne the tunnel devive\n"));
#if 0        
		xnet_terminate();
#endif
		return PPPD_STATUS_FAILURE;
	}

	int32_t xnet_ret;
	/* Obtain the tunnel interface name */
	xnet_ret = xnet_ipdatagram_tunnel_get_if(*TunnelFd, ifname);
	if(xnet_ret == -1)
	{
		PPPD_LOG_ERROR(("could not find interface name"));
		xnet_ipdatagram_tunnel_close(*TunnelFd);
#if 0        
		xnet_terminate();
#endif
		return PPPD_STATUS_FAILURE;
	}
	PPPD_LOG_INFO(("*TunnelFd = %d ifname=<%s>\n" , *TunnelFd, (char *)ifname ));
	return PPPD_STATUS_OK;
}

/******************************************************************************************/
/**  @brief close_modem
 *
 *  This function is to close the Modem Manager and Terminate the Modem Manager Library
 *
 *  @return PPPD_STATUS_OK in case of success 
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
SYSTEM_STATUS close_modem(void)
{
	SYSTEM_STATUS lret;
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	/*closing modem instance */
	lret =  MODEM_DATA_CloseModem();
	if(!SYSTEM_STATUS_IS_OK(lret))
	{
		PPPD_LOG_ERROR(("MODEM_CloseModem failed ret %d\n",lret));
		return PPPD_STATUS_FAILURE;
	}
	else
	{
		PPPD_LOG_INFO((" MODEM_CloseModem success \n"));
	}
	return PPPD_STATUS_OK;
}

/******************************************************************************************/
/**  @brief close_tunnel
 *
 *  This function is to de-initialize the xnet library, close the tunnel device used for the 
 *  communication with TCP/IP Stack
 *
 *  @param[in] fd tunnel device file descriptor
 *
 *  @return PPPD_STATUS_OK always
 */
/******************************************************************************************/
SYSTEM_STATUS close_tunnel(int fd)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	xnet_ipdatagram_tunnel_close(fd);
#if 0    
	xnet_terminate();
#endif

	PPPD_LOG_INFO(("tunnel closed\n"));
	return PPPD_STATUS_OK;
}

/******************************************************************************************/
/**  @brief handleModemData
 *
 *  This function is to handle the read operation of the data available on the modem device
 *  and pass the same to the BSD portion for further operations.
 *
 *  @param[in] if_info	device information
 *
 */
/******************************************************************************************/
SYSTEM_STATUS handleModemData(PPPD_SERVER_DeviceInterface* if_info)
{
	size_t  nReadBytes = 0;
	SYSTEM_STATUS lret=MODEM_DATA_STATUS_OK;
	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	/* Read data from Modem device */

	lret =  MODEM_DATA_RequestRx (0,(char *)modem_data, IPDATA_LENGTH, &nReadBytes);


	if( lret == MODEM_DATA_STATUS_OK)
	{
	if(nReadBytes > 0)
    {
        PPPD_LOG_INFO(("Data_Read from Modem Device = %d bytes \n",nReadBytes));
        if(g_debug_pppd_enabled)
        {
            fprintf(dump_fd, "Read from Modem %d bytes\n", nReadBytes);
            int count = 0;
            for(count = 0; count < nReadBytes; count++)
                fprintf(dump_fd,"[%c 0x%02x] ",modem_data[count], modem_data[count]);
            fprintf(dump_fd, "\n");
        }
        PPPD_LOG_INFO(("Calling physical_DescriptorRead ... \n"));
        /* Call the BSD registered read function for further processing */ 
        physical_DescriptorRead((char *)&modem_data[0], nReadBytes, if_info->bundle_info);
        PPPD_LOG_INFO(("Completed physical_DescriptorRead ... \n"));
        lret = PPPD_STATUS_OK;
    }
	else
	{
			PPPD_LOG_ERROR(("Data Length = 0\n"));
			lret = PPPD_STATUS_TIMEOUT;
	}
	}
	else
	{
		PPPD_LOG_ERROR(("RequestRx-Failed\n"));
		return PPPD_ModemErrorMap(lret);
	}
	return lret;
}

/******************************************************************************************/
/**  @brief handleTunnelData
 *
 *  This function is to handle the read operation of the data available on the tunnel device
 *  and pass the same to the BSD portion for further operations.
 *
 *  @param[in] if_info	device information
 *
 */
/******************************************************************************************/
void handleTunnelData(PPPD_SERVER_DeviceInterface* if_info)
{
	size_t  nReadBytes = 0;
	char tunnel_data[IPDATA_LENGTH];
	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	/* Read data from Tunnel device */
	nReadBytes = read(if_info->bundle_info->tun_fd, &tunnel_data[0], IPDATA_LENGTH);
	if(nReadBytes > 0)
    {
        PPPD_LOG_INFO(("read sucess, bytes = %d\n",nReadBytes));
        if(g_debug_pppd_enabled)
        {
            fprintf(dump_fd, "Read from Tunnel %d bytes\n", nReadBytes);
            int count = 0;
            for(count = 0; count < nReadBytes; count++)
                fprintf(dump_fd,"[%c 0x%02x] ",tunnel_data[count], tunnel_data[count]);
            fprintf(dump_fd, "\n");
        }

        /* Call the BSD registered read function for further processing */ 
        ncp_FillPhysicalQueues(&if_info->bundle_info->ncp, if_info->bundle_info, 0/*priority*/, &tunnel_data[0], nReadBytes);
    }
	else
	{
		PPPD_LOG_ERROR(("read failed \n"));

	}
}

