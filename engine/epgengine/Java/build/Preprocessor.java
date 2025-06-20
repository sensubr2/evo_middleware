import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;
import java.io.FileWriter;
import java.io.PrintWriter;
import java.util.Enumeration;
import java.util.Hashtable;
import java.util.Stack;


class FeatureBlock
{
	static final byte ACTIVE_IF = 0;
	static final byte ACTIVE_ELSE = 1;
	static final byte ACTIVE_NONE = 2;
	
	int ActiveBlock = ACTIVE_IF;
	boolean CurrentState = true;
	boolean BlockStart = true;
}

public class Preprocessor {
	private static final int FEATURE_USED = 0;

	private static final int FEATURE_NOT_USED = 1;

	private static final int FEATURE_NOT_LISTED = 2;

	private static final int PARSING_ERROR = 3;

	private static final int END_ENCOUNTERED = 4;

	LexenAndSyn las = null;

	Hashtable featureList = null;

	String boxType = "";

	String srcPath = "";

	int counter = 0;

	static boolean enabledAllFeature = false;
	/*These tow variables  together keep necessary information to parse nested 
	featre blocks. top stores the depth of the current block while the stack stores 
	the active parts of each feature block.
	*/
	FeatureBlock depthStack[] = new FeatureBlock[10];
	int top = -1;
	
	public Preprocessor() {
	}

	public Preprocessor(String type, String path) {
		try {
			String tmp = type.substring(type.lastIndexOf(System
					.getProperty("file.separator")));
			boxType = tmp;
			srcPath = path;
		} catch (Exception e) {
		}
	}

	public void readPropertyFile(String path, String buildToolPath,
			String featureDefines, String target) {
        String tmpTarget = target.substring(target.lastIndexOf(System.getProperty("file.separator"))+1);
		System.out.println(tmpTarget);
		String fileName = path + System.getProperty("file.separator")
				+ "projects" + System.getProperty("file.separator") + boxType
				+ System.getProperty("file.separator") +tmpTarget +System.getProperty("file.separator")  + "defines.mk";
		featureList = new Hashtable();
		FileReader fr = null;
		BufferedReader inputStream = null;
		File f = null;
		boolean iniFileUsed = false;

		try {
			try {
				f = new File(fileName);
				if (!f.exists()) {
					fileName = buildToolPath
							+ System.getProperty("file.separator") + "Ini"
							+ System.getProperty("file.separator")
							+ "NDS_build_BootJava_Types.ini";
					System.out.println("BuildTool file name::" + fileName);
					f = new File(fileName);
					if (!f.exists()) {
						System.out
								.println("Either a defines.mk or .ini file should be present");
						System.exit(2);
					}
					iniFileUsed = true;
				}
			} catch (Exception e) {
				System.out
						.println("Either a defines.mk or .ini file should be present");
			}

			if (iniFileUsed) {
				fr = new FileReader(f);
				inputStream = new BufferedReader(fr);
				String inLine = null;
				while ((inLine = inputStream.readLine()) != null) {
					if (!((inLine.trim().toUpperCase()).startsWith("#"))) {
						String[] keyValuePair = inLine.trim().split(":=");
						if (keyValuePair != null) {
							if (keyValuePair.length == 2
									&& (keyValuePair[1]
											.equalsIgnoreCase("used") || keyValuePair[1]
											.equalsIgnoreCase("unused"))) {
								if (keyValuePair[0].equals("FEATURE_ALL")
										&& keyValuePair[1]
												.equalsIgnoreCase("used")) {
									System.out.println("FEATURE_ALL is used");
									enabledAllFeature = true;
									break;
								}
								featureList.put(keyValuePair[0],
										keyValuePair[1]);
								System.out.println("Key::" + keyValuePair[0]
										+ " Value::" + keyValuePair[1]);
							}

						} else {
							System.out
									.println("No Feature definition found: All the features are being disabled.");
						}

					}
				}
			} else {
				int beginIndex = 0;
				int length = featureDefines.length();
				int endIndex = length;
				boolean flag = true;
				while (flag) {
					beginIndex = featureDefines.lastIndexOf("FEATURE_");
					if (beginIndex <= 0) {
						flag = false;
						break;
					}
					String str = featureDefines.substring(beginIndex, endIndex);
					String[] keyValuePair = str.trim().split(":=");
					if (keyValuePair != null) {
						if (keyValuePair.length == 2
								&& (keyValuePair[1].equalsIgnoreCase("used") || keyValuePair[1]
										.equalsIgnoreCase("unused"))) {
							if (keyValuePair[0].equals("FEATURE_ALL")
									&& keyValuePair[1]
													.equalsIgnoreCase("used")){
								System.out.println("FEATURE_ALL is used");
								enabledAllFeature = true;
								break;
							}
							featureList.put(keyValuePair[0], keyValuePair[1]);
							System.out.println("Key::" + keyValuePair[0]
									+ " Value::" + keyValuePair[1]);
						}
					} else {
						System.out
								.println("No Feature definition found: All the features are being disabled.");
						flag = false;
					}
					featureDefines = featureDefines.substring(0, beginIndex);
					endIndex = featureDefines.length();
				}

			}
		} catch (Exception e) {
			System.out.println("problem reading feature definition file");
		} finally {
			try {
				fr.close();
				inputStream.close();
			} catch (Exception e) {
			}
		}
		las = new LexenAndSyn(this.featureList);
	}

	public void preprocessJavaCode(File rootNode) {
			String[] fileList = rootNode.list();
			int numberOfSubNodes = fileList.length;

			for (int count = 0; count < numberOfSubNodes; count++) {
				File tmpFile = new File(rootNode.getAbsolutePath()
						+ System.getProperty("file.separator")
						+ fileList[count]);
				if (tmpFile.isDirectory()) {
					try {
						preprocessJavaCode(tmpFile);
					} catch (Exception e) {
						e.printStackTrace();
						break;
					}
				} else {
					counter++;
					preprocess(tmpFile);
				}
			}
	}

	private class LexenAndSyn {
		private Stack tokenStack = null;

		private Hashtable featureList = null;

		LexenAndSyn(Hashtable featureList) {
			this.featureList = featureList;
			this.tokenStack = new Stack();
		}

		/**
		 * Lexen & syntax analyser algo
		 * 
		 * Error check is completely NOT DONE.....0.
		 * 
		 * @param line
		 * @return
		 */
		private int featureUsed(String line) {
			int isUsed = FEATURE_NOT_USED;
			boolean continue4Next = true;
			String str = "";
			char[] ch = line.toCharArray();
			for (int i = 0; continue4Next && (i < ch.length);) {
				switch (ch[i]) {
				case '/':
				case '[':
				case ' ':
				case '\t':
					/* Skip the characters */
					i++;
					break;
				case '|':
					if (ch[i + 1] != '|') {
						isUsed = PARSING_ERROR;
						continue4Next = false;
					}
					i += 2;
					if (isUsed == FEATURE_USED) {
						continue4Next = false;
					}
					str = "";
					break;
				case '&':
					if (ch[i + 1] != '&') {
						isUsed = PARSING_ERROR;
						continue4Next = false;
					}
					i += 2;
					if (isUsed == FEATURE_NOT_USED) {
						continue4Next = false;
					}
					str = "";
					break;
				case ']':
					i++;
					if(str.trim().endsWith("_ND"))
					{
						isUsed = isUsed(str.substring(0,str.length()-3));
						if(isUsed == FEATURE_USED)
						{
							isUsed = FEATURE_NOT_USED;
						}
						else
						{
							isUsed = FEATURE_USED;
						}
					}
					else
					{
						isUsed = isUsed(str);
					}
					if (isUsed == PARSING_ERROR || isUsed == FEATURE_NOT_LISTED) {
						continue4Next = false;
					}
					break;
				default:
					str += ch[i++];
					break;
				}
			}

			return isUsed;
		}

		private int isUsed(String featureName) {
			int isUsed = FEATURE_NOT_LISTED;
			String key;
			if(enabledAllFeature == false)
			{
				for (Enumeration e = this.featureList.keys(); e.hasMoreElements();) {
					key = e.nextElement().toString();
					if ((key.trim() + "_START").equals(featureName.trim())) {
						String value = this.featureList.get(key).toString();
						if (value == null || value.equals("")) {
							value = "UNUSED";
						}
						if (value.equalsIgnoreCase("unused")) {
							isUsed = FEATURE_NOT_USED;
						} else {
							isUsed = FEATURE_USED;
						}
						break;
					} else if ((key.trim() + "_END").equals(featureName.trim())) {
						isUsed = END_ENCOUNTERED;
					}
				}
			}
			else
			{
				if(featureName.trim().equals("FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START"))
				{
					isUsed = FEATURE_NOT_USED;
				}
				else
				{
					isUsed = FEATURE_USED;
				}
			}
			return isUsed;
		}
	}

	private String fName = null;

	public void preprocess(File fileName) {
		try {
			File f = new File(fileName.getAbsolutePath());
			File f1 = new File(fileName.getAbsolutePath() + "__");
			fName = fileName.getName();

			FileReader fr = new FileReader(f);
			FileWriter fw = new FileWriter(f1);
			BufferedReader inputStream = new BufferedReader(fr);
			PrintWriter outputStream = new PrintWriter(fw);
			String inLine = null;
			
		
			FeatureBlock obj = new FeatureBlock();
			obj.BlockStart = false;
			top ++;
			depthStack[top] = obj;
			while ((inLine = inputStream.readLine()) != null) {
			if(inLine.trim().startsWith("//[FEATURE_") && inLine.trim().endsWith("_END]//"))
			{
				top --;
				if(top < 0)
				{
					break; /*Error in parsing.*/
				}
			}
			else if((inLine.trim().startsWith("//[FEATURE_") && inLine.trim().endsWith("_START]//"))||(inLine.trim().startsWith("//[FEATURE_") && inLine.trim().endsWith("_START_ND]//"))) /*found one block*/
			{
				obj = new FeatureBlock();
				if(depthStack[top].CurrentState)
				{
					int status = las.featureUsed(inLine);
					if(status == FEATURE_NOT_USED || status == FEATURE_NOT_LISTED)
					{
						obj.ActiveBlock = FeatureBlock.ACTIVE_ELSE;
						obj.CurrentState = false;
					}
				}
				else
				{
					obj.ActiveBlock = FeatureBlock.ACTIVE_NONE;
					obj.CurrentState = false;
				}
				depthStack[++top] = obj;
			}
			else if(inLine.trim().equals("//[ELSE]//"))
			{
				if(depthStack[top].BlockStart == false)
				{
					System.out.println("Java Preprocessor: Error in Parsing...!!!!");
					System.exit(1);
				}
				depthStack[top].BlockStart = false;
				
				if(depthStack[top].ActiveBlock != FeatureBlock.ACTIVE_NONE)
				{
					depthStack[top].CurrentState = !(depthStack[top].CurrentState);
				}
			}
			else
			{
				outputStream.println(((depthStack[top].CurrentState) ? "" : "//") + inLine);
				continue;
			}
			outputStream.println(inLine);
		}
		top--;
		if(top != -1)
		{
			System.out.println("Java Preprocessor: Error in Parsing...!!!!");
			System.exit(1);
		}
		outputStream.close();
		inputStream.close();
		fr.close();
		boolean b = f.delete();
		b = f1.renameTo(f);
		} catch (Exception e) {
			e.printStackTrace();
		}
	}

	public static void main(String args[]) {
		/*
		 * arg[0] is used to get boxtype, boxtype is parsed from $(buiild)
		 * arg[1] is used for property file or feature specification file path
		 * arg[2] is used for build_tool_path for HDI projects using build tool
		 * arg[3] is used for preprocessed folder path arg[4] is used for
		 * feature defines variable
		 */
		if(args[4].trim().equals("FEATURE_ALL"))
		{
			enabledAllFeature = true;
		}
		Preprocessor obj = new Preprocessor(args[0], args[1]);
		obj.readPropertyFile(args[1], args[2], args[4],args[5]);
		File f = new File(args[3]);
		System.out.println(f.getAbsolutePath());
		obj.preprocessJavaCode(f);
	}
}
