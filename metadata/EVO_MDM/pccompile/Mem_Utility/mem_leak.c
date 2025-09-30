/*!******************************************************************************
*  Project Name         : Memory Leak Utility
*  File Name            : mem_leak.c
*  Author               : Mahind PG
*  Originated           : 19/12/2012
*
*  Description          : This file find the memory leak by indentifing the 
*						  pointers not freed in the input logs shared.
*						  Also, this will creates memleak_logs.txt, which
*						  contain the pointers which are not freed.
*
*******************************************************************************/
#include<stdio.h>
#include<string.h>
#include<stdlib.h>
//#include<conio.h>
#include<stdbool.h>

/*===================================================================*/
/*************************** Global Defines **************************/
/*===================================================================*/
#define MAX_POINTER_LEN  11
#define MAX_SIZE_LEN	 9
#define g_alloc_str 	 "MEM_LEAK_ALLOC:"
#define g_free_str 		 "MEM_LEAK_FREE:"
#define	g_ptr_str		 "Pointer :"
#define	g_size_str		 "Size :"
#define g_mem_log		"Memory not freed: "
#define g_mem_total		"Total Unfreed Memory: "
#define g_string_tmp 	"\n================================\n"
#define g_mem_header	"\n       Pointer        	Size       			File_Name                    								Line_No\n"


/*===================================================================*/
/*************************** Static Variables ************************/
/*===================================================================*/


/*===================================================================*/
/************************* Static Functions **************************/
/*===================================================================*/
void MEM_Utils_Itoa(int val, char* buffer, int base);


/*===================================================================*/
/************************* Function Definations **********************/
/*===================================================================*/

/******************************************************************************
 *  Function Name : mem_get_total_unfreed_size
 *****************************************************************************/
 /*!
 *  \brief            This fuction calculated the total unfreed memory
 *
 *  \param[in]        fd     -  'memleak_log.txt' file handle.
 *
 *  \return           None.
 *
 *****************************************************************************/
 void mem_get_total_unfreed_size(FILE * fd)
{
	const char * 	temp_str = NULL;
	char * 			ptr_str  = g_ptr_str;
	char *			size_str = g_size_str;
    char 			line[BUFSIZ];
	char 			size[MAX_SIZE_LEN] = {0};
	int				total_unfreed_mem = 0;
	
	rewind(fd); 
	
	/* Read line by line to check the Allocation prints in the logs */
	while(fgets(line, sizeof(line), fd))
	{
		/* Check for 'Pointer :' string in the buffer */
		if(NULL == strstr((const char *)&line, (const char *)ptr_str))
		{
			continue;
		}

		/* Jump to the 'Size' string */
		if(NULL == (temp_str = strstr((const char *)&line, (const char *)size_str)))
		{
			continue;
		}

		memset(size,0,sizeof(MAX_SIZE_LEN));
		
		temp_str+=7;
		strncpy(size,temp_str,MAX_SIZE_LEN-1);
		
		total_unfreed_mem += atoi(size);		
		printf("size: %d\n",total_unfreed_mem);
		
	}
	
	fseek(fd, 0, SEEK_END);

	MEM_Utils_Itoa(total_unfreed_mem,(char *)&size,10);
		
	fwrite(g_string_tmp,strlen(g_string_tmp),1,fd);
	fwrite(g_mem_total,strlen(g_mem_total),1,fd);
	fwrite(size,strlen(size),1,fd);
	fwrite(" Bytes",strlen(" Bytes"),1,fd);
	fwrite(g_string_tmp,strlen(g_string_tmp),1,fd);
	
}


/******************************************************************************
 *  Function Name : main
 *****************************************************************************/
 /*!
 *  \brief            Main Function
 *
 *  \param[in]        arg     -  Log file to be parsed
 *
 *  \return           None.
 *
 *****************************************************************************/
 int main(int argc, char *argv[])
{
    FILE *			file;
	FILE *			leak_fd;
	fpos_t 			pos;
	const char * 	temp_str = NULL;
    char *			alloc_str = g_alloc_str;
	char *			free_str = g_free_str;
	char *			ptr_str = g_ptr_str;
    char 			line[BUFSIZ];
	char 			line_temp[BUFSIZ];
	char 			alloc_ptr[MAX_POINTER_LEN] = {0};
	char 			free_ptr[MAX_POINTER_LEN] = {0};
	bool 			flag = false;

	do
	{

		/* 
		* Create memleak_log.txt for storing the 
		* Non_freed Memory pointers 
		*/
		leak_fd = fopen("memleak_log.txt", "w+");
		if(leak_fd == NULL)
		{
			printf("leak_fd is NULL\n");
			break;
		}

		/* Open the input file passed as a Argument */
		file = fopen(argv[1], "r");
		if(file == NULL)
		{
			printf("file is NULL\n");
			break;
		}
		
		fwrite(g_string_tmp,strlen(g_string_tmp),1,leak_fd);
		fwrite(g_mem_log,strlen(g_mem_log),1,leak_fd);
		fwrite(g_string_tmp,strlen(g_string_tmp),1,leak_fd);
		
		fwrite(g_mem_header,strlen(g_mem_header),1,leak_fd);
		
		/* Read line by line to check the Allocation prints in the logs */
		while(fgets(line, sizeof(line), file))
		{
			/* Check for 'MEM_LEAK_ALLOC:' string in the buffer */
			if(NULL == strstr((const char *)&line, (const char *)alloc_str))
			{
				continue;
			}

			/* Jump to the 'Pointer' string */
			if(NULL == (temp_str = strstr((const char *)&line, (const char *)ptr_str)))
			{
				continue;
			}

			memset(alloc_ptr,0,sizeof(MAX_POINTER_LEN));
			
			fgetpos(file, &pos);   // save the position
			temp_str+=10;
			strncpy(alloc_ptr,temp_str,MAX_POINTER_LEN-1);

			/* Read line by line value in the buffer to check for Freed pointer */
			while(fgets(line_temp, sizeof(line_temp), file))
			{
				/* Check for 'MEM_LEAK_FREE:' string in the buffer */
				if(NULL == strstr((const char *)&line_temp, (const char *)free_str))
				{
					continue;
				}
				
				/* Jump to the 'Pointer' string */
				if(NULL == (temp_str = strstr((const char *)&line_temp, (const char *)ptr_str)))
				{
					continue;
				}
				
				memset(free_ptr,0,sizeof(MAX_POINTER_LEN));
				temp_str+=10;
				strncpy(free_ptr,temp_str,MAX_POINTER_LEN-1);

				/* Compare the Allocated pointer with Free Pointer */	
				if(0 == strcmp((const char *)&alloc_ptr, (const char *)&free_ptr))
				{
					flag = true;
					break;
				}
			}

			/* Check that pointer matching done already */
			if(!flag)
			{
				temp_str = strstr((const char *)&line, (const char *)ptr_str);
				printf("%s",temp_str);
				fwrite(temp_str, strlen(temp_str), 1, leak_fd);
			}

			flag = false;
			fsetpos(file, &pos);   // now restore the position to where we saved
			memset(line,0,sizeof(line));
		}

		mem_get_total_unfreed_size(leak_fd);

		
	} while(0);

    fclose(file);
	fclose(leak_fd);
	
    return 0;
}


/******************************************************************************
 *  Function Name : MEM_Utils_Itoa
 *****************************************************************************/
 /*!
 *  \brief            This Function convert integer to String
 *
 *  \param[in]        value     - Value to be converted to string.
 *
 *  \param[out]       string    - Value in String format
 *
 *  \return           None.
 *
 *****************************************************************************/
void MEM_Utils_Itoa(int val, char* buffer, int base)
{
    char *       ptr = buffer;
    char *       ptr1 = buffer;
    char         tmp_char;
    unsigned int tmp_value;

    do
    {
        tmp_value = val;
        val /= base;
        *ptr++ = "zyxwvutsrqponmlkjihgfedcba9876543210123456789abcdefghijklmnopqrstuvwxyz" [35 + (tmp_value - val * base)];
    } while ( val );

    *ptr-- = '\0';

    while(ptr1 < ptr)
    {
        tmp_char = *ptr;
        *ptr--= *ptr1;
        *ptr1++ = tmp_char;
    }
}
