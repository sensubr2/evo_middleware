#include <stdio.h>
#include <stdlib.h>

#include "c2shell.h"


FILE * C2SHELL_SendCommand(const char *cmd)
{
	FILE *fid;

	fid = popen(cmd, "r");
	if (NULL == fid) {
		perror(cmd);
	}
	return fid;
}

char * C2SHELL_ReadOutput(char *buffer, int buffer_size, FILE *fid)
{
	char *ptr;

	ptr = fgets(buffer, buffer_size, fid);

	return ptr;
}	

int    C2SHELL_CloseCmd(FILE *fid)
{
	return pclose(fid);
}

