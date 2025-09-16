import sys
import argparse
import string
import random
import csv

parser = argparse.ArgumentParser()
parser.add_argument("-f", "--file", type=str, dest="filename", help="base file name for output", required=True)
parser.add_argument("-p", "--packets_per_frame",  type=int, dest="packets_per_frame", help="number of packets per frame", required=True)
parser.add_argument("-t", "--total_number_of_frames",  type=int, dest="total_number_of_frames", help="number of frames in file", required=True)
parser.add_argument("-g", "--gop_size_in_frames", type=int, dest="gop_size_in_frames", help="gop size in frames, each frame 40 milli", required=True)

args = parser.parse_args()

base_name = args.filename
packets_per_frame = args.packets_per_frame
number_of_frames = args.total_number_of_frames
gop_size_in_frames = args.gop_size_in_frames

stream_file = open('{0}.str'.format(base_name),'wb')
mdi_file = open('{0}.mdi'.format(base_name),'wb')
iframe_file = open('{0}.ifm'.format(base_name),'wb')

cur_packet = 0 
cur_pts = 2000
cur_time = 0

for frame in range(0,number_of_frames):
    if (frame % gop_size_in_frames) == 0:
        iframe_file.write('{0},{1}\n'.format(cur_packet,packets_per_frame))    
    for packet in range(0,packets_per_frame):
        line = 'pts={0},packet={1},time={2}\n'.format(cur_pts,cur_packet,cur_time)
        stream_file.write(line)
        for i in range(0,187-len(line)):
		    stream_file.write(random.choice(string.letters))
        stream_file.write('\n')
        mdi_file.write('{0},{1},{2}\n'.format(cur_packet,cur_pts,cur_time))
        cur_packet += 1
    cur_pts += 3600
    cur_time += 40
	
stream_file.close()
mdi_file.close()
iframe_file.close()	    
	


