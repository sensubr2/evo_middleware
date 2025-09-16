#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>

#define MAX_LINE_LEN 2048
#define MAX_ROUTINE_NAME 2048

static int extractRoutineName(char *buf, char *name)
{
    char *ptr1;
    char *ptr2;
    int nameLen;

    ptr1 = strchr(buf, '<');
    ptr2 = strchr(buf, '>');

    nameLen = ptr2-(ptr1+1);
    if (nameLen > (MAX_ROUTINE_NAME-1))
    {
        printf("Name too long for disassembly parser:\n%s\n", buf);
        return 1;
    }

    strncpy(name, ptr1+1, (size_t)(ptr2-ptr1));
    name[nameLen] = 0;

    return 0;
}

int main(int argc, char* argv[])
{
    FILE *fIn;
    int stackUsageSize;
    int negative=0;
    unsigned char buf[MAX_LINE_LEN];
    char path[1000];
    int i;
    int exitLoop=0;
    char routineSeq[]=">:";
    char routineName[MAX_ROUTINE_NAME];
    char stackPointerSeq[]="sp,sp,";
    char *ptr;
    int max_stack_frame;
    int found_large_frame = 0;

    if (argc < 3)
    {
	printf ("Usage: %s <disassembly_file> <max_stack_frame>\n", argv[0]);
	return 1;
    }

    max_stack_frame = atoi(argv[2]);
    if (max_stack_frame <= 0 || max_stack_frame > 10000)
    {
	printf("max_stack_frame : %s is not a valid number\n", argv[2]);
	return 1;
    }

    strcpy(path, argv[1]);

    fIn = fopen(path,"rb");

    if (!fIn)
    {
	printf ("Can't open input file\n");
    }

    while (!exitLoop && !feof(fIn))
    {
	ptr = fgets(buf, MAX_LINE_LEN, fIn);
	if (ptr == NULL)
	{
	    break;
	}
	else
	{
	    ptr = strstr(buf, routineSeq);
	    if(ptr != NULL)
	    {
		/*
		  We have found a routine sequence
		  look for stack pointer increment.
		*/
	        if (extractRoutineName(buf, routineName))
	            return 1;
		for(i=0;i<=3;i++)
		{
		    ptr = fgets(buf, MAX_LINE_LEN, fIn);
		    if (ptr == NULL)
		    {
			exitLoop = 1;
			break;
		    }
		    else
		    {
			ptr = strstr(buf, stackPointerSeq);
			if(ptr != NULL)
			{
			    /*
			      stack pointer increment have been found
			      retrieve memory used for declarations etc...
			    */
			    ptr += (sizeof(stackPointerSeq)-1);
			    stackUsageSize = atoi(ptr);
			    if(abs(stackUsageSize) > max_stack_frame)
			    {
				printf("%s : %d\n", routineName, abs(stackUsageSize));
				found_large_frame = 1;
			    }
			}
		    }
		}
	    }
	    else
	    {
		continue;
	    }
	}
    }

    fclose(fIn);
    return found_large_frame;
}

