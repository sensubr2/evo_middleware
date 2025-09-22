
#include <stdio.h>
#include <assert.h>
#include <stdarg.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"

#ifdef _WIN32
#include <windows.h>
#endif

XDEBUG_DEFINE_FILE(__FILE__, LLT);

typedef  unsigned char        NDS_BYTE;
typedef  unsigned char        NDS_UBYTE;
typedef  unsigned short       NDS_USHORT;
typedef  unsigned long        NDS_ULONG;

typedef  NDS_USHORT           NDS_STATUS;        /* Added RAQUEL */
typedef  unsigned char        NDS_BOOLEAN;       /* Added RAQUEL */
typedef  NDS_BOOLEAN          NBOOL;

#define STATUS_OK             0
#define STATUS_FAIL           1

#define NDS_TRUE              1
#define NDS_FALSE             0

#define NVRAM_AREA_SIZE_MAX   1048576
#define DRM_NVRAM_AREA_TYPE   8

static unsigned short s_drm_area_access_handle = 0;
static unsigned short s_next_area_access_handle = 1;
static int s_nvram_area_size;
static unsigned long s_write_cnt = 0;
static unsigned long s_read_cnt = 0;

static FILE *pfile;

NDS_STATUS X_InitNvramArea (int nvram_area_size, NDS_USHORT nvram_area_type, NDS_USHORT *nvram_area_access_handle);
NDS_STATUS X_CloseNvramArea(NDS_USHORT nvram_area_access_handle);
NDS_STATUS X_WriteNvramData(NDS_USHORT nvram_area_access_handle, int location, int length, NDS_BYTE *data);
NDS_STATUS X_ReadNvramData(NDS_USHORT nvram_area_access_handle, int location, int length, NDS_BYTE *data);
void TEST_CleanNvram(void);

static void PrintDebug(char *format, ...);

void TEST_CleanNvram(void)
{
	XDEBUG_DEFINE_FUNC(TEST_CleanNvram);
	int result;
	size_t bytes_written;
	int i;
	unsigned char byte_to_write;
	/* Truncate to zero length or create file for writing */
	XDEBUG_MILESTONE_0(0u, "TEST_CleanNvram: Truncate NVRAM file to zero length or create file for writing");
	pfile = fopen ("/NDS/bin/nvram_mock.txt","w+b");
	assert (pfile != NULL);
	/* Write default memory value to all bytes of the NVRAM area */
	result = fseek (pfile, 0, SEEK_SET);
	assert (result == 0);
	byte_to_write = 0xFFU;
	for (i = 0; i < NVRAM_AREA_SIZE_MAX; ++i)
	{
		bytes_written = fwrite (&byte_to_write, 1U, 1U, pfile);
		assert (bytes_written == 1U);
	}
	result = fclose (pfile);
	assert (result == 0);
}

NDS_STATUS X_InitNvramArea (int nvram_area_size, NDS_USHORT nvram_area_type, NDS_USHORT *nvram_area_access_handle)
{
	XDEBUG_DEFINE_FUNC(X_InitNvramArea);
	int result;
	size_t bytes_written;
	int i;
	unsigned char byte_to_write;

	if (nvram_area_type == DRM_NVRAM_AREA_TYPE)
	{
		assert (nvram_area_size <= NVRAM_AREA_SIZE_MAX);
		pfile = fopen ("/NDS/bin/nvram_mock.txt","r+b");
		if (pfile == NULL)
		{
			XDEBUG_MILESTONE_0(0u, "Create file for writing");
			pfile = fopen ("/NDS/bin/nvram_mock.txt","w+b");
			assert (pfile != NULL);
			/* Write default memory value to all bytes of the NVRAM area */
			result = fseek (pfile, 0, SEEK_SET);
			assert (result == 0);
			byte_to_write = 0xFFU;
			for (i = 0; i < nvram_area_size; ++i)
			{
				bytes_written = fwrite (&byte_to_write, 1U, 1U, pfile);
				assert (bytes_written == 1U);
			}
		}
		assert (pfile != NULL);
		result = fseek (pfile, 0, SEEK_SET);
		assert (result == 0);

		s_nvram_area_size = nvram_area_size;
		s_write_cnt = 0;
		s_read_cnt = 0;
		*nvram_area_access_handle = s_next_area_access_handle++;
		s_drm_area_access_handle = *nvram_area_access_handle;
		PrintDebug("X_InitNvramArea nvram_area_access_handle after init %u", *nvram_area_access_handle);
	}
	else
	{
		*nvram_area_access_handle = s_next_area_access_handle++;
	}
	
	return STATUS_OK;
}

NDS_STATUS X_CloseNvramArea (NDS_USHORT nvram_area_access_handle)
{
	if (nvram_area_access_handle == s_drm_area_access_handle)
	{
		int result;
		
		PrintDebug(" X_CloseNvramArea: read-cnt=%lu, write-cnt=%lu", s_read_cnt, s_write_cnt);
		
		result = fflush (pfile);
		assert (result == 0);
		result = fclose (pfile);
		assert (result == 0);
	}

	return STATUS_OK;
}

NDS_STATUS X_WriteNvramData(NDS_USHORT nvram_area_access_handle, int location, int length, NDS_BYTE *data)
{
	if (nvram_area_access_handle == s_drm_area_access_handle)
	{
		int result;
		size_t bytes_written;
		size_t bytes_to_write = (size_t)length;
		
		PrintDebug("X_WriteNvramData: loc=%#d, len=%#d", location, length);
		
		assert (location >= 0);
		assert (length > 0);
		assert (location + length <= s_nvram_area_size);
		result = fseek (pfile, location, SEEK_SET);
		assert (result == 0);
		bytes_written = fwrite (data, 1U, bytes_to_write, pfile);
		result = fflush (pfile);
		assert (result == 0);
		s_write_cnt++;
		return (bytes_written == bytes_to_write) ? STATUS_OK : STATUS_FAIL;
	}
	
	return STATUS_OK;
}

NDS_STATUS X_ReadNvramData(NDS_USHORT nvram_area_access_handle, int location, int length, NDS_BYTE *data)
{
	if (nvram_area_access_handle == s_drm_area_access_handle)
	{
		int result;
		size_t bytes_read;
		size_t bytes_to_read = (size_t)length;
		
		PrintDebug("X_ReadNvramData: loc=%#d, len=%#d", location, length);

		assert (nvram_area_access_handle == s_drm_area_access_handle);
		assert (location >= 0);
		assert (length > 0);
		assert (location + length <= s_nvram_area_size);
		result = fseek (pfile, location, SEEK_SET);
		assert (result == 0);
		bytes_read = fread (data, 1U, bytes_to_read, pfile);
		s_read_cnt++;
		
		return (bytes_read == bytes_to_read) ? STATUS_OK : STATUS_FAIL;
	}

	return STATUS_OK;
}


static void PrintDebug(char *format, ...)
{
	XDEBUG_DEFINE_FUNC(PrintDebug);
	int len, index1 = 0;
	char dest[1024];

	va_list l;
	va_start(l, format);
#ifdef _WIN32
	len = _vsnprintf(&dest[index1], sizeof(dest)-index1-2, format, l) + 1;   //one for the \n and one for NULL
#else
	len = vsnprintf(&dest[index1], sizeof(dest)-index1-2, format, l) + 1;   //one for the \n and one for NULL
#endif
	if (strstr(dest,"\n") == NULL)
	{
		sprintf (dest, "%s\n", dest);
		len++;
	}
	XDEBUG_MILESTONE_1(0u,"%s",dest);
#ifdef _WIN32
	OutputDebugString(dest);
#endif   
	va_end(l);
}
