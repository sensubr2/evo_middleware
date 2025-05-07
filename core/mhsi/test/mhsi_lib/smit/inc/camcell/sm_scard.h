/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File	:	sm_scard.h
//	Purpose	:	smart card driver
//	History	:
//
---------------------------------------------------------------------------*/

#ifndef __SM_SCARD_H
#define __SM_SCARD_H

#ifdef __cplusplus
extern "C"{
#endif

#define SCARD_ERROR_BASE  0x00100000

enum
{
	SCARD_ERROR_ARGUMENT = SCARD_ERROR_BASE,
	SCARD_ERROR_OVERFLOW,
	SCARD_ERROR_UNDERFLOW,
	SCARD_ERROR_NO_RESOURCES,
	SCARD_ERROR_OPERATION_NOT_ALLOWED,
	SCARD_ERROR_FPGACONFIG_NOT_SUCC,
};

enum
{
	SCARD_USAGE_SC,            // use as smart card
	SCARD_USAGE_UART,          // use as uart
};

enum
{
	BIG_SC,				      // Select Big Scard
	SMALL_SC,			      // Select Small Scard
};

typedef enum
{
   SCARD_NOT_INSERTED = 0,    // Not inserted
   SCARD_INSERTED     = 1,    // Inserted but ATR not received
   SCARD_ON           = 3     // Inserted and ATR received
} scardState_t;

typedef enum
{
   SCARD_INSERTION,           // Callback due to smart card insertion
   SCARD_EXTRACTION,          // Callback due to smart card extraction
   SCARD_ERROR,               // Callback due to smart card error
} scardCallbackReason_t;

typedef enum
{
	SCARD_OPT_PARITY,				   //parity
	SCARD_OPT_STOPBIT,				   //stop bit
	SCARD_OPT_SMALLSC_SLOT_STATE,	   //only for sm1658。small SC Slot state, '1' exist
	SCARD_OPT_SELECT,				   //only for sm1658。select big scard / small scard

	SCARD_OPT_USAGE = 0x10,            //only for sm1658。设置接口电路的使用类型

	SCARD_OPT_AUTO_ADF = 0xD0,         //自动数据格式采集, value1 取值："0" 禁用, 其他值：启用。
	SCARD_OPT_AUTO_ABR = 0xD1,         //自动波特率检测, value1 取值："0" 禁用, 其他值：启用。

	SCARD_OPT_UARTIO = 0xE0,           //only for sm1658。hardware use UART.IO instead of SCARD.IO
	SCARD_OPT_IRDETOT14 = 0xE1,        //only for sm1658。use IRDETO-T14 protocol
	SCARD_OPT_SDT = 0xE2,              //only for sm1658。为1使用SCARD模块的DT中断，否则就是使用INT0中断
	SCARD_OPT_SCCLOCK = 0xE3,          //设置SCARD为固定时钟频率
	SCARD_OPT_GUARDTIME = 0xE4,        //发送每个BYTE之间的GUARDTIME, 单位为 ETU。
	SCARD_OPT_ERRRPTTX = 0xE5,         //only for sm1658。是否启用出错重发机制，需要外部MCU的支持
	SCARD_OPT_CLASS = 0xE6,            //AB CLASS，use the i_value1, don't care the i_value2(special for NDS)
	SCARD_OPT_PSEOFF = 0xE7,           //only for sm1658。ISO7816在SCARD拔出以后关闭PSE,但将不能看到调试信息
	SCARD_OPT_TRYBCLSFIRST = 0xE8,     //为1时，先尝试B类卡后尝试A类卡
	SCARD_OPT_USEFIQ = 0xE9,           //only for sm1658。为1时使用FIQ作为GARTTIME定时器
	SCARD_OPT_EXTRAGUARDTIME = 0xEA,   //only for flow control
	SCARD_OPT_ENFLOWCONTROL = 0xEB,    //enable flow control

	SCARD_OPT_CPUCLOCK = 0xF0,         //设置CPU时钟频率，用于计算SCARD波特率
	SCARD_OPT_IOREVERT = 0xF1,         //only for sm1658。IO反相，在小卡平台
	SCARD_OPT_ATRBWT = 0xF2,           //ATR BWT, ms
	SCARD_OPT_ATRCWT = 0xF3,           //ATR CWT, ms
//	SCARD_OPT_SUPPORT_TDA = 0xF4,  //support tda chip
    SCARD_OPT_OPENSTATE = 0xF5,        //Set the state of card has been opened. Set 1 is opened OK and set 0 is FAIL.
    SCARD_OPT_IOLOW = 0xF6,            //用于无8024芯片环境，下电后将IO拉低防止电压倒灌vcc损坏卡
}scardOption_t;

enum
{
	SCARD_OPT_OP_EVEN,		//even parity
	SCARD_OPT_OP_ODD,		//odd parity
	SCARD_OPT_OP_ZERO,		//parity is 0
	SCARD_OPT_OP_ONE,		//parity is 1
	SCARD_OPT_OP_OFF,		//no parity
	SCARD_OPT_OP_AUTO       //only for sm1658。auto select accordding to iso 7816-3
};

enum
{
	SCARD_OPT_STP_2BIT,	     // 2 stop bit
	SCARD_OPT_STP_1BIT,	     // 1 stop bit
};

enum
{
	SC_CLASS_B = 0x01,  //3v
	SC_CLASS_A = 0x02,  //5v
};

typedef void (*scardCallbackFunction_t)(const scardCallbackReason_t  i_why);


/*******************************************************************************
 * Description
 *    Set options for selected SmartCard interface
 *
 * Parameters                  Description
 *    i_optId				   option id
 *    i_value1			   	   option value 1
 *    i_value2			   	   option value 2
 *
 * Returns
 *    SCARD_ERROR_ARGUMENT     one or more argument are invalid
 *    OK
 *
 * Notes
 *
 ******************************************************************************/
unsigned long SM_ScardSetOptions(scardOption_t		i_optId,
							     unsigned long 		i_value1,
							     unsigned long 		i_value2);


/*******************************************************************************
 * Description
 *    Get options for selected SmartCard interface
 *
 * Parameters                  Description
 *    i_optId				   option id
 *    o_value1			   	   option value 1
 *    o_value2			   	   option value 2
 *
 * Returns
 *    SCARD_ERROR_ARGUMENT     one or more argument are invalid
 *    OK
 *
 * Notes
 *
 ******************************************************************************/
unsigned long SM_ScardGetOptions(scardOption_t		i_optId,
							     unsigned long* 	o_value1,
							     unsigned long* 	o_value2);


/*******************************************************************************
 * Description
 *    Initialices module internal structures for selected SmartCard interface
 *
 * Parameters                  Description
  *
 * Returns
 *    SCARD_ERROR_NO_RESOURCES	not enough hardware resources to perform operation
 *    OK
 *
 * Notes
 *    This function sets some interrupt handlers that should not be overwritten
 *
 ******************************************************************************/
unsigned long SM_ScardInit(void);


/*******************************************************************************
 * Description
 *    Returns Smart Card state
 *
 * Parameters                  Description
 *    o_state                  SmartCard state
 *
 * Returns
 *    SCARD_ERROR_ARGUMENT    one or more argument are invalid
 *    OK
 *
 * Notes
 *
 ******************************************************************************/
unsigned long SM_ScardStateGet(scardState_t* o_state);


/*******************************************************************************
 * Description
 *    Sends reset to smart card and waits till Answer To Reset arrives
 *
 * Parameters                  Description
 *    o_ATR					   a pointer to a buffer where received
 *                             ATR will be placed.
 *	  io_ATRLen				   [IN]the maximum length of ATR buf
 *							   [OUT]received ATR length
 *    i_multiplier             CLK / BAUD relationship
 *
 * Returns
 *    SCARD_ERROR_ARGUMENT    one or more argument are invalid
 *    SCARD_ERROR_OVERFLOW    received ATR length was greater than max
 *    SCARD_ERROR_UNDERFLOW   no ATR received or ATR error flag detected
 *    OK
 *
 * Notes
 *
 ******************************************************************************/
unsigned long SM_ScardOpen(unsigned char*	o_ATR,
						   unsigned long*	io_ATRLen,
						   unsigned long 	i_multiplier);


/*******************************************************************************
 * Description
 *    Sets a new baud rate for a smart card
 *
 * Parameters                  Description
  *    i_baudRate               New baud rate (see values in manual Anex 1)
 *
 * Returns
 *    OK
 *    SCARD_ERROR_OPERATION_NOT_ALLOWED
 *
 * Notes
 *
 ******************************************************************************/
unsigned long SM_ScardBaudRateSet(unsigned long  i_baudRate);




/*******************************************************************************
 * Description
 *    Changes relationship between CLK and BAUD
 *
 * Parameters                  Description
  *     i_multiplier            New CLK / BAUD relationship
 *
 * Returns
 *    OK
 *    SCARD_ERROR_OPERATION_NOT_ALLOWED
 *
 * Notes
 *
 ******************************************************************************/
unsigned long SM_ScardMultiplierSet(unsigned long i_multiplier);


/*******************************************************************************
 * Description
 *    Receive characters from the smart card.
 *
 * Parameters           Description
 *    o_dataRead      	The data to be received from the smart card.
 *    io_len        	[IN] requested data size [OUT] received data size
 *	  i_bwt				block waiting time(BWT) for smart card.(refer to ISO7816)
 *    i_cwt				character waiting time(CWT) for smart card.(refer to ISO7816)
 *
 * Returns
 *    SCARD_ERROR_ARGUMENT    one or more argument are invalid
 *    SCARD_ERROR_UNDERFLOW   the expected read operation was not performed.
 *    OK
 *
 * Notes
 *    The characters can be received serially or interruptedly. And the
 *	  program should satisfy the wait time of smart card.(see the detail
 *	  of CWT and BWT in protocol 7816-3)
 *
 ******************************************************************************/
unsigned long SM_ScardDataRead(char*			o_dataRead,
							   unsigned int*	io_len,
							   unsigned int		i_bwt,
							   unsigned int		i_cwt);


/*******************************************************************************
 * Description
 *    Sends bytes to the smart card.
 *
 * Parameters                  Description
 *    i_toWrite                Bytes to be sent to the card
 *    i_len                    Number of bytes to be sent to the card
 *
 * Returns
 *    OK
  *    SCARD_ERROR_UNDERFLOW        - SmartCard extracted during write process
 *
 * Notes
 *
 ******************************************************************************/
unsigned long SM_ScardDataWrite(const char*		i_toWrite,
							    unsigned int 	i_len);


/*******************************************************************************
 * Description
 *    Sets a callback function for smart card extraction
 *
 * Parameters                  Description
 *    i_fun                    Callback function for smart card extraction
 *
 * Returns
 *    OK
  *
 * Notes
 *    i_fun may be 0 if you want extraction to be software disabled
 *
 ******************************************************************************/
unsigned long SM_ScardCallbackExtractSet(scardCallbackFunction_t  i_fun);


/*******************************************************************************
 * Description
 *    Sets a callback function for smart card insertion
 *
 * Parameters                  Description
 *    i_fun                    Callback function for smart card insertion
 *
 * Returns
 *    OK
  *
 * Notes
 *    i_fun may be 0 if you want insertion to be software disabled
 *
 ******************************************************************************/
unsigned long SM_ScardCallbackInsertSet(scardCallbackFunction_t  i_fun);

unsigned long SM_ScardCallbackErrorSet(scardCallbackFunction_t i_fun);

unsigned long SM_ScardPowerOn(void);

unsigned long SM_ScardClose(void);

//+++_s20131209, JimZhang, 使用8024芯片的下电时序
unsigned long SM_ScardClose8024(void);
//+++_e20131209

unsigned long SM_ScardReset(unsigned char*  io_pbATR,unsigned long*  io_pdwATRLength);

//+++_s20120906,Jollen
unsigned long SM_ScardSetIoPin(unsigned char i_pin);
unsigned long SM_ScardGetIoPin(unsigned char *o_pin);
unsigned long SM_ScardSetRxParityErrTh(unsigned long i_th);
unsigned long SM_ScardSetTxParityErrTh(unsigned long i_th);
//+++_e20120906

#ifdef __cplusplus
}
#endif

#endif // __SM_SCARD_H


