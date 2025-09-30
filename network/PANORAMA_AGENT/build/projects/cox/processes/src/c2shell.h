#ifndef __C2SHELL_H__
#define __C2SHELL_H__

FILE * C2SHELL_SendCommand(const char *cmd);
char * C2SHELL_ReadOutput(char *buffer, int buffer_size, FILE *fid);
int    C2SHELL_CloseCmd(FILE *fid);

#endif /* __C2SHELL_H__ */
