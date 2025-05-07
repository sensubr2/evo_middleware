
/* ANSI includes */
#include "types.h"
#include "system_common.h"
#include "zlib_util.h"
#include "api_ffs.h"
#include "apitype.h"
#include "zlib.h"

int ZLibUncompressFile ( uint8_t  *compFile,
                     uint8_t  *uncompFile )
{
	int status = Z_DATA_ERROR;
	FILE *fp;
	int size;
	char *compressBuf = NULL, *uncompressBuf = NULL;
	ULONG uncompressLen = 4<<20;

	fp = fopen(compFile, "rb");
	if (fp == NULL)
	{
		printf("\n**********Unable to open fail[%s]",compFile);
		return Z_OK;
	}

	fseek (fp, 0, SEEK_END);
	size = ftell(fp);
	fseek (fp, 0, SEEK_SET);

	compressBuf = malloc(size);
	if (compressBuf != NULL)
	{
		printf("\n**********Malloc Success Size[%d]",size);
		fread(compressBuf,1,size,fp);
	}
	else
	{
		printf("\n**********Malloc Failed Size[%d]",size);
		return Z_DATA_ERROR;
	}

	uncompressBuf = malloc(4<<20);
	if (uncompressBuf != NULL)
	{
		status = uncompress(uncompressBuf, &uncompressLen, compressBuf, size);
		if(Z_OK != status)
		{
			free(compressBuf);
			free(uncompressBuf);
			fclose(fp);
			printf("\n**********Decompress Fail[%d]",status);
			return Z_DATA_ERROR;
		}
		else
		{
			printf("\n**********Decompress success[%d]",status);
		}
	}
	else
	{
		free(compressBuf);
		fclose(fp);
		printf("\n**********Malloc fail[%d]",(4<<20));
		return Z_DATA_ERROR;
	}

	free(compressBuf);
	fclose(fp);

	fp = fopen(uncompFile, "wb");
	if (fp == NULL)
	{
		printf("\n**********Unable to open fail[%s]",uncompFile);
		return Z_DATA_ERROR;
	}

	fwrite(uncompressBuf, 1, uncompressLen, fp);
	free(uncompressBuf);
	fclose(fp);

	return status;
}
