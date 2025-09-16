namespace MslInteractive
{
    partial class DynamicPlaybackControl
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

        #region Component Designer generated code

        /// <summary> 
        /// Required method for Designer support - do not modify 
        /// the contents of this method with the code editor.
        /// </summary>
        private void InitializeComponent()
        {
            this.dynamicPropertiesControl1 = new MslInteractive.DynamicPropertiesControl();
            this.speedHandlingControl1 = new MslInteractive.SpeedHandlingControl();
            this.setPositionControlS = new MslInteractive.SetPositionControl();
            this.getPositionControl1 = new MslInteractive.GetPositionControl();
            this.m_playbackFileNameDD = new System.Windows.Forms.ComboBox();
            this.label1 = new System.Windows.Forms.Label();
            this.m_StartButton = new System.Windows.Forms.Button();
            this.m_StopButton = new System.Windows.Forms.Button();
            this.SuspendLayout();
            // 
            // dynamicPropertiesControl1
            // 
            this.dynamicPropertiesControl1.Location = new System.Drawing.Point(2, 83);
            this.dynamicPropertiesControl1.Name = "dynamicPropertiesControl1";
            this.dynamicPropertiesControl1.Size = new System.Drawing.Size(496, 56);
            this.dynamicPropertiesControl1.TabIndex = 3;
            this.dynamicPropertiesControl1.Load += new System.EventHandler(this.dynamicPropertiesControl1_Load);
            // 
            // speedHandlingControl1
            // 
            this.speedHandlingControl1.Location = new System.Drawing.Point(238, 154);
            this.speedHandlingControl1.Name = "speedHandlingControl1";
            this.speedHandlingControl1.Size = new System.Drawing.Size(202, 92);
            this.speedHandlingControl1.TabIndex = 2;
            // 
            // setPositionControlS
            // 
            this.setPositionControlS.Location = new System.Drawing.Point(3, 141);
            this.setPositionControlS.Name = "setPositionControlS";
            this.setPositionControlS.Size = new System.Drawing.Size(208, 108);
            this.setPositionControlS.TabIndex = 1;
            this.setPositionControlS.Load += new System.EventHandler(this.setPositionControlS_Load);
            // 
            // getPositionControl1
            // 
            this.getPositionControl1.Location = new System.Drawing.Point(3, 269);
            this.getPositionControl1.Name = "getPositionControl1";
            this.getPositionControl1.Size = new System.Drawing.Size(437, 75);
            this.getPositionControl1.TabIndex = 0;
            // 
            // m_playbackFileNameDD
            // 
            this.m_playbackFileNameDD.FormattingEnabled = true;
            this.m_playbackFileNameDD.Location = new System.Drawing.Point(27, 36);
            this.m_playbackFileNameDD.Name = "m_playbackFileNameDD";
            this.m_playbackFileNameDD.Size = new System.Drawing.Size(181, 21);
            this.m_playbackFileNameDD.TabIndex = 4;
            // 
            // label1
            // 
            this.label1.AutoSize = true;
            this.label1.Location = new System.Drawing.Point(27, 17);
            this.label1.Name = "label1";
            this.label1.Size = new System.Drawing.Size(127, 13);
            this.label1.TabIndex = 5;
            this.label1.Text = "Main Playback File Name";
            // 
            // m_StartButton
            // 
            this.m_StartButton.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(192)))), ((int)(((byte)(255)))), ((int)(((byte)(192)))));
            this.m_StartButton.Location = new System.Drawing.Point(16, 360);
            this.m_StartButton.Name = "m_StartButton";
            this.m_StartButton.Size = new System.Drawing.Size(75, 23);
            this.m_StartButton.TabIndex = 18;
            this.m_StartButton.Text = "Start";
            this.m_StartButton.UseVisualStyleBackColor = false;
            this.m_StartButton.Click += new System.EventHandler(this.m_StartButton_Click);
            // 
            // m_StopButton
            // 
            this.m_StopButton.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(255)))), ((int)(((byte)(192)))), ((int)(((byte)(192)))));
            this.m_StopButton.Location = new System.Drawing.Point(126, 360);
            this.m_StopButton.Name = "m_StopButton";
            this.m_StopButton.Size = new System.Drawing.Size(75, 23);
            this.m_StopButton.TabIndex = 19;
            this.m_StopButton.Text = "Stop";
            this.m_StopButton.UseVisualStyleBackColor = false;
            this.m_StopButton.Click += new System.EventHandler(this.m_StopButton_Click);
            // 
            // DynamicPlaybackControl
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.Controls.Add(this.m_StopButton);
            this.Controls.Add(this.m_StartButton);
            this.Controls.Add(this.label1);
            this.Controls.Add(this.m_playbackFileNameDD);
            this.Controls.Add(this.dynamicPropertiesControl1);
            this.Controls.Add(this.speedHandlingControl1);
            this.Controls.Add(this.setPositionControlS);
            this.Controls.Add(this.getPositionControl1);
            this.Name = "DynamicPlaybackControl";
            this.Size = new System.Drawing.Size(504, 399);
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private GetPositionControl getPositionControl1;
        private SetPositionControl setPositionControlS;
        private SpeedHandlingControl speedHandlingControl1;
        private DynamicPropertiesControl dynamicPropertiesControl1;
        private System.Windows.Forms.ComboBox m_playbackFileNameDD;
        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.Button m_StartButton;
        private System.Windows.Forms.Button m_StopButton;
    }
}
