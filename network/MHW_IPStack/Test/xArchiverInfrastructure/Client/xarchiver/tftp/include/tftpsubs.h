#pragma once 

void read_ahead(xtvfsFile filehandle,  int convert , XBOOL vfs );
int readit(xtvfsFile filehandle, struct tftphdr **dpp, int convert , XBOOL vfs);
int writeit(xtvfsFile filehandle, struct tftphdr **dpp, int ct, int convert , XBOOL vfs);
int write_behind(xtvfsFile filehandle, int convert, XBOOL vfs);
void write_buf_to_file(xtvfsFile filehandle, char c, int force) ;

