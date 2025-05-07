/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 3.1
*  Task/Module Name    :  NDS-CORE-STB-MIB support
*  File Name           :  core_var.h
*  Author              :  Jeremy Samways
*
*  Description         :  Constants for leafs in the  NDS-CORE-STB-MIB. This file 
*                      :  was generated entirely by TRCG, the treck mib compiler. 
*                      :  Therefore some of the types and generated code may not 
*                      :  match NDS C coding standards. 
*                      :
*                      :  DO NOT CHANGE THIS FILE !
*                           
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   BARNESR  $$Date:   Oct 15 2003 11:22:42  $
*
******************************************************************************/
/**	GROUPS PART	**/

#define CSTBSTBMODELNUMBER  	1
#define CSTBSTBSERIALNUMBER 	2
#define CSTBHARDWAREVERSION 	3
#define CSTBFIRMWAREBUILDSTRING 8

#define CSTBBOUQUETID       	1
#define CSTBCASYSTEMID      	2
#define CSTBSMARTCARDID     	3
#define CSTBSMARTCARDSTATUS 	4
#define CSTBLASTREPORTBACK  	5
#define CSTBLASTREPORTBACKSTATUS	6

#define CSTBVODNODEGROUPID  	1
#define CSTBREGIONID        	2
#define CSTBLEPCODE         	3

#define CSTBFATMODULATIONTYPE	1
#define CSTBFATFREQUENCY    	2
#define CSTBFATSIGNALLEVEL  	3
#define CSTBFATCARRIERLOCKSTATUS	4
#define CSTBFATSNR          	5
#define CSTBFATPCRLOCKSTATUS	6
#define CSTBFATPREFECBER    	7
#define CSTBFATSYMBOLRATE   	8

#define CSTBCCCHANNELTYPE   	1
#define CSTBCCAUTHORISATION 	2
#define CSTBCCPURCHASABLE   	3
#define CSTBCCPURCHASED     	4
#define CSTBCCPREVIEW       	5
#define CSTBCCPARENTALCONTROL	6
#define CSTBCCCHANNEL       	7
#define CSTBCCVIDEOPID      	8
#define CSTBCCAUDIOPID      	9
#define CSTBCCECMPID        	10
#define CSTBCCPMTPID        	11
#define CSTBCCSERVICEID     	12

#define CSTBPRIMARYDNSIPADDRTYPE	1
#define CSTBPRIMARYDNSIPADDR	2
#define CSTBSECONDARYDNSIPADDRTYPE	3
#define CSTBSECONDARYDNSIPADDR	4
#define CSTBDHCPSRVIPADDRTYPE	6
#define CSTBDHCPSRVIPADDR   	7
#define CSTBOOBDATACHANNELTYPE	9

#define CSTBCMIPADDRTYPE    	1
#define CSTBCMIPADDR        	2
#define CSTBCMRFIFMACADDR   	3

#define CSTBNUMTRANSPORTSTREAMS	2

#define CSTBHOSTMACADDR     	2

#define CSTBIEEE1394LOOPSTATUS	1
#define CSTBIEEE1394ROOTSTATUS	2
#define CSTBIEEE1394CYCLEMASTERSTATUS	3
#define CSTBIEEE1394PORT1CONNSTATUS	4
#define CSTBIEEE1394PORT2CONNSTATUS	5
#define CSTBIEEE1394TOTALNUMNODES	6

#define CSTBDVICONNSTATUS   	1
#define CSTBDVIHOSTHDCPSTATUS	2
#define CSTBDVIDEVICEHDCPSTATUS	3
#define CSTBDVIHORIZLINES   	4
#define CSTBDVIVERTLINES    	5
#define CSTBDVISCANRATE     	6
#define CSTBDVIASPECTRATIO  	7
#define CSTBDVISCANTYPE     	8

/**	TABLES PART	**/

#define CSTBSOFTWAREVERINDEX	1
#define CSTBSOFTWAREVERNAME 	2
#define CSTBSOFTWAREVERNUMBER	3
#define CSTBSOFTWAREVERSTATUS	4
#define CSTBSOFTWAREVERSIGNATURE	5

#define CSTBDVBSIINFOTABID  	1
#define CSTBODVBSIINFOVERNUM	2
#define CSTBDVBSIINFODATETIME	3

#define CSTBMEMORYINDEX     	1
#define CSTBMEMORYTYPE      	2
#define CSTBMEMORYSIZE      	3

#define CSTBFIPSINDEX       	1
#define CSTBFIPSCODE        	2
#define CSTBFIPSSUBDIV      	3

#define CSTBOOBADDRINDEX    	1
#define CSTBOOBADDROOBTABID 	2
#define CSTBOOBADDROOBPID   	3
#define CSTBOOBADDRIPADDRTYPE	4
#define CSTBOOBADDRIPADDR   	5
#define CSTBOOBADDRPORT     	6
#define CSTBOOBDSGTUNNELIDX 	7

#define CSTBOIGINDEX        	1
#define CSTBOIGIPADDRTYPE   	2
#define CSTBOIGIPADDR       	3
#define CSTBOIGSTATUS       	4
#define CSTBOIGLASTACCESS   	5

#define CSTBOOBEMMINDEX     	1
#define CSTBOOBEMMIPADDRTYPE	2
#define CSTBOOBEMMIPADDR    	3
#define CSTBOOBEMMPORT      	4
#define CSTBOOBEMMDSGTUNNELIDX	5

#define CSTBTRAPADDRINDEX   	1
#define CSTBTRAPADDRIPADDRTYPE	2
#define CSTBTRAPADDRIPADDR  	3

#define CSTBDSGTUNNELINDEX  	1
#define CSTBDSGTUNNELADDR   	2

#define CSTBMULTICASTINDEX  	1
#define CSTBMULTICASTIPADDRTYPE	2
#define CSTBMULTICASTIPADDR 	3

/***	Functions Prototypes	***/

u_char *tfvar_cstb(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstb1(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstb2(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstbfat(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstbcc(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstb5(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstbcm(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstbnumtransportstreams(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstbhostmacaddr(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstbieee1394(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstbdvi(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstbsoftwarevertable(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstbdvbsiinfotable(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstbmemorytable(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstbfipstable(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstboobaddrtable(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstboigtable(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstboobemmtable(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstbtrapaddrtable(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstbdsgtunneltable(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));
u_char *tfvar_cstbmulticasttable(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));


