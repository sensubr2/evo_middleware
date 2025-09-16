namespace MslInteractive
{
    partial class DynamicLiveControl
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
            this.label12 = new System.Windows.Forms.Label();
            this.comboBoxChannels = new System.Windows.Forms.ComboBox();
            this.m_liveStartButton = new System.Windows.Forms.Button();
            this.m_liveStopButton = new System.Windows.Forms.Button();
            this.dynamicPropertiesControlLive = new MslInteractive.DynamicPropertiesControl();
            this.SuspendLayout();
            // 
            // label12
            // 
            this.label12.AutoSize = true;
            this.label12.Location = new System.Drawing.Point(23, 11);
            this.label12.Name = "label12";
            this.label12.Size = new System.Drawing.Size(46, 13);
            this.label12.TabIndex = 15;
            this.label12.Text = "Channel";
            // 
            // comboBoxChannels
            // 
            this.comboBoxChannels.FormattingEnabled = true;
            this.comboBoxChannels.Location = new System.Drawing.Point(70, 8);
            this.comboBoxChannels.Name = "comboBoxChannels";
            this.comboBoxChannels.Size = new System.Drawing.Size(209, 21);
            this.comboBoxChannels.TabIndex = 16;
            // 
            // m_liveStartButton
            // 
            this.m_liveStartButton.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(192)))), ((int)(((byte)(255)))), ((int)(((byte)(192)))));
            this.m_liveStartButton.Location = new System.Drawing.Point(21, 100);
            this.m_liveStartButton.Name = "m_liveStartButton";
            this.m_liveStartButton.Size = new System.Drawing.Size(75, 23);
            this.m_liveStartButton.TabIndex = 17;
            this.m_liveStartButton.Text = "Start";
            this.m_liveStartButton.UseVisualStyleBackColor = false;
            this.m_liveStartButton.Click += new System.EventHandler(this.m_liveStartButton_Click);
            // 
            // m_liveStopButton
            // 
            this.m_liveStopButton.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(255)))), ((int)(((byte)(192)))), ((int)(((byte)(192)))));
            this.m_liveStopButton.Location = new System.Drawing.Point(118, 100);
            this.m_liveStopButton.Name = "m_liveStopButton";
            this.m_liveStopButton.Size = new System.Drawing.Size(75, 23);
            this.m_liveStopButton.TabIndex = 18;
            this.m_liveStopButton.Text = "Stop";
            this.m_liveStopButton.UseVisualStyleBackColor = false;
            this.m_liveStopButton.Click += new System.EventHandler(this.m_liveStopButton_Click);
            // 
            // dynamicPropertiesControlLive
            // 
            this.dynamicPropertiesControlLive.Location = new System.Drawing.Point(3, 44);
            this.dynamicPropertiesControlLive.Name = "dynamicPropertiesControlLive";
            this.dynamicPropertiesControlLive.Size = new System.Drawing.Size(496, 56);
            this.dynamicPropertiesControlLive.TabIndex = 25;
            // 
            // DynamicLiveControl
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.Controls.Add(this.dynamicPropertiesControlLive);
            this.Controls.Add(this.m_liveStopButton);
            this.Controls.Add(this.m_liveStartButton);
            this.Controls.Add(this.comboBoxChannels);
            this.Controls.Add(this.label12);
            this.Name = "DynamicLiveControl";
            this.Size = new System.Drawing.Size(505, 135);
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.Label label12;
        private System.Windows.Forms.ComboBox comboBoxChannels;
        private System.Windows.Forms.Button m_liveStartButton;
        private System.Windows.Forms.Button m_liveStopButton;
        private DynamicPropertiesControl dynamicPropertiesControlLive;
    }
}
