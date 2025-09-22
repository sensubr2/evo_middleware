#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xtvtypes.h"
#include "PCDESTest.h"
#include "des.h"


/***** High level secondary keys ***************/
static unsigned char	ReadSecondaryKey [SECONDARY_KEY_SIZE];
static unsigned char	WriteSecondaryKey[SECONDARY_KEY_SIZE];

/***** DES module Encryption/Decription keys ***/
static unsigned char	DESEncryptKey[DES_KEY_SIZE];
static unsigned char	DESDecryptKey[DES_KEY_SIZE];

/***** Final key table for read/write **********/
static unsigned char	write_keys_table[KEY_TABLE_SIZE];
static unsigned char	read_keys_table [KEY_TABLE_SIZE];

static XBOOL			DESIsInitialized = XFALSE;
static XBOOL			DESIsRKeySet	 = XFALSE;
static XBOOL			DESIsWKeySet	 = XFALSE;
static XULONG			FlushBlockSize   = 0;

static unsigned char	*flush_block;
static unsigned long	flush_block_i;	
static unsigned char	*buffered;
static unsigned long	buffered_len;	

extern "C"
{
XBOOL SecondaryToDES(unsigned char *SecondaryKey, unsigned char *DESKey);

/******************************************************************************************/
/*
/* Exported functions
/*
/******************************************************************************************/

/*****************************************************************************************/
XSTATUS DES_Init(unsigned long EncryptBlockSize)
{
	printf("DESDLL ::>> Starting DES_Init...\n");

	if(DESIsInitialized == XTRUE)
	{
		printf("DESDLL ::>> DES dll is already initialized!!!\n");
		return X_ERROR;
	}

	if(EncryptBlockSize < MIN_BLOCK_SIZE)
	{
		printf("DESDLL ::>> Unvalid encryption block size was set!!!\n");
		return X_ERROR;
	}
	FlushBlockSize = EncryptBlockSize;
	
	flush_block = (unsigned char*)malloc(FlushBlockSize*2);
	if(flush_block == NULL)
	{
		printf("DESDLL ::>> Allocation failed for blush_block[]!!!\n");
		return X_ERROR;
	}
	
	buffered = (unsigned char*)malloc(FlushBlockSize);
	if(buffered == NULL)
	{
		printf("DESDLL ::>> Allocation failed for buffered[]!!!\n");
		return X_ERROR;
	}

	printf("DESDLL ::>> Encryption block size is set to %d Bytes.\n", FlushBlockSize);	

	DESIsInitialized = XTRUE;
	printf("DESDLL ::>> DES_Init finished.\n\n\n");

	return X_OK;
}

/******************************************************************************************/
XSTATUS DES_Parser(message item)
{		
	if(DESIsInitialized == XFALSE)
	{
		printf("DESDLL ::>> The DES dll is NOT initialized, Client must call DES_Init()!!!\n");
		return X_ERROR;
	}		
		
	switch(item.add1)
	{
		case DES_ACTIVATE_MESSAGE:
		  	memcpy((void*)&ReadSecondaryKey[0],  (void*)item.data, 4);
		  	memcpy((void*)&WriteSecondaryKey[0], (void*)item.data, 4);
			break;

		case SET_READ_KEY_MESSAGE :
		  	memcpy((void*)&ReadSecondaryKey[4], (void*)item.data, 8);
			break;

		case SET_WRITE_KEY_MESSAGE :
			memcpy((void*)&WriteSecondaryKey[4], (void*)item.data, 8);
			break;

		default:
			break;
	}

	DESIsRKeySet = SecondaryToDES(ReadSecondaryKey, DESDecryptKey);
	printf("DESDLL ::>> Secondary key for READING was set to %s.\n", (DESIsRKeySet)?"ENABLED":"Bypass DES");
	
	DESIsWKeySet = SecondaryToDES(WriteSecondaryKey, DESEncryptKey);
	printf("DESDLL ::>> Secondary key for WRITING was set to %s.\n", (DESIsRKeySet)?"ENABLED":"Bypass DES");

	return X_OK;
}

/******************************************************************************************/
FILE* OpenStreamFile(const char *path, const char *mode)
{ 
	if(DESIsInitialized == XFALSE)
	{
		printf("DESDLL ::>> The DES dll is NOT initialized, Client must call DES_Init()!!!\n");		
	}		

	return fopen(path, mode);
}

/******************************************************************************************/
int CloseStreamFile(FILE *fp)
{ 
	if(DESIsInitialized == XFALSE)
	{
		printf("DESDLL ::>> The DES dll is NOT initialized, Client must call DES_Init()!!!\n");
	}		

	return fclose(fp);
}

/******************************************************************************************/
XULONG WriteStreamFile(unsigned char	buff[], 
					 unsigned long buff_len, 
					 FILE			*f2p_file)
{
	int				write_res;	/* Result from writing to the file	*/
	int				i = 0;
	int				len = 0;

	if(DESIsInitialized == XFALSE)
	{
		printf("DESDLL ::>> The DES dll is NOT initialized, Client must call DES_Init()!!!\n");
		return fwrite((void*)buff, 1, buff_len, f2p_file);
	}		

	/* we have a maximum buffer size that needs to be checked */
	if(buff_len > FlushBlockSize)
	{
		printf("Elegal call to WriteStreamFile() with a buffer larger than %d Bytes!!!\n", FlushBlockSize);
		return -1;
	}

	/* If we have buffered data from last flush, we move it to the */
	/* flush block for next flush.								   */
	if(buffered_len > 0)
	{
		memcpy((void*)&flush_block[0], (void*)&buffered[0], buffered_len);
		flush_block_i += buffered_len;
		buffered_len  = 0;		
	}

	/* At any case we also add the input buffer to the flush block */
	memcpy((void*)&flush_block[flush_block_i], (void*)&buff[0], buff_len);
	flush_block_i += buff_len;

	/* If we have enough data to flush we buffer the remaining data */
	/* and write the flush block to the stream file.				*/
	if(flush_block_i >= FlushBlockSize)
	{
		memcpy((void*)&buffered[0], (void*)&flush_block[FlushBlockSize], flush_block_i - FlushBlockSize);
		buffered_len = flush_block_i-FlushBlockSize;
		
		if(DESIsWKeySet)
		{
			UTIL_DES_EncryptBlock(flush_block, FlushBlockSize, write_keys_table, false, false);
		}

		write_res = fwrite((void*)flush_block, 1, FlushBlockSize, f2p_file);
		printf("Flush block was writen to the f2p_file\n");

		flush_block_i = 0;
	}

	return write_res;
}

/******************************************************************************************/
XULONG ReadStreamFile(unsigned char buff[], 
					unsigned long buff_len, 
					FILE *f2p_file)
{
	unsigned long	read_res;			/* Result from writing to the file	*/
	unsigned char	*block=(unsigned char*)malloc(FlushBlockSize);;	/* Data block to write				*/
	int				i = 0;

	if(DESIsInitialized == XFALSE)
	{
		printf("DESDLL ::>> The DES dll is NOT initialized, Client must call DES_Init()!!!\n");
		return fread((void*)buff, 1, buff_len, f2p_file);
	}		

	read_res = fread(block, 1, FlushBlockSize, f2p_file);

	if(read_res != FlushBlockSize)
	{
		return 0;
	}
		   
	if(DESIsRKeySet)
	{
		UTIL_DES_DecryptBlock(block, FlushBlockSize, read_keys_table, false, false);
	}

	memcpy((void*)&buff[i], (void*)block, FlushBlockSize);

	return read_res;

}


/******************************************************************************************/
/*
/* Private functions
/*
/******************************************************************************************/

/******************************************************************************************/
XBOOL SecondaryToDES(unsigned char *SecondaryKey/*12 Byte*/, unsigned char *DESKey/*8 Byte*/)
{
	int i = 0;

	if(SecondaryKey[0] == 0x00)
	{
		/* we return -1 to indicate DES is to be bypassed */
		return XFALSE;
	}

	while(memcmp((void*)SecondaryKey, (void*)SecondaryKeyTable[i], SECONDARY_KEY_SIZE) && 
		 (i < NUM_OF_TABLE_KEYS) )
	{
		i++;
	}

	if(i >= NUM_OF_TABLE_KEYS)
		return XFALSE;

	memcpy((void*)DESKey, (void*)DESKeyTable[i], DES_KEY_SIZE);

	return XTRUE;		
}
/******************************************************************************************/

} //extern "C"



