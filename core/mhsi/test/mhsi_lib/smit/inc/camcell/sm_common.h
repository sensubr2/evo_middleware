/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File	:	sm_common.h
//	Purpose	:	SMCAM Common Type/Declare
//	History :
//				2004-09-09 created by pmy
//				2007-08-24 added by yang xiaoming.
//
---------------------------------------------------------------------------*/


#ifndef __SM_COMMON_H
#define __SM_COMMON_H

#ifdef __cplusplus
extern "C"{
#endif

enum ioSwitch {
    SM_ENABLE,
    SM_DISABLE,
};

//+++_s20121219,Jollen
#define LOCK_ADES_B()       lock_ades_b()
#define UNLOCK_ADES_B()     unlock_ades_b()

void lock_ades_b(void);
void unlock_ades_b(void);
//+++_e20121219


#define LOCK_KL(id)         lock_kl(id)
#define UNLOCK_KL(id)       unlock_kl(id)
void lock_kl(unsigned char i_index);
void unlock_kl(unsigned char i_index);

//+++_s20120810,Jollen, move from common_inner.h
typedef unsigned long (*SM_PlatformFlashRead)(unsigned char* i_pbData, unsigned long i_dwDataLen, unsigned long i_dwPosition);
typedef unsigned long (*SM_PlatformFlashWrite)(unsigned char* i_pbData, unsigned long i_dwDataLen, unsigned long i_dwPositon);

extern SM_PlatformFlashRead g_FuncFlashRead;
extern SM_PlatformFlashWrite g_FuncFlashWrite;
extern unsigned long g_dwFlashBaseAddr;
extern unsigned long 	g_platform_capability;
//+++_e20120810

#define SM_GET_MAJOR(fullversion)  (((fullversion) & 0xFF000000) >> 24)
#define SM_GET_MINOR(fullversion)  (((fullversion) & 0xFF0000) >> 16)
#define SM_GET_EXTEND(fullversion) (((fullversion) & 0xFF00) >> 8)
#define SM_COMBINE_VERSION(major,minor,extend) (((major) & 0xFF) << 24 \
								   				| ((minor) & 0xFF) << 16 \
								   				| ((extend) & 0xFF) << 8)

#ifndef OK
#define OK	0
#endif

enum
{
	PLATFORM_CAPABILITY_CP_DES_RESCRAMBLE	= 0x0001,
	PLATFORM_CAPABILITY_CP_AES_RESCRAMBLE	= 0x0002,

	PLATFORM_CAPABILITY_SUPPORT_CIPLUS		= 0x2000,
	PLATFORM_CAPABILITY_CP_KEY_DISTURB		= 0x4000,
	PLATFORM_CAPABILITY_CP_DES_DESCRAMBLE	= 0x8000,

	PLATFORM_CAPABILITY_CP_TEST_ILLEGAL_EVEN_CC_KEY			= 0x10000000,
	PLATFORM_CAPABILITY_CP_TEST_ILLEGAL_FLIP_DESD_KEY		= 0x20000000,
	PLATFORM_CAPABILITY_CP_TEST_ILLEGAL_FLIP_DISTURB_KEY	= 0x40000000,
};

#define PINMAP_TYPE_MASK  		0x7FFF
#define PINMAP_TYPE_1 			1		//hw1.2.1, hw1.2.2, hw1.2.5
#define PINMAP_TYPE_2 			2		//reserved
#define PINMAP_TYPE_3 			3		//hw2.2.1
#define PINMAP_TYPE_4 			4		//hw2.3.0
#define	PINMAP_TYPE_5 			5		//hw3.2.1, hw3.3.3
#define PINMAP_TYPE_6 			6		//reserved
#define PINMAP_TYPE_7 			7		//hw4.0.2, hw4.0.3
#define PINMAP_TYPE_8 			8		//hw4.1.0, hw4.1.1
#define PINMAP_TYPE_9 			9		//Dongle 1.0.x
#define PINMAP_TYPE_10 			10		//hw4.2.0, hw4.2.1

enum
{
	ECI_CRYPTO_DATA_INPUT_MODE_MORMAL		= 0,
	ECI_CRYPTO_DATA_INPUT_MODE_REVERSE		= 1,
};

typedef enum
{
	CAMCELL_OPT_ID_PLATFORM_CAPABILITY,
	CAMCELL_OPT_ID_PINMAP_TYPE,
	CAMCELL_OTP_ID_ECI_CRYPTO_DATA_INPUT_MODE,
	CAMCELL_OPT_ID_FUNC_FLASH_READ,				// value1 - flash read function, value2 - reserve
	CAMCELL_OPT_ID_FUNC_FLASH_WRITE,			// value1 - flash write function, value2 - reserve
	CAMCELL_OPT_ID_SCARD_ROBUSTNESS,			// scard 读写时暂停flash擦写
}CAMCellOption_t;

typedef struct fuse_data_s
{
    unsigned char rev1[8];
    unsigned long m_bl_ver;   //BLDB and MSDB Version (may be called update times)
    unsigned char rev2[4];
}fuse_data_t;

void SM_GetCAMCellVersion(unsigned char* o_version);
unsigned long SM_CAMCellGetOption(CAMCellOption_t  i_optId,
									unsigned long* o_value1,
									unsigned long* o_value2);
unsigned long SM_CAMCellSetOption(CAMCellOption_t  i_optId,
								 	unsigned long   i_value1,
									unsigned long   i_value2);

unsigned long SM_CAMCellInit(unsigned long i_value1, unsigned long i_value2);

enum
{
	MEMORY_HANDLE_FIFO_IN,//源地址递增
	MEMORY_HANDLE_FIFO_OUT,	//目标地址递增
	MEMORY_HANDLE_STD_COPY,//源地址和目标递增都递增
};

void SM_SystemReset(void);
void SM_SystemIntDisable(void);

void SM_MemHandle(int i_handle_type, void *i_to, const  void *i_from, unsigned long i_count);

//+++_s 20120907 added by YuDianXian
unsigned long SM_AppVerGet(void);

/*******************************************************************************
*Function:      SM_BlVerOffsetGet
*Description:   get Bootloader software version address offset
*Input:         none
*Output:        none
*Return:        Bootloader software version address offset in flash
* Notice:       none.
*******************************************************************************/
unsigned long SM_BlVerOffsetGet(void);

/*******************************************************************************
*Function:      SM_BlVerConvert
*Description:   convert Bootloader software version from unsigned int to string
*Input:         i_bl_ver - Bootloader software version in unsigned integer format
                o_bl_ver - Bootloader software version string buffer
                i_size   - Bootloader software version string buffer size in byte
*Output:        none
*Return:        OK     - convert success  
                others - convert failed
* Notice:       none.
*******************************************************************************/
unsigned long SM_BlVerConvert(unsigned long i_bl_ver, char *o_bl_ver, int i_size);
//+++_e 20120907

/*******************************************************************************
*Function:      SM_CweStatusGet
*Description:   get CWE status
*Input:         none
*Output:        *o_status - CWE status
*Return:
*              OK  - CWE status valid
               !OK - CWE status invalid
* Notice:      none.
*******************************************************************************/
unsigned long SM_CweStatusGet(unsigned char *o_status);

/*******************************************************************************
*Function:      SM_CweEnable
*Description:   set CWE enable
*Input:         none
*Output:        none
*Return:
*              OK  - CWE enable succeed
               !OK - CWE enable failed
* Notice:      none.
*******************************************************************************/
unsigned long SM_CweEnable(void);

/*******************************************************************************
*Function:      SM_FuseDataGet
*Description:   get fuse data
*Input:         none
*Output:        *o_fuse_data - fuse data
*Return:
*              OK     - fuse region data valid
               others - fuse region data invalid
* Notice:      none.
*******************************************************************************/
unsigned long SM_FuseDataGet(fuse_data_t *o_fuse_data);

/*******************************************************************************
*Function:      SM_BlVerSet
*Description:   set bootloader version number
*Input:         i_bl_ver - bootloader version number
*Output:        None
*Return:
*              OK     - set bootloader version succeed
               ohters - set bootloader version failed
* Notice:      none.
*******************************************************************************/
unsigned long SM_BlVerSet(unsigned long i_bl_ver);

//+++_s 20121129 added by ChenQi
/*******************************************************************************
*Function:      SM_VseFuncCall
*Description:   VSE SRPC Call
*Input:         i_Command - command sent to VSE
				i_pBufferSize - valid data length in exchange buffer
*Output:        None
*Return:        
				OK  - VSE SRPC call succeed
                HAL_VSE_ERROR_NULL_POINTER - i_pBufferSize is a NULL pointer
                HAL_VSE_ERROR_CALL_FAILED - VSE SPRC call failed
* Notice:       none.
*******************************************************************************/
unsigned long SM_VseFuncCall(unsigned long i_Command, unsigned long *i_pBufferSize);
//+++_e 20121129

//+++_s 20130131 added by JimZhang
/*******************************************************************************
*Function:      SM_GetCAMRstCnt
*Description:   Get CAM RST counter
*Input:         None
*Output:        None
*Return:        Count of CAM reset times
* Notice:       none.
*******************************************************************************/
unsigned long SM_GetCAMRstCnt(void);
//+++_e 20130131

//+++_s20130411,Jollen,add for standby OTP after read access.
unsigned long SM_OTPRead(unsigned long i_addr, unsigned long i_size, unsigned char *o_buf);
unsigned char SM_OTPReadByte(unsigned long i_addr);
//+++_e20130411

//+++_s20131122,Jollen,add for GPIO operation
enum gpio {
    GPIO_A0, GPIO_A1, GPIO_A2, GPIO_A3, GPIO_A4, GPIO_A5, GPIO_A6, GPIO_A7,
    GPIO_A8, GPIO_A9, GPIO_A10,GPIO_A11,GPIO_A12,GPIO_A13,GPIO_A14,GPIO_A15,
    GPIO_A16,GPIO_A17,GPIO_A18,GPIO_A19,GPIO_A20,GPIO_A21,GPIO_A22,GPIO_A23,
    GPIO_A24,GPIO_A25,GPIO_A26,GPIO_A27,GPIO_A28,GPIO_A29,GPIO_A30,GPIO_A31,

    GPIO_B0, GPIO_B1, GPIO_B2, GPIO_B3, GPIO_B4, GPIO_B5, GPIO_B6, GPIO_B7,
    GPIO_B8, GPIO_B9, GPIO_B10,GPIO_B11,GPIO_B12,GPIO_B13,GPIO_B14,GPIO_B15,
    GPIO_B16,GPIO_B17,GPIO_B18,GPIO_B19,GPIO_B20,GPIO_B21,GPIO_B22,GPIO_B23,
    GPIO_B24,GPIO_B25,GPIO_B26,GPIO_B27,GPIO_B28,GPIO_B29,GPIO_B30,GPIO_B31,
};

enum gpioLevel {
    GPIO_LOW,
    GPIO_HIGH,
};

unsigned long SM_GPIOInit(enum gpio i_gpio);
void SM_GPIOLevelSet(enum gpio i_gpio, enum gpioLevel i_level);
unsigned long SM_GPIOLevelGet(enum gpio i_gpio);
//+++_e20131122

#ifdef __cplusplus
}
#endif

#endif // __SM_COMMON_H
