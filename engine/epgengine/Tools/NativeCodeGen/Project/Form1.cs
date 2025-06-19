using System;
using System.Drawing;
using System.Collections;
using System.ComponentModel;
using System.Windows.Forms;
using System.Data;
using System.IO;
using System.Text;
using System.Threading;

using NativeCodeGen.Src.Parser;

namespace NativeCodeGen
{
	/// <summary>
	/// Summary description for Form1.
	/// </summary>
	public class Form1 : System.Windows.Forms.Form
	{
		private System.Windows.Forms.GroupBox groupBox1;
		private System.Windows.Forms.GroupBox groupBox2;
		private System.Windows.Forms.TextBox source;
		private System.Windows.Forms.TextBox destination;
		private System.Windows.Forms.Button button1;
		private System.Windows.Forms.Button button2;
		private System.Windows.Forms.Button ok;
		private System.Windows.Forms.Button cancel;
		private System.Windows.Forms.CheckBox folderSelection;
		private System.Windows.Forms.Label statusBar;
		/// <summary>
		/// Required designer variable.
		/// </summary>
		private System.ComponentModel.Container components = null;

		public Form1()
		{
			//
			// Required for Windows Form Designer support
			//
			InitializeComponent();

			//
			// TODO: Add any constructor code after InitializeComponent call
			//
			loadConfig();
		}

		/// <summary>
		/// Clean up any resources being used.
		/// </summary>
		protected override void Dispose( bool disposing )
		{
			if( disposing )
			{
				if (components != null) 
				{
					components.Dispose();
				}
			}
			base.Dispose( disposing );
		}

		#region Windows Form Designer generated code
		/// <summary>
		/// Required method for Designer support - do not modify
		/// the contents of this method with the code editor.
		/// </summary>
		private void InitializeComponent()
		{
			System.Resources.ResourceManager resources = new System.Resources.ResourceManager(typeof(Form1));
			this.groupBox1 = new System.Windows.Forms.GroupBox();
			this.folderSelection = new System.Windows.Forms.CheckBox();
			this.source = new System.Windows.Forms.TextBox();
			this.button2 = new System.Windows.Forms.Button();
			this.groupBox2 = new System.Windows.Forms.GroupBox();
			this.destination = new System.Windows.Forms.TextBox();
			this.button1 = new System.Windows.Forms.Button();
			this.ok = new System.Windows.Forms.Button();
			this.cancel = new System.Windows.Forms.Button();
			this.statusBar = new System.Windows.Forms.Label();
			this.groupBox1.SuspendLayout();
			this.groupBox2.SuspendLayout();
			this.SuspendLayout();
			// 
			// groupBox1
			// 
			this.groupBox1.Controls.Add(this.folderSelection);
			this.groupBox1.Controls.Add(this.source);
			this.groupBox1.Controls.Add(this.button2);
			this.groupBox1.Location = new System.Drawing.Point(16, 8);
			this.groupBox1.Name = "groupBox1";
			this.groupBox1.Size = new System.Drawing.Size(576, 96);
			this.groupBox1.TabIndex = 0;
			this.groupBox1.TabStop = false;
			this.groupBox1.Text = "Input";
			// 
			// folderSelection
			// 
			this.folderSelection.Location = new System.Drawing.Point(32, 56);
			this.folderSelection.Name = "folderSelection";
			this.folderSelection.Size = new System.Drawing.Size(120, 24);
			this.folderSelection.TabIndex = 3;
			this.folderSelection.Text = "Select whole folder";
			// 
			// source
			// 
			this.source.Location = new System.Drawing.Point(16, 24);
			this.source.Name = "source";
			this.source.Size = new System.Drawing.Size(520, 20);
			this.source.TabIndex = 0;
			this.source.Text = "";
			// 
			// button2
			// 
			this.button2.Location = new System.Drawing.Point(536, 23);
			this.button2.Name = "button2";
			this.button2.Size = new System.Drawing.Size(24, 23);
			this.button2.TabIndex = 2;
			this.button2.Text = "...";
			this.button2.Click += new System.EventHandler(this.button2_Click);
			// 
			// groupBox2
			// 
			this.groupBox2.Controls.Add(this.destination);
			this.groupBox2.Controls.Add(this.button1);
			this.groupBox2.Location = new System.Drawing.Point(16, 112);
			this.groupBox2.Name = "groupBox2";
			this.groupBox2.Size = new System.Drawing.Size(576, 56);
			this.groupBox2.TabIndex = 1;
			this.groupBox2.TabStop = false;
			this.groupBox2.Text = "Output";
			// 
			// destination
			// 
			this.destination.Location = new System.Drawing.Point(16, 20);
			this.destination.Name = "destination";
			this.destination.Size = new System.Drawing.Size(520, 20);
			this.destination.TabIndex = 1;
			this.destination.Text = "";
			// 
			// button1
			// 
			this.button1.Location = new System.Drawing.Point(536, 19);
			this.button1.Name = "button1";
			this.button1.Size = new System.Drawing.Size(24, 23);
			this.button1.TabIndex = 1;
			this.button1.Text = "...";
			this.button1.Click += new System.EventHandler(this.button1_Click);
			// 
			// ok
			// 
			this.ok.Location = new System.Drawing.Point(432, 184);
			this.ok.Name = "ok";
			this.ok.TabIndex = 2;
			this.ok.Text = "OK";
			this.ok.Click += new System.EventHandler(this.ok_Click);
			// 
			// cancel
			// 
			this.cancel.Location = new System.Drawing.Point(518, 184);
			this.cancel.Name = "cancel";
			this.cancel.TabIndex = 3;
			this.cancel.Text = "Cancel";
			this.cancel.Click += new System.EventHandler(this.cancel_Click);
			// 
			// statusBar
			// 
			this.statusBar.BorderStyle = System.Windows.Forms.BorderStyle.Fixed3D;
			this.statusBar.Dock = System.Windows.Forms.DockStyle.Bottom;
			this.statusBar.Location = new System.Drawing.Point(0, 230);
			this.statusBar.Name = "statusBar";
			this.statusBar.Size = new System.Drawing.Size(608, 23);
			this.statusBar.TabIndex = 4;
			// 
			// Form1
			// 
			this.AutoScaleBaseSize = new System.Drawing.Size(5, 13);
			this.ClientSize = new System.Drawing.Size(608, 253);
			this.Controls.Add(this.statusBar);
			this.Controls.Add(this.cancel);
			this.Controls.Add(this.ok);
			this.Controls.Add(this.groupBox2);
			this.Controls.Add(this.groupBox1);
			this.Icon = ((System.Drawing.Icon)(resources.GetObject("$this.Icon")));
			this.Name = "Form1";
			this.Text = "Native Code Generator";
			this.groupBox1.ResumeLayout(false);
			this.groupBox2.ResumeLayout(false);
			this.ResumeLayout(false);

		}
		#endregion

		/// <summary>
		/// The main entry point for the application.
		/// </summary>
		[STAThread]
		static void Main() 
		{
			Application.Run(new Form1());
		}

		private void button2_Click(object sender, System.EventArgs e)
		{
			if(this.folderSelection.Checked)
			{
				FolderBrowserDialog openFileDialog = new FolderBrowserDialog();

				DialogResult result = openFileDialog.ShowDialog(this);
				if(result == DialogResult.OK)
				{
					this.source.Text = openFileDialog.SelectedPath;
				}
			}
			else
			{
				OpenFileDialog openFileDialog = new OpenFileDialog();

				openFileDialog.Filter = "Java class files (*.class)|*.class|All files (*.*)|*.*" ;
				DialogResult result = openFileDialog.ShowDialog(this);
				if(result == DialogResult.OK)
				{
					this.source.Text = openFileDialog.FileName;
				}
			}
		}

		private void button1_Click(object sender, System.EventArgs e)
		{
			FolderBrowserDialog openFileDialog = new FolderBrowserDialog();

			DialogResult result = openFileDialog.ShowDialog(this);
			if(result == DialogResult.OK)
			{
				this.destination.Text = openFileDialog.SelectedPath;
			}
		}
		private void loadConfig()
		{
			string path = System.IO.Path.GetTempPath() + "\\config.txt";
			if(File.Exists(path))
			{
				StreamReader reader = File.OpenText(path);
				this.source.Text = reader.ReadLine().Trim();
				this.folderSelection.Checked = Boolean.Parse(reader.ReadLine().Trim());
				this.destination.Text = reader.ReadLine().Trim();
				reader.Close();
			}
		}
		private void saveInputs()
		{
			string content = "";
			content += this.source.Text + "\n";
			content += this.folderSelection.Checked + "\n";
			content += this.destination.Text + "\n";

			byte []buffer = System.Text.Encoding.ASCII.GetBytes(content);
			FileStream fos = File.OpenWrite(System.IO.Path.GetTempPath() + "\\config.txt");
			fos.Write(buffer, 0, buffer.Length);
			fos.Close();
		}
		private Thread worker = null;
		private void ok_Click(object sender, System.EventArgs e)
		{
			ThreadStart ts = new ThreadStart(this.start);
			worker = new Thread(ts);
			worker.Start();
			this.ok.Enabled = false;
		}
		private void start()
		{
			saveInputs();
			if(!this.folderSelection.Checked)
			{
				this.parseFile(this.source.Text, this.destination.Text);
			}
			else
			{
				this.processDirectory(this.source.Text);
			}
			this.ok.Enabled = true;
			this.statusBar.Text = "Completed";
		}
		private void processDirectory(string path)
		{
			DirectoryInfo dir = new DirectoryInfo(path);
			if(dir.Exists)
			{
				FileInfo []files = dir.GetFiles("*.class");
				for(int i = 0; i < files.Length; i++)
				{
					string classFilePath = files[i].FullName;
					string p = classFilePath.Replace(this.source.Text, "");
					string destFolder = destination.Text + "\\" + p.Substring(0, p.LastIndexOf("\\"));
					DirectoryInfo d = new DirectoryInfo(destFolder);
					if(!d.Exists)
					{
						d.Create();
					}
					this.parseFile(classFilePath, destFolder);
				}
				DirectoryInfo []dirs = dir.GetDirectories("*.*");
				for(int i = 0; i < dirs.Length; i++)
				{
					processDirectory(dirs[i].FullName);
				}
			}
			else
			{
				MessageBox.Show(this, "Folder "+dir.Name + "does not exist.", 
					"Error", 
					MessageBoxButtons.OK,
					MessageBoxIcon.Error);
			}
		}
		private void parseFile(string classFilePath, string destination)
		{
			try
			{
				bool innerClass = false;
				this.statusBar.Text = classFilePath;
				this.Update();
				if(classFilePath.EndsWith("Listener.class")) return;
				if(classFilePath.EndsWith("Exception.class")) return;
				
				if(classFilePath.IndexOf("$") > 0)
				{
					innerClass = true;
				}
				ClassFileParser parser = new ClassFileParser();
				parser.parseFile(classFilePath);
				string header = NativeCodeGen.Src.HeaderGenerator.getInstance().generateHeader(parser.getClassFile(), innerClass);
				if(header.Trim().Length > 0)
				{
					string fileName = parser.getClassFile().getName().ToLower();
					fileName = fileName.Substring(fileName.LastIndexOf("/")+1);
					string filePath = destination + "/nat" + fileName.Replace("$", "__") + ".h";
					byte []buffer = System.Text.Encoding.ASCII.GetBytes(header);
					FileStream fos = File.OpenWrite(filePath);
					fos.Write(buffer, 0, buffer.Length);
					fos.Close();
				}
			}
			catch(Exception e)
			{
			}
		}

		private void cancel_Click(object sender, System.EventArgs e)
		{
			if(!this.ok.Enabled) /* Processing is in progress */
			{
				worker.Abort();
			}
			worker.Join();
			Application.Exit();
		}
	}
}
