namespace IPTestUI
{
    partial class Form1
    {
        /// <summary>
        /// Required designer variable.
        /// </summary>
        private System.ComponentModel.IContainer components = null;

        /// <summary>
        /// Clean up any resources being used.
        /// </summary>
        /// <param name="disposing">true if managed resources should be disposed; otherwise, false.</param>
        protected override void Dispose(bool disposing)
        {
            if (disposing && (components != null))
            {
                components.Dispose();
            }
            base.Dispose(disposing);
        }

        #region Windows Form Designer generated code

        /// <summary>
        /// Required method for Designer support - do not modify
        /// the contents of this method with the code editor.
        /// </summary>
        private void InitializeComponent()
        {
            this.sendFile = new System.Windows.Forms.Button();
            this.recieveFile = new System.Windows.Forms.Button();
            this.UDPSend = new System.Windows.Forms.Button();
            this.SimpleTcpSend = new System.Windows.Forms.Button();
            this.SuspendLayout();
            // 
            // sendFile
            // 
            this.sendFile.Location = new System.Drawing.Point(12, 23);
            this.sendFile.Name = "sendFile";
            this.sendFile.Size = new System.Drawing.Size(99, 33);
            this.sendFile.TabIndex = 2;
            this.sendFile.Text = "TCP Send File";
            this.sendFile.UseVisualStyleBackColor = true;
            this.sendFile.Click += new System.EventHandler(this.sendFile_Click);
            // 
            // recieveFile
            // 
            this.recieveFile.Location = new System.Drawing.Point(12, 72);
            this.recieveFile.Name = "recieveFile";
            this.recieveFile.Size = new System.Drawing.Size(101, 34);
            this.recieveFile.TabIndex = 3;
            this.recieveFile.Text = "TCP Recieve File";
            this.recieveFile.UseVisualStyleBackColor = true;
            this.recieveFile.Click += new System.EventHandler(this.recieveFile_Click);
            // 
            // UDPSend
            // 
            this.UDPSend.Location = new System.Drawing.Point(12, 173);
            this.UDPSend.Name = "UDPSend";
            this.UDPSend.Size = new System.Drawing.Size(99, 34);
            this.UDPSend.TabIndex = 4;
            this.UDPSend.Text = "UDP Send";
            this.UDPSend.UseVisualStyleBackColor = true;
            this.UDPSend.Click += new System.EventHandler(this.UDPSend_Click);
            // 
            // SimpleTcpSend
            // 
            this.SimpleTcpSend.Location = new System.Drawing.Point(12, 227);
            this.SimpleTcpSend.Name = "SimpleTcpSend";
            this.SimpleTcpSend.Size = new System.Drawing.Size(101, 33);
            this.SimpleTcpSend.TabIndex = 5;
            this.SimpleTcpSend.Text = "Simple TCP Send";
            this.SimpleTcpSend.UseVisualStyleBackColor = true;
            this.SimpleTcpSend.Click += new System.EventHandler(this.SimpleTcpSend_Click);
            // 
            // Form1
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(292, 273);
            this.Controls.Add(this.SimpleTcpSend);
            this.Controls.Add(this.UDPSend);
            this.Controls.Add(this.recieveFile);
            this.Controls.Add(this.sendFile);
            this.Name = "Form1";
            this.Text = "Form1";
            this.ResumeLayout(false);

        }

        #endregion

        private System.Windows.Forms.Button sendFile;
        private System.Windows.Forms.Button recieveFile;
        private System.Windows.Forms.Button UDPSend;
        private System.Windows.Forms.Button SimpleTcpSend;

    }
}

