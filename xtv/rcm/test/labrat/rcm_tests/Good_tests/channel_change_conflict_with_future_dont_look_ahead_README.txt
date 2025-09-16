The scenario tested is:

time		0	100                               110
			|	 |                                 |
Live + A	|----|---------------------------------| 
B			|----|---------------------------------| 


Rec A is a recording on ch.1, from time 100 to 110. Time units is in seconds.
Rec B is a recording on ch.2, from time 100 to 110.
Live is in on ch.1

The test starts at time 0, when A and B are in SGT. 
Live, A and B should have tuners assigned.

Time is changed to 40 (60 seconds before A and B enter body).
User tries to change the channel to 101 without checking ahead. XRCM_GetConflictHandle before the channel change
does not detect a conflict.
New live is started on 101 and as a result RCM notifies EPG of a conflict.
User chooses to stop recording A.

