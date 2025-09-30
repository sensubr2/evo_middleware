#pragma once
#include "propbag.h"

namespace xArchiver {

    typedef unsigned long tSessionID;
    typedef unsigned char tOpCode;
    typedef unsigned short tPropID;

    class MessagePrinter;

    class Message {
    public:
        Message(tSessionID session, tOpCode opCode);
		~Message();
	
        tSessionID getSessionID();
        void setSessionID(tSessionID sid);

        tOpCode getOpCode();
        void setOpCode(tOpCode oc);

        bool getUShortProp(tPropID prop, unsigned short& value);
        bool setUShortProp(tPropID prop, unsigned short value);

        bool getULongProp(tPropID prop, unsigned long& value);
        bool setULongProp(tPropID prop, unsigned long value);

        bool getStringProp(tPropID prop, const unsigned char*& value);
        bool setStringProp(tPropID prop, const unsigned char* value);

        void clear();

		static const int MAX_PROP_COUNT = 10;

		//For testing puropses
		static unsigned char* strDuplicate(const unsigned char* s);
	private:
        tSessionID session_;
        tOpCode opCode_;
        typedef PropertyBag<tPropID, unsigned short, MAX_PROP_COUNT>  tShortPropBag;
        typedef PropertyBag<tPropID, unsigned long, MAX_PROP_COUNT>  tLongPropBag;
        typedef PropertyBag<tPropID, const unsigned char*, MAX_PROP_COUNT>  tStringPropBag;
        tShortPropBag shortPBag_;
        tLongPropBag longPBag_;
        tStringPropBag strPBag_;
        friend class MessagePrinter;
		void freeStringProps();
    };

    enum MessageOpCode {
        MSG_ACK = 0,
        MSG_ERROR = 1,
        MSG_SESSION_START = 2,
        MSG_SESSION_COMPLETE = 3,
        MSG_UPLOAD_REQUEST = 16,
        MSG_UPLOAD_METADATA = 17,
		MSG_UPLOAD_CHUNK = 18,
		MSG_DOWNLOAD_TRIGGER = 126, /* internal trigger msg */
		MSG_UPLOAD_TRIGGER = 127, /* internal trigger msg */
        MSG_DOWNLOAD_REQUEST = 28,
        MSG_DOWNLOAD_METADATA = 29,
		MSG_DOWNLOAD_CHUNK = 30
    };

    enum MessagePropertyID {
        PROP_ACK_OPCODE,
        PROP_ACK_DETAILS,
        PROP_ERROR_CODE,
        PROP_ERROR_MESSAGE,
        PROP_CLIENT_REQ,
        PROP_NOMINAL_TIME,
        PROP_SERVICE_KEY,
        PROP_START_GUARD_TIME,
        PROP_END_GUARD_TIME,
        PROP_REC_TITLE,
        PROP_SERVER_ADDR,
        PROP_SERVER_PORT,
        PROP_SERVER_FOLDER,
		PROP_CHUNK_NUM,
		PROP_CHUNK_ID,
		PROP_CHUNK_COMPLETE,
		PROP_CONTENT_ID,
		// Internal properties
		PROP_LOCAL_FOLDER,
		PROP_CATALOG_HANDLE,
		PROP_PROGRAM_HANDLE
    };

	enum TriggerOpcode {
		TRG_BACKUP,
		TRG_RESTORE,
		TRG_LOCAL_DELETE,
		TRG_CANCEL
	};


};

