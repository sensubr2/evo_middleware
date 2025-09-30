#include "stdafx.h"

using namespace xArchiver;

#define CHECK_STATUS_AND_RETURN(st) if (0 != (st)) return false

const int PscAdapter::XARC_STATUS_PROP = E_XCATALOG_PROP_RATING;
const int PscAdapter::XARC_OPCODE_PROP = E_XCATALOG_PROP_GENRE;

enum o_message_class {
 	MSG_CLASS_USER        = 256		/* User Defined */
};

bool PscAdapter::notifyReady() {
	return true;
}

bool PscAdapter::getUploadDetails(tXCatalogHandle hCat,
                                  tXProgramHandle hProg,
                                  UploadDetails& details) {
	if (XPROGHANDLE_ILLEGAL == hProg) {
		return false;
	}
	CHECK_STATUS_AND_RETURN(XCATALOG_GetPropNumber(hCat, hProg, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &details.clientId));
    CHECK_STATUS_AND_RETURN(XCATALOG_GetPropNumber(hCat, hProg, E_XCATALOG_PROP_START_TIME, &details.nominalTime));
    CHECK_STATUS_AND_RETURN(XCATALOG_GetPropNumber(hCat, hProg, E_XCATALOG_PROP_LOGICAL_CHANNEL, 
		(XULONG*)&details.serviceKey));
    // Apparently the properties below are not supported
    //CHECK_STATUS_AND_RETURN(XCATALOG_GetPropNumber(hCat, hProg, E_XCATALOG_PROP_START_TIME_EXTENSION, &tmp));
    //details.startGuardTime = tmp;
    //CHECK_STATUS_AND_RETURN(XCATALOG_GetPropNumber(hCat, hProg, E_XCATALOG_PROP_END_TIME_EXTENSION, &tmp));
    //details.endGuardTime = tmp;
    details.startGuardTime = 0;
    details.endGuardTime = 0;

    CHECK_STATUS_AND_RETURN(XCATALOG_GetPropString(hCat, hProg, E_XCATALOG_PROP_EVENT_NAME, details.title));
    return true;
}


bool PscAdapter::getDirectory(tXCatalogHandle hCat,
                              tXProgramHandle hProg,
                              XUCHAR* dir) {
	if (XPROGHANDLE_ILLEGAL == hProg) {
		return false;
	}
    CHECK_STATUS_AND_RETURN(XCATALOG_GetPropString(hCat, hProg, E_XCATALOG_PROP_FILE_NAME, dir));
    return true;
}

bool PscAdapter::setArchiveStatus(tXCatalogHandle hCat, 
								  tXProgramHandle hProg, 
								  unsigned short status,
								  unsigned short msgCode) {
	if (XPROGHANDLE_ILLEGAL == hProg) {
		return false;
	}

    CHECK_STATUS_AND_RETURN(XCATALOG_SetPropNumber(hCat, hProg, XARC_STATUS_PROP, (XULONG)status));

	return notifyApp(msgCode);
}


bool PscAdapter::getArchiveStatus(tXCatalogHandle hCat, 
								  tXProgramHandle hProg, 
								  unsigned short* status) {
	  if (XPROGHANDLE_ILLEGAL == hProg) {
		  return false;
	  }

	  CHECK_STATUS_AND_RETURN(XCATALOG_GetPropNumber(hCat, hProg, XARC_STATUS_PROP, (XULONG*)status));

	  return true;
}

bool PscAdapter::getFileSize(tXCatalogHandle hCat, 
							 tXProgramHandle hProg, 
							 unsigned long* fsize) {
	 if (XPROGHANDLE_ILLEGAL == hProg) {
		 return false;
	 }

	 CHECK_STATUS_AND_RETURN(XCATALOG_GetPropNumber(hCat, hProg, E_XCATALOG_PROP_PROGRAM_SIZE_KB, fsize));
	 (*fsize) *= 1024;
	 return true;
}




bool PscAdapter::notifyApp(unsigned short msgCode) {
	optv_message mymsg;

	mymsg.oclass = MSG_CLASS_USER;
	mymsg.type = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	mymsg.info.c[0] = (unsigned char)msgCode;

	app_post_message(&mymsg);

	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()/100);
	return true;
}

bool PscAdapter::setOpCode(tXCatalogHandle hCat, 
						   tXProgramHandle hProg,
						   unsigned short opCode) {
	if (XPROGHANDLE_ILLEGAL == hProg) {
		return false;
	}

    CHECK_STATUS_AND_RETURN(XCATALOG_SetPropNumber(hCat, hProg, XARC_OPCODE_PROP, (XULONG)opCode));
	return notifyApp(E_PROGRESS_UPDATE);
}

bool PscAdapter::getOpCode(tXCatalogHandle hCat, 
						   tXProgramHandle hProg,
						   unsigned short* opCode) {
	if (XPROGHANDLE_ILLEGAL == hProg) {
		return false;
	}

    CHECK_STATUS_AND_RETURN(XCATALOG_GetPropNumber(hCat, hProg, XARC_OPCODE_PROP, (XULONG*)opCode));
	return true;

}


bool PscAdapter::setProgress(tXCatalogHandle hCat, 
				 tXProgramHandle hProg,
				 unsigned short percent) {
	return setOpCode(hCat, hProg, percent);
}
