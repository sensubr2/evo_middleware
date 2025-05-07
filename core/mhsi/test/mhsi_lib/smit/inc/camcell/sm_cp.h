/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2009-2019.
//
//	File	:	sm_cp.h
//	Purpose	:	write data to FPGA for DES encrypt module
//	History :
//				2009-01-06 created by chufa jiang.
//
---------------------------------------------------------------------------*/

#ifndef __SM_CP_H
#define __SM_CP_H

#ifndef __SM_VERSION_H
#include "sm_version.h"
#endif

#ifdef  __cplusplus
extern "C" {
#endif


#if SM_CHIP_TYPE == SM_CHIP_1659
typedef enum
{
	CP_KEY_SELECT_ODD  = 0x02,
	CP_KEY_SELECT_EVEN = 0x00
}CP_KEY_TYPE;
#elif ((SM_CHIP_TYPE == SM_CHIP_1660) || (SM_CHIP_TYPE == SM_CHIP_1670))
typedef enum
{
	CP_KEY_SELECT_ODD  = 0x01,
	CP_KEY_SELECT_EVEN = 0x00
}CP_KEY_TYPE;
#endif

#define CP_ENCRYPT_ARITH_NO		0
#define CP_ENCRYPT_ARITH_DES	1
#define CP_ENCRYPT_ARITH_AES	2

/****************************************************************************
//	函数名:		SM_CPTrace
//	描述:		打印CP模块寄存器映射表
//	调用:		无
//	被调用:		无
//	输入参数:	i_flag: 保留
//	输出参数:	无
//	返回值:		无
//	修改说明:
//	其他:
****************************************************************************/
unsigned long SM_CPTrace(unsigned long i_flag);


/****************************************************************************
//	函数名:		SM_CpInit
//	描述:		初始化CP 模块及其映射表
//	调用:		有
//	被调用:		有
//	输入参数:	无
//	输出参数:	无
//	返回值:		无
//	修改说明:
//	其他:
****************************************************************************/
void  SM_CpInit( void );


/****************************************************************************
//	函数名:		SM_CPPidAdd
//	描述:		向PID 寄存器 添加一个PID，但不使能
//	调用:		有
//	被调用:		有
//	输入参数:	i_pid: 添加PID 数据
//	输出参数:	无
//	返回值:		0: 添加成功；  0xFF:  溢出
//	修改说明:
//	其他:
****************************************************************************/
unsigned long SM_CPPidAdd( unsigned short i_pid );


/****************************************************************************
//	函数名:		SM_CPPidRemove
//	描述:			从PID 寄存器 移除指定的PID
//	调用:			有
//	被调用:		有
//	输入参数:	i_pid : 移除的PID
//	输出参数:	无
//	返回值:		0 :移除成功； 0xFF : PID不存在
//	修改说明:
//	其他:
****************************************************************************/
unsigned long SM_CPPidRemove( unsigned short i_pid );


/****************************************************************************
//	函数名:		SM_CPPidStart
//	描述:		使能指定的PID
//	调用:		有
//	被调用:		有
//	输入参数:	i_pid:  使能PID 值
//	输出参数:	无
//	返回值:		0 : 成功；0xFF: PID不存在
//	修改说明:
//	其他:
****************************************************************************/
unsigned long SM_CPPidStart(unsigned short i_pid);


/****************************************************************************
//	函数名:		SM_CPPidStop
//	描述:		停止一个正在使用的PID，但不从PID寄存器移除
//	调用:		有
//	被调用:		有
//	输入参数:	i_pid: 停止的PID值
//	输出参数:	无
//	返回值:		0: 成功； 0xFF: PID不存在
//	修改说明:
//	其他:
****************************************************************************/
unsigned long SM_CPPidStop(unsigned short i_pid);


/****************************************************************************
//	函数名:		SM_CPStartAll
//	描述:		使能PID 寄存器中所有PID
//	调用:		有
//	被调用:		有
//	输入参数:	无
//	输出参数:	无
//	返回值:		0: 完成
//	修改说明:
//	其他:
****************************************************************************/
unsigned long SM_CPStartAll( void );


/****************************************************************************
//	函数名:		SM_CPStopAll
//	描述:		停止PID寄存器中所有PID
//	调用:		有
//	被调用:		有
//	输入参数:	无
//	输出参数:	无
//	返回值:		0: 完成
//	修改说明:
//	其他:
****************************************************************************/
unsigned long SM_CPStopAll( void );


/****************************************************************************
//	函数名:		SM_CPDesKeySet
//	描述:		向DES KEY寄存器写加密密钥
//	调用:		有
//	被调用:		有
//	输入参数:	i_keytype: 0x01 Odd key 、0x02 Even key；
//				i_key: key地址；
//				i_keylength: key长度(64bits)
//	输出参数:	无
//	返回值:		0: 成功； 0xFF: 所选Key寄存器在正在被使用
//	修改说明:
//	其他:
****************************************************************************/
unsigned long SM_CPDesKeySet(CP_KEY_TYPE i_keytype, unsigned char* i_key, unsigned short i_keylength);

unsigned long SM_CPAesCIvSet(CP_KEY_TYPE i_keytype, unsigned char *i_civ, unsigned long i_len);

/****************************************************************************
//	函数名:		SM_CPAesKeySet
//	描述:		向AES KEY寄存器写加密密钥
//	调用:		有
//	被调用:		有
//	输入参数:	i_keytype: 0x02 Odd key 、0x00 Even key；
//				i_key: key地址；
//				i_civ: Key初始向量
//				i_keylength: key长度(128bits)
//	输出参数:	无
//	返回值:		0: 成功； 0xFF: 所选Key寄存器在正在被使用
//	修改说明:
//	其他:
****************************************************************************/
unsigned long SM_CPAesKeySet(CP_KEY_TYPE i_keytype, unsigned char* i_key, unsigned char* i_civ, unsigned short i_keylength);


/****************************************************************************
//	函数名:		SM_CPEncryptArithSelect
//	描述:		选择加扰算法 AES or DES
//	调用:		无
//	被调用:		有
//	输入参数:	i_arith: 0--No; 1--DES; 2--AES
//	输出参数:	无
//	返回值:		0: 成功；  0xFF: 选择加扰算法错误
//	修改说明:
//	其他:
****************************************************************************/
unsigned long SM_CPEncryptArithSelect(unsigned char i_arith);


/****************************************************************************
//	函数名:		SM_CPKeySelect
//	描述:		切换Key寄存器进行加密
//	调用:		有
//	被调用:		有
//	输入参数:	i_keytype: 0x02 Odd key; 0x00 Even key;
//	输出参数:	无
//	返回值:		0: 成功；  0xFF: 所选key寄存器正在被使用
//	修改说明:
//	其他:
****************************************************************************/
unsigned long SM_CPKeySelect(CP_KEY_TYPE i_keytype);

#ifdef  __cplusplus
}
#endif

#endif

