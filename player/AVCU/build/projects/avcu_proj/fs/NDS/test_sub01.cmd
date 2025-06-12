100		select			-1	-1	-1
		get_duration
		select			1	0	32
		seek	500
		frame_get
		frame_advance
		select			-1	-1	32
		frame_advance
		select			0	1	-1
		get_duration
		offset			0	-500
8000	seek			100
		frame_get
500		offset			32	1500
		read_streams
5000	offset			0	-500
5500	offset			32	-500
		frame_get
7000	frame_advance
		frame_advance
		frame_get
		frame_get
		frame_get
		select			0	1	-1
		frame_get
		offset			0	-500
		