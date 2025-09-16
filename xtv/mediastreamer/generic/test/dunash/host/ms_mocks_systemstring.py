import ms_dunash_constants
import logging
    
class MsMocksSystemstring(object):
                  
    global ok_stat
    ok_stat = ms_dunash_constants.constants['SYSTEMSTRING_STATUS_OK']
    
    m_StringDictionary = {}
    m_Handle = 0
		
    def SYSTEMSTRING_Create(self, encodedString, byteLength, encoding, language, clonable ):
        logging.debug("SYSTEMSTRING_Create - m_Handle is: %d", self.m_Handle)
        self.m_StringDictionary[self.m_Handle] = encodedString
        self.m_Handle += 1
        return (ok_stat, {"handle":(self.m_Handle-1)})
 
    def SYSTEMSTRING_GetBytes(self, handle, encoding, maxLength):
	if (self.m_StringDictionary.get(handle,0) == 0):
            logging.debug("SYSTEMSTRING_GetBytes Error: Handle %d does not exist", handle)
        else:
            string_val = self.m_StringDictionary[handle]
	logging.debug("SYSTEMSTRING_GetBytes Returning String: %s", string_val)
        return (ok_stat, {"actualLength":(len(string_val)+1),"buffer":string_val})		
