The Test Cases covered in this TestApp:
1. Decode images using synchronous calls.
2. Decode images using Asynchronous calls by enabling SMP.
3. Decode images using Asynchronous calls using Byte Array (SMP disabled).
4. Decode images using Asynchronous calls using Core Files (SMP disabled).

Steps for Testing:
1. Copy the TestApp.java present in this folder to the following path:
      M:\vasulp_Evolution_Project_Releases_lnx\MHC_JEPG_3\JEPG_EVOLUTION\Source\TestApp.java

2.Copy the images inside Image folder to the following path:
      /vobs/JEPG_DESIGNER/JEPG_MOR_DESIGNER/COMMON/asset/evo12/bin

3. Please press the following buttons of the remote for testing:
      Button 1 - For opening all the Image files.
      Button 2 - For decoding the Images synchronously.
      Button 3 - For decoding the Images asynchronously using SMP.
      Button 4 - For decoding the Images asynchronously using Byte Array (SMP Disabled).
      Button 5 - For decoding the Images asynchronously using Corefile (SMP Disabled).

4. If you face failure in Java compilation due to increase in the warning then please increase number of warnings in the below file:
      /vobs/MHC_JEPG_3/JEPG_EVOLUTION/PVR/build/stb.properties