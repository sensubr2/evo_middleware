/*****************************************************************************\
Copyright (C) 2007  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose: Define the CTM listeners parameter bag classes.

\*****************************************************************************/

#ifndef _INCLUDE_CTMLISTENERSPARAMBAG_H_
#define _INCLUDE_CTMLISTENERSPARAMBAG_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtv.h"
#include "ct_types.h"
#include <string.h>

namespace CTM_NS {

	#define MAX_EXTENDED_INFO_ITEMS		1 

	struct ExtendedInfoItem {
		CTM_NFY_EXT_INFO_TYPE	type;
		CTM_NFY_EXT_INFO_VAL	val;
	};

	/* CTMListenerNotifyParamBag class represents a bag of notification's attributes.
	This bag is used both for a state notification and a progress notification,
	although some attributes are relevant only to one type of notifications and not to the other.
	In order to know which attributes were set and which were not - the class holds a boolean variable
	per attribute. Getter functions return false if the requested attribute was not set.
	A handle to this class is sent to a listener-callback upon notification */
	class CTMListenerNotifyParamBag
	{
	public:
		CTMListenerNotifyParamBag() { clean(); };

		//reset all attributes
		void clean() {
			isCurrByteSet = false;
			isPrevByteSet = false;
			isCurrTimeSet = false;
			isPrevTimeSet = false;
			isFileByteSet = false;
			isUserDataSet = false;
			isErrorCodeSet = false;
			isSessionHandleSet = false;

			//give default values to attributes
			XI64SetLong(&currByteCount_, 0, 0);
			XI64SetLong(&prevByteCount_, 0, 0);
			XI64SetLong(&fileByteCount_, 0, 0);
			currTimeStamp_ = XDURATION_NULL;
			prevTimeStamp_ = XDURATION_NULL;
			userData_ = 0;
			errorCode_ = XSTATUS_OK;
			numInfoItems_ = 0;
			sessionHandle_ = CTM_SESSION_HANDLE_ILLEGAL;
		};

		//Setter functions
		void setProgressData(XI64 currByteCount, XI64 prevByteCount, 
			XDURATION currTimeStamp, XDURATION prevTimeStamp, XI64 fileByteCount)
		{
			XI64Set(&currByteCount_,&currByteCount);
			XI64Set(&prevByteCount_,&prevByteCount);
			currTimeStamp_ = currTimeStamp;
			prevTimeStamp_ = prevTimeStamp;
			XI64Set(&fileByteCount_,&fileByteCount);

			isCurrByteSet = true;
			isPrevByteSet = true;
			isCurrTimeSet = true;
			isPrevTimeSet = true;
			isFileByteSet = true;
		};
		void setFileByteCount(XI64 fileByteCount)
		{
			XI64Set(&fileByteCount_,&fileByteCount);
			isFileByteSet = true;
		};
		void setUserData(XULONG userData)
		{
			userData_ = userData;
			isUserDataSet = true;
		};
		void setErrorCode(CTM_TRANSFER_ERROR errorCode)
		{
			errorCode_ = errorCode;
			isErrorCodeSet = true;
		};
		bool addExtendedInfoItem(CTM_NFY_EXT_INFO_TYPE extInfoType, CTM_NFY_EXT_INFO_VAL extInfoVal)
		{
			ExtendedInfoItem info;
			bool stat = false;

			if (numInfoItems_ < MAX_EXTENDED_INFO_ITEMS) {
				info.type = extInfoType;
				//copy value
				if (extInfoType == E_CTM_LISTENER_NFY_URL_REDIRECTION) {
					strcpy(info.val.pUrlRedirection, extInfoVal.pUrlRedirection);
				}
				else {
					info.val = extInfoVal;
				}
				//add item to list
				extendedInfoList_[numInfoItems_] = info;
				numInfoItems_++;
				stat = true;
			}
			return stat;
		};
		void setSessionHandle(CTM_SESSION_HANDLE sessionHandle)
		{
			sessionHandle_ = sessionHandle;
			isSessionHandleSet = true;
		};

		//Getter functions
		bool	getCurrByteCount(XI64 &currByteCount)
		{
			XI64Set(&currByteCount,&currByteCount_);
			return isCurrByteSet;
		};

		bool	getPrevByteCount(XI64 &prevByteCount)
		{
			XI64Set(&prevByteCount,&prevByteCount_);
			return isPrevByteSet;
		};

		bool	getCurrTimeStamp(XDURATION &currTimeStamp)
		{
			currTimeStamp = currTimeStamp_;
			return isCurrTimeSet;
		};

		bool	getPrevTimeStamp(XDURATION &prevTimeStamp)
		{
			prevTimeStamp = prevTimeStamp_;
			return isPrevTimeSet;
		};

		bool	getFileByteCount(XI64 &fileByteCount)
		{
			XI64Set(&fileByteCount,&fileByteCount_);
			return isFileByteSet;
		};

		bool	getUserData(XULONG &userData)
		{
			userData = userData_;
			return isUserDataSet;
		};

		bool	getSessionHandle(CTM_SESSION_HANDLE &sessionHandle)
		{
			sessionHandle = sessionHandle_;
			return isSessionHandleSet;
		};

		bool	getErrorCode(CTM_TRANSFER_ERROR& errorCode)
		{
			errorCode = errorCode_;
			return isErrorCodeSet;
		};

		bool	getExtendedInfo(CTM_NFY_EXT_INFO_TYPE infoType,	CTM_NFY_EXT_INFO_VAL& pExtendedInfo)
		{
			bool bFound = false;
			for (int i=0; i<numInfoItems_; i++) {
				if (extendedInfoList_[i].type == infoType) {
					if (infoType == E_CTM_LISTENER_NFY_URL_REDIRECTION) {
						strcpy(pExtendedInfo.pUrlRedirection, extendedInfoList_[i].val.pUrlRedirection);
					}
					else {
						pExtendedInfo = extendedInfoList_[i].val;
					}
					bFound = true;
					break;
				}
			}
			return bFound;
		};

	private:
		XI64	currByteCount_;
		XI64	prevByteCount_;
		XDURATION	currTimeStamp_;
		XDURATION	prevTimeStamp_;
		XI64	fileByteCount_;
		XULONG	userData_;
		CTM_TRANSFER_ERROR	errorCode_;
		ExtendedInfoItem	extendedInfoList_[MAX_EXTENDED_INFO_ITEMS];
		int		numInfoItems_;
		CTM_SESSION_HANDLE	sessionHandle_;

		bool	isCurrByteSet;
		bool	isPrevByteSet;
		bool	isCurrTimeSet;
		bool	isPrevTimeSet;
		bool	isFileByteSet;
		bool	isUserDataSet;
		bool	isErrorCodeSet;
		bool	isSessionHandleSet;
	};


	/* CTMListenerRequestParamBag class represents listener's attributes.
	The listener's owner set values to these attributes and the CTM get them.
	This bag is used both for a state listener and a progress listener,
	although some attributes are relevant only to one type of notifications and not to the other.
	In order to know which attributes were set and which were not - the class holds a boolean variable
	per attribute. Getter functions return false if the requested attribute was not set.*/
	class CTMListenerRequestParamBag
	{
	public:
		CTMListenerRequestParamBag() { init(); };

		void init()
		{
			minDuration_ = XDURATION_NULL;
			maxDuration_ = XDURATION_NULL;
			byteThreshold_ = 0;
			userData_ = 0;
		};
		
		//Setter functions
		void setByteThreshold(XULONG byteThreshold)
		{
			byteThreshold_ = byteThreshold;
		}

		void setMinDuration(XDURATION minDuration)
		{
			minDuration_ = minDuration;
		}

		void setMaxDuration(XDURATION maxDuration)
		{
			maxDuration_ = maxDuration;
		}

		void setUserData(XULONG userData)
		{
			userData_ = userData;
		};

		//Getter functions
		bool getProgressReqParams(XDURATION &minDuration, XDURATION &maxDuration,
			XULONG &byteThreshold)
		{
			minDuration = minDuration_;
			maxDuration = maxDuration_;
			byteThreshold = byteThreshold_;
			return ((byteThreshold_ > 0) || (minDuration > 0) || (maxDuration > 0));
		};

		bool getUserData(XULONG &userData)
		{
			userData = userData_;
			return (userData_ != 0);
		};

	private:
		XDURATION	minDuration_;
		XDURATION	maxDuration_;
		XULONG		byteThreshold_;
		XULONG		userData_;
	};


}; /* namespace CTM_NS */

#endif 


