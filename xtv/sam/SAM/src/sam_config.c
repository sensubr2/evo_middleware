 /********************************************************************************\
 Copyright (C) 2011  : NDS Ltd.
 
 P R O P R I E T A R Y        C O N F I D E N T I A L
 
 The copyright of this document is vested in NDS Ltd. without whose prior
 written permission its contents must not be published,adapted
 or reproduced in any form or disclosed or issued to any third party.
 
 ===========================================================================
 \Purpose: SAM API
 
 ===========================================================================
 
 \*****************************************************************************/
#include "sam_config.h"

/*use a hash define instead of using multiple files*/

SAM_CLIENT_DATA client_master[MAX_CLIENTS];

SAM_USER_CLIENT_DATA client_User_master[MAX_CLIENTS] = { 
	{ 1,0,0,SAM_PVR_CLIENT},/*MS CLIENT*/
	{ 2,0,0,SAM_PVR_CLIENT},/*MDI CLIENT*/
	{ 3,0,0,SAM_PVR_CLIENT},/*ARA CLIENT*/
	{ 4,0,0,SAM_PVR_CLIENT},/*EHDD CLIENT ??*/
	{ 5,0,0,SAM_NON_PRIVILIDGED_CLIENT},/*OFS*/
	{ 6,0,0,SAM_PVR_CLIENT},/*Not used*/
	{ 7,0,25,SAM_QUOTA_CLIENT},/*QUOTA CLIENT */
	{ 8,0,0,SAM_QUOTA_CLIENT},/*QUOTA CLIENT */
	{ 9,0,0,SAM_PVR_CLIENT},/* XDB CLIENT*/
	{ 10,0,0,SAM_PVR_CLIENT},/*CNPMON  CLIENT*/
	{ 11,0,0,SAM_PVR_CLIENT},/*XDEBUG CLIENT*/
	{ 12,0,0,SAM_PVR_CLIENT},/*XPVR CLIENT*/
	{ 13,0,0,SAM_PVR_CLIENT},/*XCATALOG CLIENT*/
	{ 14,0,0,SAM_PVR_CLIENT},/*XUTILS_HIGH CLIENT*/
	{ 15,0,0,SAM_PVR_CLIENT}/*BDLMGR CLIENT*/
};



void SAM_QuotaInit(void)
{
	XLONG client;

	for( client = 0;client < MAX_CLIENTS;client++)
	{
		XI64SetLong(&client_master[client].max_quota_size,0,0 );
		XI64SetLong(&client_master[client].quota_size_used,0,0 );

		client_master[client].clientid = client_User_master[client].clientid;
		client_master[client].priority = client_User_master[client].priority ;
		client_master[client].quota_Percent = client_User_master[client].quota_Percent;
		client_master[client].clientClass = client_User_master[client].clientClass; 
	}
}


