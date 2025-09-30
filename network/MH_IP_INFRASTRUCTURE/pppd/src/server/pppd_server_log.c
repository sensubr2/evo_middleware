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
 * pppd log
 * This file API definations related to log for pppd server and pppd client.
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

#include <string.h>
#include <ssm_api_componentrecord.h>
#include <pppd_messages.h>
#include <pppd_log.h>
#include <pppd_memman.h>
#include <pppd_messages.h>
#include <diag.h>
#include <diag_log.h>
#include <sysinit_api.h>
#include <systemconfig.h>
#include <systemconfig_common.h>
#include <memman_api.h>
#include <unistd.h>
#include <pppd_server.h>
#include <hdlc.h>
#include <sys/timeb.h>

extern bool g_debug_pppd_enabled; /* PPPD debug feature */

/******************************************************************************************/
/**  @brief PPPD_server_diaglog_init function
  *
  *  This function does the initialialisation of Diag component on server side
  *
  *  @return PPPD_STATUS_OK if success
  *  @return PPPD_STATUS_FAILURE if failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_server_diaglog_init(void)
{
	/* Initialisation of the Log system DIAG */
	SYSTEM_STATUS lret;

	lret = DIAG_LOG_Init();
	if(lret == DIAG_LOG_STATUS_SUCCESS)
	{
		PPPD_PRINT_INFO("DIAG_LOG_Init success \n");
		lret = DIAG_LOG_RegisterTraceSegment((char *)PPPD_SERVER_NAME,
				(uint32_t)strlen(PPPD_SERVER_NAME),
				(DIAG_CMN_tRPCTable_t *)NULL,
				&PPPD_DiagLogID);
		if(lret == DIAG_LOG_STATUS_SUCCESS) 
		{
			PPPD_PRINT_INFO("DIAG_LOG_RegisterTraceSegment succes..\n");
			lret = DIAG_LOG_SetTraceSettings(PPPD_DiagLogID, PPPD_LOG_ALL);
			if(lret == DIAG_LOG_STATUS_SUCCESS) 
			{
				PPPD_PRINT_INFO("DIAG_LOG_SetTraceSettings success \n");
				return PPPD_STATUS_OK;
			}
			PPPD_PRINT_ERROR("DIAG_LOG_SetTraceSettings failed \n");
			lret = DIAG_LOG_UnregisterTraceSegment(PPPD_DiagLogID);
			if(lret != DIAG_LOG_STATUS_SUCCESS) 
			{
				PPPD_PRINT_ERROR("DIAG_LOG_UnregisterTraceSegment failed \n");
			}
		}
		if(DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS) 
		{
			PPPD_PRINT_ERROR("DIAG_LOG_Term failed \n");
		}
		else 
		{
			PPPD_PRINT_INFO("DIAG_LOG_Term success \n");
		}
		return PPPD_STATUS_FAILURE;
	}
	PPPD_PRINT_ERROR("DIAG_LOG_Init failed \n");
	return PPPD_STATUS_FAILURE;

}

/* Function to terminate the log */
/******************************************************************************************/
/**  @brief PPPD_server_diaglog_term function
  *
  *  This function does the termination of Diag component
  *
  *  @return PPPD_STATUS_OK if success
  *  @return PPPD_STATUS_FAILURE if failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_server_diaglog_term(void)
{
	SYSTEM_STATUS lret;

	PPPD_LOG_FN_ENTRY(( __FUNCTION__));
	lret = DIAG_LOG_UnregisterTraceSegment(PPPD_DiagLogID);
	if(lret != DIAG_LOG_STATUS_SUCCESS) 
	{
		PPPD_LOG_ERROR(("DIAG_LOG_UnregisterTraceSegment failed \n"));
	}
	else 
	{
		PPPD_LOG_INFO(("DIAG_LOG_UnregisterTraceSegment success \n"));
	}
	if(DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS) {
		PPPD_PRINT_ERROR("DIAG_LOG_Term failed \n");
	}
	else 
	{
		PPPD_PRINT_INFO("DIAG_LOG_Term success \n");
	}
	return PPPD_STATUS_OK;
}
/******************************************************************************************/
/**  @brief PPPD_MSG_Log function
  *
  *  This function does the logging of message sent across the modem if message logging is enabled
  *
  *  @param[in]  fd      File descriptor for logging
  *  @param[in]  buff    Input buffer containing unformatted message
  *  @param[in]  len     Length of buffer  buff
  */
/******************************************************************************************/
#define LOG_BUFF_SIZE (IPDATA_LENGTH * 2)
void PPPD_MSG_Log(int fd, char* buff, int len)
{
    if(g_debug_pppd_enabled)
    {
        int lval;
        uint8_t lbuff[LOG_BUFF_SIZE];
        if(len > IPDATA_LENGTH)
        {
            return;
        }		
        memset(&lbuff,0,(LOG_BUFF_SIZE));
        int fval =0;
        int cnt = 0;
        bool escape_char = false;
        for(lval=0;lval<len;lval++)
        {
            if(buff[lval] == HDLC_ESC)
            {
                escape_char = true;
                continue;
            }
            else if(escape_char ==  true)
            {
                lbuff[cnt++] = buff[lval]-HDLC_XOR;
                escape_char = false;
            }
            else
            {
                lbuff[cnt++] = buff[lval];
            }
        }
        lval = 0;
        if (lbuff[lval] == 0x7e)
            lval++;
        if (lbuff[lval] == 0xff)
            lval++;
        if (lbuff[lval] == 0x03)
            lval++;
        int ival = 0;
        struct timeb tp;
        char timestr[100];
        char data[200];
        ftime(&tp);
        strftime(timestr, 100, "%Y-%m-%d %H:%M:%S",localtime(&tp.time));
        fval = sprintf(&data[0],"\r\n\r\n%s.%d",timestr,tp.millitm);
        fval += sprintf(&data[fval], "\r\n%06x ", ival);
        write(fd, &data[0], fval);
        fval = 0;
        for (ival=0;lval<cnt;lval++) 
        {
            fval += sprintf(&data[fval], "%02x ",lbuff[lval]);
            ival++;
            if ((ival%8) == 0) 
            {
                write(fd,&data[0],fval);
                fval = 0;
                int i=0;
                for (i=0;i<8;i++)
                    fval += sprintf(&data[fval], ".");
                fval += sprintf(&data[fval], "\r\n%06x ", ival);
                write(fd, &data[0], fval);
                fval = 0;
            }
        }
        cnt = ival % 8;
        if (cnt > 0) 
        {
            write(fd,&data[0],fval);
            fval = 0;
            int i = 0;
            for (i=0;i<(8-cnt);i++)
                fval += sprintf(&data[fval], "   ");
            for (i=0;i<cnt;i++)
                fval += sprintf(&data[fval], ".");
            write(fd,&data[0],fval);
        }
        fval += sprintf((char*)&lbuff[fval],"\r\n");
        write(fd,&lbuff[0],fval);
    }
}

