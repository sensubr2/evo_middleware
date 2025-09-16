import ms_dunash_constants
import logging
    
class MsMocksSystemlocator(object):
                  
    global ok_stat
    ok_stat = ms_dunash_constants.constants['SYSTEMLOCATOR_STATUS_OK']
    
    m_LocatorsTypeDictionary = {}
    m_LocatorsPropDictionary = {}	
    m_Handle = 0
 

    def SYSTEMLOCATOR_CreateEmpty(self, protocol, type):
        logging.debug("SYSTEMLOCATOR_CreateEmpty - m_Handle is: %d", self.m_Handle)
        self.m_LocatorsTypeDictionary[self.m_Handle] = type
        self.m_LocatorsPropDictionary[self.m_Handle] = {}
        self.m_Handle += 1
        return (ok_stat, {"handle":(self.m_Handle-1)})
		
    def SYSTEMLOCATOR_Create(self, external_representationPtr):
        logging.debug("SYSTEMLOCATOR_Create - m_Handle is: %d", self.m_Handle)
        self.m_LocatorsTypeDictionary[self.m_Handle] = external_representationPtr
        self.m_LocatorsPropDictionary[self.m_Handle] = {}
        self.m_Handle += 1
        return (ok_stat, {"handlePtr":(self.m_Handle-1)})
        
		
    def SYSTEMLOCATOR_SetStringProperty(self, handle, property_id, property_value):	
        if (self.m_LocatorsPropDictionary.get(handle,0) != 0):
            self.m_LocatorsPropDictionary[handle][property_id] = property_value
        else:
            print "SYSTEMLOCATOR_SetStringProperty Error: Handle %d does not exist" % (handle)
        return (ok_stat, {"handle":self.m_Handle})	
	
    def SYSTEMLOCATOR_GetStringProperty(self, handle, property_id, max_size):
	if (self.m_LocatorsPropDictionary.get(handle,0) == 0):
            logging.debug("SYSTEMLOCATOR_GetStringProperty Error: Handle %d does not exist", handle)
        elif (self.m_LocatorsPropDictionary[handle].get(property_id,0) == 0):
            logging.debug("SYSTEMLOCATOR_GetStringProperty Error: Handle %d does not contain prop %s", handle, property_id)
        else:
            prop_val = self.m_LocatorsPropDictionary[handle][property_id]
        return (ok_stat, {"property_value":prop_val})
		
    def SYSTEMLOCATOR_SetIntegerProperty(self, handle, property_id, property_value):	
        if (self.m_LocatorsPropDictionary.get(handle,0) != 0):
            self.m_LocatorsPropDictionary[handle][property_id] = property_value
        else:
            logging.debug("SYSTEMLOCATOR_SetIntegerProperty Error: Handle %d does not exist", handle)
        return (ok_stat, {"handle":self.m_Handle})	
	
    def SYSTEMLOCATOR_GetIntegerProperty(self, handle, property_id):
	if (self.m_LocatorsPropDictionary.get(handle,0) == 0):
            logging.debug("SYSTEMLOCATOR_GetIntegerProperty Error: Handle %d does not exist", handle)
        #elif (self.m_LocatorsPropDictionary[handle].get(property_id,0) == 0):
        #    print "SYSTEMLOCATOR_GetIntegerProperty Error: Handle %d does not contain prop %d" % (handle, property_id)
        else:
            prop_val = self.m_LocatorsPropDictionary[handle][property_id]
        return (ok_stat, {"property_value":prop_val})		
	
    def SYSTEMLOCATOR_GetType(self, handle):
        if (self.m_LocatorsTypeDictionary.get(handle,0) == 0):
            logging.debug("SYSTEMLOCATOR_GetType Error: Handle %d does not exist", handle)
        else:
            loc_type = self.m_LocatorsTypeDictionary[handle]
        return (ok_stat, {"locator_type":loc_type})	
	

    
    

 
