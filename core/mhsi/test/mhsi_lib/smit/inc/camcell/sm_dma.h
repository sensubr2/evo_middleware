/*******************************************************************************
* Copyright (C), 2003-2011, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    sm_dma.h
* Author:       ChenQi
* Version:      1.0
* Date:         2013-03-08
* Description:  SM1670 DMA driver for PVR header file
* History:
*               ChenQi 2013-03-08  v1.0 created
*******************************************************************************/

#ifndef __SM_DMA_H
#define __SM_DMA_H

#include "hal_dma.h"

#define DMA_INVALID_HANDLE     -1
typedef int dmaHandle_t;

/*message that passed to callback function*/
#define SM_DMA_MSG_ALL_DONE    HAL_GDMA_MSG_ALL_DONE
#define SM_DMA_MSG_TOTAL_DONE  HAL_GDMA_MSG_TOTAL_DONE   
#define SM_DMA_MSG_ERROR       HAL_GDMA_MSG_ERR
#define SM_DMA_MSG_INVALID     HAL_GDMA_MSG_INVALID

#define DMA_ERROR_BASE         0x00400000

typedef enum
{
    DMA_OK,
    DMA_ERROR_ARGUMENT = DMA_ERROR_BASE,
    DMA_ERROR_OVERFLOW,
    DMA_ERROR_UNDERFLOW,
    DMA_ERROR_NO_RESOURCES,
    DMA_ERROR_OPERATION_NOT_ALLOWED,
    DMA_ERROR_TIMEOUT,
    DMA_ERROR_NO_CHANNEL,
    DMA_ERROR_NO_PIPE,
    DMA_ERROR_MALLOC_FAIL,
    DMA_ERROR_NULL_POINTER,
    DMA_ERROR_INVALID_HANDLE,
}dmaError_t;

typedef enum
{
    DMA_ONCE_SIZE_15360,      //0
    DMA_ONCE_SIZE_1,          //1
    DMA_ONCE_SIZE_2,          //2
    DMA_ONCE_SIZE_4,          //3
    DMA_ONCE_SIZE_8,          //4
    DMA_ONCE_SIZE_16,         //5
    DMA_ONCE_SIZE_32,         //6
    DMA_ONCE_SIZE_64,         //7
    DMA_ONCE_SIZE_128,        //8
    DMA_ONCE_SIZE_256,        //9
    DMA_ONCE_SIZE_512,        //10
    DMA_ONCE_SIZE_1024,       //11
    DMA_ONCE_SIZE_188,        //12
    DMA_ONCE_SIZE_192,        //13
    DMA_ONCE_SIZE_194,        //14
    DMA_ONCE_SIZE_198,        //15
    DMA_ONCE_SIZE_INVALID,    //16
}dmaOnceSize_t;

typedef enum
{
    DMA_BUS_WIDTH_BYTE,
    DMA_BUS_WIDTH_HALF_WORD,
    DMA_BUS_WIDTH_WORD,
    DMA_BUS_WIDTH_INVALID,
}dmaBusWidth_t;

typedef enum
{
    DMA_ADDRESS_INCREASE_MODE_ACTUAL,
    DMA_ADDRESS_INCREASE_MODE_FIXED,
    DMA_ADDRESS_INCREASE_MODE_HALF_WORD,
    DMA_ADDRESS_INCREASE_MODE_WORD,
    DMA_ADDRESS_INCREASE_MODE_INVALID,
}dmaAddressIncreaseMode_t;

typedef enum
{
    DMA_TOTAL_DONE_INTR_DISABLE,
    DMA_TOTAL_DONE_INTR_ENABLE,
    DMA_TOTAL_DONE_INTR_INVALID,
}dmaTotalDoneIntr_t;

typedef enum
{
    DMA_REQ_MODE_SW,
    DMA_REQ_MODE_HW,
    DMA_REQ_MODE_INVALID,
}dmaRequestMode_t;

typedef enum
{
    DMA_SW_REQ_0,                      //0
    DMA_SW_REQ_1,                      //1
    DMA_SW_REQ_2,                      //2
    DMA_SW_REQ_3,                      //3
    DMA_SW_REQ_4,                      //4
    DMA_SW_REQ_5,                      //5
    DMA_SW_REQ_6,                      //6
    DMA_SW_REQ_7,                      //7
    DMA_SW_REQ_8,                      //8
    DMA_SW_REQ_9,                      //9
    DMA_SW_REQ_10,                     //10
    DMA_SW_REQ_11,                     //11
    DMA_SW_REQ_12,                     //12
    DMA_SW_REQ_13,                     //13
    DMA_SW_REQ_14,                     //14
    DMA_SW_REQ_15,                     //15
    DMA_SW_REQ_16,                     //16
    DMA_SW_REQ_17,                     //17
    DMA_SW_REQ_18,                     //18
    DMA_SW_REQ_19,                     //19
    DMA_SW_REQ_20,                     //20
    DMA_SW_REQ_21,                     //21
    DMA_SW_REQ_22,                     //22
    DMA_SW_REQ_23,                     //23
    DMA_SW_REQ_24,                     //24
    DMA_SW_REQ_25,                     //25
    DMA_SW_REQ_26,                     //26
    DMA_SW_REQ_27,                     //27
    DMA_SW_REQ_28,                     //28
    DMA_SW_REQ_29,                     //29
    DMA_SW_REQ_30,                     //30
    DMA_SW_REQ_31,                     //31
    DMA_SW_REQ_INVALID,                //32
}dmaSwReq_t;

typedef enum
{
    DMA_HW_REQ_NFC,                    //0
    DMA_HW_REQ_TSP2_OBUF,              //1
    DMA_HW_REQ_SSP_T,                  //2
    DMA_HW_REQ_SSP_R,                  //3
    DMA_HW_REQ_SDIO_HOST,              //4
    DMA_HW_REQ_TSB,                    //5
    DMA_HW_REQ_TSP_OBUF,               //6
    DMA_HW_REQ_TSP_ELOG,               //7
    DMA_HW_REQ_ADES_A_W,               //8
    DMA_HW_REQ_ADES_A_R,               //9
    DMA_HW_REQ_ADES_B_W,               //10
    DMA_HW_REQ_ADES_B_R,               //11
    DMA_HW_REQ_ADES_C_W,               //12
    DMA_HW_REQ_ADES_C_R,               //13
    DMA_HW_REQ_RNG,                    //14
    DMA_HW_REQ_TSB2,                   //15
    DMA_HW_REQ_EXTERN,                 //16
    DMA_HW_REQ_EBI_SLV_INTERNAL,       //17
    DMA_HW_REQ_TSP2_ELOG,              //18
    DMA_HW_REQ_TSP_CBUF,               //19
    DMA_HW_REQ_TSP_EMM,                //20
    DMA_HW_REQ_TSP2_CBUF,              //21
    DMA_HW_REQ_RESERVED,               //22
    DMA_HW_REQ_TSP2_EMM,               //23
    DMA_HW_REQ_INVALID,                //24
}dmaHwReq_t;

typedef struct
{
    unsigned long            m_srcAddr;       //source address
    unsigned long            m_dstAddr;       //destination address
    unsigned long            m_allSize;       //all size to transfer, in byte
    dmaOnceSize_t            m_onceSize;      //unit size to transfer, in byte
    dmaBusWidth_t            m_wSize;         //DMA write bus width
    dmaBusWidth_t            m_rSize;         //DMA read bus width
    dmaAddressIncreaseMode_t m_wInc;          //DMA write address increase mode
    dmaAddressIncreaseMode_t m_rInc;          //DMA read address increase mode
    dmaTotalDoneIntr_t       m_totalDoneIntr; //enable or disable 'TotalDone' interrupt
    dmaRequestMode_t         m_reqMode;       //request mode
    union
    {
        dmaSwReq_t m_swReq;
        dmaHwReq_t m_hwReq;
    };
}dmaPipeParam_t;

#ifdef TSP_WATERMARK_OPEN/* WATERMARKING[2013/06/07]增加水印功能 */
/* GDMA通道配置及状态信息*/
typedef struct {
    unsigned long m_ctrl_info;		//GDMAn通道控制寄存器
    unsigned long m_src_addr;        //GDMAn源地址寄存器
    unsigned long m_dest_addr;      //GDMAn目的地址寄存器
    unsigned long m_desc_addr;     //GDMAn描述符地址寄存器
    unsigned long m_cfg_info;		//GDMAn配置寄存器
    unsigned long m_status;		//GDMAn状态寄存器
}gdma_chn_sts_t;
#endif
typedef int (*dmaCallbackFunction_t)(int msg, void *param);

/*******************************************************************************
* Function:    SM_DMAChannelRequest
* Description: Request a physical DMA channel, and initialize interrupt func
* CallS:       hal_gdma_register_intr_vector, hal_gdma_register_callback_func
* Called by:
* Input:       None 
* Output:      o_chHandle - returned handle to the channel               
* Return:      DMA_OK - channel request success
*              DMA_ERROR_NULL_POINTER - o_chHandle is a NULL pointer
*              DMA_ERROR_NO_CHANNEL - there is no remaining free dma channel
*              DMA_ERROR_NO_RESOURCES - register interrupt vector failed
* Others:      None
*******************************************************************************/
unsigned long SM_DMAChannelRequest(dmaHandle_t *o_chHandle);
/*******************************************************************************
* Function:    SM_DMAChannelRelease
* Description: Release a physical DMA channel
* CallS:       
* Called by:
* Input:       i_chHandle - handle of the channel to be released 
* Output:      None               
* Return:      DMA_OK - channel release success
*              DMA_ERROR_INVALID_HANDLE - i_chHandle is not invalid
*              DMA_ERROR_ARGUMENT - i_chHandle has not been requested
* Others:      None
*******************************************************************************/
unsigned long SM_DMAChannelRelease(dmaHandle_t i_chHandle);
/*******************************************************************************
* Function:    SM_DMAPipeRequest
* Description: Request a virtual DMA pipe, and allocate a heap associated with the pipe
* CallS:       
* Called by:
* Input:       i_onceSize - data bytes transferred in one request(when all_desc is 0)
*              i_allSize - all data bytes transferred in the pipe
* Output:      o_pipeHandle - returned handle to the pipe             
* Return:      DMA_OK - pipe request success
*              DMA_ERROR_NULL_POINTER - o_pipeHandle is a NULL pointer
*              DMA_ERROR_ARGUMENT - i_onceSize is not invalid / i_allSize is 0
*              DMA_ERROR_NO_PIPE - there is no remaining free dma pipe
*              DMA_ERROR_MALLOC_FAIL - heap allocate fail
* Others:      None
*******************************************************************************/
unsigned long SM_DMAPipeRequest(dmaHandle_t *o_pipeHandle, 
                                dmaOnceSize_t i_onceSize,
                                unsigned long i_allSize);
/*******************************************************************************
* Function:    SM_DMAPipeRelease
* Description: Release a virtual DMA pipe, and free the heap associated with the pipe
* CallS:       
* Called by:
* Input:       i_pipeHandle - handle of the pipe to be released
* Output:      None
* Return:      DMA_OK - pipe release success
*              DMA_ERROR_INVALID_HANDLE - i_pipeHandle not invalid
*              DMA_ERROR_ARGUMENT - i_pipeHandle has not been requested
* Others:      None
*******************************************************************************/                                
unsigned long SM_DMAPipeRelease(dmaHandle_t i_pipeHandle);
/*******************************************************************************
* Function:    SM_DMAPipeParamSet
* Description: Set a virtual DMA pipe's parameter, and create link list for the pipe
* CallS:       dma_create_link_list
* Called by:
* Input:       i_pipeHandle - handle of the pipe to be set parameter
*              i_pipeParam - pointer to the parameter structure
* Output:      None             
* Return:      DMA_OK - set parameter success
*              DMA_ERROR_INVALID_HANDLE - i_pipeHandle is not invalid
*              DMA_ERROR_ARGUMENT - i_pipeHandle has not been requested / 
*                                   parameter is not invalid
* Others:      None
*******************************************************************************/
unsigned long SM_DMAPipeParamSet(dmaHandle_t i_pipeHandle, dmaPipeParam_t *i_pipeParam);
/*******************************************************************************
* Function:    SM_DMAPipeParamGet
* Description: Get a virtual DMA pipe's parameter
* CallS:       
* Called by:
* Input:       i_pipeHandle - handle of the pipe to be get parameter
* Output:      o_pipeParam - returned pointer to the parameter structure              
* Return:      DMA_OK - get parameter success
*              DMA_ERROR_INVALID_HANDLE - i_pipeHandle is not invalid
*              DMA_ERROR_ARGUMENT - i_pipeHandle has not been requested
*              DMA_ERROR_NULL_POINTER - o_pipeParam is a NULL pointer
* Others:      None
*******************************************************************************/
unsigned long SM_DMAPipeParamGet(dmaHandle_t i_pipeHandle, dmaPipeParam_t *o_pipeParam);
#ifdef TSP_WATERMARK_OPEN/* WATERMARKING[2013/06/07]增加水印功能 */
/*******************************************************************************
* Function:    SM_DMAGetRegStatus
* Description: Get a physical DMA channel's register value 
* CallS:       hal_gdma_get_status
* Called by:
* Input:       i_chHandle - handle of the channel
* Output:      o_status - returned pointer to the status structure              
* Return:      DMA_OK - get register value success
*              DMA_ERROR_INVALID_HANDLE - i_chHandle is not invalid
*              DMA_ERROR_ARGUMENT - i_chHandle has not been requested
*              DMA_ERROR_NULL_POINTER - o_status is a NULL pointer
* Others:      None
*******************************************************************************/
unsigned long SM_DMAGetRegStatus(dmaHandle_t i_chHandle, gdma_chn_sts_t *o_status);
/*******************************************************************************
* Function:    SM_DMAClearChannel
* Description: Set all the registers associated with the channel to 0
* CallS:       hal_gdma_clear_channel
* Called by:
* Input:       i_pipeHandle - handle of the channel
* Output:      None             
* Return:      DMA_OK - Set success
*              DMA_ERROR_INVALID_HANDLE - i_chHandle is not invalid
*              DMA_ERROR_ARGUMENT - i_chHandle has not been requested
* Others:      None
*******************************************************************************/
unsigned long SM_DMAClearChannel(dmaHandle_t i_chHandle);
/*******************************************************************************
* Function:    SM_DMAStartEx
* Description: Start a DMA channel
* CallS:       hal_gdma_clear_channel, hal_gdma_init, hal_gdma_cfg, hal_gdma_enable, 
*              hal_gdma_launch_sw_request
* Called by:
* Input:       i_chHandle - handle of the channel
*              i_headAddr - the link list's head
*              i_softReqNo - the software request number
* Output:      None             
* Return:      DMA_OK - start success
*              DMA_ERROR_INVALID_HANDLE - i_chHandle is not invalid
*              DMA_ERROR_ARGUMENT - i_chHandle has not been requested / 
*                                   i_softReqNo is not valid
* Others:      None
*******************************************************************************/
unsigned long SM_DMAStartEx(dmaHandle_t i_chHandle, unsigned long i_headAddr, unsigned int i_softReqNo);
#endif
/*******************************************************************************
* Function:    SM_DMAPipeLink
* Description: Link head pipe to tail pipe(i_tailPipeHandle is not DMA_PIPE_END & different with i_headPipeHandle), 
*              Cut head pipe's link(i_tailPipeHandle is DMA_PIPE_END) 
*              Make head pipe to be cycle(i_tailPipeHandle is the same to i_headPipeHandle)
* CallS:        
* Called by:
* Input:       i_headPipeHandle - handle of the head pipe
*              i_tailPipeHandle - handle of the tail pipe
* Output:      None             
* Return:      DMA_OK - Config success
*              DMA_ERROR_INVALID_HANDLE - i_headPipeHandle/i_tailPipeHandle is not invalid
*              DMA_ERROR_ARGUMENT - i_headPipeHandle has not been requested 
* Others:      None
*******************************************************************************/
unsigned long SM_DMAPipeLink(dmaHandle_t i_headPipeHandle, dmaHandle_t i_tailPipeHandle);
/*******************************************************************************
* Function:    SM_DMAStart
* Description: Start a DMA channel with specified pipe 
* CallS:       hal_gdma_init, hal_gdma_cfg, hal_gdma_enable, hal_gdma_set_request_mod
*              hal_gdma_launch_sw_request
* Called by:
* Input:       i_chHandle - handle of the channel
*              i_pipeHandle - handle of the pipe
* Output:      None             
* Return:      DMA_OK - Start success
*              DMA_ERROR_INVALID_HANDLE - i_chHandle/i_pipeHandle is not invalid
*              DMA_ERROR_ARGUMENT - i_chHandle/i_pipeHandle has not been requested 
* Others:      None
*******************************************************************************/
unsigned long SM_DMAStart(dmaHandle_t i_chHandle, dmaHandle_t i_pipeHandle);
/*******************************************************************************
* Function:    SM_DMAStop
* Description: Stop a DMA channel
* CallS:       hal_gdma_pause, hal_gdma_disable
* Called by:
* Input:       i_chHandle - handle of the channel
* Output:      None             
* Return:      DMA_OK - Stop success
*              DMA_ERROR_INVALID_HANDLE - i_chHandle is not invalid
*              DMA_ERROR_ARGUMENT - i_chHandle has not been requested 
* Others:      None
*******************************************************************************/
unsigned long SM_DMAStop(dmaHandle_t i_chHandle);
/*******************************************************************************
* Function:    SM_DMASuspend
* Description: Suspend a DMA channel
* CallS:       hal_gdma_pause
* Called by:
* Input:       i_chHandle - handle of the channel
* Output:      None             
* Return:      DMA_OK - Suspend success
*              DMA_ERROR_INVALID_HANDLE - i_chHandle is not invalid
*              DMA_ERROR_ARGUMENT - i_chHandle has not been requested 
* Others:      None
*******************************************************************************/
unsigned long SM_DMASuspend(dmaHandle_t i_chHandle);
/*******************************************************************************
* Function:    SM_DMAResume
* Description: Resume a DMA channel
* CallS:       hal_gdma_resume
* Called by:
* Input:       i_chHandle - handle of the channel
* Output:      None             
* Return:      DMA_OK - Suspend success
*              DMA_ERROR_INVALID_HANDLE - i_chHandle is not invalid
*              DMA_ERROR_ARGUMENT - i_chHandle has not been requested 
* Others:      None
*******************************************************************************/
unsigned long SM_DMAResume(dmaHandle_t i_chHandle);
/*******************************************************************************
* Function:    SM_DMARegisterCallback
* Description: Register a function to be called when interrupt of the channel occurs
* CallS:       
* Called by:
* Input:       i_chHandle - handle of the channel
*              i_func - pointer to the function
* Output:      None             
* Return:      DMA_OK - Register success
*              DMA_ERROR_INVALID_HANDLE - i_chHandle is not invalid
*              DMA_ERROR_ARGUMENT - i_chHandle has not been requested
*              DMA_ERROR_NULL_POINTER - i_func is a NULL pointer
* Others:      None
*******************************************************************************/
unsigned long SM_DMARegisterCallback(dmaHandle_t i_chHandle, dmaCallbackFunction_t i_func);

#endif

