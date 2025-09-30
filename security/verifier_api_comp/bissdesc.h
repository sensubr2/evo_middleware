/* ***** BISSDESC.H - Definitions for BISS descrambler functions ***** */
#ifndef H_BISSDESC
#define H_BISSDESC


/******************************************************************************
* Function: setBissSessionWord
*
* Purpose:  Starts descrambling of Biss stream. 
*			Should be called for each stream type (audio/video).
*
* Input:    stream_pid		- Stream PID which will be descrambled.
*			sw				- Session Word (8 bytes long)
* Output:   none
*
* Returns:  NDS_OK = 0,
*           NDS_FAIL = 1
*
*******************************************************************************/
NDS_STATUS setBissSessionWord(NDS_ULONG x_connection, NDS_USHORT stream_pid, NDS_BYTE *sw);

/******************************************************************************
* Function: stopBissDescrambler
*
* Purpose:  Stops descrambling of Biss stream. 
			Should be called for each stream type (audio/video).
*
* Input:    stream_pid		- Stream PID which will be descrambled.
*
* Output:   none
*
* Returns:  NDS_OK = 0,
*           NDS_FAIL = 1
*
*******************************************************************************/
NDS_STATUS stopBissDescrambler(NDS_ULONG x_connection, NDS_USHORT stream_pid);

#endif
