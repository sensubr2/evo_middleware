#ifndef PLAY_EVENT_PROCESSOR_H
#define PLAY_EVENT_PROCESSOR_H


#include <framework/inc/eventProcessor.h>
#include <framework/inc/compactor.h>
#include <play/inc/playState.h>


class PlayEP : public EventProcessor{
public:
	PlayEP();
	virtual void ProcessEvent   (const char *descriptor);
	virtual void   ProcessNotification(unsigned short message);
	PlayStateBase *GetCurrentState() const { return state_; }
	void		   SetCurrentState(PlayStateBase *s){state_ = s;}

private:
	PlayStateBase     *state_;

};

#endif

