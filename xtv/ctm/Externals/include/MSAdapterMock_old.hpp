#pragma once
#include "ms.h"

namespace NDS_NS {
	class MSAdapter {
	private:
		// private copy constructor and assignment operator to avoid object copying
		MSAdapter();
		MSAdapter(const MSAdapter&);
		MSAdapter& operator= (const MSAdapter&);
	public:
		static MSAdapter* getInstance();
		void registerStateNotifier(MSNFY_State notifier);
		void registerEOFNotifier(MSNFY_EOF notifier);
		void setCurrentState(XCONNECTION xcon, MS_ITEM_STATE state);
		void changeCurrentState();
		void complete(XCONNECTION xcon, unsigned int fileSize); 
		void progress(XCONNECTION xcon, unsigned int fileSize); 

		static DWORD WINAPI changeState(LPVOID);
	
	private:
		MSNFY_State stateNotifier_;
		MSNFY_EOF eofNotifier_;

		XCONNECTION xcon_;
		MS_ITEM_STATE state_;
	};

}
