import sys
import os
import os.path
import re
import pprint

def print_usage():
    print ""
    print "find_obj_leak.py - make sure you compile the code with SYSTEMOBJECT_DEBUG flag\n"
    print "\tpython find_obj_leak.py [log_file]"
    
def parse_log(f):
    ''' parse the log of f (which is the Python File handle), and
        return two dicts, one with the location and ref counts, 
        and one with location and filename and lineno
    '''
    regexs = dict(
        add_child  = re.compile(r".*> AC > p (.*?) c (.*?) \((.*):(.*)\)", re.DOTALL),
        delete = re.compile("> D  < (.*) \((.*):(.*)\)", re.DOTALL),
        create = re.compile("> C  > (.*) (.*)/(.*) \((.*):(.*)\)", re.DOTALL),
        clone  = re.compile("> c  > (.*) < (.*) \((.*):(.*)\)", re.DOTALL),
    )

    object_list = dict()
    locations = dict()
    
    for line in f:
        for name, regex in regexs.items():
            m = regex.search(line)
            if m:
                 
                handle = m.groups()[0]
                #print name, handle
                if name=="create":
                    filename = m.groups()[3] 
                    line_no = m.groups()[4]
                    object_list[ handle ] = 1
                    locations[ handle ] = list()
                    locations[ handle ].append( (filename, line_no) )
                    
                elif name=="clone":
                    filename = m.groups()[2]
                    line_no = m.groups()[3]
                    if handle not in object_list:
                        object_list[ handle ] = 1
                    object_list[ handle ] += 1
                    if handle not in locations:
                        locations[ handle ] = list()
                    locations[ handle ].append( (filename, line_no) )
                    
                elif name=="add_child":
                    handle = m.groups()[1]
                    if handle in object_list:
                        del object_list[ handle ]
                    if handle in locations:
                        del locations[ handle ]
                        
                elif name=="delete":
                    if handle in object_list:
                        object_list[ handle ] -= 1
                        if object_list[ handle ] == 0:
                            del object_list[  handle ]
                            if handle in locations:
                                del locations[ handle ]
                        
    return object_list, locations
    
def main():
    filename = sys.argv[1]
    try:
        fh = open(filename)
    except IOError as e:
        print("({})".format(e))
        print_usage()
        sys.exit(1)
    
    object_list , locations = parse_log(fh)
    if not (
        (object_list == {} ) and ( locations == {} )
        ):
        pprint.pprint(object_list)
        pprint.pprint( locations)

if __name__ == "__main__":
    main()
    

import unittest

class TestFindObjLeak(unittest.TestCase):
    def test_01(self):
        text = '''
            NDS: ^1301616291.924853 !WARN  -SOBJ         < p:00000c64 t:09573910 T:MCM_ITCMAIN_THREAD P:MW M:systemobject.c F:SYSTEMOBJECT_Delete_DEBUG L:08530 > D  < 0x08d0802d (mcm_mediaconn_event.c:4554)
            NDS: ^1301616292.021417 !WARN  -SOBJ         < p:00000c64 t:7590bb90 T:FEM_WORKER_THREAD P:MW M:systemobject.c F:SYSTEMOBJECT_Delete_DEBUG L:08530 > D  < 0x07b08024 (fem_device.c:888)
            NDS: ^1301616292.021560 !WARN  -SOBJ         < p:00000c64 t:7590bb90 T:FEM_WORKER_THREAD P:MW M:systemobject.c F:SYSTEMOBJECT_Clone_DEBUG L:08579 > c  > 0x08d0802d < 0x08d0802d (fem_device.c:895)
            NDS: ^1301616292.021640 !WARN  -SOBJ         < p:00000c64 t:7590bb90 T:FEM_WORKER_THREAD P:MW M:systemobject.c F:SYSTEMOBJECT_Clone_DEBUG L:08579 > c  > 0x08d0802d < 0x08d0802d (fem_plugin_cable.c:286)
            NDS: ^1301616292.107080 !WARN  -SOBJ         < p:00000c64 t:7590bb90 T:FEM_WORKER_THREAD P:MW M:systemobject.c F:SYSTEMOBJECT_Create_DEBUG L:08466 > C  > 0x0940802f 0x77048698/0x77048740 (fem_signalstatus.c:440)
            NDS: ^1301616292.107547 !WARN  -SOBJ         < p:00000c64 t:09573910 T:MCM_ITCMAIN_THREAD P:MW M:systemobject.c F:SYSTEMOBJECT_Clone_DEBUG L:08579 > c  > 0x0940802f < 0x0940802f (mcm_mediaconn_event.c:4035)
            NDS: ^1301616292.107678 !WARN  -SOBJ         < p:00000c64 t:09573910 T:MCM_ITCMAIN_THREAD P:MW M:systemobject.c F:SYSTEMOBJECT_Clone_DEBUG L:08579 > c  > 0x0940802f < 0x0940802f (mcm_media_connection.c:900)
            NDS: ^1301616292.108555 !WARN  -SOBJ         < p:00000c64 t:09573910 T:MCM_ITCMAIN_THREAD P:MW M:systemobject.c F:SYSTEMOBJECT_Delete_DEBUG L:08530 > D  < 0x0940802f (mcm_media_connection.c:917)
            NDS: ^1301616292.108744 !WARN  -SOBJ         < p:00000c64 t:09573910 T:MCM_ITCMAIN_THREAD P:MW M:systemobject.c F:SYSTEMOBJECT_Clone_DEBUG L:08579 > c  > 0x0940802f < 0x0940802f (mcm_mediaconn_event.c:4059)
            NDS: ^1301616292.108947 !WARN  -SOBJ         < p:00000c64 t:09573910 T:MCM_ITCMAIN_THREAD P:MW M:systemobject.c F:SYSTEMOBJECT_Delete_DEBUG L:08530 > D  < 0x0940802f (sim_deviceman_mock.c:905)
            NDS: ^1301616292.109289 !WARN  -SOBJ         < p:00000c64 t:09573910 T:MCM_ITCMAIN_THREAD P:MW M:systemobject.c F:SYSTEMOBJECT_Delete_DEBUG L:08530 > D  < 0x0940802f (mcm_mediaconn_event.c:4554)
            NDS: ^1301616292.137732 !WARN  -SOBJ         < p:00000c64 t:754fab70 T:no name P:MW M:systemobject.c F:SYSTEMOBJECT_Delete_DEBUG L:08530 > D  < 0x0940802f (/extra/views/ifruchte/builds/master_MSL_MNT_hudson_gw/labrat/gen/gen_out/lrt_mon_systemobject.c:227)
            NDS: ^1301616292.538575 !WARN  -SOBJ         < p:00000c64 t:09583f10 T:MSL_SRV_SFM P:MW M:systemobject.c F:SYSTEMOBJECT_Create_DEBUG L:08466 > C  > 0x0950802f 0x77048698/0x77048740 (msl_srv_parse_pmt.c:1250)
            NDS: ^1301616292.539446 !WARN  -SOBJ         < p:00000c64 t:09583f10 T:MSL_SRV_SFM P:MW M:systemobject.c F:SYSTEMOBJECT_Create_DEBUG L:08466 > C  > 0x09608030 0x7704862c/0x77048674 (msl_srv_parse_pmt.c:730)
            NDS: ^1301616292.539634 !WARN  -SOBJ         < p:00000c64 t:09583f10 T:MSL_SRV_SFM P:MW M:systemobject.c F:SYSTEMOBJECT_AddChild_DEBUG L:08603 > AC > p 0x0950802f c 0x09608030 (msl_srv_parse_pmt.c:1494)
            NDS: ^1301616292.540257 !WARN  -SOBJ         < p:00000c64 t:09583f10 T:MSL_SRV_SFM P:MW M:systemobject.c F:SYSTEMOBJECT_Create_DEBUG L:08466 > C  > 0x09708031 0x77048610/0x7704867c (msl_srv_parse_pmt.c:730)
            NDS: ^1301616292.540824 !WARN  -SOBJ         < p:00000c64 t:09583f10 T:MSL_SRV_SFM P:MW M:systemobject.c F:SYSTEMOBJECT_Create_DEBUG L:08466 > C  > 0x09808032 0x770485f4/0x77048680 (msl_srv_parse_pmt.c:786)
            NDS: ^1301616292.541011 !WARN  -SOBJ         < p:00000c64 t:09583f10 T:MSL_SRV_SFM P:MW M:systemobject.c F:SYSTEMOBJECT_AddChild_DEBUG L:08603 > AC > p 0x09708031 c 0x09808032 (msl_srv_parse_pmt.c:814)
            NDS: ^1301616292.541103 !WARN  -SOBJ         < p:00000c64 t:09583f10 T:MSL_SRV_SFM P:MW M:systemobject.c F:SYSTEMOBJECT_AddChild_DEBUG L:08603 > AC > p 0x0950802f c 0x09708031 (msl_srv_parse_pmt.c:1494)
            NDS: ^1301616292.541731 !WARN  -SOBJ         < p:00000c64 t:09583f10 T:MSL_SRV_SFM P:MW M:systemobject.c F:SYSTEMOBJECT_Create_DEBUG L:08466 > C  > 0x09908033 0x77048588/0x770485d8 (msl_srv_parse_pmt.c:730)
            NDS: ^1301616292.542262 !WARN  -SOBJ         < p:00000c64 t:09583f10 T:MSL_SRV_SFM P:MW M:systemobject.c F:SYSTEMOBJECT_Create_DEBUG L:08466 > C  > 0x09a08034 0x7704856c/0x770485dc (msl_srv_parse_pmt.c:786)
            NDS: ^1301616292.542388 !WARN  -SOBJ         < p:00000c64 t:09583f10 T:MSL_SRV_SFM P:MW M:systemobject.c F:SYSTEMOBJECT_AddChild_DEBUG L:08603 > AC > p 0x09908033 c 0x09a08034 (msl_srv_parse_pmt.c:814)
        '''

        import StringIO
        input = StringIO.StringIO(text)
        object_list, locations = parse_log(input)
        
        object_list_expected = {'0x08d0802d': 3, '0x0950802f': 1, '0x09908033': 1}
        locations_expected = {
            '0x08d0802d': [('fem_device.c', '895'), ('fem_plugin_cable.c', '286')],
            '0x0950802f': [('msl_srv_parse_pmt.c', '1250')],
            '0x09908033': [('msl_srv_parse_pmt.c', '730')]
        }
 
        self.assertEqual(object_list, object_list_expected)
        self.assertEqual(locations, locations_expected)
        pprint.pprint(object_list)
        pprint.pprint( locations)