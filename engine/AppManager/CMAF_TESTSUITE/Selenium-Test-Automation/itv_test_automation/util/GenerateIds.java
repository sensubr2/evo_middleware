

public class GenerateIds {

	/**
	 * @param args
	 */
	public static void main(String[] args) {
			final int[][][] pageArr = {{{0,0,0,0},{0,0},{0,0},{0,0}},{{0,0},{0,0,0,0,0,0,0,0}},{{0,0},{0}}};
//			final int[][][] pageArr = {{{0}}};
			final String id1 = "col", id2 = "status";
			StringBuilder idString = new StringBuilder();
				System.out.println("Total number of pages : "+pageArr.length);
				for (int i = 0; i < pageArr.length; i++) {
					System.out.println("Page "+i+", number of sequences : "+pageArr[i].length);
					for (int j = 0; j < pageArr[i].length; j++) {
						System.out.println("Sequence "+j+", number of Tests : "+pageArr[i][j].length);
						for (int k = 0; k < pageArr[i][j].length; k++) {
							idString.delete(0, idString.length());
							idString.append(id1);
							idString.append(i);
							idString.append(j);
							idString.append(k);
							idString.append(id2);
							idString.trimToSize();
							System.out.println(idString.toString());
						}
					}
				}

	}

}
