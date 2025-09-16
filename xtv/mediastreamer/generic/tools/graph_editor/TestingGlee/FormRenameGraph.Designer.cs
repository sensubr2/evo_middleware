namespace TestingGlee
{
    partial class FormRenameGraph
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
            System.ComponentModel.ComponentResourceManager resources = new System.ComponentModel.ComponentResourceManager(typeof(FormRenameGraph));
            this.comboBoxNameToChange = new System.Windows.Forms.ComboBox();
            this.label1 = new System.Windows.Forms.Label();
            this.textBoxNewName = new System.Windows.Forms.TextBox();
            this.label2 = new System.Windows.Forms.Label();
            this.buttonAccpet = new System.Windows.Forms.Button();
            this.ButtonCancel = new System.Windows.Forms.Button();
            this.SuspendLayout();
            // 
            // comboBoxNameToChange
            // 
            this.comboBoxNameToChange.FormattingEnabled = true;
            this.comboBoxNameToChange.Location = new System.Drawing.Point(36, 35);
            this.comboBoxNameToChange.Name = "comboBoxNameToChange";
            this.comboBoxNameToChange.Size = new System.Drawing.Size(366, 21);
            this.comboBoxNameToChange.TabIndex = 0;
            this.comboBoxNameToChange.SelectedIndexChanged += new System.EventHandler(this.comboBoxNameToChange_SelectedIndexChanged);
            // 
            // label1
            // 
            this.label1.AutoSize = true;
            this.label1.Location = new System.Drawing.Point(108, 9);
            this.label1.Name = "label1";
            this.label1.Size = new System.Drawing.Size(116, 13);
            this.label1.TabIndex = 1;
            this.label1.Text = "Graph name to change";
            // 
            // textBoxNewName
            // 
            this.textBoxNewName.Location = new System.Drawing.Point(36, 113);
            this.textBoxNewName.Name = "textBoxNewName";
            this.textBoxNewName.Size = new System.Drawing.Size(366, 20);
            this.textBoxNewName.TabIndex = 2;
            this.textBoxNewName.TextChanged += new System.EventHandler(this.textBoxNewName_TextChanged);
            // 
            // label2
            // 
            this.label2.AutoSize = true;
            this.label2.Location = new System.Drawing.Point(111, 94);
            this.label2.Name = "label2";
            this.label2.Size = new System.Drawing.Size(88, 13);
            this.label2.TabIndex = 3;
            this.label2.Text = "New graph name";
            // 
            // buttonAccpet
            // 
            this.buttonAccpet.Enabled = false;
            this.buttonAccpet.Location = new System.Drawing.Point(48, 188);
            this.buttonAccpet.Name = "buttonAccpet";
            this.buttonAccpet.Size = new System.Drawing.Size(75, 23);
            this.buttonAccpet.TabIndex = 4;
            this.buttonAccpet.Text = "Accpet";
            this.buttonAccpet.UseVisualStyleBackColor = true;
            this.buttonAccpet.Click += new System.EventHandler(this.buttonAccpet_Click);
            // 
            // ButtonCancel
            // 
            this.ButtonCancel.Location = new System.Drawing.Point(242, 188);
            this.ButtonCancel.Name = "ButtonCancel";
            this.ButtonCancel.Size = new System.Drawing.Size(75, 23);
            this.ButtonCancel.TabIndex = 5;
            this.ButtonCancel.Text = "Cancel";
            this.ButtonCancel.UseVisualStyleBackColor = true;
            this.ButtonCancel.Click += new System.EventHandler(this.ButtonCancel_Click);
            // 
            // FormRenameGraph
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(436, 262);
            this.Controls.Add(this.ButtonCancel);
            this.Controls.Add(this.buttonAccpet);
            this.Controls.Add(this.label2);
            this.Controls.Add(this.textBoxNewName);
            this.Controls.Add(this.label1);
            this.Controls.Add(this.comboBoxNameToChange);
            this.Icon = ((System.Drawing.Icon)(resources.GetObject("$this.Icon")));
            this.Name = "FormRenameGraph";
            this.Text = "Rename Graph";
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.ComboBox comboBoxNameToChange;
        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.TextBox textBoxNewName;
        private System.Windows.Forms.Label label2;
        private System.Windows.Forms.Button buttonAccpet;
        private System.Windows.Forms.Button ButtonCancel;
    }
}