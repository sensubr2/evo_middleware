/*---------------------------------------------------------------------------
		Copyright (c) 2000, OpenTV, Inc.
 -----------------------------------------------------------------------------

		Paris. October 18, 2000

 -----------------------------------------------------------------------------


 FILENAME:      sqnc.h
 
 Oct 18 2000:   REV 1.00 - Use SQnC to exchange miscellaneous data between
                different applications ocod. (Gustave)
 
 ----------------------------------------------------------------------------*/


#define MISC_DRIVER  "miscellaneous"  /* To be moved in another header file */

#define MISC_MAX_INTEGER_DATA  5
#define MISC_MAX_CHAR_DATA     5

typedef struct _sys_miscellaneous_data_t{
        int             IntegerData[MISC_MAX_INTEGER_DATA];
        char            CharData[MISC_MAX_CHAR_DATA];
}sys_miscellaneous_data_t;
  

extern void sys_miscellaneous_init(void);
