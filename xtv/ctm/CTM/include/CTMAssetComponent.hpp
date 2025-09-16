#ifndef _INCLUDE_CTMASSETCOMPONENT_HPP_
#define _INCLUDE_CTMASSETCOMPONENT_HPP_

#include "CTMSessionServant.hpp"
#include "CTMAssetComponentState.hpp"

namespace CTM_NS {

    class CTMAssetComponent {
    public:
        CTMAssetComponent(CTMSessionServant* session, CTMAssetComponentState* initState);
        virtual ~CTMAssetComponent();

		void init();
        XSTATUS download();
		XSTATUS stop();
		XSTATUS stopped();
		XSTATUS started();
        XSTATUS close();
        XSTATUS complete(XI64 byteCount);
        XSTATUS failure(XSTATUS reason);
		XSTATUS	failureInCTM(XSTATUS reason);
		XSTATUS progress(XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes);

        virtual XSTATUS startComponent() = 0;
		virtual XSTATUS stopComponent() = 0;
        virtual XSTATUS endComponent() = 0;
		virtual XSTATUS notifyStarted() = 0;
		virtual XSTATUS notifyProgress(XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes) = 0;
        virtual XSTATUS notifyFailure(XSTATUS reason) = 0;
        virtual CTM_CONTENT_TYPE getType() const = 0;
        virtual XSTATUS getNextItem(CTMTransferItemImp** item) = 0;
        virtual XSTATUS openItem(CTMTransferItemImp* it) = 0;
        virtual XSTATUS closeItem() = 0;
		virtual XSTATUS stopItem() = 0;
        void setState(CTMAssetComponentState* state);
        CTMAssetComponentState* getInitialState();
    protected: 
        CTMAssetComponentState* state_;
        CTMSessionServant* session_;
        virtual bool isComplete() = 0;
    };

    class CTMMediaComponent : public CTMAssetComponent {
    public:
        CTMMediaComponent(CTMSessionServant* session);
        virtual XSTATUS startComponent();
		virtual XSTATUS stopComponent();
        virtual XSTATUS endComponent();
		virtual XSTATUS notifyStarted();
		virtual XSTATUS notifyProgress(XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes);
		virtual XSTATUS notifyFailure(XSTATUS reason);
        virtual CTM_CONTENT_TYPE getType() const;
		virtual XSTATUS getNextItem(CTMTransferItemImp** item);
        virtual XSTATUS openItem(CTMTransferItemImp* it);
        virtual XSTATUS closeItem();
		virtual XSTATUS stopItem();
        virtual bool isComplete();
    };


    class CTMIndexComponent: public CTMAssetComponent {
    public:
        CTMIndexComponent(CTMSessionServant* session);
        virtual XSTATUS startComponent();
		virtual XSTATUS stopComponent();
        virtual XSTATUS endComponent();
		virtual XSTATUS notifyStarted();
		virtual XSTATUS notifyProgress(XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes);
		virtual XSTATUS notifyFailure(XSTATUS reason);
        virtual CTM_CONTENT_TYPE getType() const;
		virtual XSTATUS getNextItem(CTMTransferItemImp** item);
        virtual XSTATUS openItem(CTMTransferItemImp* it);
        virtual XSTATUS closeItem();
		virtual XSTATUS stopItem();
        virtual bool isComplete();
    };

}

#endif /* _INCLUDE_CTMASSETCOMPONENT_HPP_ */
