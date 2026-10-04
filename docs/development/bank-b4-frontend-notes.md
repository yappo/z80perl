# B4 frontend移行の継続事項

2026-09-30。B4全体は未完了。94種のOP入口の接続版は1,034件＋分割ROM部品233件が成功。その後compiler context、Bison表、shift/reduce、reader/lexer、print・式の意味処理を接続しcompiler組190件が成功した。scalar名解決と文末のmy有効化・代入・増減を追加した意味処理47件も成功した。全体1,034件の再実行とは分ける。最新の状態は[B4記録](bank-b4.md)、理由はD111以降。

## 接続済みの入口

- `compile32_new/view/delete`: unit、独立RAMページ、parser/scope vectorの所有者。専用ページは窓Cを使う。実行文脈とは別のページであり、同時に同じCPU窓へ写さない。
- `compile32_push/reduce_begin/rhs/reduce_end`: 幅32 Bのparser frameを扱う。frame先頭はstate u16と予約u16、続いてfirst/last/tree/count/location/binding hint/spareのu32。IDはunitから借りる。RHS読取りは`CC32_FRAME`へコピーする。
- `parser32_next/feed/reduce_done`: 次のtokenが必要ならstatus1、意味処理が必要なら2、受理なら3、失敗なら4と`CC32_ERRNO`を残す。低位byteのreduce観測はF7へ出す。デフォルトreduceをlexerより先に実行する順序をnative Bisonとも照合した。
- `compiler32_step/parse`: validation、lexer、意味処理をZ80で呼ぶ。中断点はtoken/reduceの処理後。文法actionの対応は`tools/bank/semantic-actions.mjs`から生成し、未移行actionは明示エラー。現時点は148種類すべてにZ80の入口を接続し、全compiler組の検証を進めている。入口の網羅だけで意味の正しさが証明されたとは扱わない。`simple_done`も新symbolの文末有効化を呼ぶ。
- `compiler-symbols.inc`はsigilを先頭に付けた永続name bufferを比較し、unit-owned bindingの+24へglobal/visible/pending/closedを保存する。runtimeのSVと混同しない。scope、subの名前解決、外側lexicalの捕捉を接続した。捕捉情報は各関数のmetadataへ登録し、実際のSV所有者はCV生成時に保持する。
- Bison2.3、文法`perly-m20.y`は継続。表はROMのsigned16列。現時点の47ページimageは、移行中の旧処理系も含む。

定数式・定数subの集中65件、その後の回収/警告接続版11件が成功した。全compiler組の結果はまだ確認中。定数の受理後回収と解析ピークの代償はD115。

## 完了まで維持すること

1. ソースの読取りとtokenの意味値を分ける。位置・長さはu32、言語のIV値は16ビットのまま。既存のASCII全入力検査、先頭ゼロ/数値suffixの拒否、引用・q/qq/qw・変数展開・文脈依存のtoken化を落とさない。未対応の構文を別の意味で受理しない。
2. 入力を保持するcompilerと、実行後にも残る名前を分ける。compilerはsource bufferを独立に保持し、unitのsourceを後で回収しても読取りを継続できる。`source-reader.inc`と部品試験を接続済み。lexerは名前と文字列をunitが保持するreadonly PVへコピーする。binding/functionの名前bufferへの移譲と、不要なtoken定数の回収は意味処理とともに接続する。
3. 名前はソースのCPU pointerを保持しない。永続bufferの名前、u32 binding ID、scope、関数IDと可視性を扱う。myの有効化は文終了後。global参照でstrict相当の制約を追加せず、未設定はundef、書込み後に保持する。
4. semantic fragmentはfirst/last/treeのID列を持ち、OPの辺はunit内の借用ID。短いOP viewを別のhelperを呼んだ後に再利用しない。位置はunit-owned location recordへ保存する。
5. 名前付きsubのmetadata、匿名CVの捕捉、初回pad、引数のlvalue化を既存仕様へ接続する。直接の配列要素をforeachへ渡す場合と、配列全体の穴の遅延別名を区別する。詳細は[callの移行メモ](bank-b4-call-migration-notes.md)。
6. 比較、短絡、代入、list文脈、map/grep/sort、末尾値のcapture flag、warn/dieの位置を現在のhandler契約どおり生成する。grammar action名と新しいZ80 actionの対応を記録し、黙ってno-opへ落とさない。
7. 定数畳み込み・readonly・定数sub・prototype警告と中間OP/定数の回収を移す。unitからlive CVへの強い参照を作り、CV→unitと管理上の循環にしない。
8. 仮配置の根F020〜F78Bを最終の常駐領域Eへ移す。試験driverの出力欄との重複も検査する。bank gateのF000〜F01Fと旧処理系の一時配置は、標準入口の切替時にまとめて整理する。

## 検証と残る段階

準備済みtoken/OPの成功を実ソースの成功とは数えない。既存の言語試験と固定Perl5.44.0比較を新経路へ接続し、所有者・readonly・容量不足を確認する。B4の全条件と性能測定を終えてから通常コミットする。

B5ではページ境界のソース、3単位以上・合計64 KiB超、名前とsourceの寿命、外側の解析中に内側を解析・実行して復帰する経路を完成させる。B6のCLI/Web、B7の全受け入れも引き続き自律実施する。新しい言語機能のM22以降やPRのmergeは開始しない。

## 次の起動入口の準備（2026-09-30）

全compiler組を検証する間に、旧ABIの機械語を持たないresident ROMと、Z80の起動/入力loaderを別ファイルへ準備している。まだ本番imageへ接続・検証していない。根E020〜E78B、起動の保持者E790以降、試験driverの出力E800以降を最終配置の候補とする。

入力装置はE0の一byte読取りとE1の残量有無だけを持つFIFO。名前長u32、ソース長u32、名前bytes、ソースbytesの順序はソフトウェアの形式で、装置は解釈しない。Z80のloaderがbufferを確保し、ページごとに窓8へ写してIN/LDで転送する。`tools/shared/byte-input.mjs`のFIFO部品3件は成功した。CPUバス・snapshotとの接続、新起動入口、容量不足・途中EOFはこれから検証する。B5の複数unit・追加解析の完成とは扱わない。
