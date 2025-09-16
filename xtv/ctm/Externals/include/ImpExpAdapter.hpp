#ifndef _INCLUDE_IMPEXPADAPTER_HPP_
#define _INCLUDE_IMPEXPADAPTER_HPP_

#include "ct_types.h"
#include "propbag.h"
#include "xtv.h"
#include "ctm_common.h"
#include "impexp.h"

namespace NDS_NS {

	//typedef unsigned int IMPEXP_ChunkId;

	enum ImpExpEventType {
		IE_EVT_POSTPROCESS_COMPLETE,
		IE_EVT_POSTPROCESS_FAILED,
		IE_EVT_SET_PROGRESS_RATE,
		IE_EVT_ABORT_COMPLETE
	};
	struct ImpExpEvent {
		ImpExpEventType type;
		void* payload;
	};

	class ImpExpListener {
	public:
		virtual ~ImpExpListener() {}
		virtual void notify(ImpExpEvent) = 0;
	};

	class ImpExpSession {
	public:
		ImpExpSession(IMPEXP_HANDLE handle, XPROGRAM_ID progId, CTM_SESSION_HANDLE ctmSessionHandle, ImpExpListener* listener);		
		
		bool getSessionHandle(IMPEXP_HANDLE* handle);
		bool getProgramId(XPROGRAM_ID* progId);
		bool getDestinationLocator(XLOCATOR* xlocator);		
		XSTATUS getFileInfo(IMPEXP_AssetFileType type, char* path, XI64* fileSize);		

		void setListener(ImpExpListener* listener);//change a listener to an existing session
		void setCtmSessionHandle(CTM_SESSION_HANDLE ctmSessionHandle);

		// metadata processing
		XSTATUS startingMetadataImport(XI64 contentFileSize);
		XSTATUS finishedMetadataImport();
		XSTATUS stopMetadataImport(IMPEXP_SESSION_CALLBACK ie_callback, void* tag);
		XSTATUS getMetadataState(_IMPEXP_MD_STATE* state);
		
		// content processing
		XSTATUS startingContentImport(XI64 contentFileSize);
		XSTATUS finishedContentImport();
		XSTATUS stopContentImport(IMPEXP_SESSION_CALLBACK ie_callback, void* tag);
		XSTATUS failedContentImport();  // CTM intimates to ImpExp about content failure when there is multiple tries from MSP
		bool contentImportProgress(CT_size_t bytesComplete);

		bool abort();
		bool close();

		void* operator new(size_t block_size);
		void operator delete(void* mem_block);

	private:
		bool init(IMPEXP_HANDLE handle, XPROGRAM_ID progId, ImpExpListener* listener);
		
		IMPEXP_HANDLE impExpHandle_;
		XPROGRAM_ID progId_;
		CTM_SESSION_HANDLE ctmSessionHandle_;
		ImpExpListener* ImpExpListener_;
	};

	enum ImpexpSessionDefs {
		IMPEXP_SESSION_TABLE_SIZE = 4
	};

	class ImpExp {
	public:
		static ImpExp* getInstance();
		bool createSession(XPROGRAM_ID progID, 
							CTM_SESSION_HANDLE ctmSessionHandle,
							ImpExpListener* listener,
							ImpExpSession** session);
		
		bool getSession(IMPEXP_HANDLE handle,						
						ImpExpSession** session,
						CTM_SESSION_HANDLE ctmSessionHandle = CTM_SESSION_HANDLE_ILLEGAL);
									
		bool releaseSession(ImpExpSession* session);

	private:
		ImpExp() {}
		ImpExp(const ImpExp&) {}
		ImpExp& operator=(const ImpExp&) {
			return *this;
		}

        bool createSessionObject(IMPEXP_HANDLE handle,
            XPROGRAM_ID progID,
 			CTM_SESSION_HANDLE ctmSessionHandle,
           ImpExpListener* listener,
            ImpExpSession** session);

		typedef PropertyBag<IMPEXP_HANDLE, ImpExpSession*, IMPEXP_SESSION_TABLE_SIZE>
			IESessions;
		IESessions sessions;
	};

}
#endif /* _INCLUDE_IMPEXPADAPTER_HPP_ */
