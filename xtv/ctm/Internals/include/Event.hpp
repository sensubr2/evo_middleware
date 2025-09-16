#ifndef _INCLUDE_EVENT_HPP_
#define _INCLUDE_EVENT_HPP_

#include "Queue.hpp"

namespace NDS_NS {
	/** @brief The Active object event - abstract class to be used for events generated 
		from methods.
	*/
	class Event {
	public:
		/** @brief destructor */
		virtual ~Event();
		 
		virtual bool call(char* msg) = 0;

	protected:
		/** @brief Default constructor */
		Event() {}
		virtual Queue* getQueue() = 0;
	private:
		/** @brief Copy constructor */
		Event(const Event& ev) {}
		/** @brief Assignment operator */
		Event& operator=(const Event&) { return *this; }

	};

}
#endif /* _INCLUDE_EVENT_HPP_ */
