The scenario tested is:

time    100              105              110
		 |                |                |
Live + A |---------------------------------| PPV
B		 |---------------------------------| 
C                         |----------------| PPV

Rec A is a PPV on ch.1, from time 100 to 110. Time units is seconds.
Rec B is on ch.2, from time 100 to 110
Rec C is a PPV on ch.3, from time 105 to 115
Live is in on ch.1

The test starts at time 0, when A and B are in SGT and C is in PTT. 
Live, A and B should have tuners assigned.

On time 100 recordings A and B enter body and C enters SGT in a single batch update.
We check that nothing has changed.

On time 105 recording C enters body and preemepts the tuner from B.
We check for the perform_instructions message and swap the tuner. 
The final check is that Recorings A and C have tuner and 2 uses of disk, and that B has only fixed disk.