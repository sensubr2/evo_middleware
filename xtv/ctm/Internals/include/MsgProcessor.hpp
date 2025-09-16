#ifndef _INCLUDE_MSGPROCESSOR_HPP_
#define _INCLUDE_MSGPROCESSOR_HPP_

namespace NDS_NS {
    class Event;
	/** @brief type of opcode for each event */
    typedef unsigned char OpcodeType;
	/** @brief Maximum number of opcodes */
    static const OpcodeType MAX_MSG_NUM = 32;

	/** @brief An opcode map single entry */
    struct OpcodeMap {
        OpcodeType opcode_; /**< @brief The opcode of that entry */
        Event* event_; /**< @brief The event object for handling that opcode. */
    };

 	/** @brief Processes messages and dispatches them to the correct Event for handling. */
   class MsgProcessor {
    public:
 		/** @brief Default constructor */
       MsgProcessor();
		/** @brief Processes a single message.
			@param[in] msg  Message to be processed.
			@return true if message successfully processes.
			@return false if failed to process message.
		*/
        bool processMsg(char* msg);
		/** @brief Register an event for a given opcode.
			@param[in] opcode  Opcode to register event for.
			@param[in] event  Event handler for the given opcode.
			@return true if event successfully registered.
			@return false if failed to register event.
		*/
        bool registerEvent(OpcodeType opcode, Event* event);

    private:
        OpcodeMap opcodeMap_[MAX_MSG_NUM];/**< @brief Maps between opcode and event handler */
        int nextFreeEntry_; /**< @brief Next free entry in opcode map. */

    private:
 		/** @brief Get opcode index in the map.
			@param[in] opcode opcode to search for.
			@return -1 if opcode not found.
			@return 0..MAX_MSG_NUM if opcode found.
		*/
       int getIndexOf(OpcodeType opcode);
    };
}


#endif /* _INCLUDE_MSGPROCESSOR_HPP_ */
