
#ifdef FEATURE_MCHAI_DEBUGGER
#include <stdio.h>
#include <string.h>

#include "type.h"
#include "ucos.h"

#include "apitype.h"
#include "circ_buf.h"
#include "cmi_cmm.h"

#define JDWP_EV_PROCESS			    0x12345002

typedef struct
{
	MEMORY_TAG							  tag;
	UBYTE*								  pData;
} JDWP_PL_PROCESS;

typedef union process_payload
{
    OS_PAYLOAD                            payload;
	JDWP_PL_PROCESS						  pl_process;
} JDWP_PROCESS_PAYLOAD;

typedef void tProcessPacket(char* buffer, int len);


extern OS_EVENT *JDWP_PROCESS_EV_QUEUE;
extern OS_EVENT *JDWP_PROCESS_RESPONSE_EV_QUEUE;
extern OS_EVENT *task_sync_sem;


static tProcessPacket* fp_ProcessPacket = NULL;


void JDWPProcessTask (void *pdata);
void setProcessPacket(tProcessPacket* ProcessJDWPPacket);
void SendProcessedRxBuffer(char* rx_buffer, int data_len);
void JDWPGetSyncResponse(ULONG ulID, UBYTE** ppData, ULONG* pulDataLength, ULONG* pulContext);
void JDWPFreeBuffer(UBYTE* pData, ULONG ulContext);


/* this recives the JDWP command from the JDWP server task and processes it */
void JDWPProcessTask (void *pdata)
{
    JDWP_PROCESS_PAYLOAD  jdwp_process_pl;

    ULONG   event = 0;
    USHORT  pl_size;
    UBYTE*	pData;
    UBYTE count=0;
    ULONG	ulDataLength;
    UBYTE error;

    OSSemPend(task_sync_sem, 0, &error);
    OSSemPost(task_sync_sem);

    /*Main state machine loop*/
    while (1)
    {
        if (OSQPendPayload(JDWP_PROCESS_EV_QUEUE, &event, (OS_PAYLOAD*)&jdwp_process_pl, &pl_size, 0) == OS_NO_ERR)
        {

        switch(event)
        {


        case JDWP_EV_PROCESS:

            count++;

			if(jdwp_process_pl.pl_process.tag != 0)
			{
				if(OK == CMIMemoryLock(jdwp_process_pl.pl_process.tag, (void**)&pData))
				{
					pData = &pData[sizeof(MEMORY_TAG)];

					ulDataLength  = (ULONG)pData[0] << 24;
					ulDataLength |= (ULONG)pData[1] << 16;
					ulDataLength |= (ULONG)pData[2] << 8;
					ulDataLength |= (ULONG)pData[3];

					if(fp_ProcessPacket != NULL)
					{
						fp_ProcessPacket((char*)pData, (int)ulDataLength); /* ProcessJDWPPacket()  */
					}
					JDWPFreeBuffer(pData, (ULONG)jdwp_process_pl.pl_process.tag);
				}
			}
			else
			{
				pData = jdwp_process_pl.pl_process.pData;


				ulDataLength  = (ULONG)pData[0] << 24;
				ulDataLength |= (ULONG)pData[1] << 16;
				ulDataLength |= (ULONG)pData[2] << 8;
				ulDataLength |= (ULONG)pData[3];

				if(fp_ProcessPacket != NULL)
				{
					fp_ProcessPacket((char*)pData, (int)ulDataLength); /* ProcessJDWPPacket()  */
				}
			}

        break;
        }

        }

	}
}


void setProcessPacket(tProcessPacket* ProcessJDWPPacket)
{
    /* Initialise RS232 */
	//rama
    //HDISetRS232BaudRate(BAUD_115200);
    //HDISetRS232FlowControl(NO_FLOW_CONTROL);

	fp_ProcessPacket = ProcessJDWPPacket;
}


/* sends the JDWP command to the VM or the JDWP reply/comand from VM to client */
void SendProcessedRxBuffer(char* rx_buffer, int data_len)
{

    JDWP_PROCESS_PAYLOAD payload;

    if(fp_ProcessPacket != NULL)
    {
            payload.pl_process.pData = (UBYTE *)rx_buffer;
            payload.pl_process.tag = 0;

            if(((unsigned char)rx_buffer[8]) == 0x80)
            {
                OSQPostPayload(JDWP_PROCESS_RESPONSE_EV_QUEUE, JDWP_EV_PROCESS, (void*)&payload, sizeof(payload));
            }
            else
            {
                OSQPostPayload(JDWP_PROCESS_EV_QUEUE, JDWP_EV_PROCESS, (void*)&payload, sizeof(payload));
            }
    }
}


void JDWPGetSyncResponse(ULONG ulID, UBYTE** ppData, ULONG* pulDataLength, ULONG* pulContext)
{
    JDWP_PROCESS_PAYLOAD  jdwp_process_pl;
    ULONG   event;
    USHORT  pl_size;
    UBYTE*	pData;
    ULONG	ulDataLength;
    ULONG	ulPacketID;

    if (OSQPendPayload(JDWP_PROCESS_RESPONSE_EV_QUEUE, &event, (OS_PAYLOAD*)&jdwp_process_pl, &pl_size, 0) == OS_NO_ERR)
    {
        switch(event)
        {
        case JDWP_EV_PROCESS:

    		if(jdwp_process_pl.pl_process.tag != 0)
    		{
    			CMIMemoryLock(jdwp_process_pl.pl_process.tag, (void**)&pData);
    			pData = &pData[sizeof(MEMORY_TAG)];
    		}
    		else
    		{
    			pData = jdwp_process_pl.pl_process.pData;
    		}

    		ulDataLength  = (ULONG)pData[0] << 24;
    		ulDataLength |= (ULONG)pData[1] << 16;
    		ulDataLength |= (ULONG)pData[2] << 8;
    		ulDataLength |= (ULONG)pData[3];

    		ulPacketID  = (ULONG)pData[4] << 24;
    		ulPacketID |= (ULONG)pData[5] << 16;
    		ulPacketID |= (ULONG)pData[6] << 8;
    		ulPacketID |= (ULONG)pData[7];

    		*ppData = pData;
    		*pulDataLength = ulDataLength;
    		*pulContext = (ULONG)jdwp_process_pl.pl_process.tag;

        break;
        }
    }

}

void JDWPFreeBuffer(UBYTE* pData, ULONG ulContext)
{
	MEMORY_TAG tag;

	tag = (MEMORY_TAG)ulContext;

	if(tag != 0)
	{
		CMIMemoryUnlock(tag);
		CMIMemoryRelease(&tag);
	}
}

#ifdef SERIAL_JDWP
/* max COM_PACKET_SIZE is 256 */
#define COM_PACKET_SIZE	0x80
#define STATIC_BUFFER_SIZE 0x1000
#define JDWP_TASK             (0x28)
#define JDWP_PROCESS_TASK     (0x29)
#define RxBufLen 0x1000

OS_EVENT *JDWP_EV_QUEUE;

static OS_EVENT* g_txBuf;
static OS_EVENT* g_txSemaphore;
static OS_EVENT* g_rxSemaphore;
static OS_EVENT* g_ackSem;

static int g_ack = 0;
static unsigned char g_PacketNum = 0;
static unsigned char g_AckPacketNum = 0;

static TAG jdwp_request_tag = (TAG)0x8000;

#define JDWP_EV_RX_DATA_AVAILABLE   0x12345001

#define TX_TIMEOUT	10000

typedef struct
{
  void    *pq;    /* Queue (circular buffer) on which data has arrived */
  USHORT  num_bytes_ready;
} JDWP_PL_RX_DATA_AVAILABLE;

typedef union lsd_payload
{
    OS_PAYLOAD                            payload;
	JDWP_PL_RX_DATA_AVAILABLE			  pl_rx;
} JDWP_PAYLOAD;

static unsigned char jdwp_AsmBytesUsed;
static unsigned int jdwp_bytesUsed;
static unsigned char jdwp_bytesLeft;
static unsigned char jdwp_Length;
static unsigned int jdwp_FullLength;
static unsigned char jdwp_HeaderPos;
static unsigned char jdwp_section;
static unsigned char jdwp_lastSection;
static unsigned int jdwp_bytesUsedStore;
static unsigned char jdwp_hdrChecksum;
static unsigned int jdwp_crc;
static unsigned char jdwp_lastPacket;
static unsigned char jdwp_packet;
static MEMORY_TAG currentRX_tag;
static unsigned char * JDWPRxPacketBuf;
static void		*RxDataBuffer = NULL;
static unsigned char  JDWPRxPacketAssembly[0x1000];
static unsigned char  JDWPRxPacketBufFixed[STATIC_BUFFER_SIZE+sizeof(MEMORY_TAG)];
static unsigned char  JDWPTxPacketBufFixed[COM_PACKET_SIZE + 0x10];
static unsigned char	RxBuffer[RxBufLen];

static UBYTE dummy_request_qualifier = 10;
static  BOOLEAN Jdwp_Rx_Buffer_In_Use = FALSE;

static void* jdwp_process_response_queue[1];


//#define JDWPACKNACK_DEBUG
extern void CoreDebug(const char *msg_str, ...);

void JDWPTask (void *pdata)
{
    JDWP_PAYLOAD  jdwp_pl;
    UBYTE   err;
    ULONG   event;
    USHORT  pl_size;
    USHORT  bytes_to_left;
    USHORT  bytes_to_send;


    //OSSemPend(task_sync_sem, 0, &err);
	g_txBuf = OSSemCreate(1);
	g_txSemaphore = OSSemCreate(0);
	g_rxSemaphore = OSSemCreate(1);
	g_ackSem = OSSemCreate(0);
    //OSSemPost(task_sync_sem);

	JDWP_PROCESS_RESPONSE_EV_QUEUE = OSQCreate(jdwp_process_response_queue, 1);

	initJDWP();

    /*Main state machine loop*/
    while (1)
    {
        if (OSQPendPayload(JDWP_EV_QUEUE, &event, &jdwp_pl.payload, &pl_size, 0) == OS_NO_ERR)
        switch(event)
        {
        case JDWP_EV_RX_DATA_AVAILABLE:
			/* Validate that this event relates to the current RxBuffer */
			if (jdwp_pl.pl_rx.pq == RxBuffer)
			{
    			PDdbg_msg("Msg from eclipse,%s",jdwp_pl.pl_rx.pq);
				bytes_to_left = jdwp_pl.pl_rx.num_bytes_ready;

				while(bytes_to_left != 0)
				{
					bytes_to_send = CB_OUTBUFFTOEND(RxBuffer);
					if(bytes_to_send > bytes_to_left)
					{
						bytes_to_send = bytes_to_left;
					}
					bytes_to_left -= bytes_to_send;
					ProcessRxBuffer((unsigned char*)CB_OUTPOINTER(RxBuffer), bytes_to_send);

					CB_MOVEOUTPOINTER(RxBuffer, bytes_to_send);
				}
			}

        break;
        }
    }
}

void initJDWP()
{
    RxDataBuffer = CB_INIT(RxBuffer, RxBufLen);

	jdwp_AsmBytesUsed = 0;
	jdwp_bytesUsed = 0;
	jdwp_bytesLeft = 0;
	jdwp_Length = 0;
	jdwp_HeaderPos = 0;
	jdwp_lastPacket = 0xFF;
}

BOOLEAN JDWPEnabled(void)
{
	if(fp_ProcessPacket == NULL)
	{
		return FALSE;
	}
	return TRUE;
}

HDI_STATUS JDWPRequestRS232RxDataTransferred(USHORT num_bytes_transferred)
{
	JDWP_PL_RX_DATA_AVAILABLE payload;
	UBYTE err;
	STATUS status;

   	OSSemPend(g_rxSemaphore, OS_NO_TIMEOUT, &err);

	if (!RxDataBuffer)
	{
		status = NOT_OK;
	}
	else if (Jdwp_Rx_Buffer_In_Use == FALSE)
	{
		status = INCOMPLETE_TRANSFER;
	}
	else
	{
		/* Increment the buffer's write pointer (see CORERequestModemRxDataBuffer) */
		CB_MOVEINPOINTER(RxDataBuffer, num_bytes_transferred);
		/*
		 * Reset the Jdwp_Rx_Buffer_In_Use to False
		 */
		Jdwp_Rx_Buffer_In_Use = FALSE;

		/* Post the CORE_EV_RX_DATA_AVAILABLE event to the core */
		payload.pq = RxDataBuffer;
		payload.num_bytes_ready = num_bytes_transferred;

		status = OSQEasyPost(&payload, sizeof(payload), JDWP_EV_QUEUE, LSD_TASK, JDWP_TASK, JDWP_EV_RX_DATA_AVAILABLE);
	}

	OSSemPost(g_rxSemaphore);
	return(status);
}

HDI_STATUS CORERS232RxDataTransferred(USHORT num_bytes_transferred)
{
	if(JDWPEnabled() == TRUE)
	{
		return JDWPRequestRS232RxDataTransferred(num_bytes_transferred);
	}

	return ERROR;
}


BOOLEAN jdwpHdiEvTxComplete(HDI_PL_RS232_TX_COMPLETE *payload)
{
	if((payload->request_tag == jdwp_request_tag) && (payload->event_qualifier > 1))
	{
		OSSemPost(g_txSemaphore);
		return TRUE;
	}
	return FALSE;
}

HDI_STATUS JDWPRequestRS232RxDataBuffer(UBYTE length, PACKET_TRANSFER_PARAMS *buffer_params_p)
{
    STATUS status;
	UBYTE err;
    USHORT partlen;

   	OSSemPend(g_rxSemaphore, OS_NO_TIMEOUT, &err);

    if (!RxDataBuffer)
    {
        status = NOT_OK;
    }
    else if (Jdwp_Rx_Buffer_In_Use == TRUE)
    {
        status = INCOMPLETE_TRANSFER;
    }
    else if (!buffer_params_p)
    {
        status = PARAMETER_ERROR;
    }
    else if (length > CB_ROOM(RxDataBuffer))
    {
        status = NO_SPACE;
    }
    else
    {
        Jdwp_Rx_Buffer_In_Use = TRUE;

        partlen  = CB_INBUFFTOEND(RxDataBuffer);

        if (partlen > length)
        {
          partlen = length;
        }

        /* IMPORTANT: note that we do NOT adjust the buffer pointers until
           the Driver returns the buffer to us (see COREModemRxDataTransferred) */

        buffer_params_p->write_p = CB_INPOINTER(RxDataBuffer);
        buffer_params_p->main_transfer_size = partlen;
        buffer_params_p->buffer_start_p = CB_STARTPOINTER(RxDataBuffer);
        buffer_params_p->additional_transfer_size = length - partlen;

        status = OK;
    }

	OSSemPost(g_rxSemaphore);

    return(status);
}

HDI_STATUS CORERequestRS232RxDataBuffer(UBYTE length, PACKET_TRANSFER_PARAMS *buffer_params_p)
{
	if(JDWPEnabled() == TRUE)
	{
		return JDWPRequestRS232RxDataBuffer(length, buffer_params_p);
	}
	return ERROR;
}

/* this function used in jdwp.c under SERIAL_JDWP macro */
void JDWPReplyFunction(unsigned char * buf, int len)
{
    UBYTE err;
	int nPos;
	unsigned char nSectionLength;
	unsigned char nSection = 0;
	unsigned int crc;
    //HDI_STATUS rs232_status = OK;

	OSSemPend(g_txBuf, OS_NO_TIMEOUT, &err);

	for(nPos = 0; nPos < len; nPos += COM_PACKET_SIZE)
	{
		nSectionLength = ((len - nPos) > COM_PACKET_SIZE) ? COM_PACKET_SIZE : (len - nPos);
		memcpy(JDWPTxPacketBufFixed, "\0JDWP", 5);
		JDWPTxPacketBufFixed[5] = nSection;
		JDWPTxPacketBufFixed[6] = nSectionLength;
		JDWPTxPacketBufFixed[7] = g_PacketNum;
		JDWPTxPacketBufFixed[8] = (nSectionLength + g_PacketNum + nSection) & 0xFF;
		g_AckPacketNum = g_PacketNum;
		g_PacketNum++;
		memcpy(&JDWPTxPacketBufFixed[9], &buf[nPos], nSectionLength);

		crc = JDWP_CRC(0xFFFFFFFF, &JDWPTxPacketBufFixed[5], (nSectionLength+4));

		JDWPTxPacketBufFixed[nSectionLength+9] = crc & 0xFF;
		JDWPTxPacketBufFixed[nSectionLength+10] = (crc >> 8) & 0xFF;
		JDWPTxPacketBufFixed[nSectionLength+11] = (crc >> 16) & 0xFF;
		JDWPTxPacketBufFixed[nSectionLength+12] = (crc >> 24) & 0xFF;

		g_ack = 0;

//		rs232_status = HDIRequestRS232Tx(JDWPTxPacketBufFixed, (USHORT)(nSectionLength+13), jdwp_request_tag, dummy_request_qualifier);
		//if(rs232_status == OK)
		{
			if(++dummy_request_qualifier >= 20)
			{
				dummy_request_qualifier = 10;
			}

			OSSemPend(g_txSemaphore, TX_TIMEOUT, &err);
		}

		if((len != 10) || (strncmp((char*)buf, "JDWP", 4) != 0))
		{
			err = 0;
			while((g_ack == 0) && (err != OS_TIMEOUT))
			{
				OSSemPend(g_ackSem, 100, &err);
			}
			if(err == OS_TIMEOUT)
			{
				nPos -= COM_PACKET_SIZE;
			}
			else if(g_ack == 1)
			{
				++nSection;
			}
			else if(g_ack == 2)
			{
				nPos -= COM_PACKET_SIZE;
			}
		}
		else
		{
			++nSection;
		}
	}
	OSSemPost(g_txBuf);
}
void JDWPAckfunction(BOOLEAN bOK, unsigned char packetNum)
{
	unsigned char ack_buf[8];
    UBYTE err;
    //HDI_STATUS rs232_status = OK;

	ack_buf[0] = '\0';
	ack_buf[1] = 'J';
	ack_buf[2] = 'D';
	ack_buf[3] = 'W';
	ack_buf[4] = 'P';
	ack_buf[5] = 0xFF;
	if(bOK)
	{
		ack_buf[6] = 0;
	}
	else
	{
		ack_buf[6] = 0xFF;
	}
	ack_buf[7] = packetNum;

//rama	rs232_status = HDIRequestRS232Tx(ack_buf, (USHORT)(8), jdwp_request_tag, dummy_request_qualifier);
	//if(rs232_status == OK)
	{
		if(++dummy_request_qualifier >= 20)
		{
			dummy_request_qualifier = 10;
		}

		//OSSemPend(g_txSemaphore, TX_TIMEOUT, &err);
	}

}

void ProcessCompleteBuffer(void)
{
	if(jdwp_crc == 0)
	{
		jdwp_lastPacket = jdwp_packet;
		if(jdwp_section != jdwp_lastSection)
		{
			JDWPAckfunction(TRUE, jdwp_packet);

			if(jdwp_section == 0)
			{
				if(jdwp_FullLength < STATIC_BUFFER_SIZE)
				{
					UBYTE* pMemData;

					currentRX_tag = 0;
					pMemData = JDWPRxPacketBufFixed;

					*((MEMORY_TAG*)pMemData) = currentRX_tag;
					JDWPRxPacketBuf = &pMemData[sizeof(MEMORY_TAG)];
				}
				else
				{
					if(OK == CMIMemoryRequest(&currentRX_tag, (UBYTE)NO_DISCARD, (size_t)(sizeof(MEMORY_TAG)+jdwp_FullLength)))
					{
						UBYTE* pMemData;
						if(OK == CMIMemoryLock(currentRX_tag, (void**)&pMemData))
						{
							*((MEMORY_TAG*)pMemData) = currentRX_tag;
							memcpy(&pMemData[sizeof(MEMORY_TAG)], JDWPRxPacketBuf, (jdwp_Length & 0xFF));
							JDWPRxPacketBuf = &pMemData[sizeof(MEMORY_TAG)];
						}
						else
						{
							CMIMemoryRelease(&currentRX_tag);
						}
					}
				}
				jdwp_bytesUsed = 0;
				jdwp_bytesUsedStore = 0;
				memcpy(JDWPRxPacketBuf, JDWPRxPacketAssembly, (jdwp_Length & 0xFF));
			}
			else
			{
				memcpy(&JDWPRxPacketBuf[jdwp_bytesUsed], JDWPRxPacketAssembly, (jdwp_Length & 0xFF));
			}

			jdwp_bytesUsed += jdwp_Length;
			jdwp_lastSection = jdwp_section;
			jdwp_bytesUsedStore = jdwp_bytesUsed;
		}
		else
		{
			JDWPAckfunction(TRUE, jdwp_packet);

#ifdef JDWPACKNACK_DEBUG
			CoreDebug("JDWP COMMS: Section Repeated");
#endif
			jdwp_bytesUsed = jdwp_bytesUsedStore;
		}

		if(jdwp_bytesUsed >= jdwp_FullLength)
		{
			if(fp_ProcessPacket != NULL)
			{
				JDWP_PROCESS_PAYLOAD payload;
				BOOLEAN nResponse = FALSE;

				if(JDWPRxPacketBuf[8] == 0x80)
				{
					nResponse = TRUE;
				}

				if(currentRX_tag != 0)
				{
					CMIMemoryUnlock(currentRX_tag);
				}
				else
				{
					payload.pl_process.pData = &JDWPRxPacketBufFixed[sizeof(MEMORY_TAG)];
				}

				payload.pl_process.tag = currentRX_tag;

				if(nResponse == TRUE)
				{
					OSQEasyPost(&payload, sizeof(payload), JDWP_PROCESS_RESPONSE_EV_QUEUE, JDWP_TASK, JDWP_PROCESS_TASK, JDWP_EV_PROCESS);
				}
				else
				{
					OSQEasyPost(&payload, sizeof(payload), JDWP_PROCESS_EV_QUEUE, JDWP_TASK, JDWP_PROCESS_TASK, JDWP_EV_PROCESS);
				}
			}
			jdwp_bytesUsed = 0;
			jdwp_bytesUsedStore = 0;
			jdwp_lastSection = 0xFF;
		}
	}
	else
	{
		JDWPAckfunction(FALSE, jdwp_packet);
		jdwp_bytesUsed = jdwp_bytesUsedStore;
#ifdef JDWPACKNACK_DEBUG
		CoreDebug("JDWP COMMS: Section[%d] (len = %d) has CRC error, residual = %08X", jdwp_section, jdwp_FullLength, jdwp_crc);
#endif
	}

}

void ProcessRxBuffer(unsigned char* rx_buffer, unsigned int data_len)
{
	int txPos = 0;
	unsigned int data_left = data_len;

	while(data_left > 0)
	{
		if(jdwp_bytesLeft != 0)
		{
			if(data_left < jdwp_bytesLeft)
			{
				jdwp_crc = JDWP_CRC(jdwp_crc, &rx_buffer[txPos], data_left);

				memcpy(&JDWPRxPacketAssembly[jdwp_AsmBytesUsed&0xFF], &rx_buffer[txPos], data_left);
				jdwp_AsmBytesUsed = (jdwp_AsmBytesUsed + data_left) & 0xFF;
				jdwp_bytesLeft = (jdwp_bytesLeft - data_left) & 0xFF;
				txPos += data_left;
				data_left = 0;
			}
			else
			{
				jdwp_crc = JDWP_CRC(jdwp_crc, &rx_buffer[txPos], (jdwp_bytesLeft & 0xFF));

				if(jdwp_bytesLeft > 4)
				{
					memcpy(&JDWPRxPacketAssembly[jdwp_AsmBytesUsed&0xFF], &rx_buffer[txPos], (jdwp_bytesLeft-4)&0xFF);
				}

				ProcessCompleteBuffer();

				txPos += jdwp_bytesLeft;
				data_left -= jdwp_bytesLeft;

				jdwp_bytesLeft = 0;
				jdwp_HeaderPos = 0;
			}
		}
		else
		{
			switch(jdwp_HeaderPos)
			{
			case 0:
				jdwp_hdrChecksum = 0;

				if(rx_buffer[txPos] == '\0')
				{
					jdwp_HeaderPos++;
				}
				else
				{
					jdwp_HeaderPos = 0;
				}
				break;

			case 1:
				if(rx_buffer[txPos] == 'J')
				{
					jdwp_HeaderPos++;
				}
				else if(rx_buffer[txPos] == '\0')
				{
					jdwp_HeaderPos = 1;
				}
				else
				{
					jdwp_HeaderPos = 0;
				}
				break;

			case 2:
				if(rx_buffer[txPos] == 'D')
				{
					jdwp_HeaderPos++;
				}
				else if(rx_buffer[txPos] == '\0')
				{
					jdwp_HeaderPos = 1;
				}
				else
				{
					jdwp_HeaderPos = 0;
				}
				break;

			case 3:
				if(rx_buffer[txPos] == 'W')
				{
					jdwp_HeaderPos++;
				}
				else if(rx_buffer[txPos] == '\0')
				{
					jdwp_HeaderPos = 1;
				}
				else
				{
					jdwp_HeaderPos = 0;
				}
				break;

			case 4:
				if(rx_buffer[txPos] == 'P')
				{
					jdwp_HeaderPos++;
				}
				else if(rx_buffer[txPos] == '\0')
				{
					jdwp_HeaderPos = 1;
				}
				else
				{
					jdwp_HeaderPos = 0;
				}
				break;

			case 5:
				jdwp_HeaderPos++;
				jdwp_section = rx_buffer[txPos];
				jdwp_hdrChecksum += (unsigned char)rx_buffer[txPos];
				jdwp_crc = JDWP_CRC(0xFFFFFFFF, &rx_buffer[txPos], 1);
				break;

			case 6:
				jdwp_HeaderPos++;
				jdwp_Length = (rx_buffer[txPos] & 0xFF);
				jdwp_hdrChecksum += (unsigned char)rx_buffer[txPos];
				jdwp_crc = JDWP_CRC(jdwp_crc, &rx_buffer[txPos], 1);
				break;

			case 7:
				jdwp_HeaderPos++;
				jdwp_packet = (unsigned char)rx_buffer[txPos];
				if((jdwp_section == 0xFF) && ((jdwp_Length == 0) || (jdwp_Length == 0xFF)))
				{
					if(jdwp_packet == g_AckPacketNum)
					{
						if(jdwp_Length == 0)
						{
#ifdef JDWPACKNACK_DEBUG
							CoreDebug("JDWP COMMS: Ack %d", jdwp_packet);
#endif
							g_ack = 1;
						}
						else
						{
#ifdef JDWPACKNACK_DEBUG
							CoreDebug("JDWP COMMS: NAck %d", jdwp_packet);
#endif
							g_ack = 2;
						}
						//OSSemPost(g_ackSem);
					}


					jdwp_Length = 0;
					jdwp_HeaderPos = 0;
				}
				else if(jdwp_lastPacket != jdwp_packet)
				{
					jdwp_hdrChecksum += (unsigned char)rx_buffer[txPos];
					jdwp_crc = JDWP_CRC(jdwp_crc, &rx_buffer[txPos], 1);
#ifdef JDWPACKNACK_DEBUG
					CoreDebug("JDWP COMMS: Packet Seen %d", jdwp_packet);
#endif
				}
				else
				{
					jdwp_bytesLeft = 0;
					jdwp_HeaderPos = 0;
					JDWPAckfunction(TRUE, jdwp_packet);
#ifdef JDWPACKNACK_DEBUG
					CoreDebug("JDWP COMMS: Packet Repeated %d", jdwp_packet);
#endif
				}
				break;

			case 8:
				if(jdwp_hdrChecksum != (unsigned char)rx_buffer[txPos])
				{
					jdwp_bytesLeft = 0;
					jdwp_HeaderPos = 0;
					JDWPAckfunction(FALSE, jdwp_packet);
#ifdef JDWPACKNACK_DEBUG
					CoreDebug("JDWP COMMS: Section has header checksum error, recieved = %02X, expected = %02X", rx_buffer[txPos], jdwp_hdrChecksum);
#endif
				}
				else
				{
					jdwp_crc = JDWP_CRC(jdwp_crc, &rx_buffer[txPos], 1);
					if(jdwp_section == 0)
					{
						jdwp_HeaderPos++;
					}
					else
					{
						jdwp_HeaderPos = 0;
						jdwp_bytesLeft = (jdwp_Length+4) & 0xFF;
					}
				}

				break;

			case 9:
				jdwp_HeaderPos++;
				jdwp_FullLength = (unsigned int)(rx_buffer[txPos] & 0xFF);
				jdwp_crc = JDWP_CRC(jdwp_crc, &rx_buffer[txPos], 1);
				break;

			case 10:
				jdwp_HeaderPos++;
				jdwp_FullLength <<= 8;
				jdwp_FullLength |= (unsigned int)(rx_buffer[txPos] & 0xFF);
				jdwp_crc = JDWP_CRC(jdwp_crc, &rx_buffer[txPos], 1);
				break;

			case 11:
				jdwp_HeaderPos++;
				jdwp_FullLength <<= 8;
				jdwp_FullLength |= (unsigned int)(rx_buffer[txPos] & 0xFF);
				jdwp_crc = JDWP_CRC(jdwp_crc, &rx_buffer[txPos], 1);
				break;

			case 12:
				jdwp_HeaderPos = 0;
				jdwp_FullLength <<= 8;
				jdwp_FullLength |= (unsigned int)(rx_buffer[txPos] & 0xFF);
				jdwp_crc = JDWP_CRC(jdwp_crc, &rx_buffer[txPos], 1);

				jdwp_lastSection = 0xFF;
				jdwp_bytesLeft = (jdwp_Length & 0xFF);/* + 4 - 4 */

				jdwp_AsmBytesUsed = 0;
				JDWPRxPacketAssembly[jdwp_AsmBytesUsed++] = (jdwp_FullLength >> 24) & 0xFF;
				JDWPRxPacketAssembly[jdwp_AsmBytesUsed++] = (jdwp_FullLength >> 16) & 0xFF;
				JDWPRxPacketAssembly[jdwp_AsmBytesUsed++] = (jdwp_FullLength >> 8) & 0xFF;
				JDWPRxPacketAssembly[jdwp_AsmBytesUsed++] = jdwp_FullLength & 0xFF;

				break;

			default:
				jdwp_bytesLeft = 0;
				jdwp_HeaderPos = 0;
#ifdef JDWPACKNACK_DEBUG
				CoreDebug("JDWP COMMS: HeaderPos has been corrupted, resetting");
#endif
			}
			txPos++;
			data_left--;
		}
	}
}

static const unsigned int crc_table[256] = {
	0x00000000, 0x77073096, 0xee0e612c, 0x990951ba,
	0x076dc419, 0x706af48f, 0xe963a535, 0x9e6495a3,
	0x0edb8832, 0x79dcb8a4, 0xe0d5e91e, 0x97d2d988,
	0x09b64c2b, 0x7eb17cbd, 0xe7b82d07, 0x90bf1d91,
	0x1db71064, 0x6ab020f2, 0xf3b97148, 0x84be41de,
	0x1adad47d, 0x6ddde4eb, 0xf4d4b551, 0x83d385c7,
	0x136c9856, 0x646ba8c0, 0xfd62f97a, 0x8a65c9ec,
	0x14015c4f, 0x63066cd9, 0xfa0f3d63, 0x8d080df5,
	0x3b6e20c8, 0x4c69105e, 0xd56041e4, 0xa2677172,
	0x3c03e4d1, 0x4b04d447, 0xd20d85fd, 0xa50ab56b,
	0x35b5a8fa, 0x42b2986c, 0xdbbbc9d6, 0xacbcf940,
	0x32d86ce3, 0x45df5c75, 0xdcd60dcf, 0xabd13d59,
	0x26d930ac, 0x51de003a, 0xc8d75180, 0xbfd06116,
	0x21b4f4b5, 0x56b3c423, 0xcfba9599, 0xb8bda50f,
	0x2802b89e, 0x5f058808, 0xc60cd9b2, 0xb10be924,
	0x2f6f7c87, 0x58684c11, 0xc1611dab, 0xb6662d3d,
	0x76dc4190, 0x01db7106, 0x98d220bc, 0xefd5102a,
	0x71b18589, 0x06b6b51f, 0x9fbfe4a5, 0xe8b8d433,
	0x7807c9a2, 0x0f00f934, 0x9609a88e, 0xe10e9818,
	0x7f6a0dbb, 0x086d3d2d, 0x91646c97, 0xe6635c01,
	0x6b6b51f4, 0x1c6c6162, 0x856530d8, 0xf262004e,
	0x6c0695ed, 0x1b01a57b, 0x8208f4c1, 0xf50fc457,
	0x65b0d9c6, 0x12b7e950, 0x8bbeb8ea, 0xfcb9887c,
	0x62dd1ddf, 0x15da2d49, 0x8cd37cf3, 0xfbd44c65,
	0x4db26158, 0x3ab551ce, 0xa3bc0074, 0xd4bb30e2,
	0x4adfa541, 0x3dd895d7, 0xa4d1c46d, 0xd3d6f4fb,
	0x4369e96a, 0x346ed9fc, 0xad678846, 0xda60b8d0,
	0x44042d73, 0x33031de5, 0xaa0a4c5f, 0xdd0d7cc9,
	0x5005713c, 0x270241aa, 0xbe0b1010, 0xc90c2086,
	0x5768b525, 0x206f85b3, 0xb966d409, 0xce61e49f,
	0x5edef90e, 0x29d9c998, 0xb0d09822, 0xc7d7a8b4,
	0x59b33d17, 0x2eb40d81, 0xb7bd5c3b, 0xc0ba6cad,
	0xedb88320, 0x9abfb3b6, 0x03b6e20c, 0x74b1d29a,
	0xead54739, 0x9dd277af, 0x04db2615, 0x73dc1683,
	0xe3630b12, 0x94643b84, 0x0d6d6a3e, 0x7a6a5aa8,
	0xe40ecf0b, 0x9309ff9d, 0x0a00ae27, 0x7d079eb1,
	0xf00f9344, 0x8708a3d2, 0x1e01f268, 0x6906c2fe,
	0xf762575d, 0x806567cb, 0x196c3671, 0x6e6b06e7,
	0xfed41b76, 0x89d32be0, 0x10da7a5a, 0x67dd4acc,
	0xf9b9df6f, 0x8ebeeff9, 0x17b7be43, 0x60b08ed5,
	0xd6d6a3e8, 0xa1d1937e, 0x38d8c2c4, 0x4fdff252,
	0xd1bb67f1, 0xa6bc5767, 0x3fb506dd, 0x48b2364b,
	0xd80d2bda, 0xaf0a1b4c, 0x36034af6, 0x41047a60,
	0xdf60efc3, 0xa867df55, 0x316e8eef, 0x4669be79,
	0xcb61b38c, 0xbc66831a, 0x256fd2a0, 0x5268e236,
	0xcc0c7795, 0xbb0b4703, 0x220216b9, 0x5505262f,
	0xc5ba3bbe, 0xb2bd0b28, 0x2bb45a92, 0x5cb36a04,
	0xc2d7ffa7, 0xb5d0cf31, 0x2cd99e8b, 0x5bdeae1d,
	0x9b64c2b0, 0xec63f226, 0x756aa39c, 0x026d930a,
	0x9c0906a9, 0xeb0e363f, 0x72076785, 0x05005713,
	0x95bf4a82, 0xe2b87a14, 0x7bb12bae, 0x0cb61b38,
	0x92d28e9b, 0xe5d5be0d, 0x7cdcefb7, 0x0bdbdf21,
	0x86d3d2d4, 0xf1d4e242, 0x68ddb3f8, 0x1fda836e,
	0x81be16cd, 0xf6b9265b, 0x6fb077e1, 0x18b74777,
	0x88085ae6, 0xff0f6a70, 0x66063bca, 0x11010b5c,
	0x8f659eff, 0xf862ae69, 0x616bffd3, 0x166ccf45,
	0xa00ae278, 0xd70dd2ee, 0x4e048354, 0x3903b3c2,
	0xa7672661, 0xd06016f7, 0x4969474d, 0x3e6e77db,
	0xaed16a4a, 0xd9d65adc, 0x40df0b66, 0x37d83bf0,
	0xa9bcae53, 0xdebb9ec5, 0x47b2cf7f, 0x30b5ffe9,
	0xbdbdf21c, 0xcabac28a, 0x53b39330, 0x24b4a3a6,
	0xbad03605, 0xcdd70693, 0x54de5729, 0x23d967bf,
	0xb3667a2e, 0xc4614ab8, 0x5d681b02, 0x2a6f2b94,
	0xb40bbe37, 0xc30c8ea1, 0x5a05df1b, 0x2d02ef8d
};
unsigned int JDWP_CRC(const unsigned int last_crc, const unsigned char* buf, const unsigned int len)
{
	unsigned int crc = last_crc;
	int nPos;
    if(len != 0)
	{
		for(nPos = 0; nPos < len; ++nPos)
		{
			crc = crc_table[(crc ^ (buf[nPos])) & 0xff] ^ (crc >> 8);
		};
	}
    return crc;
}
#endif
#endif
