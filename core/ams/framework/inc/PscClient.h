#ifndef PSC_CLIENT_H_
#define PSC_CLIENT_H_

#include <framework/inc/notifier.h>
#include <framework/inc/PscAdapter.h>



class PscClient : public Notifier{
public:
	static PscClient* GetInstance();
	void Init(const int xclient_msg_group = F_XCLIENT_MSG_GROUP_ALL);
	static XSTATUS xclient_notify(XCLIENT_ID client, XCLIENT_notifyParams *params);
	static XCLIENT_ID GetClientId(){return clientId_;}
	void InitPvr();
private:
	PscClient(){}
	static XCLIENT_ID clientId_;
};


#endif

