/**	GROUPS PART	**/

#define DIAGSTBMODELNUMBER  	1
#define DIAGSTBSERIALNUMBER 	2
#define DIAGSMARTCARDID     	3
#define DIAGSOFTWAREVERSION 	4
#define DIAGHARDWAREVERSION 	5
#define DIAGDOWNLOADSTATUS  	6
#define DIAGBOUQUETID       	7
#define DIAGDOCSISMAC       	8
#define DIAGMOTHERBOARDMAC  	9
#define DIAGUSBEXTERNALMAC  	10
#define DIAGVODNODEGROUPID  	11
#define DIAGCURRENTDATEANDTIME	12
#define DIAGTUNESTATUS      	13

/***	Functions Prototypes	***/

u_char *tfvar_diag(struct tsSnmpVariable * , oid * , int * , int , int * ,
	int(**write_method)(int , u_char * , u_char , int , oid * , int ),
	int(**create_method)(oid * , int , oid ),
	int(**delete_method)(oid * , int ));


