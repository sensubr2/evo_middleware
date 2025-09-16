#ifndef _INCLUDE_CTMASSETCOMPONENTSTATE_HPP_
#define _INCLUDE_CTMASSETCOMPONENTSTATE_HPP_

#include <Singleton.hpp>

namespace CTM_NS {
 
    class CTMAssetComponent;

    class CTMAssetComponentState {
    public:
        virtual ~CTMAssetComponentState();
        virtual XSTATUS download(CTMAssetComponent* context);
		virtual XSTATUS stop(CTMAssetComponent* context);
		virtual XSTATUS stopped(CTMAssetComponent* context);
		virtual XSTATUS started(CTMAssetComponent* context);
        virtual XSTATUS close(CTMAssetComponent* context);
        virtual XSTATUS complete(CTMAssetComponent* context, 
            XI64 byteCount);
		virtual XSTATUS failure(CTMAssetComponent* context, XSTATUS reason);
		virtual XSTATUS failureInCTM(CTMAssetComponent* context, XSTATUS reason);
		virtual XSTATUS progress(CTMAssetComponent* context,
			XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes);
	protected:
		XSTATUS lastError;
		CTMAssetComponentState();
    };


	/************************************************************************/
	/* CTMAssetComponentEmptyClass                                         */
	/************************************************************************/

    class CTMAssetComponentEmptyClass : public CTMAssetComponentState {
    public:
        virtual XSTATUS download(CTMAssetComponent* context);
        virtual XSTATUS close(CTMAssetComponent* context);
    protected:
        CTMAssetComponentEmptyClass(); 
    };

    typedef Singleton<CTMAssetComponentEmptyClass> CTMAssetComponentEmpty; 

	/************************************************************************/
	/* CTMAssetComponentDownloading                                         */
	/************************************************************************/

    class CTMAssetComponentDownloadingClass : public CTMAssetComponentState {
    public:
        virtual XSTATUS complete(CTMAssetComponent* context, 
            XI64 byteCount);
		virtual XSTATUS progress(CTMAssetComponent* context,
			XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes);
		virtual XSTATUS stop(CTMAssetComponent* context);
		virtual XSTATUS started(CTMAssetComponent* context);

    protected:
        CTMAssetComponentDownloadingClass();
    };

    typedef Singleton<CTMAssetComponentDownloadingClass> CTMAssetComponentDownloading;

	/************************************************************************/
	/* CTMAssetComponentCompleteClass                                         */
	/************************************************************************/

    class CTMAssetComponentCompleteClass : public CTMAssetComponentState {
	public:
		virtual XSTATUS download(CTMAssetComponent* context);
    protected:
        CTMAssetComponentCompleteClass();
    };

    typedef Singleton<CTMAssetComponentCompleteClass> CTMAssetComponentComplete;
	

	//////////////////////////////////////////////////////////////////////////
	// New states added to state machine as a result to ctmasset state machine 
	// changes (stop feature).
	//////////////////////////////////////////////////////////////////////////
	
	/************************************************************************/
	//  Class CTMAssetComponentStoppingClass
	//	Represents stopping state in CTMAssetComponent state machine                                                                    
	/************************************************************************/
	class CTMAssetComponentStoppingClass : public CTMAssetComponentState {
	public:
		virtual XSTATUS stopped(CTMAssetComponent* context);
		virtual XSTATUS complete(CTMAssetComponent* context, 
			XI64 byteCount);
	protected:
		CTMAssetComponentStoppingClass();
	};
	typedef Singleton<CTMAssetComponentStoppingClass> CTMAssetComponentStopping;


	/************************************************************************/
	//  Class CTMAssetComponentFailureClass
	//	Represents failure state in CTMAssetComponent state machine                                                                    
	/************************************************************************/
	class CTMAssetComponentFailureClass : public CTMAssetComponentState {
	public:
		virtual XSTATUS stopped(CTMAssetComponent* context);
		virtual XSTATUS complete(CTMAssetComponent* context, 
			XI64 byteCount);
	protected:
		CTMAssetComponentFailureClass();
	};
	typedef Singleton<CTMAssetComponentFailureClass> CTMAssetComponentFailure;


	/************************************************************************/
	//  Class CTMAssetComponentAlreadyComplete
	//	Represents already complete state.
	/************************************************************************/

	class CTMAssetComponentAlreadyCompleteClass : public CTMAssetComponentState {
	public:
		virtual XSTATUS download(CTMAssetComponent* context);
	protected:
		CTMAssetComponentAlreadyCompleteClass();
	};
	typedef Singleton<CTMAssetComponentAlreadyCompleteClass> CTMAssetComponentAlreadyComplete;


	/************************************************************************/
	//  Class CTMAssetComponentDoneClass
	//	Represents Done state in CTMAssetComponent state machine                                                                    
	/************************************************************************/
	
	class CTMAssetComponentDoneClass : public CTMAssetComponentState {
	public:
		virtual XSTATUS download(CTMAssetComponent* context);
	protected:
		CTMAssetComponentDoneClass();
	};
	typedef Singleton<CTMAssetComponentDoneClass> CTMAssetComponentDone;

}

#endif /* _INCLUDE_CTMASSETCOMPONENTSTATE_HPP_ */
