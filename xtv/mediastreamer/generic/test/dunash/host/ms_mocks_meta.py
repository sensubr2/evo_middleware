import ms_dunash_constants
import csv 
from ctypes import c_longlong as ll
import logging

class MsMocksMeta(object):

    global ok_stat
    ok_stat = ms_dunash_constants.constants['META_SUCCESS']
    m_FileHandle = {}
    m_StreamIndex = 1
    m_RecordFile = 0
    m_RecordFileSize = 0

    def __init__(self):
        self.m_FileHandle = {}

    def MockAssignMetaFile(self, contextHandle):
	logging.debug("MockAssignMetaFile contextHandle: %d", contextHandle)
	if (self.m_FileHandle.get(contextHandle,0) == 0):
            if (contextHandle == 87654321):
                l_MetaFileName = 'currentRecording'
                logging.debug("Meta Mock New contextHandle using new recording meta file: %s", l_MetaFileName)
            else:
                l_MetaFileName = 'mdiStream' + str(self.m_StreamIndex)
                logging.debug("Meta Mock New contextHandle using new meta file: %s", l_MetaFileName)
                self.m_StreamIndex += 1
            self.m_FileHandle[contextHandle] = l_MetaFileName

        logging.debug("Meta Mock Using File: %s", self.m_FileHandle[contextHandle])			
        return (ok_stat)

    def MockMetaCreateRecordFile(self):
       	logging.debug("MockMetaCreateRecordFile")
        if (self.m_RecordFile != 0):
            logging.debug("Closing Previous record metadata file %s", self.m_RecordFile.name)
            self.m_RecordFile.close()
        self.m_RecordFileSize = 0
        self.m_RecordFile = open("./currentRecording.mdi", "wb")
        cur_packet=0
        cur_pts=2000
        cur_time=0
        self.m_RecordFile.write('{0},{1},{2}\n'.format(cur_packet,cur_pts,cur_time)) 			
        return (ok_stat) 

    def MockMetaUpdateRecordFile (self, a_AddedNumOfBytes):
        logging.debug("MockMetaUpdateRecordFile curr size: %d, add: %d", self.m_RecordFileSize, a_AddedNumOfBytes)
        self.m_RecordFileSize += a_AddedNumOfBytes
        cur_packet = self.m_RecordFileSize / 188
        cur_pts = 2000 + ((cur_packet / 20) * 3600)
        cur_time = ((cur_packet / 20) * 40)
        self.m_RecordFile.write('{0},{1},{2}\n'.format(cur_packet,cur_pts,cur_time))
        self.m_RecordFile.flush()
        return (ok_stat)

    def int32_to_int64(self,high,low):
        return (high << 32) | low
    
    def int64_to_int32(self,number):
        high = number >> 32
        low  = number & 0xFFFFFFFF
        return (high,low)

    def MetaMstGetSupportedFeatures(self, playConHandle):
        FeaturesVersions = 0
	FeaturesBitmask = 3
        return (ok_stat, {"pFeaturesVersion":FeaturesVersions,"pFeaturesBitmask":FeaturesBitmask})

    def MockMetaMstConvertTime(self, contextHandle,timeOrigin, time_offset_high, time_offset_low):
        time_offset = self.int32_to_int64(time_offset_high,time_offset_low)
        mdi_file = open('{0}.mdi'.format(self.m_FileHandle[contextHandle]),'rb')
        mdi_file_reader = csv.reader(mdi_file)
        mdi_file_dict = {}
        for row in mdi_file_reader:
            if int(row[2]) not in mdi_file_dict:
                mdi_file_dict[int(row[2])] = int(row[0])
        keys = mdi_file_dict.keys()

        if (timeOrigin == ms_dunash_constants.constants['META_ORIGIN_END']):
            time_offset = max(keys) - time_offset 

        closest_time_index = min(range(len(keys)), key=lambda i: abs(keys[i] - time_offset))

        ret_val = ok_stat
        if (time_offset > max(keys)):
            ret_val = ms_dunash_constants.constants['META_WARN_AFTER_END']
            
        if (time_offset < min(keys)):
            ret_val = ms_dunash_constants.constants['META_WARN_BEFORE_BEGIN']

        (NewTimeHigh,NewTimeLow)     = self.int64_to_int32(keys[closest_time_index])
        (NewPacketHigh,NewPacketLow) = self.int64_to_int32(mdi_file_dict[keys[closest_time_index]])

        mdi_file.close()
        return (ret_val, {"p_new_time_high":NewTimeHigh,"p_new_time_low":NewTimeLow,"p_new_packet_high":NewPacketHigh,"p_new_packet_low":NewPacketLow})	
		
    def MockMetaMstGetLastPacketAndTime(self, contextHandle):
        logging.debug("MockMetaMstGetLastPacketAndTime - Handle=%d, name=%s", contextHandle, self.m_FileHandle[contextHandle])
        mdi_file = open('{0}.mdi'.format(self.m_FileHandle[contextHandle]),'rb')
        mdi_file_reader = csv.reader(mdi_file)
        mdi_file_dict = {}
	ret_val = ok_stat
		
        for row in mdi_file_reader:
            mdi_file_dict[int(row[0])] = int(row[2])

        keys = mdi_file_dict.keys()
            
        (NewPacketHigh,NewPacketLow) = self.int64_to_int32(max(keys))
        (NewTimeHigh,NewTimeLow)     = self.int64_to_int32(mdi_file_dict[max(keys)])
        mdi_file.close()
        logging.debug("MockMetaMstGetLastPacketAndTime - Handle=%d, Time: [%d,%d], Packet [%d,%d]", contextHandle, NewTimeHigh, NewTimeLow, NewPacketHigh, NewPacketLow)
        return (ret_val, {"p_new_time_high":NewTimeHigh,"p_new_time_low":NewTimeLow,"p_new_packet_high":NewPacketHigh,"p_new_packet_low":NewPacketLow})

    def MockMetaConvertPacket(self, contextHandle, packet_offset_high, packet_offset_low):
        packet_number = self.int32_to_int64(packet_offset_high,packet_offset_low)
        mdi_file = open('{0}.mdi'.format(self.m_FileHandle[contextHandle]),'rb')
        mdi_file_reader = csv.reader(mdi_file)
        mdi_file_dict = {}
        for row in mdi_file_reader:
            mdi_file_dict[int(row[0])] = int(row[2])

        keys = mdi_file_dict.keys()
        closest_packet_index = min(range(len(keys)), key=lambda i: abs(keys[i] - packet_number))

        ret_val = ok_stat
        if (packet_number > max(keys)):
            ret_val = ms_dunash_constants.constants['META_WARN_AFTER_END']
            
        if (packet_number < min(keys)):
            ret_val = ms_dunash_constants.constants['META_WARN_BEFORE_BEGIN']
            
        (NewPacketHigh,NewPacketLow) = self.int64_to_int32(keys[closest_packet_index])
        (NewTimeHigh,NewTimeLow)     = self.int64_to_int32(mdi_file_dict[keys[closest_packet_index]])
        mdi_file.close()
        return (ret_val, {"p_new_time_high":NewTimeHigh,"p_new_time_low":NewTimeLow,"p_new_packet_high":NewPacketHigh,"p_new_packet_low":NewPacketLow})	
