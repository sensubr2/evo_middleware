


to update the web reference:
1) right click the reference and select update
2) Modify the following:
       public msl() {
            this.Url = global::MslInteractive.Properties.Settings.Default.WindowsApplication1_WebReference_msl;
            
		to 
		
        public msl(string ip)
        {
            this.Url = "http://" + ip + "/msl_server"; 
            
 3) In settings change the first (and only value) to 127.0.0.1
 
 