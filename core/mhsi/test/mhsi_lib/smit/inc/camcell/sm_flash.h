/*---------------------------------------------------------------------------
//
//  Copyright(C) SMIT Corporation, 2000-2010.
//
//  File    :   sm_flash.h
//  Purpose :   flash driver
//  History :
//              2006-02-20 created by Pmy
//
---------------------------------------------------------------------------*/

#ifndef __SM_FLASH_H
#define __SM_FLASH_H

#define SPI_FLASH_START_ADDR                      0x02000000
#define EBI_FLASH_START_ADDR                      0x00000000

/*Serial Nor Flash Support Switch*/
#define FLASH_SUPPORT_SPANSION_S25FL128S          1
#define FLASH_SUPPORT_SPANSION_S25FL032P          1
#define FLASH_SUPPORT_SPANSION_S25FL064P          1
#define FLASH_SUPPORT_MXIC_MX25L12835F            1
#define FLASH_SUPPORT_MXIC_MX25L12855F            1
#define FLASH_SUPPORT_MXIC_MX25L6406F             1

#define FLASH_SUPPORT_NUMONYX_N25Q064             0
#define FLASH_SUPPORT_WINBOND_W25Q64FV            0
#define FLASH_SUPPORT_SST_25VF080B                0
#define FLASH_SUPPORT_GIGADEVICE_GD25Q32          0
#define FLASH_SUPPORT_EON_EN25Q128                1
#define FLASH_SUPPORT_EON_EN25QH128A              1

/*Parallel Nor Flash Support Switch*/
#define FLASH_SUPPORT_SST_39VF1601                0
#define FLASH_SUPPORT_SST_39VF3201                0
#define FLASH_SUPPORT_SPANSION_S29GL032N          0
#define FLASH_SUPPORT_SPANSION_S29GL064           0

#define FLASH_ERROR_BASE  0x00700000
enum
{
    FLASH_ERROR_OK,
    FLASH_ERROR_VOID_ARGUMENT = FLASH_ERROR_BASE,
    FLASH_ERROR_OUT_OF_RANGE,
    FLASH_ERROR_OVERFLOW,
    FLASH_ERROR_INIT,
    FLASH_ERROR_UNKOWN_TYPE,
    FLASH_ERROR_RW_FAIL,
    FLASH_ERROR_NOT_CFI,
    FLASH_ERROR_ALLOC_MEM,
    FLASH_ERROR_SUSPEND,
};
#define OK 0

enum
{
    FLASH_STATUS_NONE = 0,
    FLASH_STATUS_GET_ID,
    FLASH_STATUS_GET_CFI,
    FLASH_STATUS_ERASE,
    FLASH_STATUS_PROGRAM,
    FLASH_STATUS_WRITE,
};

enum
{
    FLASH_OPT_ID = 0x01,        // value1 -> Manual id, value2 -> device id
    FLASH_OPT_BASE_ADDR,
    FLASH_OPT_SIZE,             // value1 -> flash size, value2 -> reserve
    FLASH_OPT_CURR_SECTOR_SIZE,      // Current sector size
    FLASH_OPT_CURR_SECTOR_START_ADDR,  //current sector start addr
    FLASH_OPT_BUF_SIZE,
    FLASH_OPT_MAX_SECTOR_SIZE,
    FLASH_OPT_INVALID,
};

unsigned long SM_FlashInit(void);
unsigned long SM_FlashWrite(unsigned char* data,
                            unsigned long size,
                            unsigned long offset);
unsigned long SM_FlashRead(unsigned char* data,
                           unsigned long size,
                           unsigned long offset);
unsigned long SM_FlashGetOptions(unsigned long i_dwOptId,
                                 unsigned long *io_pdwValue1,
                                 unsigned long *io_pdwValue2);
unsigned long SM_FlashSetOptions(unsigned long i_dwOptId,
                                 unsigned long i_dwValue1,
                                 unsigned long i_dwValue2);
unsigned long SM_FlashErase(unsigned long i_dwStartAddr,
                            unsigned long i_dwSize);
unsigned long SM_FlashWriteNoErase(unsigned char *i_pbData,
                                   unsigned long i_dwDataLen,
                                   unsigned long i_dwPositon);

#endif //__SM_FLASH_H
