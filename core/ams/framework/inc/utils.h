#ifndef UTILS_H
#define UTILS_H

typedef struct _GREGORIAN_DATE {
	unsigned short year;   
	unsigned char  month;  
	unsigned char  day;    
	unsigned long  hour;  
} GREGORIAN_DATE;

/******************************************************
* Convert Data format
******************************************************/
unsigned short SetShort   (const char* current);
unsigned long  SetLong    (const char* current);
void  PutChar (const short v, unsigned char* buf);
void  PutChar (const long v, unsigned char* buf);
unsigned char* Char(short value, unsigned char *buf );
unsigned char* Char(long value, unsigned char *buf);

/******************************************************
* Convert Time format
******************************************************/
unsigned short GetMjdFromGdate(GREGORIAN_DATE *gDate);
unsigned long  GetUtcFromMjd(unsigned short mjd, unsigned long hour);
unsigned long  GetUtcFromGdate(GREGORIAN_DATE *gDate);

#endif

