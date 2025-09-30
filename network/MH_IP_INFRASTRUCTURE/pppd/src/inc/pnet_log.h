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
 * This file contains the internal structures and APIs of log for client and server.
 *
 * @author Karim sayed
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author Dinesh M. Bhoyar
 * @version 1.1.0
 * @date 21/10/2008
 *
 */

#ifndef PNET_LOG_H_
#define PNET_LOG_H_

#define PDEBUG_FILE PPPD_CONFIG_DIR"pdebug.txt"

/*! @brief ppp protocal message logging to file.
 *  @retval None
 */
#define PPPD_PMSG_LOGGING 1
void PPPD_PMSG_Log(char *buff, int len);
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/timeb.h>
#define HDLC_ESC 0x7d		/* Escape character */
#define HDLC_XOR 0x20		/* Modifier value */
#define LOG_BUFF_SIZE (IPDATA_LENGTH * 2)
void PPPD_PMSG_Log(char *buff, int len)
{
    int fval =0, cnt = 0;
    bool escape_char = 0;
    int lval, ival=0, i;
	char data[180];
	char timestr[100];
	struct timeb tp;
    unsigned char lbuff[LOG_BUFF_SIZE];
	int pdebug_fd = -1;

	pdebug_fd = open(PDEBUG_FILE, (O_RDWR | O_CREAT | O_APPEND));
	if(pdebug_fd < 0)
		printf("debug file %s coudn't be opened \n",PDEBUG_FILE);

    memset(&lbuff,0,(LOG_BUFF_SIZE));
    if(len > LOG_BUFF_SIZE)
    {
   		 printf("PPPD LOG ERROR : Received length is larger than LOG_BUFF_SIZE len %d", len);
		return;
    }		

    for(lval = 0;lval<len;lval++)
    {
		if(buff[lval] == HDLC_ESC)
		{
            escape_char = 1;
	    	continue;
		}
		else if(escape_char ==  1)
		{
 		    lbuff[cnt++] = buff[lval]-HDLC_XOR;
            escape_char = 0;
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
	ival = 0;
	ftime(&tp);
	strftime(timestr, 100, "%Y-%m-%d %H:%M:%S",localtime(&tp.time));
	fval = sprintf(&data[0],"\r\n\r\n%s.%d",timestr,tp.millitm);
	fval += sprintf(&data[fval], "\r\n%06x ", ival);
	write(pdebug_fd, &data[0], fval);
	fval = 0;
	for (ival=0;lval<cnt;lval++) {
		fval += sprintf(&data[fval], "%02x ",lbuff[lval]);
		ival++;
		if ((ival%8) == 0) {
			write(pdebug_fd,&data[0],fval);
			fval = 0;
			for (i=0;i<8;i++)
				fval += sprintf(&data[fval], ".");
			fval += sprintf(&data[fval], "\r\n%06x ", ival);
			write(pdebug_fd,&data[0],fval);
			fval = 0;
		}
	}
	cnt = ival % 8;
	if (cnt > 0) {
		write(pdebug_fd,&data[0],fval);
		fval = 0;
		for (i=0;i<(8-cnt);i++)
			fval += sprintf(&data[fval], "   ");
		for (i=0;i<cnt;i++)
			fval += sprintf(&data[fval], ".");
		write(pdebug_fd,&data[0],fval);
	}
	if(pdebug_fd !=-1 )
		close(pdebug_fd);
}
#endif

/* ICD RULE - must have final whitespace at end of header (and source files) */
