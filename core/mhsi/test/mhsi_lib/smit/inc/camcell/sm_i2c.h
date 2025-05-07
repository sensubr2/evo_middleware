/*******************************************************************************
* Copyright (C), 2003-2013, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    sm_i2c.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2013-11-14
* Description:  SM1670 I2CM module compatible driver APIs header file.
* History:
*               Jollen Wang   2013-11-14  v1.0 created
*******************************************************************************/

#ifndef __SM_I2C_H
#define __SM_I2C_H

#ifdef  __cplusplus
extern "C" {
#endif

/*******************************************************************************
* Function:     SM_I2CBusInit
* Description:  Initialize SM1670 I2C bus with target clock
* Input:        i_clkValue - I2C bus configure clock, unit in Hz.
*                            if i_clkValue is 0, use the default value 210kHz
* Output:       None.
* Return:       I2C_OK - if I2C bus initialize OK.
*               others - I2C bus initialize failed.
* Notice:       SM1670 I2C master support clock range: 13.3KHz ~ 3.375MHz,
*               default clock is 210KHz.
*               This API must be called earlier than any other SM_I2CXXX() APIs.
*******************************************************************************/
unsigned long SM_I2CBusInit(unsigned long i_clkValue);

/*******************************************************************************
* Function:     SM_I2CDeviceOpen
* Description:  Register an I2C device with its address, and get a device handler.
* Input:        i_devAddr - device address, 8bits
* Output:       o_devHandle - pointer to the device handler.
* Return:       I2C_OK - I2C device open OK.
*               ohters - I2C device open failed.
* Notice:       None.
*******************************************************************************/
unsigned long SM_I2CDeviceOpen(unsigned char i_devAddr, void **o_devHandle);

unsigned long SM_I2CDeviceReset(void *i_devHandle);

/*******************************************************************************
* Function:     SM_I2CDeviceRead
* Description:  Read bytes from target I2C device
* Input:        i_devHandle - target I2C device handler, which gets from SM_I2CDeviceOpen().
*               i_readAddr  - the read address of the target I2C device.
*               i_rxBuf     - pointer to the buffer that saving read data.
*               i_rxCnt     - count of the read bytes.
* Output:       None.
* Return:       I2C_OK - if read bytes OK.
*               others - if read bytes failed.
* Notice:       None.
*******************************************************************************/
unsigned long SM_I2CDeviceRead(void *i_devHandle, unsigned short i_readAddr, unsigned char *i_rxBuf, int i_rxCnt);

/*******************************************************************************
* Function:     SM_I2CDeviceWrite
* Description:  Write bytes to target I2C device
* Input:        i_devHandle - target I2C device handler, which gets from SM_I2CDeviceOpen().
*               i_writeAddr - the write address of the target I2C device.
*               i_txBuf     - pointer to the buffer that saving write data.
*               i_txCnt     - count of the write bytes.
* Output:       None.
* Return:       I2C_OK - if write bytes OK.
*               others - if write bytes failed.
* Notice:       None.
*******************************************************************************/
unsigned long SM_I2CDeviceWrite(void *i_devHandle, unsigned short i_writeAddr, unsigned char *i_txBuf, int i_txCnt);

/*******************************************************************************
* Function:     SM_I2CDeviceClose
* Description:  Close an I2C device and release it's data structure.
* Input:        i_devHandle - target I2C device handler, which gets from SM_I2CDeviceOpen().
* Output:       None.
* Return:       I2C_OK - if close target I2C device OK.
*               others - if i_devHandle is NULL.
* Notice:       None.
*******************************************************************************/
unsigned long SM_I2CDeviceClose(void *i_devHandle);

/*******************************************************************************
* Function:     SM_I2CDeviceAddressProbe
* Description:  Check the proper address is whether an I2C device or not.
* Input:        i_devAddr - 8bit target address.
* Output:       None.
* Return:       -I2C_ERR_BUS - if SM_I2CBusInit() is not called before.
*               I2C_OK       - if target address is an I2C device address.
*               others       - if target address is not an I2C device address.
* Notice:       None.
*******************************************************************************/
unsigned long SM_I2CDeviceAddressProbe(unsigned char i_devAddr);

#ifdef  __cplusplus
}
#endif

#endif // __SM_I2C_H

