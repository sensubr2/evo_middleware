namespace MslInteractive
{
    partial class SpeedHandlingControl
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
            this.label2 = new System.Windows.Forms.Label();
            this.m_playbackSetSpeedTB = new System.Windows.Forms.TextBox();
            this.m_setSpeedButton = new System.Windows.Forms.Button();
            this.m_playbackGetSpeedButton = new System.Windows.Forms.Button();
            this.m_playbackGetSpeedTB = new System.Windows.Forms.TextBox();
            this.SuspendLayout();
            // 
            // label2
            // 
            this.label2.AutoSize = true;
            this.label2.Location = new System.Drawing.Point(16, 14);
            this.label2.Name = "label2";
            this.label2.Size = new System.Drawing.Size(38, 13);
            this.label2.TabIndex = 3;
            this.label2.Text = "Speed";
            // 
            // m_playbackSetSpeedTB
            // 
            this.m_playbackSetSpeedTB.Location = new System.Drawing.Point(19, 33);
            this.m_playbackSetSpeedTB.Name = "m_playbackSetSpeedTB";
            this.m_playbackSetSpeedTB.Size = new System.Drawing.Size(72, 20);
            this.m_playbackSetSpeedTB.TabIndex = 4;
            this.m_playbackSetSpeedTB.Text = "1000";
            // 
            // m_setSpeedButton
            // 
            this.m_setSpeedButton.Location = new System.Drawing.Point(16, 58);
            this.m_setSpeedButton.Name = "m_setSpeedButton";
            this.m_setSpeedButton.Size = new System.Drawing.Size(75, 23);
            this.m_setSpeedButton.TabIndex = 5;
            this.m_setSpeedButton.Text = "Set Speed";
            this.m_setSpeedButton.UseVisualStyleBackColor = true;
            this.m_setSpeedButton.Click += new System.EventHandler(this.m_setSpeedButton_Click);
            // 
            // m_playbackGetSpeedButton
            // 
            this.m_playbackGetSpeedButton.Location = new System.Drawing.Point(108, 58);
            this.m_playbackGetSpeedButton.Name = "m_playbackGetSpeedButton";
            this.m_playbackGetSpeedButton.RightToLeft = System.Windows.Forms.RightToLeft.Yes;
            this.m_playbackGetSpeedButton.Size = new System.Drawing.Size(75, 23);
            this.m_playbackGetSpeedButton.TabIndex = 10;
            this.m_playbackGetSpeedButton.Text = "Get Speed";
            this.m_playbackGetSpeedButton.UseVisualStyleBackColor = true;
            this.m_playbackGetSpeedButton.Click += new System.EventHandler(this.m_playbackGetSpeedButton_Click);
            // 
            // m_playbackGetSpeedTB
            // 
            this.m_playbackGetSpeedTB.BackColor = System.Drawing.Color.Linen;
            this.m_playbackGetSpeedTB.Location = new System.Drawing.Point(108, 32);
            this.m_playbackGetSpeedTB.Name = "m_playbackGetSpeedTB";
            this.m_playbackGetSpeedTB.ReadOnly = true;
            this.m_playbackGetSpeedTB.Size = new System.Drawing.Size(75, 20);
            this.m_playbackGetSpeedTB.TabIndex = 11;
            // 
            // SpeedHandlingControl
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.Controls.Add(this.m_playbackGetSpeedTB);
            this.Controls.Add(this.m_playbackGetSpeedButton);
            this.Controls.Add(this.m_setSpeedButton);
            this.Controls.Add(this.m_playbackSetSpeedTB);
            this.Controls.Add(this.label2);
            this.Name = "SpeedHandlingControl";
            this.Size = new System.Drawing.Size(202, 92);
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.Label label2;
        private System.Windows.Forms.TextBox m_playbackSetSpeedTB;
        private System.Windows.Forms.Button m_setSpeedButton;
        private System.Windows.Forms.Button m_playbackGetSpeedButton;
        private System.Windows.Forms.TextBox m_playbackGetSpeedTB;
    }
}
