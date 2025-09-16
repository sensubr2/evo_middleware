namespace TestingGlee
{
    partial class RemoveNode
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
            System.ComponentModel.ComponentResourceManager resources = new System.ComponentModel.ComponentResourceManager(typeof(RemoveNode));
            this.buttonAcceptRemoveNode = new System.Windows.Forms.Button();
            this.buttonCancelRemoveNode = new System.Windows.Forms.Button();
            this.comboBox1 = new System.Windows.Forms.ComboBox();
            this.label1 = new System.Windows.Forms.Label();
            this.label2 = new System.Windows.Forms.Label();
            this.SuspendLayout();
            // 
            // buttonAcceptRemoveNode
            // 
            this.buttonAcceptRemoveNode.Enabled = false;
            this.buttonAcceptRemoveNode.Location = new System.Drawing.Point(85, 146);
            this.buttonAcceptRemoveNode.Name = "buttonAcceptRemoveNode";
            this.buttonAcceptRemoveNode.Size = new System.Drawing.Size(75, 23);
            this.buttonAcceptRemoveNode.TabIndex = 3;
            this.buttonAcceptRemoveNode.Text = "Accept";
            this.buttonAcceptRemoveNode.UseVisualStyleBackColor = true;
            this.buttonAcceptRemoveNode.Click += new System.EventHandler(this.buttonAcceptRemoveNode_Click);
            // 
            // buttonCancelRemoveNode
            // 
            this.buttonCancelRemoveNode.Location = new System.Drawing.Point(210, 146);
            this.buttonCancelRemoveNode.Name = "buttonCancelRemoveNode";
            this.buttonCancelRemoveNode.Size = new System.Drawing.Size(75, 23);
            this.buttonCancelRemoveNode.TabIndex = 4;
            this.buttonCancelRemoveNode.Text = "Cancel";
            this.buttonCancelRemoveNode.UseVisualStyleBackColor = true;
            this.buttonCancelRemoveNode.Click += new System.EventHandler(this.buttonCancelRemoveNode_Click);
            // 
            // comboBox1
            // 
            this.comboBox1.FormattingEnabled = true;
            this.comboBox1.Location = new System.Drawing.Point(12, 91);
            this.comboBox1.Name = "comboBox1";
            this.comboBox1.Size = new System.Drawing.Size(412, 21);
            this.comboBox1.TabIndex = 5;
            this.comboBox1.SelectedIndexChanged += new System.EventHandler(this.comboBox1_SelectedIndexChanged);
            // 
            // label1
            // 
            this.label1.AutoSize = true;
            this.label1.Location = new System.Drawing.Point(24, 20);
            this.label1.Name = "label1";
            this.label1.Size = new System.Drawing.Size(371, 13);
            this.label1.TabIndex = 6;
            this.label1.Text = "You can also edit the graph itself. Choose the job to remove using the mouse.";
            // 
            // label2
            // 
            this.label2.AutoSize = true;
            this.label2.Location = new System.Drawing.Point(27, 37);
            this.label2.Name = "label2";
            this.label2.Size = new System.Drawing.Size(315, 13);
            this.label2.TabIndex = 7;
            this.label2.Text = "A chosen job had bold border lines. Now, press the DELETE key.";
            // 
            // RemoveNode
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(436, 266);
            this.Controls.Add(this.label2);
            this.Controls.Add(this.label1);
            this.Controls.Add(this.comboBox1);
            this.Controls.Add(this.buttonCancelRemoveNode);
            this.Controls.Add(this.buttonAcceptRemoveNode);
            this.Icon = ((System.Drawing.Icon)(resources.GetObject("$this.Icon")));
            this.Name = "RemoveNode";
            this.Text = "RemoveNode";
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.Button buttonAcceptRemoveNode;
        private System.Windows.Forms.Button buttonCancelRemoveNode;
        private System.Windows.Forms.ComboBox comboBox1;
        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.Label label2;
    }
}