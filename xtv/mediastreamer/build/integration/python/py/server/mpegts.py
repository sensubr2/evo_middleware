from construct import *
def Number(name, size):
    return BitIntegerAdapter(Field(name, size), size)
'''

program_association_section() {
    table_id  8 uimsbf
    section_syntax_indicator 1 bslbf
    '0'  1 bslbf
    reserved  2 bslbf
    section_length 12 uimsbf
    transport_stream_id 16 uimsbf
    reserved  2 bslbf
    version_number 5 uimsbf
    current_next_indicator 1 bslbf
    section_number 8 uimsbf
    last_section_number 8 uimsbf
    for (i = 0; i < N; i++) {
        program_number 16 uimsbf
        reserved 3 bslbf
        if (program_number == '0') {
            network_PID 13 uimsbf
        }
        else {
            program_map_PID 13 uimsbf
        }
    }
    CRC_32  32 rpchof
}
'''
program_association_section = Struct("PAT",
    Const(UBInt8('table_id'),0x00),
    EmbeddedBitStruct(
        Flag('section_syntax_indicator'),
        Flag('private_indicator'),
        Padding(2),
        Number('section_length', 12),
    ),
    Anchor('section_start'),
    UBInt16('transport_stream_id'),
    EmbeddedBitStruct(
        Padding(2),
        Number('version_number', 5),
        Flag('current_next_indicator'),
    ),
    UBInt8('section_number'),
    UBInt8('last_section_number'),
    GreedyRange(
        Struct('programs',
            UBInt16('program_number'),
            EmbeddedBitStruct(
                Padding(3),
                Number('pid', 13),
            ),
        )
    ),
    Anchor('section_end'),
)

'''
TS_program_map_section() {
 table_id  8 uimsbf
 section_syntax_indicator 1 bslbf
 '0'  1 bslbf
 reserved  2 bslbf
 section_length 12 uimsbf
 program_number 16 uimsbf
 reserved  2 bslbf
 version_number 5 uimsbf
 current_next_indicator 1 bslbf
 section_number 8 uimsbf
 last_section_number 8 uimsbf
 reserved  3 bslbf
 PCR_PID 13 uimsbf
 reserved  4 bslbf
 program_info_length 12 uimsbf
 for (i = 0; i < N; i++) {
  descriptor()
 }
 for (i = 0; i < N1; i++) {
  stream_type 8 uimsbf
  reserved 3 bslbf
  elementary_PID 13 uimsbf

  reserved 4 bslbf
  ES_info_length 12 uimsbf
  for (i = 0; i < N2; i++) {
   descriptor()
    }
 }
 CRC_32  32 rpchof
}
'''
PMT_SECTION = Struct("PMT",
    Const(UBInt8('table_id'),0x02),
    EmbeddedBitStruct(
        Flag('section_syntax_indicator'),
        Flag('private_indicator'),
        Padding(2),
        Number('section_length', 12),
    ),
    Anchor('section_start'),
    UBInt16('program_number'),
    EmbeddedBitStruct(
        Padding(2),
        Number('version_number', 5),
        Flag('current_next_indicator'),
    ),
    UBInt8('section_number'),
    UBInt8('last_section_number'),
    EmbeddedBitStruct(
        Padding(3),
        Number('PCR_PID', 13),
        Padding(4),
        Number('program_info_length', 12),
    ),
    #TODO: add support for descriptors
    GreedyRange(
        Struct('es',
            UBInt8('stream_type'),
            EmbeddedBitStruct(
                Padding(3),
                Number('elementary_PID', 13),
                Padding(4),
                Number('ES_info_length', 12),
            ),
            Field("descriptors", lambda ctx: ctx.ES_info_length ),
            #TODO info descriptors
        )
    )

)

import binascii
import crcmod.predefined

def createPAT(pmt_pid):
    pat_template = "00800900011b00000001000a"
    obj = program_association_section.parse(binascii.unhexlify(pat_template))
    obj.programs = [ Container(program_number=1, pid=pmt_pid) ]

    section_length = len(program_association_section.build(obj)) - obj.section_start + 4
    obj.section_length = section_length
    packet = program_association_section.build(obj)
    # add crc32 to the packet
    crc32 = crcmod.predefined.Crc('crc-32-mpeg')
    crc32.update(packet)
    packet += binascii.unhexlify(crc32.hexdigest())
    print binascii.hexlify(packet)
    return packet

def createPMT(video_pid, audio_pid, pcr_pid, video_format, audio_format):
    pmt_template = "028019006a03000000030000020001000004000200060a04656e6700"

    obj = PMT_SECTION.parse(binascii.unhexlify(pmt_template))
    print obj
    obj.es = [
        Container(stream_type=video_format, elementary_PID=video_pid, ES_info_length=0, descriptors=''),
        Container(stream_type=audio_format, elementary_PID=audio_pid, ES_info_length=0, descriptors='')
    ]
    obj.PCR_PID = pcr_pid
    obj.program_number = 1
    obj.version_number = 0

    section_length = len(PMT_SECTION.build(obj)) - obj.section_start + 4
    obj.section_length = section_length

    packet = PMT_SECTION.build(obj)
    # add crc32 to the packet
    crc32 = crcmod.predefined.Crc('crc-32-mpeg')
    crc32.update(packet)
    packet += binascii.unhexlify(crc32.hexdigest())
    print binascii.hexlify(packet)
    return packet

if __name__ == "__main__":
    createPAT(20)
    createPMT(1, 2, 3)
