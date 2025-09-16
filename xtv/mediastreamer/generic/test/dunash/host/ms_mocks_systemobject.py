import ms_dunash_constants

class MsMocksSystemObject(object):

    global ok_stat
    ok_stat = ms_dunash_constants.constants['SYSTEMOBJECT_STATUS_OK']

    m_ObjectTypeDictionary = {}
    m_ObjectPropDictionary = {}	
    m_Handle = 0
 
    #def __init__(self):
	#self.locatorsTypeDictionary = {}
	#self.locatorsPropDictionary = {}
	#self.m_Handle = 0

    def SYSTEMOBJECT_Create(self, sys_object_type):
        #print "SYSTEMOBJECT_Create - m_Handle is: %d" % (self.m_Handle)
        self.m_ObjectTypeDictionary[self.m_Handle] = sys_object_type
        self.m_ObjectPropDictionary[self.m_Handle] = {}
        self.m_Handle += 1
        return (ok_stat, {"sys_object_handle":(self.m_Handle-1)})
	
    def SYSTEMOBJECT_GetInteger(self, sys_object_handle, property_id):
	#print "SYSTEMOBJECT_GetInteger Handle: %d" % (sys_object_handle)
	if (self.m_ObjectPropDictionary.get(sys_object_handle,0) == 0):
            print "SYSTEMOBJECT_GetInteger Error: Handle %d does not exist" % (sys_object_handle)
        #elif (self.m_ObjectPropDictionary[sys_object_handle].get(property_id,0) == 0):
          #  print "SYSTEMOBJECT_GetInteger Error: Handle %d does not contain prop %s" % (sys_object_handle, property_id)
        else:
            prop_val = self.m_ObjectPropDictionary[sys_object_handle][property_id]
	#print "SYSTEMOBJECT_GetInteger property_id: %d, prop_value %d" % (property_id, prop_val)
        return (ok_stat, {"prop_value":prop_val})
  
    def SYSTEMOBJECT_SetInteger(self, sys_object_handle, property_id, prop_value):
	#print "SYSTEMOBJECT_SetInteger Handle: %d" % (sys_object_handle)
	#print "SYSTEMOBJECT_SetInteger property_id: %d, prop_value %d" % (property_id, prop_value)
        if (self.m_ObjectPropDictionary.get(sys_object_handle,0) != 0):
            self.m_ObjectPropDictionary[sys_object_handle][property_id] = prop_value
        else:
            print "SYSTEMOBJECT_SetInteger Error: Handle %d does not exist" % (sys_object_handle)	
        return (ok_stat)
		
    def SYSTEMOBJECT_SetString(self, sys_object_handle, property_id, prop_value):
        if (self.m_ObjectPropDictionary.get(sys_object_handle,0) != 0):
            self.m_ObjectPropDictionary[sys_object_handle][property_id] = prop_value
        else:
            print "SYSTEMOBJECT_SetString Error: Handle %d does not exist" % (sys_object_handle)	
        return (ok_stat)
   
    def SYSTEMOBJECT_GetString(self, sys_object_handle, property_id):
	if (self.m_ObjectPropDictionary.get(sys_object_handle,0) == 0):
            print "SYSTEMOBJECT_GetString Error: Handle %d does not exist" % (sys_object_handle)
        else:
            prop_val = self.m_ObjectPropDictionary[sys_object_handle][property_id]
        return (ok_stat, {"prop_value":prop_val})
  
    def SYSTEMOBJECT_SetByteArray(self, sys_object_handle, property_id, byte_array, num_bytes):
        if (self.m_ObjectPropDictionary.get(sys_object_handle,0) != 0):
            self.m_ObjectPropDictionary[sys_object_handle][property_id] = byte_array
        else:
            print "SYSTEMOBJECT_SetByteArray Error: Handle %d does not exist" % (sys_object_handle)	
        return (ok_stat)										
   
    def SYSTEMOBJECT_GetByteArray(self, sys_object_handle, property_id, max_array_size):
	#print "SYSTEMOBJECT_GetByteArray Handle: %d" % (sys_object_handle)
	#print "Prop Dictionary:"
	#print self.m_ObjectPropDictionary
	#print "Second :"
	#print self.m_ObjectPropDictionary[sys_object_handle]
	if (self.m_ObjectPropDictionary.get(sys_object_handle,0) == 0):
            print "SYSTEMOBJECT_GetByteArray Error: Handle %d does not exist" % (sys_object_handle)
        #elif (self.m_ObjectPropDictionary[sys_object_handle].get(property_id,0) == 0):
        #    print "SYSTEMOBJECT_GetByteArray Error: Handle %d does not contain prop %s" % (sys_object_handle, property_id)
        else:
            #print "Third:" 
            #print self.m_ObjectPropDictionary[sys_object_handle][property_id]
            #print "Length:"
            #print len(self.m_ObjectPropDictionary[sys_object_handle][property_id])
            prop_val = self.m_ObjectPropDictionary[sys_object_handle][property_id]
        #print "SYSTEMOBJECT_GetByteArray property_id: %d, prop_value %s, prop len: %d" % (property_id, prop_val, len(prop_val))
        return (ok_stat, {"byte_array":prop_val,"array_size":(len(prop_val)+1)})		


    def SYSTEMOBJECT_GetType(self, sys_object_handle):
	#print "SYSTEMOBJECT_GetType Handle: %d" % (sys_object_handle)
        if (self.m_ObjectTypeDictionary.get(sys_object_handle,0) == 0):
            print "SYSTEMOBJECT_GetType Error: Handle %d does not exist" % (sys_object_handle)
        else:
            obj_type = self.m_ObjectTypeDictionary[sys_object_handle]
	#print "SYSTEMOBJECT_GetType Type: %d" % (obj_type)
        return (ok_stat, {"sys_object_type":obj_type})	

  
    def SYSTEMOBJECT_Delete(self, sys_object_handle):
        return (ok_stat)
        
        
