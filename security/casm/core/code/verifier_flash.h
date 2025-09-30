#ifndef _VERIFIER_FLASH_H_
#define _VERIFIER_FLASH_H_

#define MAX_NUM_OF_COMPONENTS          (6)
#define MAX_FILE_NAME_LENGTH           (100)
#define FLASH_AREA_TYPE_LEGTH          (10)
#define DIRECTORY_NAME                 "comp_1/"
#define FILE_BASE_OFFSET               (0)
#define MAX_BUFFER_SIZE                (2*1024)

#ifndef FLASH_FILE_BASE_PATH
#define FLASH_FILE_BASE_PATH           "/mnt/flash/"
#endif


/* Verifier Flash Area Type */
typedef enum
{
  CA_FLASH_AREA_TYPE         = 0,
  EMAIL_FLASH_AREA_TYPE      = 1,
  CHAINING_FLASH_AREA_TYPE   = 2,
  IVG_FLASH_AREA_TYPE        = 3,
  XTV_FLASH_AREA_TYPE        = 4,
  VGS_FLASH_AREA_TYPE        = 5,
  FLASH_AREA_TYPE_LAST       = 0xFF
} FLASH_COMPONENT_AREA_TYPE;


/* Interfaces to create, read, write files in flash file system */
STATUS Verifier_CreateFlashFile(NVRAM_AREA_TYPE nvram_area_type, ULONG size);
STATUS Verifier_WriteFlashFile(NVRAM_AREA_TYPE nvram_area_type, ULONG offset, ULONG length, UBYTE *write_buffer);
STATUS Verifier_ReadFlashFile(NVRAM_AREA_TYPE nvram_area_type, ULONG offset, ULONG length, UBYTE *read_buffer);
STATUS Verifier_CloseFlashFile(NVRAM_AREA_TYPE nvram_area_type);

#endif /* _VERIFIER_FLASH_H_ */