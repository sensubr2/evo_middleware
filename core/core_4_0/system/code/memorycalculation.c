#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <unistd.h>
/* General includes */
#include "type.h"
#include "coredbg.h"



#define CHUNK_SIZE 10485
void coreUtilCalculateFreeRAMMemory(void);
void coreUtilprintMemoryData(void);
void CalFreeMemory(void);
void GetMemoryInfo(int);


void CalFreeMemory(void)
{
    static unsigned long count = 0;
    int  i =0,itr= (1024*1024)/CHUNK_SIZE;
    void *ptr = NULL;

    for(i=0;i<itr;i++)
    {
        ptr =malloc((size_t)CHUNK_SIZE);
        if(ptr != NULL)
        {
           count++;
           memset(ptr,1,(size_t)CHUNK_SIZE);
        }
        else
        {
           break;
        }
    }
    if(ptr != NULL)
    {
       MEM_ANALYSIS_LOG((" New: Total Free Memory is %d.%d MB\n",count/itr,count%itr));
    }
    else
    {
       MEM_ANALYSIS_LOG((" New: Total Free Memory is %d.%d MB\n",count/itr,count%itr));
    }

}

void coreUtilCalculateFreeRAMMemory(void)
{
   coreUtilprintMemoryData();
   while(1)
   {
      CalFreeMemory();
   }
}


void GetMemoryInfo(int numoflines)
{
    FILE         *meminfo = NULL;
    unsigned int i        = 0;

    MEM_ANALYSIS_LOG(("\n NEW ##### meminfo #####\n"));

    meminfo = fopen("/proc/meminfo", "r");
    if(meminfo != NULL)
    {
       char line[1024];

       while(((numoflines == -1) || (i++ < numoflines)) && (fgets(line, sizeof(line), meminfo)))
       {
          MEM_ANALYSIS_LOG(("%s",line));
       }

       fclose(meminfo);
       meminfo = NULL;
    }
    else
    {
       MEM_ANALYSIS_LOG(("\nfopen() Failed\n"));
    }

}

void CoreUtilGetSystemInfoAfterBootUp(void)
{
    FILE    *version        = NULL,
            *cmdline        = NULL,
            *mtd            = NULL,
            *iomem          = NULL,
            *commitmem      = NULL,
            *commitratio    = NULL,
            *temp_fp        = NULL;

    MEM_ANALYSIS_LOG(("\n##### mtd #####\n"));
    mtd = fopen("/proc/mtd", "r");
    if(mtd != NULL)
    {
       char line[1024];

       while(fgets(line, sizeof(line), mtd))
       {
          MEM_ANALYSIS_LOG(("%s",line));
       }

       fclose(mtd);
       mtd = NULL;
    }
    else
    {
       MEM_ANALYSIS_LOG(("\nfopen() Failed\n"));
    }

    MEM_ANALYSIS_LOG(("\n##### iomem #####\n"));
    iomem = fopen("/proc/iomem", "r");
    if(iomem != NULL)
    {
       char line[1024];

       while(fgets(line, sizeof(line), iomem))
       {
          MEM_ANALYSIS_LOG(("%s",line));
       }

       fclose(iomem);
       iomem = NULL;
    }
    else
    {
       MEM_ANALYSIS_LOG(("\nfopen() Failed\n"));
    }
    MEM_ANALYSIS_LOG(("\n##### version #####\n"));
    version = fopen("/proc/version", "r");
    if(version != NULL)
    {
        char line[1024];
     
        while(fgets(line, sizeof(line), version))
        {
           MEM_ANALYSIS_LOG(("%s",line));
        }

        fclose(version);
        version = NULL;
    }
    else
    {
       MEM_ANALYSIS_LOG(("\nfopen() Failed\n"));
    }

    MEM_ANALYSIS_LOG(("\n##### cmdline #####\n"));
    cmdline = fopen("/proc/cmdline", "r");
    if(cmdline != NULL)
    {
       char line[1024];
  
       while(fgets(line, sizeof(line), cmdline))
       {
          MEM_ANALYSIS_LOG(("%s",line));
       }

       fclose(cmdline);
       cmdline = NULL;
    }
    else
    {
       MEM_ANALYSIS_LOG(("\nfopen() Failed\n"));
    }

    MEM_ANALYSIS_LOG(("\n##### overcommit_memory #####\n"));
    commitmem = fopen("/proc/sys/vm/overcommit_memory", "r");
    if(commitmem != NULL)
    {
       char line[1024];
  
       while(fgets(line, sizeof(line), commitmem))
       {
          MEM_ANALYSIS_LOG(("%s",line));
       }

       fclose(commitmem);
       commitmem = NULL;
    }
    else
    {
       MEM_ANALYSIS_LOG(("\nfopen() Failed\n"));
    }

    MEM_ANALYSIS_LOG(("\n##### overcommit_ratio #####\n"));

    commitratio = fopen("/proc/sys/vm/overcommit_ratio", "r");
    if(commitratio != NULL)
    {
       char line[1024];

       while(fgets(line, sizeof(line), commitratio))
       {
          MEM_ANALYSIS_LOG(("%s",line));
       }

       fclose(commitratio);
       commitratio = NULL;
    }
    else
    {
       MEM_ANALYSIS_LOG(("\nfopen() Failed\n"));
    }

    GetMemoryInfo(-1);

}


void coreUtilprintMemoryData(void)
{

extern void MEMMAN_PrintStats (void);

MEM_ANALYSIS_LOG(("\n\n\n---------------------------------------------\n"));
MEMMAN_PrintStats();
GetMemoryInfo(-1);
MEM_ANALYSIS_LOG(("---------------------------------------------\n\n\n\n"));
}


