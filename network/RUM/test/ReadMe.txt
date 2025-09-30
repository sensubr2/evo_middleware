-	To test, we need to be able to create fifo. By defualt, the fifo name is /dev/nds/fifo.
-	If we are running on morbuild/pvrint-lnx, we do not have permission to create in /dev.
-	So to test, eclipse rum_fifo.c and change fifo name to 
	/tmp/nds/external_input
-	Test app also assumes this name.
-	Delete any existing /tmp/nds/external_input  (rm -rf /tmp/nds/external_input)  
	[***Note: Deletion is a must. Test app will not run if fifo is already present***]

Run ./rum.exe

