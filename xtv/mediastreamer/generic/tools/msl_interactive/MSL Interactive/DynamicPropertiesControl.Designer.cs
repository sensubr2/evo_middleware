namespace MslInteractive
{
    partial class DynamicPropertiesControl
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
            this.comboBoxScenario = new System.Windows.Forms.ComboBox();
            this.label1 = new System.Windows.Forms.Label();
            this.comboBoxStrategy = new System.Windows.Forms.ComboBox();
            this.label2 = new System.Windows.Forms.Label();
            this.textBoxTimeBeforeSwitch = new System.Windows.Forms.TextBox();
            this.label3 = new System.Windows.Forms.Label();
            this.SuspendLayout();
            // 
            // comboBoxScenario
            // 
            this.comboBoxScenario.FormattingEnabled = true;
            this.comboBoxScenario.Location = new System.Drawing.Point(22, 21);
            this.comboBoxScenario.Name = "comboBoxScenario";
            this.comboBoxScenario.Size = new System.Drawing.Size(75, 21);
            this.comboBoxScenario.TabIndex = 0;
            // 
            // label1
            // 
            this.label1.AutoSize = true;
            this.label1.Location = new System.Drawing.Point(20, 4);
            this.label1.Name = "label1";
            this.label1.Size = new System.Drawing.Size(49, 13);
            this.label1.TabIndex = 1;
            this.label1.Text = "Scenario";
            // 
            // comboBoxStrategy
            // 
            this.comboBoxStrategy.FormattingEnabled = true;
            this.comboBoxStrategy.Location = new System.Drawing.Point(124, 22);
            this.comboBoxStrategy.Name = "comboBoxStrategy";
            this.comboBoxStrategy.Size = new System.Drawing.Size(121, 21);
            this.comboBoxStrategy.TabIndex = 2;
            // 
            // label2
            // 
            this.label2.AutoSize = true;
            this.label2.Location = new System.Drawing.Point(121, 5);
            this.label2.Name = "label2";
            this.label2.Size = new System.Drawing.Size(131, 13);
            this.label2.TabIndex = 3;
            this.label2.Text = "Apply Switch Def strategy ";
            // 
            // textBoxTimeBeforeSwitch
            // 
            this.textBoxTimeBeforeSwitch.Location = new System.Drawing.Point(269, 22);
            this.textBoxTimeBeforeSwitch.Name = "textBoxTimeBeforeSwitch";
            this.textBoxTimeBeforeSwitch.Size = new System.Drawing.Size(100, 20);
            this.textBoxTimeBeforeSwitch.TabIndex = 4;
            // 
            // label3
            // 
            this.label3.AutoSize = true;
            this.label3.Location = new System.Drawing.Point(266, 5);
            this.label3.Name = "label3";
            this.label3.Size = new System.Drawing.Size(176, 13);
            this.label3.TabIndex = 5;
            this.label3.Text = "Time before switch to set switch def";
            // 
            // DynamicPropertiesControl
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.Controls.Add(this.label3);
            this.Controls.Add(this.textBoxTimeBeforeSwitch);
            this.Controls.Add(this.label2);
            this.Controls.Add(this.comboBoxStrategy);
            this.Controls.Add(this.label1);
            this.Controls.Add(this.comboBoxScenario);
            this.Name = "DynamicPropertiesControl";
            this.Size = new System.Drawing.Size(496, 56);
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.ComboBox comboBoxScenario;
        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.ComboBox comboBoxStrategy;
        private System.Windows.Forms.Label label2;
        private System.Windows.Forms.TextBox textBoxTimeBeforeSwitch;
        private System.Windows.Forms.Label label3;
    }
}
