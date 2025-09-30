/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		: Evolution
*  Task/Module Name    	: Remote Ui Manager
*  File Name           		: rum_fifo.h
*  Author              			: Sujit P
*  Originated          		: 16/09/2011
*
*  Description         		: Wrapper writing to fifo. RUM only expects to write to fifo.
*
*
******************************************************************************/
#ifndef __FIFO_RUM__
#define __FIFO_RUM__

#include "rum.h"
#include "rum_common.h"


/*--------------------------------------------
			 RUM_FIFO_GetName 
--------------------------------------------*/
/*! 
	\brief 
		 gets fifo name 
		 
		
	\param[out] fifoName
	\return RUM_FIFO_STATUS_OK / RUM_FIFO_STATUS_NOT_OK
*/
RUM_STATUS RUM_FIFO_GetName(char ** fifoName);


/*--------------------------------------------
			 RUM_FIFO_Open 
--------------------------------------------*/
/*! 
	\brief 
		 Opens the fifo 
		 
		
	\param[in] fifoName
	\param[out] fd of the opened fifo
	\return RUM_FIFO_STATUS_OK / RUM_FIFO_STATUS_NOT_OK
*/

RUM_STATUS RUM_FIFO_Open(char * fifoName, int32_t * fifo_WriteFD);

/*--------------------------------------------
			 RUM_FIFO_Close 
--------------------------------------------*/
/*! 
	\brief 
		 closes the fifo 
		 
		
	\param[in] fd of the fifo
	\return RUM_FIFO_STATUS_OK / RUM_FIFO_STATUS_NOT_OK
*/
RUM_STATUS RUM_FIFO_Close(int32_t fifo_WriteFD );

/*--------------------------------------------
			 RUM_FIFO_Write 
--------------------------------------------*/
/*! 
	\brief 
		 writes to the fifo 
		 
		
	\param[in] fd of the fifo
	\param[in] wr_buffer data to be written
	\param[in] write_sz size of dat to be written
	\return RUM_FIFO_STATUS_OK / RUM_FIFO_STATUS_NOT_OK
*/

RUM_STATUS RUM_FIFO_Write(int32_t fifo_WriteFD , char * wr_buffer, uint32_t write_sz);

#endif

