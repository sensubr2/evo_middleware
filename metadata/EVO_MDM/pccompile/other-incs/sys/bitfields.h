/*
  THIS FILE HAS BEEN MODIFIED OR ADDED BY STMicroelectronics, Inc. 1999-2003
*/

/* bitfields.h - Declaration for accessing bitfields. 
   static char sccs_id[] = "@(#)bitfields.h	1.4 02/07/00 12:08:11";

   Author: Richard L. Ford
   Modified by: Geoffrey Brown

   Most of this file is gone. 

*/

#ifndef INCLUDED_BITFIELDS_H
#define INCLUDED_BITFIELDS_H

     /* cast an address to a dereferenced unsigned int pointer */

#define VOLUINT(address) (*((volatile unsigned int*)(address)))

#ifndef POW2
#define POW2(i) (1<<(i))
#endif

    /* Round x up to the next multiple of n where n must be a
       power of 2. */

#define ROUNDUP(x,n)  ((((x)) + ((n) - 1)) & (~((n) - 1)))

#endif /* INCLUDED_BITFIELDS_H */
