namespace MslInteractive
{
    partial class EnterIPForm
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
            this.m_okButton = new System.Windows.Forms.Button();
            this.label1 = new System.Windows.Forms.Label();
            this.m_cancelButton = new System.Windows.Forms.Button();
            this.label2 = new System.Windows.Forms.Label();
            this.m_ip16 = new System.Windows.Forms.TextBox();
            this.label4 = new System.Windows.Forms.Label();
            this.m_ip24 = new System.Windows.Forms.TextBox();
            this.label5 = new System.Windows.Forms.Label();
            this.m_ip8 = new System.Windows.Forms.TextBox();
            this.m_ip32 = new System.Windows.Forms.TextBox();
            this.label3 = new System.Windows.Forms.Label();
            this.m_port = new System.Windows.Forms.TextBox();
            this.SuspendLayout();
            // 
            // m_okButton
            // 
            this.m_okButton.Location = new System.Drawing.Point(102, 75);
            this.m_okButton.Name = "m_okButton";
            this.m_okButton.Size = new System.Drawing.Size(75, 23);
            this.m_okButton.TabIndex = 5;
            this.m_okButton.Text = "OK";
            this.m_okButton.UseVisualStyleBackColor = true;
            this.m_okButton.Click += new System.EventHandler(this.m_okButton_Click);
            // 
            // label1
            // 
            this.label1.AutoSize = true;
            this.label1.Location = new System.Drawing.Point(12, 15);
            this.label1.Name = "label1";
            this.label1.Size = new System.Drawing.Size(98, 13);
            this.label1.TabIndex = 2;
            this.label1.Text = "Remote IP Address";
            // 
            // m_cancelButton
            // 
            this.m_cancelButton.DialogResult = System.Windows.Forms.DialogResult.Cancel;
            this.m_cancelButton.Location = new System.Drawing.Point(183, 75);
            this.m_cancelButton.Name = "m_cancelButton";
            this.m_cancelButton.Size = new System.Drawing.Size(75, 23);
            this.m_cancelButton.TabIndex = 6;
            this.m_cancelButton.Text = "Cancel";
            this.m_cancelButton.UseVisualStyleBackColor = true;
            this.m_cancelButton.Click += new System.EventHandler(this.m_cancelButton_Click);
            // 
            // label2
            // 
            this.label2.AutoSize = true;
            this.label2.Location = new System.Drawing.Point(144, 19);
            this.label2.Name = "label2";
            this.label2.Size = new System.Drawing.Size(10, 13);
            this.label2.TabIndex = 4;
            this.label2.Text = ".";
            // 
            // m_ip16
            // 
            this.m_ip16.Location = new System.Drawing.Point(192, 12);
            this.m_ip16.Name = "m_ip16";
            this.m_ip16.Size = new System.Drawing.Size(28, 20);
            this.m_ip16.TabIndex = 3;
            this.m_ip16.Text = "256";
            this.m_ip16.TextChanged += new System.EventHandler(this.m_ip16_TextChanged);
            // 
            // label4
            // 
            this.label4.AutoSize = true;
            this.label4.Location = new System.Drawing.Point(182, 19);
            this.label4.Name = "label4";
            this.label4.Size = new System.Drawing.Size(10, 13);
            this.label4.TabIndex = 8;
            this.label4.Text = ".";
            // 
            // m_ip24
            // 
            this.m_ip24.Location = new System.Drawing.Point(154, 12);
            this.m_ip24.Name = "m_ip24";
            this.m_ip24.Size = new System.Drawing.Size(28, 20);
            this.m_ip24.TabIndex = 2;
            this.m_ip24.Text = "256";
            this.m_ip24.TextChanged += new System.EventHandler(this.m_ip24_TextChanged);
            // 
            // label5
            // 
            this.label5.AutoSize = true;
            this.label5.Location = new System.Drawing.Point(220, 19);
            this.label5.Name = "label5";
            this.label5.Size = new System.Drawing.Size(10, 13);
            this.label5.TabIndex = 10;
            this.label5.Text = ".";
            // 
            // m_ip8
            // 
            this.m_ip8.Location = new System.Drawing.Point(230, 12);
            this.m_ip8.Name = "m_ip8";
            this.m_ip8.Size = new System.Drawing.Size(28, 20);
            this.m_ip8.TabIndex = 4;
            this.m_ip8.Text = "256";
            this.m_ip8.TextChanged += new System.EventHandler(this.m_ip8_TextChanged);
            // 
            // m_ip32
            // 
            this.m_ip32.Location = new System.Drawing.Point(116, 12);
            this.m_ip32.Name = "m_ip32";
            this.m_ip32.Size = new System.Drawing.Size(28, 20);
            this.m_ip32.TabIndex = 1;
            this.m_ip32.Text = "256";
            this.m_ip32.TextChanged += new System.EventHandler(this.m_ip_32_TextChanged);
            // 
            // label3
            // 
            this.label3.AutoSize = true;
            this.label3.Location = new System.Drawing.Point(12, 46);
            this.label3.Name = "label3";
            this.label3.Size = new System.Drawing.Size(26, 13);
            this.label3.TabIndex = 12;
            this.label3.Text = "Port";
            // 
            // m_port
            // 
            this.m_port.Location = new System.Drawing.Point(116, 43);
            this.m_port.Name = "m_port";
            this.m_port.Size = new System.Drawing.Size(38, 20);
            this.m_port.TabIndex = 11;
            this.m_port.Text = "80";
            this.m_port.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
            // 
            // EnterIPForm
            // 
            this.AcceptButton = this.m_okButton;
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.CancelButton = this.m_cancelButton;
            this.ClientSize = new System.Drawing.Size(265, 115);
            this.Controls.Add(this.label3);
            this.Controls.Add(this.m_port);
            this.Controls.Add(this.m_ip8);
            this.Controls.Add(this.m_ip24);
            this.Controls.Add(this.m_ip16);
            this.Controls.Add(this.label2);
            this.Controls.Add(this.m_cancelButton);
            this.Controls.Add(this.label1);
            this.Controls.Add(this.m_ip32);
            this.Controls.Add(this.m_okButton);
            this.Controls.Add(this.label4);
            this.Controls.Add(this.label5);
            this.Name = "EnterIPForm";
            this.Text = "Enter IP";
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.Button m_okButton;
        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.Button m_cancelButton;
        private System.Windows.Forms.Label label2;
        private System.Windows.Forms.TextBox m_ip16;
        private System.Windows.Forms.Label label4;
        private System.Windows.Forms.TextBox m_ip24;
        private System.Windows.Forms.Label label5;
        private System.Windows.Forms.TextBox m_ip8;
        private System.Windows.Forms.TextBox m_ip32;
        private System.Windows.Forms.Label label3;
        private System.Windows.Forms.TextBox m_port;
    }
}