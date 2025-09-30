#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "stddef.h"
#include <sys/time.h>

#include "mem_check.h"

#define NDS_LOG_NAME		  	"MemAnalysis"
#define NDS_LOG_EXTENTION       ".txt"
#define NDS_LOG_FILEMODE		"w"
#define TOTAL_FILES 			5
#define EACH_FILESIZE      	 	(50 * 1024 * 1024)
#define FILE_LENGTH       		255
#define EXT_LENGTH          		5


int MemChecker_CheckSanityLL(MEM_CHECK_LL_NODE *first)
{

    while(first)
    {
        if(first->ptr)
        {

            if( MEMORY_CHECKER_SUCCESS != MemChecker_checkHeadSign(first->ptr) ||
                MEMORY_CHECKER_SUCCESS != MemChecker_checkTailSign(first->ptr, first->size) )
            {
                MEM_CHECKER_LOG_ERROR("ERROR DETECTED : MemChecker_CheckSanity FAILED ptr - 0x%x\n",first->ptr);
                return MEMORY_CHECKER_ERROR;
            }
        }
        else
        {
            MEM_CHECKER_LOG_ERROR("ERROR DETECTED : MemChecker_CheckSanity ptr was NULL \n",first->ptr);
            return MEMORY_CHECKER_ERROR;
        }

        first = first->next;
    }

    return MEMORY_CHECKER_SUCCESS;

}

int MemChecker_CheckLeaksLL(MEM_CHECK_LL_NODE *first, int mem_leak_monitor_fag)
{

    int totalSize = 0;
    while(first)
    {
        if( (first->flag != 0) && (first->flag == mem_leak_monitor_fag) )
        {
            totalSize += first->size;
            MEM_CHECKER_PRINT_LEAKS("0x%x  %d\n",first->ptr,first->size);
        }

        /* Reset the flag here */
        first->flag = 0;
        first = first->next;
    }

    return totalSize;

}


int MemChecker_AddPtrToLL(MEM_CHECK_LL_NODE **first, unsigned char *ptr, int size, unsigned int flag)
{

    MEM_CHECK_LL_NODE *free_hdr = malloc(sizeof(MEM_CHECK_LL_NODE));

    if(free_hdr)
    {
        free_hdr->ptr = ptr;
        free_hdr->size = size;
        free_hdr->flag = flag;

        if(*first == NULL)
        {
            free_hdr->next = NULL;
        }
        else
        {
            free_hdr->next = *first;
        }

        *first = free_hdr;
        return MEMORY_CHECKER_SUCCESS;
    }

    return MEMORY_CHECKER_ERROR;

}

int MemChecker_RemovePtrFromLL(MEM_CHECK_LL_NODE **first, unsigned char  *ptr, unsigned int *sizeFreed)
{

    MEM_CHECK_LL_NODE *tmp = *first;
    MEM_CHECK_LL_NODE *tmpPrev = *first;

    *sizeFreed = 0;

    if(tmp == NULL)
    {
        return MEMORY_CHECKER_ERROR;
    }

    if(tmp->ptr == ptr)
    {
        *sizeFreed = tmp->size;
        *first = tmp->next;
        free(tmp);
        return MEMORY_CHECKER_SUCCESS;
    }
    else
    {
        tmp = tmp->next;

        while(tmp)
        {
            if(tmp->ptr == ptr)
            {
                *sizeFreed = tmp->size;
                tmpPrev->next = tmp->next;
                free(tmp);
                return MEMORY_CHECKER_SUCCESS;
            }

            tmpPrev = tmp;
            tmp = tmp->next;
        }

    }

    return MEMORY_CHECKER_ERROR;

}

char * MemChecker_addHeadSign(unsigned char *ptrOrg)
{
    ptrOrg[0] = (unsigned char )MEM_CHCEK_SIGN_0_BYTE;
    ptrOrg[1] = (unsigned char )MEM_CHCEK_SIGN_1_BYTE;
    ptrOrg[2] = (unsigned char )MEM_CHCEK_SIGN_2_BYTE;
    ptrOrg[3] = (unsigned char )MEM_CHCEK_SIGN_3_BYTE;

    return (ptrOrg+SIZE_OF_SIGNATURE);
}

char * MemChecker_addTailSign(unsigned char *ptrOrg, int size)
{
    ptrOrg += (SIZE_OF_SIGNATURE + size);

    ptrOrg[0] = (unsigned char )MEM_CHCEK_SIGN_0_BYTE;
    ptrOrg[1] = (unsigned char )MEM_CHCEK_SIGN_1_BYTE;
    ptrOrg[2] = (unsigned char )MEM_CHCEK_SIGN_2_BYTE;
    ptrOrg[3] = (unsigned char )MEM_CHCEK_SIGN_3_BYTE;

/* Skip the Head Sign and return */
    return (ptrOrg-size);
}


int MemChecker_checkHeadSign(unsigned char *ptrToApp)
{

    ptrToApp -= SIZE_OF_SIGNATURE;

    if(     ( ptrToApp[0] == (unsigned char )MEM_CHCEK_SIGN_0_BYTE)
        &&  ( ptrToApp[1] == (unsigned char )MEM_CHCEK_SIGN_1_BYTE)
        &&  ( ptrToApp[2] == (unsigned char )MEM_CHCEK_SIGN_2_BYTE)
        &&  ( ptrToApp[3] == (unsigned char )MEM_CHCEK_SIGN_3_BYTE) )
    {
        return MEMORY_CHECKER_SUCCESS;
    }
    else
    {
       MEM_CHECKER_LOG_ERROR("Head Sign Failed : [ 0x%x 0x%x 0x%x 0x%x ] was seen\n",ptrToApp[0],ptrToApp[1],ptrToApp[2],ptrToApp[3]);
       return MEMORY_CHECKER_ERROR;
    }
}


int MemChecker_checkTailSign(unsigned char *ptrToApp, int sizeAskedByApp)
{
    ptrToApp += sizeAskedByApp;

     if(    ( ptrToApp[0] == (unsigned char )MEM_CHCEK_SIGN_0_BYTE)
        &&  ( ptrToApp[1] == (unsigned char )MEM_CHCEK_SIGN_1_BYTE)
        &&  ( ptrToApp[2] == (unsigned char )MEM_CHCEK_SIGN_2_BYTE)
        &&  ( ptrToApp[3] == (unsigned char )MEM_CHCEK_SIGN_3_BYTE) )
    {
        return MEMORY_CHECKER_SUCCESS;
    }
    else
    {
       MEM_CHECKER_LOG_ERROR("Tail Sign Failed : [ 0x%x 0x%x 0x%x 0x%x ] was seen\n",ptrToApp[0],ptrToApp[1],ptrToApp[2],ptrToApp[3]);
       return MEMORY_CHECKER_ERROR;
    }
}




/* NDS_GetFileName() mainly creates/gets the files with names and extensions specified in the above macros and returns a complete Filenmae with extension */
static char *MemChecker_GetFileName(int Index)
{
	static char file_name[FILE_LENGTH];
	static char file_extn[EXT_LENGTH];

	memset(file_name, 0, FILE_LENGTH);
	memset(file_extn, 0, EXT_LENGTH);

	strcpy(file_name, NDS_LOG_NAME);
	snprintf(file_extn,EXT_LENGTH, "%d",Index);
	strcat(file_name,  file_extn);
	strcat(file_name,NDS_LOG_EXTENTION);

	return file_name;
}

int MemChecker_printf(char *fmt,...)
{
	va_list vp;
	char *pchEndPtr = fmt;
	static FILE *fd = NULL;
	static int total_bytes_perfile = 0;    /* Max size of each File */
	int bytes_written = -1;

	static unsigned int CurrentFileIndex;
	static unsigned int DeleteFileIndex;

	OSEnterCritical();
	va_start(vp, fmt);
	if(fd == NULL)
	{

		CurrentFileIndex++;

		fd=fopen(MemChecker_GetFileName(CurrentFileIndex), NDS_LOG_FILEMODE);
        //fd=fopen(NDS_LOG_NAME, NDS_LOG_FILEMODE);
		if(fd == NULL)
		{
			fprintf(stdout,fmt);
            printf("ERROR OPENING FILE for OP\n");
            exit(0);
			OSExitCritical();
			return bytes_written;
	 	}

		if(CurrentFileIndex > TOTAL_FILES)
		{
			if(unlink(MemChecker_GetFileName(++DeleteFileIndex)))
			{
				OSExitCritical();
				return -1 ;
			}
		}

	}

	bytes_written = vfprintf(fd,fmt,vp);

	if (bytes_written == NULL)
		fprintf(stdout,fmt);
	else
	{
		vfprintf(fd,"\r",vp);
		total_bytes_perfile += (++bytes_written);
	}


	if(total_bytes_perfile >= EACH_FILESIZE )
	{
		total_bytes_perfile = 0;
		fclose(fd);
		fd = NULL;
	}

	va_end(vp);					/* pointer reset with va_end() */
	OSExitCritical();

	return bytes_written;

}

