

== ビルドの方法 ==

(1) libwww/ml/smil以下のファイルを全てリンクする

(2) slim/config/config.h の中で
#define SLIM_CONFIG_USE_SMIL
とdefineする

これでStandard ProfileではSMILコンテンツが見られるはず。


== audio、及びその他のプラグインについて ==

FlashやSVGのプラグインは、通常の方法で組み込んで、

<ref src="sample.smp" type="application/x-simple-plugin" width="30" height="30" region="Image"/>


という風に、refタグで指定してやれば良い。
audioに関しては音のプラグインを組み込んでaudioタグで指定してやれば鳴る。


==  対応タグと備考 ==

まず、ここに無いタグは無視する。
だから、headやmeta、smil、body等の何もしていないタグは、
ここには含めていない。
また、基本的にはSMIL 2.0のサブセット、SMIL Basicに準拠。

・layout
CSSにも対応済み。対応していないタイプの時に次のlayoutに進む、
という機能は未実装。

・region
・root-layout
widthとheightには未対応。このwidthとheightはウィンドウのサイズと
仕様でなっていたので、無視するのが正しいと判断。

・a
フラグメントジャンプ、sourcePlayStateやdestinationPlayState等のstate関係には未対応

・audio
サウンド関係のプラグインを組み込む事

・img
・text
テキスト内の改行等をどう扱うかが定められていないので、
まずは改行のあるテキストファイルは未対応とした。

・dur
・begin
・end

・par
・seq
