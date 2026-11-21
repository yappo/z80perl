# 現在の実装と記録の入口

M60まで完了した。Perl 5.44.0を基準に、Class::Accessor::Lite 0.08の原本4本・26項目がZ80で全て成功した。Config::Tiny 2.30の通常試験は5本・14項目が成功し、4本はCwd.pmの159行目で停止した。作者向け3本は固定Perlと同じ理由でskipした。全16ファイルを実行し、未実行ファイルは0本。M59で停止したTest::MoreのSKIP・TODO・subtestの複合入力も、修正版で出力全文と終了0が一致した。 [M60の記録と残る差](development/m60.md)

Web試験を一巡した版はABI 69、実ROM 166ページ、常駐部8,140バイト。Web試験は全104ファイル・1,918件を実行し、全件成功した。正規表現の照合位置、サブルーチン再定義中の警告、バージョン番号の取得を修正した。出力中に機械を保存する際、容量検査ではファイルI/Oが使っているRAMも集計する。[Web試験の修正と検証](reviews/z80perl-2026-11-19/web-suite.md)・[初回構築とWebサンプルの修正](reviews/z80perl-2026-11-19/fixes.md)・[M60の配布試験結果](development/results/m60/distributions-final.json)・[速度の比較条件と実測](development/m55.md)

現行版を基準にした速度調査では、Z80上のバンク呼び出し、バッファ処理、メモリ転送、終了時のID探索を短くした試作を比較した。一般11入力の合計は5.29%減、CPANモジュールを使うアプリケーションは4.63%減だった。いずれもT-stateによる比較で、配布版への採用前の結果である。[速度調査と実ブラウザでの測定](reviews/z80perl-2026-11-21/performance.md)

この調査を進めた試作では、実ブラウザで現行版より文字列表示が21.6%、ハッシュ集計が20.9%、32行のテキスト集計が18.7%短くなった（各3回の中央値）。[追加調査の結果と採用前の確認事項](reviews/z80perl-2026-11-21/twenty-percent.md)

さらに、ID検索と短い転送を共通処理で改善した試作では、通常版と比べて15入力のT-state合計が13.88%減った。別に用意した請求額計算・ログ分類・クロージャの実時間は、ブラウザで各22.32〜22.87%短くなった。前回の試作から新たに短縮した実時間は2.01〜2.34%。[一般的なコードでの測定と次の改善候補](reviews/z80perl-2026-11-21/general-performance.md)

同じ値の格納場所を引き直す回数を減らした。直前の試作から、一般15本の実行量は合計1.93%、Class::Accessor::LiteとConfig::Tinyの原本を使うアプリは1.90%減った。今回の変更だけを加えた通常ビルドはABI 69、実ROM 166ページ、常駐部8,189バイト。[今回の測定と残る試験差](reviews/z80perl-2026-11-21/lookup-reuse.md)

試作を通常のCLIとWebに統合した。標準出力がメモリバンクを戻していなかった問題と、クロージャの解放時に外側の変数表の走査位置を壊していた問題を修正した。前回失敗した28件はすべて成功した。ABI 69、実ROM 166ページ、常駐部8,127バイト。一般15入力のT-state合計は、高速化前の通常版から14.25%減った。実ブラウザでは原本アプリが147.09秒から114.30秒に短縮した。Web全1,918件とTest::More原本の3入力が成功し、配布試験全16ファイルの出力・終了値はM60の記録と一致した。[通常ビルドでの修正と検証](reviews/z80perl-2026-11-21/adoption.md)

## 各段階の作業当時の状況

以下は開発中に記録した進捗を新しい順に並べたもの。「未着手」「検証中」や機械語の識別値は、その記録を書いた時点の状況を示す。

原本Test::More 1.302219をZ80で読み込み、同じ保存状態から独立に3入力を実行した。候補dsでは基本3項目の出力と終了0、意図的な失敗の診断全文と終了1がPerl 5.44.0と一致した。複合試験は8番目のSKIPを表示した直後に終了5となり、残りのTODO・subtest・最終計画まで到達しなかった。この3機能は候補dqでは独立入力で一致した。dsの関連テスト717件は成功し、原本3入力とも終了後の所有者と媒体構造に問題はなかった。 [M59の記録](development/m59.md)

M59の候補ds（image `ad92cd95`）で、未定義の変数から配列・ハッシュへの参照を作る処理と、波括弧の中に添字を書く変数の字句解析を修正した。字句解析・引用・保存復帰等148件、原本で問題になった参照を含む別の8件が成功した。一般11入力の出力も固定Perlと一致した。CLIとWebのimageは同一。255ファイルを載せた同じ候補でTest::More原本の準備を開始した。

候補dqでTest::More原本の受け入れ3件をすべて実行し、2件が固定Perlと一致した。基本の3アサーションは終了0、意図的に失敗させた試験は後続のテストも実行し、差分の診断全文と終了1が一致した。残る1件は `is_deeply` までの7件を出力した後、最初の `SKIP` で終了52となった。Test2::Event::Okの78行目で未定義のハッシュ要素を配列として参照している。3件とも終了後の所有者と媒体構造の検査に成功した。

M59の名前付き関数によるレキシカル変数の共有と、ENDからの関数呼び出しを修正した。候補dqで保存復帰を含む新しい18件と、終了時の既存試験19件がすべて成功。固定Perlの原本を含む255ファイルを使い、同じ候補でTest::Moreの読み込みを開始した。受け入れ3件は準備待ち。

M59の候補doはTest::Builderの解析を通過したが、初期化中の441行目で停止した。27,352,800,848 T-state、終了47。保存した状態では、同じ変数を参照する2関数が別々のSVを保持していた。短い11入力のうち8件で共有の不一致を再現し、修正を検証中。原本の受け入れ3件は未実行。

M59では原本から取り出した85関数の独立検査で停止した24件を再確認した。候補doで20件が成功し、上限に達した4件はpragma原本を読み込んだ共有状態からすべて正常終了した。ヒアドキュメント26件、警告28件、一般11入力も成功。まとめた修正の検証を終え、同じimageでTest::More原本の共有準備を開始した。M59の受け入れ3入力・完了コミットとM60はこれからである。以下は各時点の記録。

M59の一括修正の最新状況: dn（ABI68/image e8b185e1、ROM165ページ・常駐8,136 B）で引用内の波括弧を省いた参照、配列末尾、変数名を囲む波括弧、Unicode先読みを共通の字句解析へ接続。関連166件、別実行の保存復帰1件が成功。一般11入力も固定Perlと一致し、M58比総量3.75%増・本文1.37%減。標準CLI/Webはdnと一致。まとめた修正の検証後、dnで原本準備を一度だけ再開して続行中。M59未完了・未コミット、M60未着手。段階通常コミット・M60までの自律進行を継続する。以下は経過の記録。

M59の原本準備dkはTest/Builder.pm 599行目を通過し、843行目の引用内の`$$val`で停止（23,418,022,286 T-state、終了47、stdout空、所有者問題なし）。共有準備が未完了のためbasic/directives/failureは未実行。すぐに修正・原本再実行せず、波括弧を使わない参照展開・添字・引用修飾・正規表現等の独立30入力を固定dkで一巡した。3成功・27失敗をまとめて修正し、dlの30件は26成功・4失敗。残る4件もまとめて修正した。

M59の一括点検: deで独立25件を最後まで実行し、14成功・11失敗（引用内の参照式10件、#lineの診断位置1件）を確認。修正をまとめ、djの関連46件は全件成功。dk（ABI68/image ef7ae0b2、実ROM165ページ・常駐8,136 B）で長いファイル名・保存復帰・既存引用を含む関連123件も全件成功。標準/Webはdkと一致し、実Chromeの行追従と出力・診断も確認した。まとめた修正の検証後、dkで長い原本準備を一度だけ再開し、続行中。M59未完了・未コミット、M60未着手。M60までの自律進行と段階通常コミットは継続。

M59の原本準備deは前回のlocalを通過したが、Test/Builder.pm 599行目の引用内の配列参照展開`@{[ $self->expected_tests ]}`で停止（22,753,981,286 T-state、終了47、所有者問題なし）。deの追加549件・別の境界2件、一般11入力、実ブラウザの時計確認は完了。ユーザーの新しい進め方に従い、修正に入る前に後続の独立した確認を一巡し、不足をまとめる。M59未完了・未コミット、M60未着手。

M59の最新状況: 原本準備dcはTest/Builder.pm 584行目のメソッド経由の要素へのlocalで停止（22,737,340,916 T-state、終了47、所有者問題なし）。localの対象を式全体から決める文法とOP走査へ整理し、de（ABI68/image6d6d89de）で関連72件が成功した。既存26失敗を起こしていた標準IO未初期化の試験経路は、入力と期待値を維持して通常起動へ訂正済み。標準/Web/candidateのimageは一致し、deでM59追加549件がすべて成功した。deの実ブラウザでもTIMEの1行目表示・実日時の範囲・RUNの出力・終了0を確認。deで原本準備を続行中。deの一般11入力は固定Perlと出力等が一致し、M58比で全体3.68%増・本文1.37%減。短いprintは12.52%増で、高速化達成とは扱わない。M59未完了・未コミット、M60未着手。M60まで自律進行・段階ごとの通常コミットを継続し、push・履歴改変なし。以下は各時点の記録。

M59の最新状況: 通常起動crはTest2/API/Context.pmの引用中の裸の@で停止（17,371,119,782 T-state、終了47、所有者問題なし）。GLOBAL_PHASEは通過した。準備cyは中止。引用の共通判定をcz（ABI68/image3d84ff06）で修正し、27件中26成功、試験準備を訂正したUnicodeと保存復帰3件が別実行で成功。czで原本読込み済み状態の準備を開始し、長い実行はこれに一本化する。標準/Webはczと一致。一般比較と実ブラウザ確認はcwの結果。M59未完了・未コミット、M60未着手。実時計は承認済み。M60まで自律進行・段階通常コミットを継続し、push・履歴改変なし。以下は各時点の記録。


M59の最新状況: 候補cy（ABI68/image3ea5e80f）でrequireの公開ファイル名をPerlに合わせ、媒体・登録ソース12件と保存・復帰1件が成功。原本準備ラッパーの検索先も`.`へ訂正した。cwの誤ったラッパーによる途中実行は中止し、cyで準備を再開。crの通常起動の原本実行は継続。標準/Webと一般11入力の測定はcwであり、cyの結果とは区別する。M59未完了・未コミット、M60未着手。実時計の確認待ちは解消済み。M60まで自律進行し段階ごとに通常コミット、push・履歴改変なし。以下は各時点の記録。


M59の最新状況: 候補cw（ABI68/image75bc3d09、ROM164ページ・常駐8,136 B）でrequireへ渡す部分文字列を修正。ファイル名4件と保存・復帰の機構1件が成功。直前cvのUnicode/eval関連17件と既存回帰56件も別実行で成功。標準/Webはcwと一致。crのM59全体回帰396件は成功し、同版の長い通常起動のTest::More原本実行を継続。cwでは原本読込み済み状態の準備を実行中。M59未完了・未コミット、M60未着手。実時計は実装済み。M60まで自律進行し段階ごとに通常コミットする。push・履歴改変なし。以下は各時点の記録。

M59の続行状況: 候補cr（ABI68/image `a5af90d2`、ROM164ページ・常駐8,136 B）でchop・xor・quotemeta・Q/E・ucfirstを追加し、引用中の制御バイトと長い文字列のバンク呼出し累積を修正した。長さ1・200・4,200のUnicode/数値エスケープと制御バイトの5試験、低水準のソース準備10件が成功。原本Test::Moreと関連回帰を実行中。M59未完了・未コミット、M60未着手。M60までの自律進行・段階ごとの通常コミットを継続する。以下は過去の記録。

M59の続行状況: ccの原本はTest2/Eventのmapを通過し、16,583,089,610 T-stateでTest2/APIのGLOBAL_PHASE未対応に停止した。空きRAM483ページ、所有者問題なし。特殊変数を横断調査し、GLOBAL_PHASE・TAINT・通常実行の$^C読取りをcg（ABI68/image152f26e9、ROM155ページ・常駐8,136 B）で検証中。-cモードへの変更は未対応として拒否する。M59未完了・未コミット、M60未着手。標準/Webはcc、全生成物はbuild。以下は過去の記録。


M59の続行状況: caの原本検証は12,200,576,354 T-state、Test2/Event.pm 145行目の`map {{...}}`で停止した。古い字句解析の拒否規則を修正し、cc（ABI68/image5488eb21）で関連検証と原本の再実行を進めている。caの325件・既存40件成功とは版を区別する。ccの新規12件・関連61件がそれぞれ成功し、標準/Web/別出力先のimage一致を確認した。M59未完了・未コミット、M60未着手。M60までの自律進行・段階ごとの通常コミットを継続する。以下は過去の記録。


M59は実装中です。実時計、Time::HiRes原本、mro原本、HashBase原本の個別確認を進めています。Test::More原本の継承一覧取得のエラーを直し、その後に止まったalarmの構文も認識するようにしました。alarmのシグナル配送は未対応で、実行すると明示的に拒否します。exit・$?・lcを含む候補ca（ABI68/image `84f79277`、ROM155ページ・常駐8,123 B）で原本と関連試験を実行中です。同版のM59追加325件と既存回帰40件は別実行ですべて成功しました。Chromeで実時計・lc・exit/ENDとステップ操作も確認しました。sleepの引数個数を訂正した別出力先cbでは、追加の拒否・正常変換・OP行番号を確認しています。M59のアサーション受入れ・最終検証・コミットと、M60はまだです。以下は過去の各時点の記録です。

M59ではユーザーが実時計を選択し、B0/B1の装置とZ80側のtime/gettimeofday・組込みsleepを追加しました。候補bfでTime::HiRes原本の時刻取得は正常終了しています。候補bi（ABI68/image b00dad04）のsleep言語14件・状態2件と、別実行の待機中保存復帰1件、装置・既存保存等11件が成功しました。Test::More原本の検証は続行中で、M59は未完了です。M60までの自律進行と段階ごとの通常コミットを継続します。以下は各時点の記録です。


M59は実装中です。Scalar::Util原本の読込みと参照APIは確認できました。Test::More原本はCarpの停止箇所を通過しましたが、Test2::Utilの`time`で止まっています。ユーザーは実時計を選択しました。時計装置とZ80側の値変換を実装し、Time::HiRes原本を検証しています。Config原本は関数参照の差を修正し、候補bbで正常終了しました。出力・診断は同じ対象設定を使った固定Perlと一致し、所有者問題はありません。候補baの追加158件、bbの変更関連45件もそれぞれ成功しています。候補ごとの結果と残る作業は[開発記録](development/m59.md)に記載しています。M59の完了コミットとM60はまだです。

[M58](development/m58.md)まで完了しました。ABI66/image `926d3ba9`、ROM124ページ・常駐8,110 Bです。ハンドルの複製、fileno、層情報と`$|`を追加し、最終33件が成功しました。共有位置の保存復帰・全解放・確保失敗も検証しています。通常readの先読みと出力バッファ、`<&=`等は固定Perlとの差が残ります。一般11入力はM57比で全体0.05%・本文0.08%増。次はM59の原本Test::More統合です。以下は各時点の記録です。

[M57](development/m57.md)まで完了しました。ABI65/image `992aba7c`、ROM122ページ・常駐8,097 Bです。弱参照と6つの参照API、静的な関数登録を実装し、クラス付きscalarの終了時に対象IDを取り違える既存不具合も修正しました。最終32件が成功し、保存復帰・全解放を含みます。一般11入力はM56比で全体0.48%・本文0.11%増でした。Scalar::Util原本は`(&$)`のprototypeでまだ停止するため、原本の依存対応はM59へ残ります。次はM58のI/Oです。以下は各時点の記録です。

[M56](development/m56.md)まで完了しました。現在はABI64/image `959b4ef0`、ROM120ページ・常駐8,060 Bです。既知の警告・strict・prototype・print修飾子・Unicodeの差を修正しました。採用候補の関連105件、出力と保存復帰14件、元の診断13入力とUnicode3入力が成功しています。原本統合は1,155,540,365 T-state、stdout251 B・媒体9ファイル・保存復帰・読取り専用・所有者検査が成功しました。一般11入力の処理量はM55比で全体0.34%・本文0.26%増です。固定Perlのprototype診断のNUL差と既存のクラス付きscalarの終了時エラーは開発記録に残しています。次はM57です。以下のM55以前の数値は当時の記録です。

M54〜M60は段階ごとの通常コミットと最後までの自律進行が承認済みです。[M54](development/m54.md)を完了しました。ABI63/image `d675b377`、ROM120ページ、常駐8,035 B。旧試験の保存領域・IO初期化・数値仕様の期待を修正し、少量RAMとID枯渇時の終了処理、離れたID間の走査も修正しています。最終版の値処理等135件、境界等63件、終了処理等100件が成功しました。別の239件中1件の試験移行漏れは、訂正後に対象1件の成功を確認しています。版ごとの詳細は開発記録を参照してください。短い現行確認は`npm test`、旧入口は`npm run test:legacy`です。

[M55](development/m55.md)も完了しました。現在はABI63/image `85428504`、ROM120ページ、常駐8,060 Bです。空の補助所有者の後処理、短い補助関数のROM往復、文字列の重複取得を減らし、一般11入力の全体1.72%・本文3.31%を削減しました。15入力の出力と媒体は固定Perlと一致しています。関連51件・追加8件が成功し、原本統合は1,150,009,766 T-stateで正常終了、保存復帰・読取り専用・所有者検査も成功しました。CLIと実ブラウザの交互3回測定は開発記録に分けて示しています。次はM56です。追加の実時間半減目標は未達で、比較元は`122e5f57`とMessageChannel版Workerのままです。

## PR #4マージ時の記録

PR #4をmainの`9edab2f`へマージしました。現在のソースはABI63、レビュー時のimage `6aa5f8e7`、実ROM118ページ、常駐8,035バイト（空き157バイト）に対応します。[ID検索・ROM配置等の改善とレビュー修正](development/m53-route-b-id-bank.md)に、実装理由・測定値・未確認事項を記録しています。今回のマージ時には標準build出力を再生成していません。

比較元`cff4d263`に対し、一般11入力の全体は2.96%、本文は4.04%減りました。修正前のPR版ではレビュアーも11入力の総量867,613,444 T-stateを再現し、修正版では作者が同じ総量を確認しています。修正版に対するレビュアーの性能再実行はprint-stringのみです。実時間の新しい測定はありません。作者の修正版の原本統合報告は1,173,495,771 T-stateで、レビュアーはその版の原本統合全体を再実行していません。

レビューで見つかった実行用スタックの空要素作成の不具合を修正し、レビュアーによる追加5件とM53既存31件の計36件が成功しました。short-bufferの300個のBUFを扱う試験はmain比較元と修正版の双方で終了コード5となり、原因は未調査です。従来の不一致も解決済みとは扱いません。**実時間の追加半減目標は未達で、比較元は`122e5f57`とMessageChannel版Workerのままです。**

次の案は[M54〜M60の計画](post-m53-implementation-plan.md)です。まず既存試験の不一致を解消し、共通処理の高速化、既知の互換性、弱参照、I/O、Test::Moreと配布物の試験へ進む順序を提案しています。計画案の段階で、M54以降の実装は開始していません。

## PR #4より前の改善と検証記録

ABI63/image `cff4d263`は、実ROM118ページ、常駐8,038バイト（空き154バイト）でした。[処理全般の点検と改善](development/m53-general-optimization.md)に、起動・解析・本文・終了の内訳と、共通の管理レコード取得を短くした結果をまとめました。以下は各版での確認結果です。

前回の改善済みf269d4d6から、一般11入力の全体処理量が追加で2.45%、本文が3.31%、解析とuseが1.62%減りました。11入力すべての本文と、変更後に追加したclosure・例外・Unicode・sortの4入力で改善しています。前回は起動終了への寄与が大きかったことも区別して記録しました。元の122e5f57と比べたstatus-reportの本文増加は、まだ約2.95%残ります。

CLIの交互3回測定では、文字列print・ハッシュ・チェックサム・状態ログ集計が中央値で追加2.14〜3.94%短くなりました。実ブラウザの新しい測定値とは区別しています。

**「改善済み版からさらに実時間を半分」という目標は未達です。** 目標の比較元はimage `122e5f57`とMessageChannel版Workerのままです。今回のf269d4d6からの追加改善や、過去のM53版からの累計と混同しません。

原本Config::TinyとC::A::Lの統合は1,202,222,011 T-stateで正常終了し、stdout251バイト・stderr空・媒体内9ファイルが固定Perlと一致しました。保存復帰・読取り専用媒体・所有者検査も成功しました。

低水準114件は89件成功・25件失敗、言語と保存復帰など208件は121件成功・87件失敗です。失敗した項目はすべて比較元でも再現しました。PVの旧数値変換の期待値、substrの内部状態や解放、手作りOPの試験を区別して記録し、全回帰成功とは扱いません。表示とOPステップの2件、標準/Webのimage一致も確認しました。今回の実ブラウザでの操作確認は未実施です。

26・28 RAMページでの終了時回収差と、printのif修飾子の一部構文差も未解決です。新しい所有者やRAM構造は追加せず、CPU・assembler・装置は変更していません。

[最初の速度改善](development/m53-optimization.md)、[登録・配列の追加改善](development/m53-optimization-followup.md)、[ブラウザの再開待ち](development/m53-web-scheduling.md)、[短いBUF・終了処理などの追加短縮](development/m53-further-optimization.md)は、各版の実測と検証範囲を残しています。[M53記録](development/m53.md)には機能の対応範囲を記載しています。

**M49でファイル処理の警告・寿命・原本Config::Tiny統合を検証しました。** ABI59/image `902d4005`、実ROM93ページ、常駐8,156バイト。版別結果と一般6入力の処理量比較は[M49記録](development/m49.md)、残る言語の差は[棚卸し](m49-compatibility-inventory.md)に記載しています。[承認済み計画](post-m42-implementation-plan.md)に従い、段階ごとの通常コミットでM53まで進めました。

M42では解析済みのGV保持・package別名後の動的検索・参照定数・診断差を修正しました。C::A::L・Carp・warnings・strictの無改変原本統合は正常終了し、stdout571バイトと空のstderrが固定Perlに一致しました。集中60件、全回収2件、CLI/Web、再構築などの版別結果は[M42記録](development/m42.md)へ残しています。Test::Moreを使う配布試験全体と、未接続の警告などの制約は残ります。

M40のstrictは`ad27873`、その後の改善は`1ebf848`に含まれる。改善前後の一般用途5入力では全体処理量が合計0.46%減、解析が2.36%減だった。[点検・改善計画・検証結果](development/m40-optimization.md)に、当時の実測と残る候補を保存している。

WebのOP・ソース追従と生成OPの位置情報修正は、mainの`f05111b`へコミット済み。引用修正前の347件中346件成功、引用修正後の関連49件成功と実ブラウザの確認は[追従と位置情報の記録](development/web-op-follow.md)に区別して記録した。

過去の更新: **M26を`060c5fe`へコミット済み。** M26当時の標準入口はABI34、文法は`grammar/perly-m26.y`、実装は`runtime/bank/`、標準CLIは`tools/bank/cli.mjs`。名前付き原本の登録、@INC検索、%INC、追加解析・実行・復帰、解析中のimport、途中保存復帰を接続した。POD部分はmainの`f3ad0b7`へコミット済みで、読込み部分は`060c5fe`へコミット済み。[M26契約](m26-modules.md)と[実施記録](development/m26.md)を参照する。

M24はmainの`8d3bcc8`へコミット済み。M25ではbless、参照先のクラス属性、クラス／オブジェクトのメソッド呼出し、callerを追加した。共有・再bless・解放、引数、公開例、保存復帰、別ソースの呼出元情報を検証した。

M25時点のABI32の解析・実行・管理値・複数unitの回帰1,739件、package名の比較56件と長い名前1件、CLI/Web38件が成功した。失敗注入12件は回帰に含まれる。これらは重複を含み合算しない。各imageの結果は[M25実施記録](development/m25.md)へまとめる。M24以前の結果を最新imageの検証数へ合算しない。

package名の共有を追加し、`package A; ... bless {}, "main::A"`のrefは固定Perlと同じ`A`を返す。最初に作られた名前、親package、解析時の宣言・修飾名、別ソースと保存復帰を扱う。`__PACKAGE__`とcallerにも共有名を使う。Perlのstash/GV/GP全体を実装したという意味ではない。

M33で、対応済みの空prototype付き定数subについて再定義・prototype不一致の警告を追加した。通常の変数・関数の型グロブ共有とlocalを扱う。package全体の別名化後の動的検索の差はM42のABI54で修正した。数値名の正規表現特殊変数はM36で捕捉状態と読み取り専用属性を接続した。再現入力と後続の扱いは[M33契約](m33-symbols-forwarding.md)を参照する。

M22で判明した長い601定数列の解析費用には、M31で平坦リストの文脈更新を改善した。同じ式の形と2,349 Bの長さから再構成した入力は約1.61億T-stateで正常終了した。当時の原本ハッシュとの一致は未確認であり、厳密な同一入力の速度比は示さない。[M22記録](development/m22.md)と[M31記録](development/m31.md)を区別する。

B0〜B8は[PR #3](https://github.com/yappo/z80perl/pull/3)でmain `c342ba8`へ統合済み。B8の性能と別checkout検証は、当時のABI27についての[完了レポート](development/b8-completion.md)に保存している。過去の件数や性能値をM24の結果へ合算しない。

## 今読む文書

| 知りたいこと | 入口 |
|---|---|
| M40後のコード点検と速度改善 | [点検と改善記録](development/m40-optimization.md)。今回の変更・実測・制約と、次に見直すデータ構造 |
| 追加改善の当初計画と終了判断 | [B8計画](b8-tenfold-plan.md)。区間ごとの予算、pad・sort等の根拠、追加実験を記録。冒頭に最新の終了方針を記載 |
| 以前の実装・検証・残る制約 | [M41実施記録](development/m41.md) / [M40実施記録](development/m40.md) / [M39実施記録](development/m39.md) / [M38実施記録](development/m38.md) / [M37実施記録](development/m37.md) / [M36実施記録](development/m36.md) / [M35実施記録](development/m35.md) / [M34実施記録](development/m34.md) / [M33実施記録](development/m33.md) / [M32実施記録](development/m32.md) / [M31実施記録](development/m31.md) / [M30実施記録](development/m30.md) / [M29実施記録](development/m29.md) / [M28実施記録](development/m28.md) / [M27統合記録](development/m27.md) / [M26実施記録](development/m26.md) / [B8完了レポート](development/b8-completion.md) / [B6の起動・観測契約](memory-bank-b6.md) |
| 対応する言語 | 下の対応表と[M24契約](m24-symbols-local.md)、[M23契約](m23-packages.md)、[M22契約](m22-lists.md)、[総点検後の修正契約](review-corrections.md) |
| 開発に時間がかかった理由 | [作業時間の事後分析](development/memory-bank-work-duration.md)。経過時間と検証・手戻り・中断を区別 |
| なぜこの方式にしたか | [技術選定](design-decisions.md)。メモリ基盤はD080以降 |
| Z80命令とレジスタの使い方 | [Z80活用記録](z80-implementation-notes.md)の最新節 |
| 完了した実装計画 | [M54〜M60の計画](post-m53-implementation-plan.md)と[M60の結果・残った課題](development/m60.md)。[M43〜M53の計画](post-m42-implementation-plan.md)と[M53の結果](development/m53.md) |
| Perl Computerの仮想ハードウェア基盤 | [メモリコントローラ設計](perl-computer-memory-controller.md) / [B0〜B7実施計画](memory-bank-plan.md)。B0〜B7を完了。全体の受け入れ結果はB7記録を参照 |
| 発表に利用できる材料 | [題材と根拠](presentation-plan.md) |

## 対応範囲

各Mの文書は**その段階の契約と当時の結果**を残している。現在の差分はこの表と[修正契約](review-corrections.md)を優先する。「確認待ち」「未コミット」も、その文書が作られた当時の状態である。

| 分野 | 現在の対応 | 詳細 |
|---|---|---|
| Unicodeと文字入出力 | 文字属性、文字単位のlength/substr/index等、Unicode識別子・キー、正規表現の文字境界・対応特性、UTF-8のread/readline/print | [M51](m51-unicode-values.md)、[M52](m52-unicode-regex-io.md) |
| M41で追加した仕組み | warnings原本、警告マスク・スコープ・eval・caller、代表的な警告とFATAL・フック。未知カテゴリのCarp経路はM42の無改変原本統合で確認済み | [M41契約](m41-warnings.md) |
| M40で追加した仕組み | strict原本、`$^H`・`%^H`、スコープ・eval・require・callerの設定、use VERSIONのstrict/feature設定 | [M40契約](m40-lexical-hints.md) |
| M39で追加した仕組み | 64ビットIV/UV・binary64 NV、数値変換、広いビット演算、バージョン指定とversionオブジェクト | [M39契約](m39-numbers-versions.md) |
| M38で追加した仕組み | 文字列eval、外側の変数との共有、生成したsubの保持、s///e・複数のe、生成ソースへの表示追従 | [M38契約](m38-string-eval.md) |
| M36で追加した仕組み | m/qr・=~/!~・捕捉と保存復元・式形式map/grep。ASCIIの対応構文をZ80で解析・照合 | [M36契約](m36-regular-expressions.md) |
| M37で追加した仕組み | /g・/c・pos・\G、s/tr/y・split、全体一致・前後・捕捉位置、引用内の配列展開 | [M37契約](m37-string-matching.md) |
| M35で追加した仕組み | AUTOLOAD・DESTROY・DOES・匿名CVの原型と寿命 | [M35契約](m35-autoload-destroy.md) |
| M34で追加した仕組み | @ISA・既定DFS・多重継承・SUPER・isa/can/VERSION・CODE参照のメソッド呼出し | [M34契約](m34-inheritance.md) |
| M33で追加した仕組み | 動的な名前・型グロブ・package表参照・関数転送・対応prototypeの警告 | [M33契約](m33-symbols-forwarding.md) |
| M32で追加した演算 | bit演算・シフト・各基数のリテラル・byte escape・ord/chr/vec・sprintf/pack/unpackの対応書式 | [M32契約](m32-byte-operations.md) |
| M31で追加した構文 | C形式for、do、スライスと要素のlocal、リスト範囲とスカラー範囲、x/x=、短絡代入、宣言済みsubの括弧省略 | [M31契約](m31-basic-syntax.md) |
| 診断・呼出元 | callerの深さ・11項目、`__FILE__`・`__LINE__`、`$SIG{__WARN__}`・`$SIG{__DIE__}`、空のdieのPROPAGATE | [M30契約](m30-diagnostics.md) |
| 実行時期 | BEGIN・UNITCHECK・CHECK・INIT・END、一般のno/unimport | [M29契約](m29-phases.md) |
| 例外 | ブロックeval、$@、dieの捕捉・再送出、参照例外、localとモジュール境界からの復帰 | [M28契約](m28-exceptions.md) |
| 値・名前 | undef、可変scalar、64ビットIV/UV・binary64 NV、共有中のPVはコピーを保持、バイト文字列とUTF-8属性付き文字列。my・ourと非strictのglobal、package・修飾名・__PACKAGE__ | [M39](m39-numbers-versions.md)、[M8](m8-expressions.md)、[M9](m9-ownership.md)、[M23](m23-packages.md) |
| シンボル・動的な退避 | `*{式}=CODE参照`、名前付きスロットの独立性、`local $x/@a/%h`と`local @_`、ハッシュ要素のlocal、括弧付き複数指定 | [M24](m24-symbols-local.md) |
| オブジェクト | bless、再bless、クラス／オブジェクトのメソッド、文字列のメソッド名、caller。同一packageの別表記は最初の登録名を共有。継承・共通メソッドはM34、AUTOLOAD・DESTROYはM35で追加 | [M25](m25-objects-caller.md) |
| モジュール | 原本の事前登録と仮想ファイルからの読込み、require/use/import、@INC/%INC、POD・DATA。読込み中・import中の保存復帰 | [M48](m48-file-modules-argv.md)、[M26](m26-modules.md) |
| ファイルと標準入出力 | 基本ファイル操作、readline、$/・$.、標準ハンドル、select、ARGV、`<>`・`<<>>`、DATA | [M46](m46-file-io.md)、[M47](m47-record-streams.md)、[M48](m48-file-modules-argv.md) |
| 算術・式 | 複数変数の四則、通常の小数除算、暗黙の数値変換、比較、短絡、三項、代入・増減 | [M39](m39-numbers-versions.md)、[M13](m13-expressions.md) |
| 出力・文字列 | print、warn、die、連結、変数展開、q/qq/qwの対応済み区切り | [M6](m6-diagnostics.md)、[M10](m10-strings.md)、[M14](m14-arrays.md) |
| 制御 | if/elsif/else、while/until、foreach、last/next/redo、修飾子、裸ブロック | [M16](m16-loops.md) |
| sub | 名前付き・匿名sub、コード参照、捕捉、引数別名、list/scalar/void、wantarray | [M12](m12-closures.md)、[M15](m15-arguments.md) |
| 配列・ハッシュ・参照 | AV/HV、要素、対応済み組み込み関数、デリファレンス、入れ子、参照数による解放 | [M14](m14-arrays.md)、[M17](m17-hashes.md)、[M18](m18-references.md) |
| 文字列関数 | length/index/substr/join。substrの2/3引数は代入先・引数・foreach・参照経由でも更新可能 | [M19](m19-string-builtins.md)、[今回の追加](review-corrections.md) |
| list演算 | map/grep、安定なsort。平坦なカンマ列は要素数に比例してMARKを消費しない。捨てる代入先、混合my、末尾カンマ | [M20](m20-list-operators.md)、[M22](m22-lists.md) |
| 定数 | 対応式のZ80上の畳み込み、空プロトタイプの定数sub、属性を区別したコピー、中間領域の再利用 | [定数契約](constant-folding.md) |

全Perl構文を受理するという意味ではない。Unicodeの基本演算とUTF-8の仮想ファイル入出力は対応済み。文字クラスの複数文字fold、不正な内部UTF-8の警告・継続、非Unicode出力時の一部警告、高度な正規表現構文、Unicodeの一部pack/unpack等には未対応がある。循環GCとホストOSのファイル操作は未対応。M41の警告設定は接続済みだが、全警告の発生箇所は揃っていない。M40では固定strict.pm原本のimport/unimportを実行できる。C::A::L・Carpの原本統合は[M42の記録](development/m42.md)を参照。原本を加工した試作を原本の実行実績と数えない。

## 段階ごとの実施記録

B0〜B8はmainへ統合済み。M22は通常コミット済み。M23は`da60b4d`、M24は`8d3bcc8`へコミット済み。M25は`aedc9f0`へコミット済み。M26はPOD部分を`f3ad0b7`へコミット済みで、読込み部分は`060c5fe`へコミット済み。

| 段階 | 現在の状態と証拠 |
|---|---|
| M60 | 原本Test::Moreを使った配布試験16ファイルの結果と残る差。[記録](development/m60.md) |
| M59 | 原本Test::Moreの読込み、実時計、試験の診断と保存状態からの再実行。[記録](development/m59.md) |
| M57・M58 | 弱参照とI/Oハンドルの複製・層。[M57](development/m57.md)・[M58](development/m58.md) |
| M54〜M56 | 現行版の回帰試験の整備、共通処理の高速化、既知の互換性の差への対応。[M54](development/m54.md)・[M55](development/m55.md)・[M56](development/m56.md) |
| M53 | 原本Config::TinyとC::A::Lによる日本語設定・保存復帰・読取り専用・一般6入力を検証。75fdc38へコミット済み。Webの正常終了・全出力・媒体内9ファイルも一致。[記録](development/m53.md) |
| M52 | Unicode正規表現とUTF-8入出力。533a8e5へコミット済み。[記録](development/m52.md) |
| M51 | Unicodeの値・基本演算と原本utf8/bytes。9df0f92へコミット済み。[記録](development/m51.md) |
| M50 | Unicode設計とZ80命令試作。9d516d2へコミット済み。[記録](development/m50.md) |
| M49 | ファイル診断と原本Config::TinyのASCII統合。2949f5cへコミット済み。[記録](development/m49.md) |
| M48 | 仮想ファイルのモジュール・ARGV・DATA。c5b2a4cへコミット済み。[記録](development/m48.md) |
| M47 | 行入力・標準ストリーム。382ed11へコミット済み。[記録](development/m47.md) |
| M37 | ユーザー承認後にmainの`f461de5`へコミット済み。[記録](development/m37.md) |
| M39 | ABI48の数値処理改善を含め、mainの`8242558`へコミット済み。[記録](development/m39.md) |
| M41 | ABI50を`6f2a25f`へコミット。原本の通常設定と代表的な警告を接続。Carp診断等の残る差はM42へ引継ぎ。[記録](development/m41.md) |
| M45 | Z80でファイル検索・作成・伸長・切詰め・容量検査・保存復帰を実装・検証。[記録](development/m45.md) |
| M46 | PerlのGLOB/IOと基本ファイル操作、保存復帰・資源不足・公開例を実装・検証。[記録](development/m46.md) |
| M44 | 標準バス・CLI/Webへの装置接続、媒体・標準入力を含む保存復帰を実装・検証。[記録](development/m44.md) |
| M43 | 仮想I/Oの設計と独立したZ80命令試作を完了。b678312へコミット済み。[記録](development/m43.md) |
| M42 | 追加修正と原本統合を実装・検証し、mainの`ba475e0`へコミット済み。[記録](development/m42.md) |
| M40 | ABI49でstrictとコンパイル時設定を実装・検証済み。成果とコミットは承認済み。[記録](development/m40.md) |
| M38 | ユーザー承認後にmainの`08516bb`へコミット済み。[記録](development/m38.md) |
| M36 | mainの`be2b4bd`へコミット済み。[記録](development/m36.md) |
| M35 | mainの`efc673b`へコミット済み。[記録](development/m35.md) |
| M34 | ABI42で実装・検証完了。mainの`d6ac517`へコミット済み。[記録](development/m34.md) |
| M33 | ABI41で実装・検証完了。mainの`39a6863`へコミット済み。[記録](development/m33.md) |
| M32 | ABI40で実装・検証完了。mainの`2f3a7bd`へコミット済み。[記録](development/m32.md) |
| M31 | ABI39で実装・検証完了。mainの`25fc583`へコミット済み。[記録](development/m31.md) |
| M30 | `107eb49`へコミット済み。ABI37で実装・検証完了。[記録](development/m30.md) |
| M29 | `47e10c3`へコミット済み。長時間容量試験を明示実行へ分離。[記録](development/m29.md) |
| M28 | `6c50fb1`へコミット済み。ABI35で実装・検証を完了。固定Perl比較50入力、例外・保存復帰・全回収・確保失敗、標準CLI/Webと実ブラウザを検証。[記録](development/m28.md) / [長期計画](post-m27-implementation-plan.md) |
| M27 | `6e292c3`へコミット済み。別checkoutで9試験・7生成物と44ページの一致、実ブラウザ成功。原本の未対応箇所と診断差を明示。[記録](development/m27.md) |
| M26 | 全bank2,386件中2,385件成功。旧形式の試験原本1件を訂正し対象19件成功。CLI/Web81件と追加2件・分割ROM249件、44ページ再構築、実ブラウザ例を確認。[契約](m26-modules.md) / [記録](development/m26.md) |
| M25 | `aedc9f0`へコミット済み。[契約](m25-objects-caller.md) / [記録](development/m25.md) |
| M24 | `8d3bcc8`へコミット済み。[契約](m24-symbols-local.md) / [記録](development/m24.md) |
| M23 | package・修飾名・ourを追加し、`da60b4d`へコミット済み。[契約](m23-packages.md) / [記録](development/m23.md) |
| M22 | リスト構文と評価順を追加・修正し、`fe5bd38`へコミット済み。[契約](m22-lists.md) / [記録](development/m22.md) |
| B0 | 試作88件・既存2108件と30成果物一致。[記録](development/bank-b0.md) |
| B1 | 装置を実装し`248a34f`へ通常コミット・push。[記録](development/bank-b1.md) |
| B2 | コード/表を18 ROMページへ移行。52件・言語1711件・875入力比較。`ab424ac`へ通常コミット・push。[記録](development/bank-b2.md) |
| B3 | Z80のページ・小レコード・ID・buffer管理。150件と20 ROMページ再構築一致。`f269b26`へ通常コミット・push。[記録](development/bank-b3.md) |
| B4 | 全94 OP入口と148種類の意味処理を管理値・管理状態へ接続し、実ソースから解析・実行。1,706原本の比較で未解決の移行差0、旧容量17件・代表性能5件・所有者検査を完了。[記録](development/bank-b4.md) |
| B5 | ABI24で追加51件・関連210件、長いソース/3単位/未完了parserへの復帰を検証。[記録](development/bank-b5.md) / [保存成果](development/results/bank-b5/README.md) |
| B6 | 標準CLI/Web、bounded観測、命令境界保存。23件+関連74件と実ブラウザの確認範囲を[記録](development/bank-b6.md)・[保存成果](development/results/bank-b6/README.md)へ保存 |
| B7 | 新checkoutの4,105試験・59生成物と33 ROMページの一致、旧容量17原本・性能7入力が成功。全1,706原本の未解決の移行差は0。[記録](development/bank-b7.md)。実ブラウザ/CLIの統合例は全観測一致、固定Perlとも出力一致 |
| B8初版（ABI24。当時の結果） | 選択済みの窓の再利用、専用値スタック、parser frameと引用文字の連続処理、常駐ROM配置を実装。別checkoutの全4,129件、59生成物・31 ROMページ・955実行入力ファイルの一致、性能7入力・容量17入力・実ブラウザを確認。全1,706原本でB7との出力・終了状態が完全一致。総T-state約1.57〜11.64倍、実時間約1.61〜12.18倍改善。全入力10倍は未達。[設計](memory-bank-b8.md) / [記録](development/bank-b8.md) |

B8追加改善（ABI27）は、冒頭の最終検証結果と[保存成果](development/results/b8-final/README.md)を参照する。

B8初版の[保存成果](development/results/bank-b8/README.md)には、その時点の原本比較・測定・再構築・失敗履歴を残した。当時の固定Perlとの分類はB7と同じ1,510一致・識別子の差2・相違/参照未完了194だった。

M49の標準imageはABI59/image `902d4005`、93物理ROMページ、常駐部8,156 Bである。B8初版のABI24・31ページ・常駐部7,829 Bは当時の記録である。B7の33ページの受け入れ記録は当時の結果として残す。字句解析、構文解析、OP生成、実行、メモリの割当てと所有権管理はZ80命令で行う。メモリ装置は各byteのOUTを直接反映する選択レジスタ、入力装置はbyte FIFOであり、Perlの値や参照数を解釈しない。

B7では、旧容量制限17原本と性能測定7入力が固定Perlと一致し、所有者検査にも成功した。同一の代表5入力は、旧ABI21に対して総T-stateが約19.07〜42.11倍である。65,537 BのPVを解析した入力の動的RAMピークは360,448 Bだった。新checkoutの4,105試験と生成物一致、全1,706原本の比較を完了した。移行前との出力・終了一致1,703件、参照の識別子の差2件、旧誤りの修正1件で、未解決の移行差は0。固定Perlは一致1,510件、識別子の差2件、相違/参照未完了194件で、全互換とは扱わない。測定の定義と生結果への入口は[B7記録](development/bank-b7.md)を参照する。

最終の[保存成果](development/results/bank-b7/README.md)に原本・測定・再構築・初回失敗の記録を残した。実ブラウザのファイル選択による復帰とdownload完了は未確認で、CLI/共有codec/Workerの検証済み範囲と区別する。

B4の各imageの試験件数・途中の不具合・性能は[B4記録](development/bank-b4.md)と[保存成果](development/results/bank-b4/README.md)に残す。過去のimageでの成功数を、ABI39当時の結果へ繰り越さない。

直前の言語仕様はPR #1からmain `56ccc34`へ統合済み。修正の最終結果は[対応結果](reviews/z80perl-2026-09-29/completion.md)。メモリ基盤の目的・範囲と完了条件は[設計](perl-computer-memory-controller.md)・[実施計画](memory-bank-plan.md)を参照する。

## 起動・測定・過去記録

- `npm start`: 現行処理系のWeb console。実行上限を入力できる。
- `npm test` は現行版の短い動作確認。CPU・アセンブラは `npm run test:dependencies`、原本モジュールの統合例は `npm run test:current:integration` で検証する。
- `npm run build:bank` / `node tools/bank/run.mjs 'print 7;'`: 現行ABIの構築と実ソース実行。
- `npm run test:bank`: 新しい装置・管理部品・parser/runopsと分割ROMの試験。
- `npm run test:bank-b0`: Z80によるメモリバンク試作の検証。
- `node tools/bank/cli.mjs`: 標準CLI。名前付きの複数ソース、構成、観測JSON、保存/復帰に対応。
- `node tools/m21/record.mjs`: 旧ABI21の比較用測定を `build/` へ生成。
- `node tools/m21/reproduce.mjs`: 上記測定と同じ入力で新checkoutを再構築。
- 保存する場合は各ツールに `--output 新しいディレクトリ`、または `--save` を指定する。`--save` は日時付きの新規保存先を作る。既存のディレクトリには上書きできない。

過去の段階を動かすときは、その段階の記録にあるGitコミットを使う。現在のnpm/Webの実行経路に旧版互換分岐は置かない。過去の開発Markdown・測定結果・対応コミットは情報源として保持する。
