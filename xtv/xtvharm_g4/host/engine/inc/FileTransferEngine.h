
/*****************************************************************************
*  Copyright (c) 2006  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			: XTV Harmonizer
*  Task/Module Name		:
*  File Name			: FileTransferEngine.h
*  Author				: Omer Ben-Tal
*  Originated			: 30/06/06 
*						:
*  Description			: This file is responsible for the File Transfer managment for the received and sent 
*						: files and meeages.
*						:
******************************************************************************/

#ifndef    __XTV_HARMNONIZER__FILETRANSFERENGINE_H_
#define    __XTV_HARMNONIZER__FILETRANSFERENGINE_H_


/* USAGE:
 *
 * only one transefer is allow at a time, in the system.
 * 
 */

#define  MAX_TRANSFER_BUFFER  10240


#define  BUFFER_ID_FILE_TRANSFER    0
#define  BUFFER_ID_DIR_INFO         1
#define  MAX_BUFFERS                2


#define  READ_TIMEOUT_MS      5000  /* 5000 ms */


/* Start Transfer 
 * 
 * Reset buffer and prepare to receive data from client
 *  
 * BufferID   [in]  - Id of buffer, one of the "BUFFER_ID_..." above
 *
 * return: 
 *        0 - on succeed
 *        1 - fail to write
 */
 __declspec( dllexport ) int __stdcall StartTransfer(int BufferID);

/* End Transfer 
 * 
 * BufferID   [in]  - Id of buffer, one of the "BUFFER_ID_..." above
 *
 * return: 
 *        0 - on succeed
 *        1 - fail to write
 */
 __declspec( dllexport ) int __stdcall EndTransfer(int BufferID);

/* Write data to buffer 
 * 
 * BufferID   [in]  - Id of buffer, one of the "BUFFER_ID_..." above
 * data       [in]  - data buffer to write
 * length     [in]  - number of byte to write, must not exceed MAX_TRANSFER_BUFFER
 *
 * return: 
 *        0 - on succeed
 *        1 - fail to write
 */
 __declspec( dllexport ) int __stdcall WriteData(int BufferID,const char* data, unsigned int length, int last);


/* Read data from buffer 
 * 
 *  THIS IS A BLOCKING FUNCTION 
 *   - The function will be suspended until there is something to read
 * 
 * BufferID  [in]  - Id of buffer, one of the "BUFFER_ID_..." above
 * data      [in]  - data buffer to write
 * MaxLength [in]  - number of byte to write, must not exceed MAX_TRANSFER_BUFFER
 * last      [out] - 1 - this is the last reading
 *
 * return:  number of bytes read
 */
 __declspec( dllexport ) int __stdcall ReadData(int BufferID,char* data,unsigned int MaxLength, int *last);



/* Read data fix length from buffer.
 * 
 * The function do not return until all require length was read.
 * 
 * 
 *  THIS IS A BLOCKING FUNCTION 
 *   - The function will be suspended until there is something to read
 *  
 * BufferID  [in]  - Id of buffer, one of the "BUFFER_ID_..." above
 * data      [in]  - data buffer to read
 * in_size   [in]  - number of byte to read
 * out_size  [out] - number of byte read
 *
 * return:   1 - Error, fail to read all require length (in_size)
 *               Probobaly because, the sender stop sending.
 *           0 - Succeed, our_size equal to in_size.
 */
 __declspec( dllexport ) int __stdcall ReadDataLength(int BufferID,char *buffer,int in_size,int *out_size);


#endif  /* __XTV_HARMNONIZER__FILETRANSFERENGINE_H_ */


