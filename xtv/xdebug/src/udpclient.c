#if 0
/*****************************************************************************
*  Copyright (c) 2004  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  Filename   	       :  udpclient.c
*  Author              :  Amatzia Tov
*  Originated          :  12/12/06
******************************************************************************/

/*****************************************************************************\
  Included files
\*****************************************************************************/

#include "opentvmy.h"
#include "xtvfsapi.h"
#include "xdebug_api.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/

#define UDPCLIENT_SERVER_ADDRESS	"10.63.61.106"
#define UDPCLIENT_PORT 				20245

#define UDPCLIENT_SERVER_ADDR_FILE	"\\Server.txt"
#define UDPCLIENT_MAX_ADDR_LENGTH	16

#define UDPCLIENT_MESSAGE_LENGTH  	64

#define UDPCLIENT_TASK_PRIORITY	 	50
#define	UDPCLIENT_TASK_STACK_SIZE	1000
#define UDPCLIENT_TASK_MAX_MSGS		10
#define	UDPCLIENT_TASK_MSG_SIZE		12

#define	UDPCLIENT_HEARTBEAT_LENGTH	4
#define	UDPCLIENT_LOAD_LENGTH		4000

#define UDP_PRINT 					XDEBUG_SERIAL_OUT
#define UDP_PRINT1 					XDEBUG_SERIAL_OUT1
#define UDP_PRINT2 					XDEBUG_SERIAL_OUT2

#define MESSAGE_LENGTH_POSITION 	1
#define STRING_BITMAP_POSITION 		16

#ifndef INADDR_NONE
#define INADDR_NONE   0xffffffff
#endif

/*****************************************************************************\
  Globals
\*****************************************************************************/

static int m_send_socket, m_recv_socket, m_msg_count, m_last_msg_count;

static unsigned long m_init_seconds = 1167924116, m_init_ticks;

static char m_seq_num, _taskId, _crc, _deviceId, _status;

static char _milestoneId = 0, _compId = 0, _subCompId = 0;

static unsigned char m_recv_num, m_recv_buf[UDPCLIENT_LOAD_LENGTH];

static unsigned char m_send_num, m_send_buf[UDPCLIENT_LOAD_LENGTH];

static o_ip_addr_t m_server_addr;

static unsigned int m_addr_len = sizeof(m_server_addr);

/*****************************************************************************\
  Implementation
\*****************************************************************************/

static int UpdateMilestone(unsigned char* data)
{
	char type;

	int index = 0, offset = 0;

	unsigned long ticks = NDS_OS_Get_Time_In_Ticks(), ticksPerSec = 1000;

	int seconds = m_init_seconds + (ticks - m_init_ticks) / ticksPerSec;

	int milli = (ticks - m_init_ticks) % ticksPerSec;

        if (m_msg_count % 100 == 5)
        {
            type = 1;
        }
        else if (m_msg_count % 100 == 6)
        {
            type = 2;
        }
        else
        {
            type = 0;
        }

        // Info
        data[index++] = 0xa5;
        data[index++] = 0;
        data[index++] = (char)((++m_seq_num) % 256);
        data[index++] = (char)_crc;

        // Flags
        data[index++] = type;
        data[index++] = (char)_deviceId;
        data[index++] = 0; // Spare
        data[index++] = 0; // Spare

        switch (type)
        {
            // Standard message
            case 0:

                // Current ticks
                data[index++] = (char)((ticks >> 24) & 0xFF);
                data[index++] = (char)((ticks >> 16) & 0xFF);
                data[index++] = (char)((ticks >> 8) & 0xFF);
                data[index++] = (char)(ticks & 0xFF);

                // ID
                data[index++] = _status;
                data[index++] = (char)((_compId++) % 3 + 1);
                data[index++] = (char)((_subCompId++) % 7 + 1);
                data[index++] = (char)((_milestoneId++) % 5 + 1);

                data[index++] = 0; // String bitmap
                data[index++] = (char)((_taskId++) % 5 + 1);
                data[index++] = 0;
                data[index++] = 0;

                if (m_msg_count % 50 == 10)
                {
                    data[MESSAGE_LENGTH_POSITION] = 24;

                    data[STRING_BITMAP_POSITION] = 1;

                    //Params
                    data[index++] = (char)'a';
                    data[index++] = (char)'b';
                    data[index++] = (char)'c';
                    data[index++] = (char)'\0';

                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 1;

                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 1;
                }
                else if (m_msg_count % 50 == 20)
                {
                    data[MESSAGE_LENGTH_POSITION] = 32;

                    data[STRING_BITMAP_POSITION] = 17;

                    //Params
                    data[index++] = (char)'d';
                    data[index++] = (char)'e';
                    data[index++] = (char)'f';
                    data[index++] = (char)'\0';

                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 1;

                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 2;

                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 7;

                    data[index++] = (char)'g';
                    data[index++] = (char)'h';
                    data[index++] = (char)'i';
                    data[index++] = (char)'\0';
                }
                else if (m_msg_count % 50 == 40)
                {
                    data[MESSAGE_LENGTH_POSITION] = 28;

                    data[STRING_BITMAP_POSITION] = 1;

                    //Params
                    data[index++] = (char)'d';
                    data[index++] = (char)'e';
                    data[index++] = (char)'f';
                    data[index++] = (char)'\0';

                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 1;

                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 1;

                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 7;
                }
                else
                {
                    data[MESSAGE_LENGTH_POSITION] = 24;

                    data[STRING_BITMAP_POSITION] = 5;

                    //Params
                    data[index++] = (char)'a';
                    data[index++] = (char)'b';
                    data[index++] = (char)'c';
                    data[index++] = (char)'\0';

                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 1;

                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 0;
                    data[index++] = 2;
                }

                break;

            case 1:

                data[MESSAGE_LENGTH_POSITION] = 12;

                // Offset
                data[index++] = (char)((offset >> 24) & 0xFF);
                data[index++] = (char)((offset >> 16) & 0xFF);
                data[index++] = (char)((offset >> 8) & 0xFF);
                data[index++] = (char)(offset & 0xFF);

                // Ticks per sec
                data[index++] = (char)((ticksPerSec >> 24) & 0xFF);
                data[index++] = (char)((ticksPerSec >> 16) & 0xFF);
                data[index++] = (char)((ticksPerSec >> 8) & 0xFF);
                data[index++] = (char)(ticksPerSec & 0xFF);

                // HW (endian)
                data[index++] = 0;
                data[index++] = 0;
                data[index++] = 0;
                data[index++] = 0;

                break;

            case 2:

                // Current ticks
                data[index++] = (char)((ticks >> 24) & 0xFF);
                data[index++] = (char)((ticks >> 16) & 0xFF);
                data[index++] = (char)((ticks >> 8) & 0xFF);
                data[index++] = (char)(ticks & 0xFF);

                // Seconds since 1/1/1970
                data[index++] = (char)((seconds >> 24) & 0xFF);
                data[index++] = (char)((seconds >> 16) & 0xFF);
                data[index++] = (char)((seconds >> 8) & 0xFF);
                data[index++] = (char)(seconds & 0xFF);

                //msec
                data[index++] = (char)((milli >> 24) & 0xFF);
                data[index++] = (char)((milli >> 16) & 0xFF);
                data[index++] = (char)((milli >> 8) & 0xFF);
                data[index++] = (char)(milli & 0xFF);

                break;
        }

	return index;
}

static void CheckMilestones(void* data)
{
	while(1)
	{
  		UDP_PRINT2("UDPClient: %d MS/sec (%d MS total)\n", m_msg_count - m_last_msg_count, m_msg_count);

		m_last_msg_count = m_msg_count;

		X_NDS_OS_Time_Delay(1000);
	}
}

static void SendMilestones(void* data)
{
	//int msg_len;

	unsigned char buf[UDPCLIENT_MESSAGE_LENGTH];

	m_init_ticks = NDS_OS_Get_Time_In_Ticks();

	while(1)
	{
		/*msg_len = */UpdateMilestone(buf);

		UDPSend(buf,UDPCLIENT_MESSAGE_LENGTH);

		if(++m_msg_count % 100 == 0)
		{
			X_NDS_OS_Time_Delay(1);
		}
	}
}

static int RunMilestones()
{
	opentv_pid_t task_handle;

	task_handle = system_process_create(SendMilestones,
										NULL,
										UDPCLIENT_TASK_PRIORITY,
										UDPCLIENT_TASK_STACK_SIZE,
										UDPCLIENT_TASK_MAX_MSGS,
										UDPCLIENT_TASK_MSG_SIZE);

	if(!task_handle)
	{
		UDP_PRINT1("UDPClient: system_process_create failed %d\n",task_handle);

		return -1;
	}

	task_handle = system_process_create(CheckMilestones,
										NULL,
										UDPCLIENT_TASK_PRIORITY,
										UDPCLIENT_TASK_STACK_SIZE,
										UDPCLIENT_TASK_MAX_MSGS,
										UDPCLIENT_TASK_MSG_SIZE);

	if(!task_handle)
	{
		UDP_PRINT1("UDPClient: system_process_create failed %d\n",task_handle);

		return -1;
	}

    return 0;
}

int UDPSetServerAddress(char* addr_buf)
{
	int bytes_written;

	xtvfsFile handle;

	XTVFSSTATUS ret_val = XTVFS_ERROR;

	ret_val = XFS_Open(UDPCLIENT_SERVER_ADDR_FILE,XFS_MODE_CREATE|XFS_MODE_WRITE|XFS_MODE_RDWR,0,&handle);

	if(ret_val != XTVFS_SUCCEED)
	{
		UDP_PRINT2("UDPClient: Could not open \"%s\" for writing (error %d)\n",UDPCLIENT_SERVER_ADDR_FILE,ret_val);

		return -1;
	}

	bytes_written = XTVFS_Write(handle,addr_buf,UDPCLIENT_MAX_ADDR_LENGTH,-1);

	XTVFS_Close(handle);

	if(bytes_written != UDPCLIENT_MAX_ADDR_LENGTH)
	{
		UDP_PRINT1("UDPClient: XTVFS_Write failed (error %d)\n",bytes_written);

		return -1;
	}

	return 0;
}

static unsigned long ReadIPAddress()
{
	int bytes_read;

	char addr_buf[UDPCLIENT_MAX_ADDR_LENGTH];

	xtvfsFile handle;

	XTVFSSTATUS ret_val = XTVFS_ERROR;

	ret_val = XFS_Open(UDPCLIENT_SERVER_ADDR_FILE,XFS_MODE_READ,0,&handle);

	if(XTVFS_SUCCEED != ret_val)
	{
		UDP_PRINT2("UDPClient: Could not open \"%s\" for reading (error %d)\n",UDPCLIENT_SERVER_ADDR_FILE,ret_val);

		return INADDR_NONE;
	}

	bytes_read = XTVFS_Read(handle,addr_buf,UDPCLIENT_MAX_ADDR_LENGTH);

	XTVFS_Close(handle);

	if(bytes_read == 0)
	{
		UDP_PRINT1("UDPClient: \"%s\" is empty\n",UDPCLIENT_SERVER_ADDR_FILE);

		return INADDR_NONE;
	}

	UDP_PRINT1("UDPClient: Server address is %s\n",addr_buf);

	return inet_addr(addr_buf);
}

static int UDPCreateSocket(void)
{
	int socket, err_code;

	socket = ebn_socket_create(AF_INET,SOCK_DGRAM,0,&err_code);

	if(socket == FAILURE)
	{
		UDP_PRINT1("UDPClient: ebn_socket_create failed (%d)\n",err_code);

		return -1;
	}

	return socket;
}

int UDPInit(void)
{
	int ret_val, err_code;

	o_ip_addr_t local_addr;

	unsigned int addr_len = sizeof(local_addr);

	//int tmp = UDPSetServerAddress(UDPCLIENT_SERVER_ADDRESS);

	unsigned long addr = ReadIPAddress();

	if(addr == INADDR_NONE)
	{
		UDP_PRINT("UDPClient: Could not retrieve server IP address\n");

		return FAILURE;
	}
	UDP_PRINT("UDPClient: Before UDPInit delay\n");

	X_NDS_OS_Time_Delay(10000);

	m_send_socket = UDPCreateSocket();

	m_recv_socket = UDPCreateSocket();

	if(m_send_socket == FAILURE || m_recv_socket == FAILURE)
	{
		return FAILURE;
	}

	local_addr.ip_af = AF_INET;
	local_addr.ip_nethost = O_INADDR_ANY;
	local_addr.ip_port = UDPCLIENT_PORT;

	ret_val = ebn_socket_bind(m_recv_socket,(o_sockaddr*)&local_addr,addr_len,&err_code);

	if(ret_val == FAILURE)
	{
		UDP_PRINT1("UDPClient: ebn_socket_bind failed (%d)\n",err_code);

		ebn_socket_close(m_send_socket,&err_code);

		ebn_socket_close(m_recv_socket,&err_code);

		return FAILURE;
	}

	o_memset((char*)&m_server_addr,0,m_addr_len);

	m_server_addr.ip_af = AF_INET;
	m_server_addr.ip_nethost = addr;
	m_server_addr.ip_port = UDPCLIENT_PORT;

	RunMilestones();

	return 0;
}

int UDPSend(unsigned char* buf, int buf_len)
{
	int err_code, bytes_sent;

	while(1)
	{
		bytes_sent = ebn_socket_sendto(m_send_socket,buf,buf_len,m_server_addr,m_addr_len,&err_code);

		if(bytes_sent == FAILURE)
		{
			if(err_code == O_EAGAIN/* || err_code == O_ENETUNREACH*/)
			{
				X_NDS_OS_Time_Delay(1);
			}
			else
			{
				UDP_PRINT1("UDPClient: ebn_socket_sendto failed (%d)\n",err_code);

				return -1;
			}
		}
		else
		{
			return bytes_sent;
		}
	}
}

int UDPRecv(unsigned char* buf, int buf_len)
{
	int ret_val, err_code, bytes_received;

	o_ebn_socket_pollfd pfd;

	pfd.socket = m_recv_socket;
	pfd.events = O_EBN_SOCKET_READ_NOTIFY;

	ret_val = ebn_socket_poll(&pfd,1,-1,&err_code);

	if(ret_val == FAILURE)
	{
		UDP_PRINT1("UDPClient: ebn_socket_poll failed (%d)\n",err_code);

		return -1;
	}

	bytes_received = ebn_socket_recv(m_recv_socket,buf,buf_len,&err_code);

	if(bytes_received == FAILURE)
	{
		UDP_PRINT1("UDPClient: ebn_socket_recv failed (%d)\n",err_code);

		return -1;
	}

	return bytes_received;
}

static void UDPSendLoad(void* data)
{
	int send_cnt, bytes_sent, total_sent = 0;

	while(1)
	{
		if(send_cnt == 100)
		{
			UDP_PRINT1("UDPClient: %d bytes sent since last HB\n",total_sent);

			m_send_buf[0] = (char)(++m_send_num % 256);

			UDPSend(m_send_buf,UDPCLIENT_HEARTBEAT_LENGTH);

			send_cnt = 0;

			total_sent = 0;
		}

		m_send_buf[0] = (char)(++m_send_num % 256);

		bytes_sent = UDPSend(m_send_buf,UDPCLIENT_LOAD_LENGTH);

		total_sent += bytes_sent;

		X_NDS_OS_Time_Delay(10);

		send_cnt++;
	}
}

static void UDPRecvLoad(void* data)
{
	int bytes_received, total_received = 0;

	while(1)
	{
		bytes_received = UDPRecv(m_recv_buf,UDPCLIENT_LOAD_LENGTH);

		if(m_recv_buf[0] != (m_recv_num + 1) % 256)
		{
			UDP_PRINT2("UDPClient: missing sequence num %d (got %d instead)\n", (m_recv_num + 1) % 256,m_recv_buf[0]);
		}

		m_recv_num = m_recv_buf[0];

		if(bytes_received == UDPCLIENT_HEARTBEAT_LENGTH)
		{
			UDP_PRINT1("UDPClient: %d bytes received since last HB\n", total_received);

			total_received = 0;
		}
		else
		{
			total_received += bytes_received;
		}
	}
}

int UDPRunLoad()
{
	int ret_val = FAILURE;

	opentv_pid_t task_handle;

	ret_val = UDPInit();

	if(ret_val == FAILURE)
	{
		return FAILURE;
	}
	else
	{
		UDP_PRINT("UDPClient: UDPInit successful!\n");
	}

	task_handle = system_process_create(UDPSendLoad,
										NULL,
										UDPCLIENT_TASK_PRIORITY,
										UDPCLIENT_TASK_STACK_SIZE,
										UDPCLIENT_TASK_MAX_MSGS,
										UDPCLIENT_TASK_MSG_SIZE);

	if(!task_handle)
	{
		UDP_PRINT1("UDPClient: system_process_create failed %d\n",task_handle);

		return -1;
	}

	task_handle = system_process_create(UDPRecvLoad,
										NULL,
										UDPCLIENT_TASK_PRIORITY,
										UDPCLIENT_TASK_STACK_SIZE,
										UDPCLIENT_TASK_MAX_MSGS,
										UDPCLIENT_TASK_MSG_SIZE);

	if(!task_handle)
	{
		UDP_PRINT1("UDPClient: system_process_create failed %d\n",task_handle);

		return -1;
	}

    return 0;
}
#else
int Avoid_Compiler_Warnings_or_Errors_By_Defining_Something;
#endif
