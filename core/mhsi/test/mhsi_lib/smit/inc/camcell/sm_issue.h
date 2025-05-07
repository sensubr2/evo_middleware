/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File	:	sm_issue.h
//	Purpose	:
//	History	:
//				2006-05-11 created by yyh
//
---------------------------------------------------------------------------*/
#ifndef __SM_ISSUE_H
#define __SM_ISSUE_H

#ifdef  __cplusplus
extern "C" {
#endif

#define ISSUE_ERROR_BASE 0x00600000
#define EXFUSE_LOCK_FLAG_BASE_ADDRESS 0x80005EF4uL

enum
{
  ISSUE_OK = 0,
  ISSUE_ERROR_ARGUMENT  = ISSUE_ERROR_BASE,
  ISSUE_ERROR_ARGUMENT_NULL_POINTER,
  ISSUE_ERROR_NOT_ISSUE,
  ISSUE_ERROR_NO_RESOURCES,
  ISSUE_ERROR_OPERATION_NOT_ALLOWED,
  ISSUE_ERROR_TIMEOUT,
  ISSUE_ERROR_OTHER
};

enum
{
	CW_MODE_FORBIDDEN = 0x00ul, // 0x00 禁止解扰
	CW_MODE_ENCRYPTED,          // 0x01 加密的CW模式
	CW_MODE_APPCONTROL,         // 0x02 APP可配的CW模式
	CW_MODE_CLEAR               // 0x03 透明CW模式
};

typedef enum
{
    ARCHITECTURE_AD = 0x01,
    ARCHITECTURE_PP = 0X02,
    ARCHITECTURE_BL_CNX = 0x04,
    ARCHITECTURE_BL_IRD = 0x08
}arch_t;

typedef struct data_block_info_s
{
    unsigned char ctrl[3];
    unsigned char rev;
    unsigned long src_addr;
    unsigned long dest_addr;
    unsigned long size;
    unsigned long ss_addr; //Signature Structure Base Address
}data_block_info_t;

typedef struct boot_block_info_s
{
    unsigned char     m_arch;
    union{
	    data_block_info_t   m_master;
	    data_block_info_t   m_bldb;
	}master;
    union{
	    data_block_info_t   m_slave;
	    data_block_info_t   m_pbldb;
	}slave;
    union{
	    data_block_info_t   m_data1;
	    data_block_info_t   m_msdb;
	}data1;
    union{
	    data_block_info_t   m_data2;
	    data_block_info_t   m_pmsdb;
	}data2;
    data_block_info_t   m_data3;
    data_block_info_t   m_data4;

}boot_block_info_t;

typedef struct boot_cfg_s
{
	boot_block_info_t   m_uboot;
	boot_block_info_t   m_bootloader;
}boot_cfg_t;

typedef enum {
    SM_OTP_BANK1 = 0ul,
    SM_OTP_BANK2,
    SM_OTP_BANK3,
    SM_OTP_BANK4,
}otpBank_t;

//Isssue模块初始化，返回值: 成功；其他值 有错误。
unsigned long SM_IssueInit(void);

//获得CW保护模式
unsigned char SM_GetCWProtectMode(void);

//以下API供用户使用
//说明：获得发行次数，返回值: 0xFF 未发行；0x01~0x10 数据有效；其他值 发行区数据有错。
unsigned char SM_GetIssuedTimes(void);

//获取芯片信息
unsigned long SM_GetCHIPInfo(unsigned char* o_mfrID, unsigned char* o_chipType, unsigned char* o_chipVersion);

//设置注册码，为保持与老版本CA兼容，通过此设置获得CA Code，新版本CA软件用SetCaCode替代。
unsigned long SM_SetRegCode(unsigned char *i_regcode);

//设置CA Code。
unsigned long SM_SetCaCode(unsigned char i_CaCode);

//o_Version输出字符串为硬件版本(如01.01.01)，1658需在CI初始化之后调用
unsigned long SM_GetHardwareVersion(unsigned char* o_Version);

//o_BatchNo输出字符串为生产批次（如06060601，表示06年6月6日第一批），1658需在CI初始化之后调用
unsigned long SM_GetBatchNo(unsigned char* o_BatchNo);

//o_SeriaNo输出字符串为CAM序列号（如0080001），1658需在CI初始化之后调用
unsigned long SM_GetSerialNo(unsigned char* o_SerialNo);

//获取Bootloader和uBoot的数据地址信息
unsigned char SM_GetBootInfo(boot_cfg_t* o_BootCFG);

//说明：函数返回IC中记录的最大支持解扰路数
unsigned char SM_GetMaxServiceNum(void);

unsigned long SM_GetChipID(unsigned long* o_chipID);
unsigned long SM_OTPWrite(unsigned long i_start, unsigned char *i_pData, unsigned int i_count);
unsigned long SM_OTPWriteCWMode(unsigned char cwMode);
unsigned long SM_OTPLock(otpBank_t i_bank);

unsigned long SM_GetFlashCommand(void *o_flash_command);
unsigned long SM_GetCiplusAuthDataBlockOffset(unsigned long *o_offset);
unsigned long SM_GetCiplusCredentialOffset(unsigned long *o_offset);
unsigned long SM_GetOTPCommonDataOffset(unsigned long *o_addr);
unsigned long SM_GetSOCBOffset(unsigned long *o_offset);
unsigned long SM_GetJtagSecureClass(unsigned long* o_JtagSecureClass);
unsigned long SM_GetChipID_64(unsigned long* o_chipID_64);

//+++_s 20121203 added by ChenQi
/*******************************************************************************
* Function:    SM_OtpWriteCustomerZone
* Description: Write a byte data to otp fuse region. 
*              The region is discontinuous at present.
*              This function treat the region as continuous one.
* CallS:       hal_otp_exfuse_map, hal_otp_fuse_write_byte
* Called by:
* Input:       i_offset - offset of the virtual continuous region
*              i_byte   - data to be wrote
*              i_mask   - mask of the data 
* Output:      None               
* Return:      OK - otp exfuse write success
*              ISSUE_ERROR_ARGUMENT - i_offset is out of range
*              ISSUE_ERROR_OTHER - call secure function to write data failed
* Others:      None
*******************************************************************************/
unsigned long SM_OtpWriteCustomerZone(unsigned char i_offset, unsigned char i_byte, unsigned char i_mask);

/*******************************************************************************
* Function:    SM_OtpReadCustomerZone
* Description: Read datas from otp fuse region. 
*              The region is discontinuous at present.
*              This function treat the region as continuous one.
* CallS:       hal_otp_exfuse_map
* Called by:
* Input:       i_offset - offset of the virtual continuous region
*              i_size   - size of the datas to read
* Output:      o_buf    - space to restore readed datas               
* Return:      OK - otp exfuse read success
*              ISSUE_ERROR_ARGUMENT_NULL_POINTER - o_buf is a NULL pointer
*              ISSUE_ERROR_ARGUMENT - i_offset is out of range
* Others:      None
*******************************************************************************/
unsigned long SM_OtpReadCustomerZone(unsigned char i_offset, unsigned char *o_buf, unsigned char i_size);
//+++_e 20121203

//+++_s 20130128 added by ChenQi
/*******************************************************************************
* Function:    SM_OtpQueryCustomerZoneLockState
* Description: Query if the byte pointed by the i_offset is locked or not.
*              The byte is in the range of 'Irdeto 96B' at present.
* CallS:       None
* Called by:
* Input:       i_offset - offset of the virtual continuous region
* Output:      None               
* Return:      0 - Not locked
*              1 - Locked
*              ISSUE_ERROR_ARGUMENT - i_offset is out of the 'Irdeto 96B' range
* Others:      None
*******************************************************************************/
unsigned long SM_OtpQueryCustomerZoneLockState(unsigned char i_offset);
//+++_e 20130128

#ifdef  __cplusplus
}
#endif

#endif //__SM_ISSUE_H
