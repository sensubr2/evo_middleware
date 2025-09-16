/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :
*  File Name           :  b64
*  Author              :
*  Originated          :  8/21/02 5:50p   
*
*  Description         : Base 64 encoding and decoding.
*					   : Functions were given by Kevin Roddick (NDS UK)
*                      : 
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 9 $$Author: Mkraus $$Date: 6/04/03 10:54a $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/Series/src/b64_enc_dec.c $						
*$Author: Mkraus $ 	mkrause											
*$Date: 6/04/03 10:54a $ 						
*$Modtime: 5/13/03 4:46p $ 	
*$Revision: 9 $ 	VSS version number							
*$Workfile: b64_enc_dec.c $ 	File name										
*$History: b64_enc_dec.c $ 	File history, VSS format						
 * 
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 6/04/03    Time: 10:54a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/Series/src
 * removed printf
 * 
 * *****************  Version 8  *****************
 * User: Dkharito     Date: 5/05/03    Time: 9:20p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/Series/src
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 3/27/03    Time: 3:29p
 * Updated in $/Tree/MODULES/XTVSer/Series_Phase3/src
 * pvr2 and new bdom merge
 * 
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 3/23/03    Time: 3:53p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_NewbDOM/XTVSer/Series/src
 * fixed memcpy to use unsigned char instead of char array
 * 
 * *****************  Version 7  *****************
 * User: Mkraus       Date: 3/23/03    Time: 12:39p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/ST5514_OpenTV_PACE_SeriesLink/xtvser/Series/src
 * casting in memcpy_to_short
 * 
 * *****************  Version 7  *****************
 * User: Mkraus       Date: 3/23/03    Time: 11:33a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_NewbDOM/XTVSer/Series/src
 * fixed memcpy_to_read function-using casting to unsigned char of src
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 3/18/03    Time: 3:46p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_NewbDOM/XTVSer/Series/src
 * merge with pvr2 and bug fixes
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 3/05/03    Time: 5:25p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/ST5514_OpenTV_PACE_SeriesLink/xtvser/Series/src
 * PVR2-read ushort byte byte, to avoid endian
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 8/08/02    Time: 3:07p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * added functions to convert short in PC (little / big indian)
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 8/07/02    Time: 5:53p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/src
 * locators are parsed by base64
*/

//#include <iostream>
//#include <string>

#include <stdio.h>
#include <string.h>
//#include "xgeneral.h"
void base64_encode(const char * src, int srclength, char * target,int *counter);
void b64_decode (const char * src, int srclength,  char * target,int *counter);
void memcpy_to_short (unsigned short * target,unsigned char * src);


static const char Base64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";


void base64_encode(const char * src, int srclength, char * target,int *counter)
{
    // 3->4 encoding ( (char)3*8bits -> (char)4*6bits )
    // No padding is required

    unsigned char input[3];
    unsigned char output[4];
	int i=0;
    char * iter;
	iter=(char *)src;   /* [SY@NDS, 30/06/05] Warnings removal */
	*counter=0;

    while (2 < srclength)
    {
        input[0] = (*iter++);
        input[1] = (*iter++);
        input[2] = (*iter++);
        srclength -= 3;

        output[0] = input[0] >> 2;
        output[1] = ((input[0] & 0x03) << 4) + (input[1] >> 4);
        output[2] = ((input[1] & 0x0f) << 2) + (input[2] >> 6);
        output[3] = input[2] & 0x3f;

        target [(*counter)++]= Base64[output[0]];
        target [(*counter)++]= Base64[output[1]];
        target [(*counter)++]= Base64[output[2]];
        target [(*counter)++]= Base64[output[3]];
    }

    // take car of the last two bytes
    if (0 != srclength)
    {
        // Get what's left.
        input[0] = input[1] = input[2] = '\0';
        for (i=0; i < srclength; i++)
            input[i] = (*iter++);

        output[0] = input[0] >> 2;
        output[1] = ((input[0] & 0x03) << 4) + (input[1] >> 4);
        output[2] = ((input[1] & 0x0f) << 2) + (input[2] >> 6);

        target [(*counter)++]= Base64[output[0]];
        target [(*counter)++]= Base64[output[1]];
        if (srclength != 1)
            target [(*counter)++]= Base64[output[2]];
    }
}

void b64_decode (const char * src, int srclength,  char * target,int *counter)
{
    unsigned char input[4];
    unsigned char output[3];
    int i;
    char * iter;
	iter= (char *)src;   /* [SY@NDS, 30/06/05] Warnings removal */
	*counter=0;

    while (3 < srclength)
    {
        input[0] = (strchr(Base64, (int)(*iter++))-Base64);
        input[1] = (strchr(Base64, (int)(*iter++))-Base64);
        input[2] = (strchr(Base64, (int)(*iter++))-Base64);
        input[3] = (strchr(Base64, (int)(*iter++))-Base64);
        srclength -= 4;

        output[0] = (input[0] << 2) + (input[1] >> 4);;
        output[1] = (input[1] << 4) + (input[2] >> 2);
        output[2] = (input[2] << 6) + (input[3]);

        target [(*counter)++]= output[0];
        target [(*counter)++]= output[1];
        target [(*counter)++]= output[2];
    }

    // Check extra bits, < 24 bits left
    if (0 != srclength)
    {
        input[0] = input[1] = input[2] = input[3] = '\0';
        for (i=0; i < srclength; i++)
        {
            input[i] = (strchr(Base64, (int)(*iter++))-Base64);
        }

        output[0] = (input[0] << 2) + (input[1] >> 4);;
        output[1] = (input[1] << 4) + (input[2] >> 2);
        output[2] = (input[2] << 6) + (input[3]);

        target [(*counter)++]= output[0];
        if (srclength == 3)
        {
            target [(*counter)++]= output[1];
        }
    }
}

/*----------------------------------------
convert a decode result of b64 to short
------------------------------------*/
void memcpy_to_short (unsigned short * target,unsigned char * src){
	unsigned short target2;
	*target=0;
	/*first byte=src[0] *8 + second byte src [1]*/
	target2=((src [0] * 0x100) + (src[1]));
	*target=target2;
}
/*
int main(int argc, char *argv[])
{

    char *str = "mypassword";
	char *str2="AL4AAc0IVAY=";
	char str_loc [9];
	char *p_str_loc;
    char enc [40];
	char enc2 [40];
    char  dec [40];
	char  dec2 [40];
	char  dec3 [40];
	char * p_str;
	unsigned short ch_key=48640;
	unsigned short ev_id=256;
	unsigned short mjd=2253;
	unsigned short start_time2=1620;


	int counter=0;

	printf ("check counter [%c]\n",str [counter++]);
	printf ("check counter [%c]\n",str [counter++]);
	printf ("check counter [%c]\n",str [counter++]);
	printf ("check counter [%c]\n",str [counter++]);
	printf ("check counter [%c]\n",str [counter++]);

    printf  ("Start =%s\n",str);
    base64_encode(str,  strlen (str), enc,&counter);
	enc [counter]='\0';
    printf  ("Encoded = %s\n",enc);
	
    b64_decode (enc, strlen (enc), dec,&counter);
	dec [counter]='\0';
    printf ("Decoded = %s\n", dec);

	p_str_loc=str_loc;
	memcpy (p_str_loc,&ch_key,sizeof (short));
	p_str_loc+=sizeof (short);
	memcpy (p_str_loc,&ev_id,sizeof (short));
	p_str_loc+=sizeof (short);
	memcpy (p_str_loc,&mjd,sizeof (short));
	p_str_loc+=sizeof (short);
	memcpy (p_str_loc,&start_time2,sizeof (short));
	p_str_loc+=sizeof (short);
	str_loc [8]='\0';

	counter=0;
	//printf  ("Start locators =%s\n",str_loc);
    base64_encode(str_loc,  8, enc2,&counter);
	enc2 [counter]='\0';
	printf  ("Encoded = %s\n",enc2);


	printf  ("Start locators from doc =%s\n",str2);
	counter=0;
	b64_decode (str2, strlen (str2), dec2,&counter);
	dec2 [counter]='\0';
    printf ("Decoded = %s\n", dec2);
	p_str=dec2;
	memcpy (&ch_key,p_str,sizeof (short));
	p_str+=sizeof (short);
	memcpy (&ev_id,p_str,sizeof (short));
	p_str+=sizeof (short);
	memcpy (&mjd,p_str,sizeof (short));
	p_str+=sizeof (short);
	memcpy (&start_time2,p_str,sizeof (short));

	printf ("[%d],[%d],[%d],[%d]\n", ch_key,ev_id,mjd,start_time2);

	printf  ("Start locators from doc =%s\n",enc2);
	counter=0;
	b64_decode (enc2, strlen (enc2), dec3,&counter);
	dec2 [counter]='\0';
    printf ("Decoded = %s\n", dec3);
	p_str=dec3;
	memcpy (&ch_key,p_str,sizeof (short));
	p_str+=sizeof (short);
	memcpy (&ev_id,p_str,sizeof (short));
	p_str+=sizeof (short);
	memcpy (&mjd,p_str,sizeof (short));
	p_str+=sizeof (short);
	memcpy (&start_time2,p_str,sizeof (short));

	printf ("[%d],[%d],[%d],[%d]\n", ch_key,ev_id,mjd,start_time2);
	getch ();

    return 0;
}
*/

