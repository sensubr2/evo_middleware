#include <windows.h>

HANDLE hCom;

int Com_Init()
{
	BOOL fSuccess;
	DCB dcb;
	char *pcCommPort;
	pcCommPort = "COM2";
	hCom = CreateFile( pcCommPort,
                     GENERIC_READ | GENERIC_WRITE,
                     0,				/* comm devices must be opened w/exclusive-access */
                     NULL,			/* no security attributes						  */
                     OPEN_EXISTING, /* comm devices must use OPEN_EXISTING			  */
                     NULL,			/* not overlapped I/O							  */
                     NULL			/* hTemplate must be NULL for comm devices		  */
                     );

	if (hCom == INVALID_HANDLE_VALUE)
		return -1;

	fSuccess = GetCommState(hCom, &dcb);

	if (!fSuccess)
		return -1;

	/* Fill in the DCB: baud=57,600 bps, 8 data bits, no parity, and 1 stop bit.		  */

	dcb.BaudRate = CBR_57600;			/* set the baud rate							  */
	dcb.ByteSize = 8;					/* data size, xmit, and rcv						  */
	dcb.Parity = NOPARITY;			/* no parity bit								  */
	dcb.StopBits = ONESTOPBIT;		/* one stop bit									  */

	fSuccess = SetCommState(hCom, &dcb);

	if (!fSuccess)
		return -1;
  
	PurgeComm (hCom, PURGE_TXABORT | PURGE_RXABORT |
                   PURGE_TXCLEAR | PURGE_RXCLEAR ) ;
  
   
	fSuccess = GetCommState(hCom, &dcb);
  
	if (!fSuccess)
		return -1;
  
	return 1;  
}


int Read_Port()
{
	char   msg[MSG_LEN];
	BOOL	boolread;
	LPSTR        msg_pointer;
	DWORD   	 read_bytes;
	

	msg_pointer = msg;
	boolread = ReadFile(hCom,msg_pointer,MSG_LEN, &read_bytes,NULL);
	if (read_bytes && boolread)
	{
		//If the read operation had succeeded.
	}
}

