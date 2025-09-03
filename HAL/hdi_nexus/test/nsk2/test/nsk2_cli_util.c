/***************************************************************************
 *     Copyright (c) 2003, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile:$
 * $brcm_Revision:$
 * $brcm_Date:$
 *
 * Module Description:	This file contains Broadcom NDS ICAM client test application. 
 *                    			                    
 *
 * Revision History:
 *
 * $brcm_Log:$
 * 
 *
 ***************************************************************************/
#include <stdio.h>  
#include <stdlib.h>  
#include <string.h>      /* for memset */


#if defined(LINUX) &&  !defined(BICM_LINUX_USER_MODE_DRV)


#else
	#include "bstd.h"
	#include "bkni.h"
	#include "bint.h"
	#include "berr_ids.h"
	#include "bxpt.h"
	/* #include "bicm.h" */
#endif

#include "catest.h"

#include "nsk2_cli_util.h"




BDBG_MODULE(BICM);

/* #if defined(LINUX)   && !defined(SCD_CLI_SUPPORT) */
int Prompt()
{
   char choice[10];
   unsigned char input_char;
   unsigned int command_id;

   input_char = 0;
   
   BKNI_Printf("\nChoice: ");

   while (input_char == 0) {
      input_char = getc(stdin); 
	if (input_char == '\n')
		input_char = 0;
   }

   choice[0] = input_char;
   choice[1] = '\0';

   if ((choice[0] == 'y')  ||  (choice[0] == 'Y')  ||
       (choice[0] == 'n')  ||  (choice[0] == 'N'))
      return choice[0];

   sscanf(choice,"%x\n",&command_id);
   return command_id;
}


void Prompt1(char * choice)
{
   unsigned char input_char;

   BKNI_Printf("\nChoice: ");
   fflush(stdout);
   
   input_char = 0;

   while (input_char == 0 || input_char == 0x0d)
   {
     input_char = getc(stdin);
	 if (input_char == '\n')
		input_char = 0;
	 
   }

   *choice = input_char;
   choice++;
   *choice = '\0';

}
/* #endif */

void DoSC1Individual(unsigned int screader)
{
   	unsigned int command_id;
	static unsigned int sc_id;
	sc_id = screader;
   while(1) {
   	
      BKNI_Printf("\n:\n");
      BKNI_Printf("1) test  1, insert  Scr3.38k   card) \n");
      BKNI_Printf("2) test  2, insert  Scr3.38k   card) \n");
      BKNI_Printf("3) test  3, insert  Scr3.38k   card) \n");
      BKNI_Printf("4) test  4, insert  Scr3.38k   card) \n");
      BKNI_Printf("5) test  5, insert  Scr3.38k   card) \n");
      BKNI_Printf("6) test  6, insert  Scr3.38k   card) \n");
      BKNI_Printf("7) test  7, insert  Scr3.38k   card) \n");
      BKNI_Printf("8) test  8, insert  Scr3.38k   card) \n");
      BKNI_Printf("9) test  9, insert  Scr3.38k   card) \n");
      BKNI_Printf("a) test 10, insert  Scr3.38k   card) \n");
      BKNI_Printf("b) test 11, insert  Scr3.38k   card) \n");
      BKNI_Printf("0) Exit\n");

	command_id = Prompt();


      switch (command_id) {
         case 0:  /* Exit */
            return;

         case 1:
			BKNI_Printf( "TEST 1\n");
            DoCASmartCardTest01();
            break;

         case 2:
            BKNI_Printf( "TEST 2\n");
            DoCASmartCardTest02(sc_id);
            break;

         case 3:
            BKNI_Printf( "TEST 3\n");
            DoCASmartCardTest03(sc_id);
            break;

         case 4:
            BKNI_Printf( "TEST 4\n");
            DoCASmartCardTest04(sc_id);
            break;

         case 5:
            BKNI_Printf("TEST 5\n");
            DoCASmartCardTest05(sc_id);
            break;

         case 6:
            BKNI_Printf("TEST 6\n");
            DoCASmartCardTest06(sc_id);
            break;

         case 7:
            BKNI_Printf("TEST 7\n");
            DoCASmartCardTest07(sc_id);
            break;

         case 8:
            BKNI_Printf("TEST 8\n");
            DoCASmartCardTest08(sc_id);
            break;

		case 9:
			BKNI_Printf("TEST 9\n");
			DoCASmartCardTest09(sc_id);
			break;

         case 10:
            BKNI_Printf("TEST 10\n");
            DoCASmartCardTest10(sc_id);
            break;

         case 11:
            BKNI_Printf("TEST 11\n");
            DoCASmartCardTest11(sc_id);
            break;


         default:
            BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
            break;
      };
   }
}

void DoSC2Individual(unsigned int screader)
{
	unsigned int command_id;
	static unsigned int sc_id;
		sc_id = screader;

   while(1) {
      BKNI_Printf("\n:\n");
      BKNI_Printf("1) test 14, insert  scr3.38k   card) \n");
      BKNI_Printf("2) test 15, insert  scr3.38k   card) \n");
      BKNI_Printf("3) test 16, insert  scr3.38k   card) \n");
	  BKNI_Printf("4) test 17, insert  scr3.38k   card) \n");
	  BKNI_Printf("5) test 18, insert  scr3.38k   card) \n");
	  BKNI_Printf("6) test 19, insert  scr3.38k   card) \n");
	  BKNI_Printf("7) test 20, insert  scr3.38k   card) \n");
      BKNI_Printf("0) Exit\n");
	command_id = Prompt();


      switch (command_id) {
         case 0:  /* Exit */
            return;

         case 1:
            BKNI_Printf( "TEST 14\n");
	   	 DoCASmartCardTest14(sc_id);	
            break;

         case 2:
            BKNI_Printf( "TEST 15\n");
             DoCASmartCardTest15(sc_id);	
 /*           DoSCFlowCtl1(NULL);*/
            break;

         case 3:
            BKNI_Printf( "TEST 16\n");
            DoCASmartCardTest16(sc_id);	
/*            DoSCFlowCtl2(NULL); */
            break;
		 case 4:
            BKNI_Printf( "TEST 17\n");
            DoCASmartCardTest17(sc_id);	
/*            DoSCFlowCtl2(NULL); */
            break;

		 case 5:
			BKNI_Printf( "TEST 18\n");
			DoCASmartCardTest18(sc_id); 
		 /* 		   DoSCFlowCtl2(NULL); */
			break;
		 case 6:
			BKNI_Printf( "TEST 19\n");
			DoCASmartCardTest19(sc_id); 
		 /* 		   DoSCFlowCtl2(NULL); */
			break;
		 case 7:
			BKNI_Printf( "TEST 20\n");
			DoCASmartCardTest20(sc_id); 
		 /* 		   DoSCFlowCtl2(NULL); */
			break;


         default:
            BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
            break;
      }
   }
}

void DoSC3Individual(unsigned int screader)
{
	unsigned int command_id;
	static unsigned int sc_id;
		sc_id = screader;

   while(1) {
      BKNI_Printf("\n:\n");
      BKNI_Printf("1) test 21, insert  SCR3.38K   card) \n");
      BKNI_Printf("2) test 22, insert  SCR3.38K    card) \n");
      BKNI_Printf("3) test 23, insert  SCR3.38K   card) \n");
      BKNI_Printf("4) test 24, insert  SCR3.38K    card) \n");
      BKNI_Printf("5) test 25, insert  SCR3.38K   card) \n");
      BKNI_Printf("6) test 26, insert  SCR3.38K    card) \n");
      BKNI_Printf("0) Exit\n");

	command_id = Prompt();


      switch (command_id) {
         case 0:  /* Exit */
            return;

         case 1:
            BKNI_Printf( "TEST 21\n");
            DoCASmartCardTest21(sc_id); 
            break;

         case 2:
            BKNI_Printf( "TEST 22\n");
            DoCASmartCardTest22(sc_id); 
            break;

         case 3:
            BKNI_Printf( "TEST 23\n");
            DoCASmartCardTest23(sc_id); 
            break;

         case 4:
            BKNI_Printf( "TEST 24\n");
            DoCASmartCardTest24(sc_id); 
            break;

         case 5:
            BKNI_Printf( "TEST 25\n");
           DoCASmartCardTest25(sc_id); 
            break;

         case 6:
            BKNI_Printf("TEST 26\n");
           DoCASmartCardTest26(sc_id); 
/*            DoSCWrite2(NULL); */
            break;

         default:
            BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
            break;
      }
   }
}

void DoSC4Individual(unsigned int screader)
{
	unsigned int command_id;
	static unsigned int sc_id;
		sc_id = screader;

   while(1) {
      BKNI_Printf("\n:\n");
      BKNI_Printf("1) test 33, insert  SCR3.38K    card) \n");
      BKNI_Printf("2) test 34, insert  SCR3.38K   card) \n");
      BKNI_Printf("3) test 35, insert  SCR3.38K   card) \n");
      BKNI_Printf("4) test 36, insert  SCR3.38K   card) \n");
      BKNI_Printf("5) test 37, insert  SCR3.38K    card) \n");
      BKNI_Printf("6) test 38, insert  SCR3.38K   card) \n");
      BKNI_Printf("0) Exit\n");

	command_id = Prompt();


      switch (command_id) {
         case 0:  /* Exit */
            return;

         case 1:
            BKNI_Printf( "TEST 33\n");
            DoCASmartCardTest33(sc_id); 
            break;

         case 2:
            BKNI_Printf( "TEST 34\n");
            DoCASmartCardTest34(sc_id); 
            break;

         case 3:
            BKNI_Printf( "TEST 35\n");
           DoCASmartCardTest35(sc_id); 
            break;

         case 4:
            BKNI_Printf( "TEST 36\n");
            DoCASmartCardTest36(sc_id); 
            break;

         case 5:
            BKNI_Printf( "TEST 37\n");
            DoCASmartCardTest37(sc_id); 
            break;

         case 6:
            BKNI_Printf("TEST 38\n");
            DoCASmartCardTest38(sc_id); 
/*            DoSCWrite2(NULL); */
            break;

         default:
            BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
            break;
      }
   }
}

void DoSC5Individual(unsigned int screader)
{
	unsigned int command_id;
	static unsigned int sc_id;
		sc_id = screader;

   while(1) {
      BKNI_Printf("\n:\n");
      BKNI_Printf("1) test 42, insert  SCR3.76K   card) \n");
      BKNI_Printf("2) test 43, insert  SCR3.76K   card) \n");
      BKNI_Printf("3) test 44, insert  SCR3.76K   card) \n");
      BKNI_Printf("4) test 45, insert  SCR3.76K   card) \n");
      BKNI_Printf("5) test 46, insert  SCR3.76K   card) \n");
      BKNI_Printf("6) test 47, insert  SCR3.76K   card) \n");
      BKNI_Printf("0) Exit\n");

	command_id = Prompt();

      switch (command_id) {
         case 0:  /* Exit */
            return;

         case 1:
            BKNI_Printf( "TEST 42\n");
            DoCASmartCardTest42(sc_id);
            break;

         case 2:
            BKNI_Printf( "TEST 43\n");
            DoCASmartCardTest43(sc_id);
            break;

         case 3:
            BKNI_Printf( "TEST 44\n");
            DoCASmartCardTest44(sc_id);
            break;

         case 4:
            BKNI_Printf( "TEST 45\n");
            DoCASmartCardTest45(sc_id); 
            break;

         case 5:
            BKNI_Printf( "TEST 46\n");
            DoCASmartCardTest46(sc_id); 
            break;

         case 6:
            BKNI_Printf("TEST 47\n");
            DoCASmartCardTest47(sc_id);
/*            DoSCWrite2(NULL); */
            break;

         default:
            BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
            break;
      }
   }
}


void DoSC6Individual(unsigned int screader)
{
	unsigned int command_id;
	static unsigned int sc_id;
		sc_id = screader;

   while(1) {
      BKNI_Printf("\n:\n");
      BKNI_Printf("1) test 50, insert  SCR3.153K   card) \n");
      BKNI_Printf("2) test 51, insert  SCR3.153K   card) \n");
      BKNI_Printf("3) test 52, insert  SCR3.153K   card) \n");
      BKNI_Printf("4) test 53, insert  SCR3.153K   card) \n");
      BKNI_Printf("5) test 54, insert  SCR3.153K   card) \n");
      BKNI_Printf("6) test 55, insert  SCR3.153K   card) \n");
      BKNI_Printf("0) Exit\n");

	command_id = Prompt();

      switch (command_id) {
         case 0:  /* Exit */
            return;

         case 1:
            BKNI_Printf( "TEST 50\n");
            DoCASmartCardTest50(sc_id);
            break;

         case 2:
            BKNI_Printf( "TEST 51\n");
            DoCASmartCardTest51(sc_id);
            break;

         case 3:
            BKNI_Printf( "TEST 52\n");
            DoCASmartCardTest52(sc_id);
            break;

         case 4:
            BKNI_Printf( "TEST 53\n");
            DoCASmartCardTest53(sc_id); 
            break;

         case 5:
            BKNI_Printf( "TEST 54\n");
            DoCASmartCardTest54(sc_id); 
            break;

         case 6:
            BKNI_Printf("TEST 55\n");
            DoCASmartCardTest55(sc_id);
/*            DoSCWrite2(NULL); */
            break;

         default:
            BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
            break;
      }

   }
}

void DoSC7Individual(unsigned int screader)
{
	unsigned int command_id;
	static unsigned int sc_id;
		sc_id = screader;

   while(1) {
      BKNI_Printf("\n:\n");
      BKNI_Printf("1) test 60, insert  SCR3.ta1_32   card) \n");
      BKNI_Printf("2) test 61, Byte with bad parity) \n");
	  BKNI_Printf("3) test 62, Null Bytes) \n");
	  BKNI_Printf("4) test 63, Null Bytes before SW1) \n");
	  BKNI_Printf("5) test 64, 0xff Null Bytes) \n");
	  BKNI_Printf("6) test 65, Completment of procudure byte) \n");
	  BKNI_Printf("7) test 66, byte value 0x60) \n");

	  BKNI_Printf("0) Exit\n");

	command_id = Prompt();

      switch (command_id) {
         case 0:  /* Exit */
            return;

         case 1:
            BKNI_Printf("TEST 60\n");
             DoCASmartCardTest60(sc_id);
            break;

         case 2:
            BKNI_Printf("TEST 61 \n");
         	DoCASmartCardTest61(sc_id);
            break;
		case 3:
			BKNI_Printf("TEST 62\n");
		  	DoCASmartCardTest62(sc_id);
			break;

		case 4:
			BKNI_Printf("TEST 63\n");
			  DoCASmartCardTest63(sc_id);
			break;

		case 5:
			BKNI_Printf("TEST 64\n");
			  DoCASmartCardTest64(sc_id);
			break;

		case 6:
			BKNI_Printf("TEST 65\n");
			  DoCASmartCardTest65(sc_id);
			break;
		case 7:
			BKNI_Printf("TEST 66\n");
			  DoCASmartCardTest66(sc_id);
			break;
         default:
            BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
            break;
      }
   }
}

void DoSC8Individual(unsigned int screader)
{

   unsigned short num = 10;
	unsigned int command_id;
	static unsigned int sc_id;
		sc_id = screader;

   while(1) {
      BKNI_Printf("\n:\n");
      BKNI_Printf("1) test 80, Grequencies and baudrate - clock 6.75Mhz) \n");
      BKNI_Printf("2) test 81, test 80, Grequencies and baudrate - clock 13.5Mhz ) \n");
      BKNI_Printf("3) test 82, switch 3v  to 5v Test ) \n");
      BKNI_Printf("4) test 83, switch 5v to 3v) \n");
      BKNI_Printf("5) TEST 85, insert/remove smartcard) \n");
      BKNI_Printf("0) Exit\n");

	command_id = Prompt();


      switch (command_id) {
         case 0:  /* Exit */
            return;

         case 1:
            BKNI_Printf( "TEST 80\n");
             DoCASmartCardTest80(sc_id);
            break;

         case 2:
            BKNI_Printf( "TEST 81\n");
         	DoCASmartCardTest81(sc_id);
            break;

         case 3:
            BKNI_Printf( "TEST 82\n");
         DoCASmartCardTest82(sc_id);
            break;

         case 4:
            BKNI_Printf("TEST 83\n");
            DoCASmartCardTest83(sc_id);
            break;

         case 5:
            BKNI_Printf( "TEST 85 with Scr3.38k card: insert/remove smartcard\n");
            DoCASmartCardTest85(sc_id);
            break;


         default:
            BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
            break;
      }
   }
}

void DoSC9Individual(unsigned int screader)
{
	unsigned int command_id;
	static unsigned int sc_id;
		sc_id = screader;

   while(1) {
      BKNI_Printf("\n:\n");
      BKNI_Printf("1) test 86, C4 line test \n");
      BKNI_Printf("2) test 87, C4 line test \n");
      BKNI_Printf("3) test 88, C8 line test \n");
      BKNI_Printf("4) test 89, C7 \n");
	  BKNI_Printf("5) test 90,C7 \n");
	  BKNI_Printf("6) test 91, C7 \n");
	  BKNI_Printf("7) test 92,  \n");
      BKNI_Printf("0) Exit\n");
	command_id = Prompt();


      switch (command_id) {
         case 0:  /* Exit */
            return;

         case 1:
            BKNI_Printf( "TEST 86\n");
            DoCASmartCardTest86(sc_id);
            break;

         case 2:
            BKNI_Printf( "TEST 87\n");
            DoCASmartCardTest87(sc_id);
            break;

         case 3:
            BKNI_Printf( "TEST 88\n");
           DoCASmartCardTest88(sc_id);
            break;

         case 4:
            BKNI_Printf( "TEST 89\n");
          DoCASmartCardTest89(sc_id);
            break;

		case 5:
			 BKNI_Printf( "TEST 90\n");
			 DoCASmartCardTest90(sc_id);
			 break;

		case 6:
			BKNI_Printf( "TEST 91\n");
			DoCASmartCardTest91(sc_id);
			break;
        
		case 7:
			BKNI_Printf( "TEST 92\n");
			DoCASmartCardTest92(sc_id);
            break;

         default:
            BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
            break;
      }
   }
}

void DoCAEmm1(void *data)
{

	DoCAEmmTest201(NULL);
	DoCAEmmTest202(NULL);
	DoCAEmmTest203(NULL);
	DoCAEmmTest204(NULL);
	DoCAEmmTest206(NULL);
	DoCAEmmTest207(NULL);
	DoCAEmmTest209(NULL);
	DoCAEmmTest210(NULL);
	DoCAEmmTest211(NULL);
	DoCAEmmTest212(NULL);
	DoCAEmmTest213(NULL);
	DoCAEmmTest214(NULL);
}

void DoCAEmm2(void *data)
{
	DoCAEmmTest221(NULL);
	DoCAEmmTest223(NULL);
	DoCAEmmTest224(NULL);
	DoCAEmmTest225(NULL);
	DoCAEmmTest226(NULL);
	DoCAEmmTest227(NULL);

	DoCAEmmTest228(NULL);
	DoCAEmmTest229(NULL);
	DoCAEmmTest230(NULL);

	DoCAEmmTest231(NULL);
	DoCAEmmTest232(NULL);
	DoCAEmmTest233(NULL);
	DoCAEmmTest234(NULL);
	DoCAEmmTest235(NULL);
	DoCAEmmTest236(NULL);
	DoCAEmmTest237(NULL);
	DoCAEmmTest238(NULL);
	DoCAEmmTest239(NULL);
	DoCAEmmTest240(NULL);
}

void DoCAEmm3(void *data)
{
	DoCAEmmTest251(NULL);
	DoCAEmmTest252(NULL);
	DoCAEmmTest253(NULL);
	DoCAEmmTest255(NULL);
	DoCAEmmTest256(NULL);
	DoCAEmmTest257(NULL);
	DoCAEmmTest258(NULL);
	DoCAEmmTest259(NULL);
	DoCAEmmTest260(NULL);
	DoCAEmmTest261(NULL);
	DoCAEmmTest262(NULL);
	DoCAEmmTest263(NULL);
}


void DoCA5EmmIndividual()
{
	unsigned int command_id;

	while(1) {
		BKNI_Printf("\n:\n");
		BKNI_Printf("1) test 201, play 5emms.ts \n");
		BKNI_Printf("2) test 202, play 5emms.ts \n");
		BKNI_Printf("3) test 203, play 5emms.ts \n");
		BKNI_Printf("4) test 204, play 5emms.ts \n");
		BKNI_Printf("5) test 205, play 5emms.ts \n");
		BKNI_Printf("6) test 206, play 5emms.ts \n");
		BKNI_Printf("7) test 207, play 5emms.ts \n");
		BKNI_Printf("8) test 208, play 5emms.ts \n");
		BKNI_Printf("9) test 209, play 5emms.ts \n");
		BKNI_Printf("a) test 210, play 5emms.ts \n");
		BKNI_Printf("b) test 211, play  \n");
		BKNI_Printf("c) test 212, play 5emms.ts \n");
		BKNI_Printf("d) test 213, play 5emms.ts \n");
		BKNI_Printf("e) test 214, play  \n");
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();

		switch (command_id) {
			case 0:  /* Exit */
				return;

			case 1:
				BKNI_Printf( "TEST 201\n");
				DoCAEmmTest201(NULL);
				break;

			case 2:
				BKNI_Printf( "TEST 202\n");
				DoCAEmmTest202(NULL);
				break;

			case 3:
				BKNI_Printf( "TEST 203\n");
				DoCAEmmTest203(NULL);
				break;


			case 4:
				BKNI_Printf( "TEST 204\n");
				DoCAEmmTest204(NULL);
				break;

			case 5:
/*
				BKNI_Printf( "TEST 205\n");
				DoCAEmmTest205(NULL);
*/
				break;

			case 6:
				BKNI_Printf("TEST 206\n");
				DoCAEmmTest206(NULL);
				break;

			case 7:
				BKNI_Printf("TEST 207\n");
				DoCAEmmTest207(NULL);
				break;
/*
			case 8:
				BKNI_Printf("TEST 208\n");
				DoCAEmmTest8(NULL);
				break;

*/
			case 9:
				BKNI_Printf("TEST 209\n");
				DoCAEmmTest209(NULL);
				break;

			case 10:
				BKNI_Printf("TEST 210\n");
				DoCAEmmTest210(NULL);
				break;
			case 11:
				BKNI_Printf("TEST 211 \n");
				DoCAEmmTest211(NULL);
				break;

			case 12:
				BKNI_Printf("TEST 212\n");
				DoCAEmmTest212(NULL);
				break;
			case 13:
				BKNI_Printf("TEST 213 \n");
				DoCAEmmTest213(NULL);
				break;	

			case 14:
				BKNI_Printf("TEST 214 \n");
				DoCAEmmTest214(NULL);
				break;	

			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
		}
	}
}

void DoCAEmmTidIndividual()
{
	char    choicebuf[10];
	memset(choicebuf, 0, sizeof(choicebuf));

	while(1) {
		BKNI_Printf("\n:\n");
		BKNI_Printf("1) test 221, play emmtid.ts  \n");
		BKNI_Printf("2) test 222, play emmtid.ts  \n");
		BKNI_Printf("3) test 223, play emmtid.ts  \n");
		BKNI_Printf("4) test 224, play emmtid.ts  \n");
		BKNI_Printf("5) test 225, play emmtid.ts  \n");
		BKNI_Printf("6) test 226, play emmtid.ts  \n");
		BKNI_Printf("7) test 227, play emmtid.ts  \n");
		BKNI_Printf("8) test 228, play emmtid.ts  \n");
		BKNI_Printf("9) test 229, play emmtid.ts  \n");
		BKNI_Printf("a) test 230, play emmtid.ts  \n");
		BKNI_Printf("b) test 231, play emmtid.ts  \n");
		BKNI_Printf("c) test 232, play emmtid.ts  \n");
		BKNI_Printf("d) test 233, play emmtid.ts  \n");
		BKNI_Printf("e) test 234, play emmtid.ts  \n");
		BKNI_Printf("f) test 235, play emmtid.ts  \n");
		BKNI_Printf("g) test 236, play emmtid.ts  \n");
		BKNI_Printf("h) test 237, play emmtid.ts  \n");
		BKNI_Printf("i) test 238, play emmtid.ts  \n");
		BKNI_Printf("j) test 239, play emmtid.ts  \n");
		BKNI_Printf("k) test 240, play emmtid.ts  \n");
		BKNI_Printf("0) Exit\n");
		
		memset(choicebuf, 0, sizeof(choicebuf));
		Prompt1(choicebuf);
		BKNI_Printf("%s\n",choicebuf);		

		switch (choicebuf[0])  {
			case '0':  /* Exit */
				return;

			case '1':
				BKNI_Printf( "TEST 221\n");
				DoCAEmmTest221(NULL);
				break;
#if 0
			case '2':

				BKNI_Printf( "TEST 222\n");
				DoCAEmmTest222(NULL);
				break;
#endif
			case '3':
				BKNI_Printf( "TEST 223\n");
				DoCAEmmTest223(NULL);
				break;

			case '4':
				BKNI_Printf( "TEST 224\n");
				DoCAEmmTest224(NULL);
				break;

			case '5':
				BKNI_Printf( "TEST 225\n");
				DoCAEmmTest225(NULL);
				break;

			case '6':
				BKNI_Printf("TEST 226\n");
				DoCAEmmTest226(NULL);
				break;

			case '7':
				BKNI_Printf("TEST 227\n");
				DoCAEmmTest227(NULL);
				break;

			case '8':
				BKNI_Printf("TEST 228\n");
				DoCAEmmTest228(NULL);
				break;

			case '9':
				BKNI_Printf("TEST 229\n");
				DoCAEmmTest229(NULL);
				break;

			case 'a':
				BKNI_Printf("TEST 230\n");
				DoCAEmmTest230(NULL);
				break;

			case 'b':
				BKNI_Printf( "TEST 231\n");
				DoCAEmmTest231(NULL);
				break;

			case 'c':
				BKNI_Printf( "TEST 232\n");
				DoCAEmmTest232(NULL);
				break;

			case 'd':
				BKNI_Printf( "TEST 233\n");
				DoCAEmmTest233(NULL);
				break;

			case 'e':
				BKNI_Printf( "TEST 234\n");
				DoCAEmmTest234(NULL);
				break;

			case 'f':
				BKNI_Printf( "TEST 235\n");
				DoCAEmmTest235(NULL);
				break;

			case 'g':
				BKNI_Printf("TEST 236\n");
				DoCAEmmTest236(NULL);
				break;

			case 'h':
				BKNI_Printf("TEST 237\n");
				DoCAEmmTest237(NULL);
				break;

			case 'i':
				BKNI_Printf("TEST 238\n");
				DoCAEmmTest238(NULL);
				break;

			case 'j':
				BKNI_Printf("TEST 239\n");
				DoCAEmmTest239(NULL);
				break;

			case 'k':
				BKNI_Printf("TEST 240\n");
				DoCAEmmTest240(NULL);
				break;

			default:
				BKNI_Printf("\nInvalid Choice!, choicebuf = %c\n\n", *choicebuf);				
				break;
		}
	}
}

void DoCAEmmNDSIndividual()
{
	unsigned int command_id;

	while(1) {
		BKNI_Printf("\n:\n");
		BKNI_Printf("1) test 251,  play emmnds.ts \n");
		BKNI_Printf("2) test 252,  play emmnds.ts \n");
		BKNI_Printf("3) test 253,  play emmnds.ts \n");
		BKNI_Printf("4) test 254,  play emmnds.ts \n");
		BKNI_Printf("5) test 255,  play emmnds.ts \n");
		BKNI_Printf("6) test 256,  play emmnds.ts \n");
		BKNI_Printf("7) test 257,  play emmnds.ts \n");
		BKNI_Printf("8) test 258,  play emmnds.ts \n");
		BKNI_Printf("9) test 259,  play emmnds.ts \n");
		BKNI_Printf("a) test 260,  play emmnds.ts \n");
		BKNI_Printf("b) test 261,  play emmnds.ts \n");
		BKNI_Printf("c) test 262,  play emmnds.ts \n");
		BKNI_Printf("d) test 263,  play emmnds.ts \n");
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();
		switch (command_id) {
			case 0:  /* Exit */
				return;

			case 1:
				BKNI_Printf( "TEST 251\n");
				DoCAEmmTest251(NULL);
				break;

			case 2:
				BKNI_Printf( "TEST 252\n");
				DoCAEmmTest252(NULL);
				break;
			
			case 3:
				BKNI_Printf( "TEST 253\n");
				DoCAEmmTest253(NULL);
				break;
			
			case 4:
				BKNI_Printf( "TEST 254\n");
				DoCAEmmTest254(NULL);
				break;

			case 5:
				BKNI_Printf( "TEST 255\n");
				DoCAEmmTest255(NULL);
				break;

			case 6:
				BKNI_Printf( "TEST 256\n");
				DoCAEmmTest256(NULL);
				break;
			
			case 7:
				BKNI_Printf( "TEST 257\n");
				DoCAEmmTest257(NULL);
				break;
			
			case 8:
				BKNI_Printf( "TEST 258\n");
				DoCAEmmTest258(NULL);
				break;

			case 9:
				BKNI_Printf( "TEST 259\n");
				DoCAEmmTest259(NULL);
				break;
			
			case 10:
				BKNI_Printf( "TEST 260\n");
				DoCAEmmTest260(NULL);
				break;

			case 11:
				BKNI_Printf( "TEST 261\n");
				DoCAEmmTest261(NULL);
				break;

			case 12:
				BKNI_Printf( "TEST 262\n");
				DoCAEmmTest262(NULL);
				break;
			
			case 13:
				BKNI_Printf( "TEST 263\n");
				DoCAEmmTest263(NULL);
				break;
			

			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
		}
	}
}

void DoCAEcm1(void *data)
{

	DoCAEcmTest401();
	DoCAEcmTest404(NULL);
	DoCAEcmTest405(NULL);
	DoCAEcmTest414(NULL);
	DoCAEcmTest415(NULL);
}

void DoCAEcm2(void *data)
{

	DoCAEcmTest420(NULL);  
	DoCAEcmTest421(NULL);  
	DoCAEcmTest422(NULL);  
	DoCAEcmTest424(NULL);
	DoCAEcmTest425(NULL);
	DoCAEcmTest426(NULL);
	DoCAEcmTest432(NULL);
	DoCAEcmTest451(NULL);
	DoCAEcmTest454(NULL);
	DoCAEcmTest460(NULL);
}


void DoCAEcm3(void *data)
{

	DoCAEcmTest483(NULL);
	DoCAEcmTest484(NULL);
	DoCAEcmTest485(NULL);
	DoCAEcmTest486(NULL);
}

void DoCAEcmSCR2Individual(unsigned long x_connection)
{
	char    choicebuf[10];
	memset(choicebuf, 0, sizeof(choicebuf));

	while(1) {
		BKNI_Printf("\n:\n");
		BKNI_Printf("1) test 401, play scr-2.ts \n");
		#if 0
		BKNI_Printf("2) test 402, play scr-2.ts \n");
		BKNI_Printf("3) test 403, play scr-2.ts \n");
		#endif
		BKNI_Printf("4) test 404, play scr-2.ts \n");
		BKNI_Printf("5) test 405, play scr-2.ts \n");
		#if 0
		BKNI_Printf("6) test 406, play scr-2.ts \n");
		BKNI_Printf("7) test 407, play scr-2.ts \n");
		BKNI_Printf("8) test 408, play scr-2.ts \n");
		BKNI_Printf("9) test 409, play scr-2.ts \n");
		BKNI_Printf("a) test 410, play scr-2.ts \n");
		BKNI_Printf("b) test 411, play scr-2.ts \n");
		BKNI_Printf("c) test 412, play scr-2.ts \n");
		BKNI_Printf("d) test 413, play scr-2.ts \n");
		#endif
		BKNI_Printf("e) test 414, play scr-2.ts \n");
		BKNI_Printf("f) test 415, play scr-2.ts \n");
		BKNI_Printf("g) test 416, play scr-2.ts \n");
		BKNI_Printf("h) test 417, play scr-2.ts \n");
		BKNI_Printf("i) test 418, play scr-2.ts \n");
		BKNI_Printf("j) test 419, play scr-2.ts \n");
		BKNI_Printf("0) Exit\n");

		memset(choicebuf, 0, sizeof(choicebuf));
		Prompt1(choicebuf);
		BKNI_Printf("%s\n",choicebuf);		

		switch (choicebuf[0])  {
			case '0':  /* Exit */
				return;

			case '1':
				BKNI_Printf( "TEST 401\n");
				
				DoCAEcmTest401();  
				break;
#if 0
			case '2':
				BKNI_Printf( "TEST 402\n");
				gXConnection = x_connection;
				DoCAEcmTest402(NULL);  
				break;


			case '3':
				BKNI_Printf( "TEST 403\n");
				gXConnection = x_connection;
				DoCAEcmTest403(NULL);  
				break;
#endif

			case '4':
				BKNI_Printf( "TEST 404\n");
				
				DoCAEcmTest404(NULL);  
				break;

			case '5':
				BKNI_Printf( "TEST 405\n");
				
				DoCAEcmTest405(NULL);  
				break;
#if 0

			case '6':
				BKNI_Printf("TEST 406\n");
				DoCAEcmTest406(NULL);  
				break;

			case '7':
				BKNI_Printf("TEST 407\n");
				DoCAEcmTest407(NULL);  
				break;
				
			case '8':
				BKNI_Printf("TEST 408\n");
				DoCAEcmTest408(NULL);  
				break;

			case '9':
				BKNI_Printf("TEST 409\n");
				DoCAEcmTest409(NULL);  
				break;

			case 'a':
				BKNI_Printf("TEST 410\n");
				DoCAEcmTest410(NULL);  
				break;

			case 'b':
				BKNI_Printf("TEST 411\n");
				DoCAEcmTest411(NULL);  
				break;

			case 'c':
				BKNI_Printf("TEST 412\n");
				DoCAEcmTest412(NULL);  
				break;

			case 'd':
				BKNI_Printf("TEST 413\n");
				DoCAEcmTest413(NULL);  
				break;
#endif
			case 'e':
				BKNI_Printf("TEST 414\n");
				
				DoCAEcmTest414(NULL);   /* Special case for 414 */
				break;

			case 'f':
				BKNI_Printf("TEST 415\n");
				DoCAEcmTest415(NULL);  
				break;
#if 0
			case 'g':
				BKNI_Printf("TEST 416\n");
				DoCAEcmTest416(NULL);  
				break;

			case 'h':
				BKNI_Printf("TEST 417\n");
				DoCAEcmTest417(NULL);  
				break;

			case 'i':
				BKNI_Printf("TEST 418\n");
				DoCAEcmTest418(NULL);  
				break;

			case 'j':
				BKNI_Printf("TEST 419\n");
				DoCAEcmTest419(NULL);  
				break;
#endif
			default:
				BKNI_Printf("\nInvalid Choice!, choicebuf = %c\n\n", *choicebuf);				
				break;
		}
	}
}



void DoCAScr2XtvIndividual()
{
	unsigned int command_id;

	while(1) {
		BKNI_Printf("\n:\n");
		BKNI_Printf("1) test 420, play scr-2.ts \n");
		BKNI_Printf("2) test 421, play scr-2.ts \n");
		BKNI_Printf("3) test 422, play scr-2.ts \n");
		BKNI_Printf("4) test 424, play scr-2.ts \n");
		BKNI_Printf("5) test 425, play scr-2.ts \n");
		BKNI_Printf("6) test 426, play scr-2.ts \n");
		BKNI_Printf("7) test 432, play scr-2.ts \n");
		BKNI_Printf("8) test 451, play scr-2.ts \n");
		BKNI_Printf("9) test 454, play scr-2.ts \n");
		BKNI_Printf("a) test 460, play scr-2.ts \n");
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();

		switch (command_id) {
			case 0:  /* Exit */
			return;

			case 1:
				BKNI_Printf( "TEST 420\n");
				DoCAEcmTest420(NULL);  
				break;

			case 2:
				BKNI_Printf( "TEST 421\n");
				DoCAEcmTest421(NULL);  /* Special case for 421 */
				break;

			case 3:
				BKNI_Printf( "TEST 422\n");
				DoCAEcmTest422(NULL); /* Special case for 422 */
				break;

			case 4:
				BKNI_Printf( "TEST 424\n");
				DoCAEcmTest424(NULL);  
				break;

			case 5:
				BKNI_Printf( "TEST 425\n");
				DoCAEcmTest425(NULL);  
				break;

			case 6:
				BKNI_Printf("TEST 426\n");
				DoCAEcmTest426(NULL);  
				break;

			case 7:
				BKNI_Printf("TEST 432\n");
				DoCAEcmTest432(NULL);  
				break;

			case 8:
				BKNI_Printf("TEST 451\n");
				DoCAEcmTest451(NULL);   
				break;

			case 9:
				BKNI_Printf("TEST 454\n");
				DoCAEcmTest454(NULL);  
				break;

			case 10:
				BKNI_Printf("TEST 460\n");
				DoCAEcmTest460(NULL);  
				break;


			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
			}
		}
	}

#if 0
void DoCA2keysXtvIndividual()
{
	unsigned int command_id;
	
	while(1) {
		BKNI_Printf("\n:\n");
		BKNI_Printf("1) test 424, play 4ecm2keys.ts \n");
		BKNI_Printf("2) test 454, play 4ecm2keys.ts \n");
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();


		switch (command_id) {
			case 0:  /* Exit */
				return;

			case 1:
				BKNI_Printf( "TEST 424\n");
				DoCAEcmTest424(NULL); 
				break;

			case 2:
				BKNI_Printf( "TEST 454\n");
				DoCAEcmTest454(NULL);  
				break;

			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
		}
	}
}
#endif
void DoCAEmmEcmIndividual()
{
	unsigned int command_id;
	
	while(1) {
		BKNI_Printf("\n:\n");
	
		BKNI_Printf("4) test 483, play 6ecmpids.ts \n");
		BKNI_Printf("5) test 484, play 6ecmpids.ts \n");
		BKNI_Printf("6) test 485, play 6ecmpids.ts \n");
		BKNI_Printf("7) test 486, play 6ecmpids.ts \n");
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();


		switch (command_id) {
			case 0:  /* Exit */
				return;


			case 4:
				BKNI_Printf( "TEST 483\n");
				DoCAEcmTest483(NULL); 
				break;

			case 5:
				BKNI_Printf( "TEST 484\n");
				DoCAEcmTest484(NULL); 
				break;

			case 6:
				BKNI_Printf( "TEST 485\n");
				DoCAEcmTest485(NULL); 
				break;

			case 7:
				BKNI_Printf( "TEST 486\n");
				DoCAEcmTest486(NULL); 
				break;

			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
		}
	}
}

#if 0
void DoCA2keysIndividual()
{
	unsigned int command_id;

	while(1) {
		BKNI_Printf("\n:\n");
		BKNI_Printf("1) test 425, play  4ecm2keys.ts \n");
		BKNI_Printf("0) Exit\n");
		
		command_id = Prompt();

		switch (command_id) {
			case 0:  /* Exit */				
				return;

			case 1:
				BKNI_Printf( "TEST 425\n");
				DoCAEcmTest425(NULL);  
				break;

			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
		}
	}
}

void DoCA1EcmIndividual()
{
	unsigned int command_id;

	while(1) {
		BKNI_Printf("\n:\n");
		BKNI_Printf("1) test 426, play 1ecm.ts \n");
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();

		switch (command_id) {
			case 0:  /* Exit */
				return;

			case 1:
				BKNI_Printf( "TEST 426\n");
				DoCAEcmTest426(NULL); 
				break;

			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
		}
	}
}

void DoCAEcmCorruptIndividual()
{
	unsigned int command_id;

	while(1) {
		BKNI_Printf("\n:\n");
		BKNI_Printf("1) test 427, play scr-2.ts \n");
		BKNI_Printf("2) disable ECM corruption \n");
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();

		switch (command_id) {
			case 0:  /* Exit */
				return;

			case 1:
				BKNI_Printf( "TEST 427\n");
				DoCAEcmTest427(NULL);
				break;

			case 2:
				BKNI_Printf( "Disable ECM corruption\n");
				DoCAEcmDisableECMCorruption(NULL);
				break;

			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
		}
	}
}

void DoCADes1EcmIndividual()
{
	unsigned int command_id;


	while(1) {
		BKNI_Printf("\n:\n");
		BKNI_Printf("1) test 601, play 1ecm.ts \n");
		BKNI_Printf("2) test 602, play 1ecm.ts \n");
		BKNI_Printf("3) test 603, play 1ecm.ts \n");
		BKNI_Printf("4) test 604, play 1ecm.ts \n");
		BKNI_Printf("5) test 605, play 1ecm.ts \n");
		BKNI_Printf("6) test 601 followed by test 605, play 1ecm.ts \n");
		BKNI_Printf("a) Stop test 601 or test 602 or test 603 \n");
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();

		switch (command_id) {
			case 0:  /* Exit */
			return;

			case 1:
				BKNI_Printf( "TEST 601\n");
				if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == NSA_DESC)
					DoCADesTest601_nsa(NULL);
				else if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == SYN_AES )
					DoCADesTest601_syn(NULL);
				else /* if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == DVB_CSA_DESC ) */
				DoCADesTest601(NULL);
				WaitSec(10); 
				BKNI_Printf( "Done with Test 601\n" );
				break;

			case 2:
				BKNI_Printf( "TEST 602\n");
				if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == NSA_DESC)
					DoCADesTest602_nsa(NULL);
				else if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == SYN_AES )
					DoCADesTest602_syn(NULL);
				else /* if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == DVB_CSA_DESC ) */
				DoCADesTest602(NULL);
				WaitSec(10); 
				BKNI_Printf( "Done with Test 602\n" );
				break;

			case 3:
				BKNI_Printf( "TEST 603\n");
				if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == NSA_DESC)
					DoCADesTest603_nsa(NULL);
				else if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == SYN_AES )
					DoCADesTest603_syn(NULL);
				else /* if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == DVB_CSA_DESC ) */
				DoCADesTest603(NULL);
				WaitSec(10); 
				BKNI_Printf( "Done with Test 603\n" );
				break;

			case 4:
				BKNI_Printf( "TEST 604\n");
				if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == NSA_DESC)
					DoCADesTest604_nsa(NULL);
				else if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == SYN_AES )
					DoCADesTest604_syn(NULL);
				else /* if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == DVB_CSA_DESC ) */
				DoCADesTest604(NULL);
				WaitSec(10); 
				BKNI_Printf( "Done with Test 604\n" );
				break;

			case 5:
				BKNI_Printf( "TEST 605\n");
#if 0				
				if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == NSA_DESC)
					DoCADesTest605_nsa(NULL);
				else if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == SYN_AES )
					DoCADesTest605_syn(NULL);
				else /* if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == DVB_CSA_DESC ) */
#endif					
				DoCADesTest605(NULL);
				WaitSec(10); 
				BKNI_Printf( "Done with Test 605\n" );
				break;

			case 6:
				BKNI_Printf( "TEST 601 follow by Test 605\n");
#if 0				
				if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == NSA_DESC)
					DoCADesTest601_nsa(NULL);
				else /* if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == DVB_CSA_DESC ) */
#endif					
				DoCADesTest601(NULL);
				WaitSec(5); 
#if 0				
				if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == NSA_DESC)
					DoCADesTest605_nsa(NULL);
				else /* if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == DVB_CSA_DESC ) */
#endif					
				DoCADesTest605(NULL);
				BKNI_Printf( "Done with Test 601 followed by 605\n" );
				break;

			case 10:
				BKNI_Printf( "Stop TEST 601 or 602 or 603\n");
				if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == NSA_DESC)
					DoCADesTest_nsa(2,0,1);
				else /* if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == DVB_CSA_DESC ) */
				DoCADesTest(2,0,1);
				break;

			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
			}
		}
	}

void DoCA4FixedEcmIndividual()
{
	unsigned int command_id;


	while(1) {
		BKNI_Printf("\n:\n");
		BKNI_Printf("1) test 616, play 4fixedecms.ts \n");
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();

		switch (command_id) {
			case 0:  /* Exit */
				return;

			case 1:
				BKNI_Printf( "TEST 616\n");
				if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == SYN_AES)
					DoCADesTest616_syn(NULL);
				else if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == NSA_DESC)
					DoCADesTest616_nsa(NULL);
				else /* if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == DVB_CSA_DESC ) */
				DoCADesTest616(NULL);
				break;

			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
		}
	}
}


void DoCAXtvPipIndividual()
{
	unsigned int command_id;


	while(1) {
		BKNI_Printf("\n:\n");
		BKNI_Printf("1) test 629, play 4FixedECMS.ts and 4ecm2keys.ts \n");
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();

		switch (command_id) {
			case 0:  /* Exit */
				return;

			case 1:
				BKNI_Printf( "TEST 629\n");
				DoCADesTest629(NULL);
				break;

			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
		}
	}
}

void DoCA4Ecm2KeysIndividual()
{
	unsigned int command_id;


	while(1) {
		BKNI_Printf("\n:\n");
		BKNI_Printf("1) test 627, play 4ecm2keys.ts \n");
		BKNI_Printf("2) test 628, play 4ecm2keys.ts \n");
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();

		switch (command_id) {
			case 0:  /* Exit */
			return;

			case 1:
				BKNI_Printf( "TEST 627\n");
				if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == SYN_AES)
					DoCADesTest627_syn(NULL);
				else if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == NSA_DESC)
					DoCADesTest627_nsa(NULL);
				else /* if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == DVB_CSA_DESC ) */
				DoCADesTest627(NULL);
				break;

			case 2:
				BKNI_Printf( "TEST 628\n");
				if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == SYN_AES)
					DoCADesTest628_syn(NULL);
				else if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == NSA_DESC)
					DoCADesTest628_nsa(NULL);
				else /* if ( BICM_CLI_GetIcmCliModuleHandle()->descrambleAlg == DVB_CSA_DESC ) */
				DoCADesTest628(NULL);
				break;

			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
		}
	}
}

void DoCA6DESIndividual()
{
	unsigned int command_id;


	while(1) {
		BKNI_Printf("\n:\n");
		BKNI_Printf("1) test 639, play 6des.ts\n");
		BKNI_Printf("0) Exit\n");

		command_id = Prompt();

		switch (command_id) {
			case 0:  /* Exit */
				return;

			case 1:
				BKNI_Printf( "TEST 639\n");
				DoCADesTest639(NULL);
				break;

			default:
				BKNI_Printf("\nInvalid Choice!, command_id = %d\n\n", command_id);
				break;
		}
	}
}

#endif

