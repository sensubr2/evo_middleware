#ifndef _DRM_FLASH_H_
#define _DRM_FLASH_H_

#define DRM_MAX_NUM_OF_COMPONENTS          (1)
#define DRM_MAX_FILE_NAME_LENGTH           (100)
#define DRM_FLASH_AREA_TYPE_LENGTH         (10)
#define DRM_DIRECTORY_NAME                 "comp_2/"
#define DRM_FILE_BASE_OFFSET               (0)
#define DRM_MAX_BUFFER_SIZE                (2*1024)

#ifndef FLASH_FILE_BASE_PATH
#define FLASH_FILE_BASE_PATH           "/mnt/flash/"
#endif

#define DRM_FLASH_OPEN          open
#define DRM_FLASH_CLOSE         close
#define DRM_FLASH_READ          read
#define DRM_FLASH_WRITE         write
#define DRM_FLASH_MKDIR         mkdir
#define DRM_FLASH_SEEK          lseek

/* FLash File Info */
typedef struct file_info
{
  ULONG file_size;
  LONG  file_descriptor;
} DRM_FILE_INFO;

#endif /* _DRM_FLASH_H_ */