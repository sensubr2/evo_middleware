/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File	:	sm_sdhost.h
//	Purpose	:	sd host driver
//	History	:
//
---------------------------------------------------------------------------*/

#ifndef __SM_SDHOST_H
#define __SM_SDHOST_H

#ifdef __cplusplus
extern "C"{
#endif

#include "hal_errors.h"

#define SDHOST_ERROR_BASE                       HAL_SDHOST_ERROR_BASE

#define SDHOST_TIMOUT_INFINITE                  0xFFFFFFFF


enum
{
    SDHOST_OK,
	SDHOST_ERROR_ARGUMENT = SDHOST_ERROR_BASE,
	SDHOST_ERROR_INITIALIAZED_ALREADY,
	SDHOST_ERROR_NO_RESOURCES,	
	SDHOST_ERROR_DMA,
	SDHOST_ERROR_OPERATION,
	SDHOST_ERROR_OPERATION_TIMEOUT,
	SDHOST_ERROR_CARD_UNKONW,
	SDHOST_ERROR_CARD_REMOVED,
	
};

enum transfer_mode
{
	SDHOST_MODE_DMA = 0,
    SDHOST_MODE_CPU,
    SDHOST_MODE_INVALID
} ;

enum sdhost_type
{    
    SM_SDHOST_REMOVED       = -2,		
    SM_SDHOST_NOT_SUPPORT, 
    SM_SDHOST_UNKNOW,		
    SM_SDHOST_SD,			
    SM_SDHOST_MMC,			
    SM_SDHOST_SDIO
} ;	

enum sdhost_wp
{
    SM_SDHOST_NO_WP,  /*no writeprotection*/
    SM_SDHOST_WP,     /*represents writeprotection*/
} ;

enum sdhost_card_status
{
    SM_SDHOST_CARD_INSERTED,
    SM_SDHOST_CARD_REMOVED
} ;

typedef struct 
{		
	enum sdhost_type            cardType;		 
	enum sdhost_wp              cardWriteProtect;
    enum sdhost_card_status     cardStatus;		 
    unsigned long long          cardCapacity;
    
} sdCardInfo_t;


#define SM_SDHOST_MSG_CARD_INSERT          		1
#define SM_SDHOST_MSG_CARD_REMOVE          		2
#define SM_SDHOST_MSG_DATA_OVER   		        3
#define SM_SDHOST_MSG_DATA_ERR    		        4

typedef int (*sdHostCallbackFunction_t)(int msg, void *param); 

/*******************************************************************************
 *
 * Parameters           Description
 *    i_handle      	SD Host handle buffer pointer.
 *    i_mode        	Data transfer mode selection, if i_mode=SDHOST_MODE_DMA, the data
 *                      copy between buffer and SD Host FIFO is used by DMA.
 *
 * Returns
 *    SDHOST_OK                    Execute successfully.
 *    SDHOST_ERROR_ARGUMENT        i_handle or i_mode is a invalid value
 *	  SDHOST_ERROR_NO_RESOURCES    There is no DMA.
 *
 * Notes
 *   This function is only for allocating the resource for SD host, the operations
 *   to identify a card which inserted in the slot of SD Host is not doing at here.
 *   When a card had been inserted in slot of SD host have never been identified,
 *   call SM_SDHostGetCardInfo() will cause the operations of identify the SD/MMC
 *   card.
 *    
 ******************************************************************************/
unsigned long SM_SDHostInit (int* i_handle, enum transfer_mode i_mode);


/*******************************************************************************
 *
 * Parameters           Description
 *   i_handle           SD Host handle .
 *   i_block_addr       block address.
 *   o_buf              Pointer to buffer.
 *   i_len              block number. the numbers of block wanna read.
 *   i_timeout          Specifies the time, in milliseconds, allowed to elapse before the
 *				        operation completes.
 *
 * Returns 
    SDHOST_OK                   write successfully.    
    SDHOST_ERROR_ARGUMENT       i_handle,i_block_addr,o_buf,i_block_num,i_timeout are invalid.
    SDHOST_ERROR_DMA            DMA have found some error.    
    SDHOST_ERROR_CARD_REMOVED   SD/MMC card have been removed.
 *
 * Notes
 *   The block size is fixed (512 bytes), the size of o_buf should be mutiple of 
 * block_size. i_timeout is used for asynchronism reading, when the i_timeout is 
 * not SDHOST_TIMOUT_INFINITE, then the SM_SDHostRead() maybe return with reading 
 * operation completes or reading, it depand on the i_timeout value; when the value is 
 * great then the time of reading operations, SM_SDHostRead() return with reading data finished,
 * when the value is less, SM_SDHostRead() return delay i_timeout ms, in this case the caller 
 * should wait the reading operation finished by the notify which registered in 
 * SM_SDHostRegisterCallback();
 *
 ******************************************************************************/
unsigned long SM_SDHostRead(int                 i_handle , 
                            unsigned int        i_block_addr, 
                            unsigned char*      o_buf, 
                            unsigned long       i_block_num, 
                            unsigned long       i_timeout);
                            
                            
/*******************************************************************************
 *                                                                              
 * Parameters           Description                                             
 *    i_handle        SD Host handle .                                                                                
 *    i_block_addr    block address.   
 *    i_data          Pointer of the data buffer.      
 *    i_block_num     block number. the numbers of block wanna write.                    
 *    i_timeout       Specifies the time, in milliseconds, allowed to elapse 
                        before the operation completes.
 * 
 * Returns                                                                      
    SDHOST_OK                   write successfully.    
    SDHOST_ERROR_ARGUMENT       i_handle,i_block_addr,o_buf,i_block_num,i_timeout are invalid.
    SDHOST_ERROR_DMA            DMA have found some error. 
    SDHOST_ERROR_CARD_REMOVED   SD/MMC card have been removed.
 *                                                                              
 * Notes
 *   The block size is fixed (512 bytes), the size of o_buf should be mutiple of 
 * block_size. i_timeout is used for asynchronism writting, when the i_timeout is 
 * not SDHOST_TIMOUT_INFINITE, then the SM_SDHostWrite() maybe return with writting 
 * operation completes or writting, it depand on the i_timeout value; when the value is 
 * great then the time of writting operations, SM_SDHostRead() return with writting operation completes,
 * when the value is less, SM_SDHostRead() return delay i_timeout ms, in this case the caller 
 * should wait the writting operation finished by the notify which registered in 
 * SM_SDHostRegisterCallback();
 *                                                                            
 ******************************************************************************/

unsigned long SM_SDHostWrite(int                i_handle , 
                            unsigned int        i_block_addr, 
                            unsigned char*      i_data, 
                            unsigned long       i_block_num, 
                            unsigned long       i_timeout);


/*******************************************************************************
 *	                                                                        
 * Parameters           Description                                             
 *             
 *  i_handle            SD Host handle .                                                                       
 *  i_pipeHandle        Handle of  pipe.                                                                   
 *  i_block_addr        block address.  
 *  i_timeout           Specifies the time, in milliseconds, allowed to elapse before
                        the operation completes.
 *              
 * Returns                                                                      
    SDHOST_OK                   read successfully.    
    SDHOST_ERROR_ARGUMENT       i_handle,i_block_addr,o_buf,i_block_num,i_timeout are invalid.
    SDHOST_ERROR_DMA            DMA have found some error. 
    SDHOST_ERROR_CARD_REMOVED   SD/MMC card have been removed.                                    
 *                                                                              
 * Notes
 *  The i_pipeHandle must be right for SD host. 
 *                                                                              
 ******************************************************************************/
unsigned long SM_SDHostPipeRead(int             i_handle , 
                                int             i_pipeHandle,
                                unsigned int    i_block_addr, 
                                unsigned long   i_timeout);


/*******************************************************************************          
 *                                                                            
 * Parameters           Description                                                                         
 *    i_handle          SD Host handle .                                                                       
 *    i_pipe            HandleHandle of  pipe.                                                                   
 *    i_sdAddr          block address. The start writing address of SD Device, 
                        and 1block = 512 bytes.         
 *    i_timeout         Specifies the time, in milliseconds, allowed to elapse before 
                        the operation completes.                             
 *                                                                              
 * Returns                                                                      
    SDHOST_OK                   write successfully.    
    SDHOST_ERROR_ARGUMENT       i_handle,i_block_addr,o_buf,i_block_num,i_timeout are invalid.
    SDHOST_ERROR_DMA            DMA have found some error. 
    SDHOST_ERROR_CARD_REMOVED   SD/MMC card have been removed.                                    
 *                                                                              
 * Notes 
 *  The i_pipeHandle must be right for SD host. 
 *                                                                              
 ******************************************************************************/

unsigned long SM_SDHostPipeWrite (int           i_handle , 
                                  int           i_pipeHandle,
                                  unsigned int  i_block_addr,
                                  unsigned long i_timeout);


/*******************************************************************************
 * Description                                                                  
 *    Get information of SD card,including card type,write protect status,card status,
 *    card capacity ,and so on.                                                        
 *                                                                              
 * Parameters           Description                                             
 *    i_handle          SD Host handle .
 *    o_info            Structure information of SD card. 
 *                          cardType: removed, unknow, sd, mmc, etc;		                     
                            cardWriteProtect: ;
                            cardStatus: insert, remove, etc;		 
                            cardCapacity: in bytes 64 bits;                       
 *                                                                              
 * Returns 
 *   SDHOST_OK                                       Execute successfully.                     
 *   SDHOST_ERROR_ARGUMENT                           i_handle or o_info is invalid..
 *                                                                              
 * Notes                                                                        
 *                                                                              
 ******************************************************************************/

unsigned long SM_SDHostGetCardInfo (int i_handle ,sdCardInfo_t* o_info);


/*******************************************************************************
 * Description                                                                  
 *  Register callback function to notify user SD card Insert/Remove status .                                           
 *                                                                              
 * Parameters           Description                                             
 *    i_handle          SD Host handle .                                        
 *    i_fun             the callback function pointer, 
 *                      type parameter of msg:    SM_SDHOST_MSG_CARD_INSERT                      
                                                  SM_SDHOST_MSG_CARD_REMOVE 
                                                  SM_SDHOST_MSG_DATA_OVER   
                                                  SM_SDHOST_MSG_DATA_ERR                                                                
 * Returns                                                                      
     SDHOST_OK                           If register callback function successfully.
     SDHOST_ERROR_ARGUMENT               i_handle or i_func is invalid.
 *                                                                              
 * Notes                                                                        
 *                                                                              
 ******************************************************************************/

unsigned long SM_SDHostRegisterCallback (int i_handle, sdHostCallbackFunction_t i_fun);


#ifdef __cplusplus
}
#endif

#endif // __SM_SDHOST_H










