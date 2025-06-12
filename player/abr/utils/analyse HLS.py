import xml.etree.ElementTree as ET
import m3u8
from datetime import datetime
from datetime import timedelta
import re
import calendar

#filter the input file to the HTTP traffic of interest either on IP address or, better, on http host
#use tshark -r wireshark_FOX2.pcapng -Y "http && ip.addr == 185.26.141.21" -t a -T pdml >c:\dump.log

#use STB log: header got from HTTPlib is Last-Modified: ... to find position
#then use time in log to work out buffer level for each media playlist request
print 'parsing ...'
doc = ET.parse('c:/dump.log')
print 'processing ...'

selectedChannel = ["", 0.0, 0.0]

stbLog = open('c:/fox3.log', 'r')
for line in stbLog:
    s = re.findall(r"Setting channel to -> (\S*)", line)
    if len(s) > 0:
        selectedChannel[0] = s[0]
        print 'Searching for ' + selectedChannel[0]
        time = re.match(r"NDS: \^([.0-9]*) (.*)", line).group(1)
        selectedChannel[1] = float(time)
        break

bufferLevel = list()
media_request_timeline = list()
local_sockets = set()
remote_sockets = set()

for line in stbLog:
    s = re.search(r"Buffer level \(ms\) \((.*)\): (.*)", line)
    if s != None:
        pair = float(re.match(r"NDS: \^([.0-9]*) (.*)", line).group(1)), int(s.group(2))
        bufferLevel.append(pair)
        

print ' buffer level entries = ' + str(len(bufferLevel))

pdml = doc.getroot()
out = ET.Element('hls')
captureOffset = None

def getFieldShowValue(src, name):
    show = src.findall("./field/[@name='" + name + "']")
    if len(show) > 0:
        return show[0].get('show')
    else:
        return None
    
def getTimeValue(src, name):
    show = src.findall("./field/[@name='" + name + "']")
    if len(show) > 0:
        return datetime.fromtimestamp(round(float(show[0].get('value'))))
    else:
        return datetime()

def getTimeHeader(src, name):
    show = src.findall("./field/[@name='" + name + "']")
    if len(show) > 0:
        return datetime.strptime(str(show[0].get('show')), '%a, %d %b %Y %H:%M:%S %Z')
    else:
        return datetime()
   
def getDateFromPacket(packet):
    http = packet.findall("./proto/[@name='http']")[0]
    return getTimeHeader(http, 'http.date')

def getCaptureTime(packet):
    http = packet.findall("./proto/[@name='geninfo']")[0]
    return getTimeValue(http, 'timestamp')

def getModified(packet):
    http = packet.findall("./proto/[@name='http']")[0]
    return getTimeHeader(http, 'http.last_modified')
    
def getLocalSocket(packet):
    tcp = packet.findall("./proto/[@name='tcp']")[0]
    ip = packet.findall("./proto/[@name='ip']")[0]
    
    return getFieldShowValue(ip, 'ip.src') + ':' + getFieldShowValue(tcp, 'tcp.srcport')

def getRemoteSocket(packet):
    tcp = packet.findall("./proto/[@name='tcp']")[0]
    ip = packet.findall("./proto/[@name='ip']")[0]
    
    return getFieldShowValue(ip, 'ip.dst') + ':' + getFieldShowValue(tcp, 'tcp.dstport')

class HttpAnalyser:
    count = 0
    closed = 0

    def findFieldByName(self, name, http):
        field = http.findall("./field/field/[@name='http." + name + "']")
        if len(field) > 0:
            return field[0]
        else:
            return None
    
    def analyseHttp(self, packet, xml, pl):
        self.count = self.count + 1
        http = packet.findall("./proto/[@name='http']")[0]
        conn = getFieldShowValue(http, 'http.connection')
        if conn != None:
            xml.set('connection', conn)
            self.closed = self.closed + 1
        else:
            xml.set('connection', '-')

        ver = self.findFieldByName('request.version', http)
        xml.set('version', ver.get('show'))
        code = self.findFieldByName('response.code', http)
        xml.set('status_code', code.get('show'))
        
        cache_control = self.findFieldByName('cache_control', http)
        if cache_control != None:
            xml.set('cache-control', cache_control.get('show'))
        else:
            xml.set('cache-control', 'none')
            if(pl.is_variant):
                print 'No cache-control set for master playlist'

        age = self.findFieldByName('max_age', http)
        if age != None:
            xml.set('max-age', age.get('show'))
        else:
            xml.set('cache-control', 'none')
            if(pl.is_variant):
                print 'No max-age set for master playlist'
            

    def showWarnings(self):
        if self.closed > 0:
            print 'Server triggered connection closure on ' + str(100 * self.closed / self.count) + '% of requests'

http_check = HttpAnalyser()    
http_traffic = pdml.findall("./packet/proto/[@name='http']/field")

#find all the packets containing media
for packet in pdml:
    requestUri = packet.findall("./proto/[@name='http']/field/[@name='http.request.full_uri']")
    if len(requestUri) > 0:
        if requestUri[0].get('show') == selectedChannel[0]:
            print 'Matched ' + selectedChannel[0]
            cap = calendar.timegm(getCaptureTime(packet).utctimetuple())
            selectedChannel[2] = selectedChannel[1] - cap
            print str(selectedChannel[2]) + ' gives ' + getCaptureTime(packet).isoformat() + ' @ ' + datetime.fromtimestamp(selectedChannel[1]).isoformat()
            print datetime.fromtimestamp(selectedChannel[1] - selectedChannel[2]).isoformat()
        
    media = packet.findall("./proto/[@name='media']")
    
    for ob in media:
        payload = ob.find('field').get('value')
        x = payload.decode('hex')
        if x.startswith('#EXTM3U'):
            cap_time = getCaptureTime(packet)
            if captureOffset == None:
                date = getDateFromPacket(packet)
                captureOffset = cap_time - date
                print 'The offset between capture and server is ' + str(captureOffset)

            buf_level = 0
            for level in bufferLevel[:]:
                adjusted_log_time = level[0] - selectedChannel[2]
                if calendar.timegm((cap_time).utctimetuple()) < adjusted_log_time:
                    buf_level = level[1]
                    break
                else:
                    bufferLevel.pop(0)

            pl = m3u8.loads(x)
            if pl.is_variant:
                p = ET.SubElement(out, 'Master')
                for playlist in pl.playlists:
                    v = ET.SubElement(p, 'Variant')
                    v.text = playlist.uri
                    v.set('bandwidth', playlist.stream_info.bandwidth)
            else:
                p = ET.SubElement(out, 'Media')
                p.set('Sequence', str(pl.media_sequence))
                ET.SubElement(p, 'TargetDuration').text = str(pl.target_duration)
                ET.SubElement(p, 'Version').text = str(pl.version)
                l = ET.SubElement(p, 'LastSegment')
                l.text = str(pl.segments[-1].uri)
                l.set('duration', str(pl.segments[-1].duration))
                media_request_timeline.append(cap_time)
            
            p.set('time', (cap_time - captureOffset).isoformat())
            p.set('server_time', getDateFromPacket(packet).isoformat())
            p.set('modified_time', getModified(packet).isoformat())
            p.set('buf', str(buf_level))
            local = getLocalSocket(packet)
            local_sockets.add(local)
            ET.SubElement(p, 'source').text = local
            remote = getRemoteSocket(packet)
            remote_sockets.add(remote)
            ET.SubElement(p, 'client').text = remote
            http_check.analyseHttp(packet, p, pl)
            #ET.SubElement(p, 'playlist').text = x

print 'interpreting ...'

last_entry = None
total = 0.0
for entry in media_request_timeline:
    if last_entry != None:
        total = total + (entry - last_entry).total_seconds()
    last_entry = entry

http_check.showWarnings()

print 'Average inter-request time for media playlists is ' + str(total / len(media_request_timeline))
#remember, local/remote is inverted because the analysis was based on response header
print str(len(local_sockets)) + ' remote sockets used for playback session'
print str(len(remote_sockets)) + ' local sockets used for playback session'

print 'writing ...'

d = ET.ElementTree(out)
d.write('c:/out.xml')

print 'done!'
