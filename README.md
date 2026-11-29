# Z80 Perl

Perl 構文の一部を Z80 アセンブリで解析し、OP tree を作って実行するプロジェクト。

- [YAPC::Tokyo 2026 発表スライド「Yet Another Perl Computer は誰が作ってもよい」](https://yappo.github.io/z80perl/yapcjapan2026-slide/) — ブラウザの中に Z80 コンピュータを作り、その上で Perl を動かすまでを紹介します。実演ページでは、コードを書き換えてその場で実行できます。
- [Web console](https://yappo.github.io/z80perl/) — 自分で書いた Perl コードを Z80 上で動かせます。「次の OP」で一つずつ進めながら、OP ツリーや CPU のレジスタを確認できます。

[開発全体の振り返りレポート](docs/development-retrospective.md)に、M0〜M53・B0〜B8で実施したこと、問題と解決の経緯、残る課題、全88コミットの索引をまとめました。

M60まで実装しました。Z80上で原本の Config::Tiny 2.30 と Class::Accessor::Lite 0.08 を読み、日本語の設定ファイルを変更・保存し、読み直せます。ライセンス文書を同梱した媒体で、実行後の出力と全15ファイルの内容がPerl 5.44.0と一致しました。[実行例](examples/m53/README.md)・[媒体と実行結果の検証](docs/reviews/z80perl-2026-11-21/license-audit.md#調査後の対応)

M60では原本のTest::Moreを使い、2つの配布物に含まれる試験16ファイルを実行しました。Class::Accessor::Lite は4本すべて成功。Config::Tiny は通常試験5本が成功し、4本はファイルの実行権限を調べる `-x` で停止、作者向け3本は固定Perlと同じ理由でスキップしました。[現行の対応範囲](docs/current-status.md)・[M60の試験別結果](docs/development/results/m60/distributions-final.json)・[M55の速度比較](docs/development/m55.md)

独自コードはPerl 5と同じ条件（Perl版Artistic LicenseまたはGPL v1以降）で利用できます。原本モジュール、ROMのUnicodeデータ、ソートの移植元については各部品の条件を参照してください。[ライセンス](LICENSE)・[第三者の著作物とコピー元](THIRD-PARTY.md)

## Web console で試す

Node.js 22以降を想定（検証版25.5.0）、Python 3.9以降、GNU Bison **2.3**、Cコンパイラ、makeが必要。初回はPerl 5.44.0も手元で構築する。ビルド時にこのPerlからUnicode 17.0.0の文字特性を読み出し、Z80用のROM表を生成する。Bison の版を固定した理由は [D015](docs/design-decisions.md#d015m2-でも-bison-の圧縮解析表を-z80-から読む)。リポジトリルートで実行する。

```sh
git submodule update --init --recursive
npm ci
python3 tools/m0/build_reference.py
npm start
```

[http://127.0.0.1:8080/](http://127.0.0.1:8080/) を開く。複数の名前付きソース、stdout/stderr、単位ごとのOP tree、CPU/物理メモリ、管理ID、値と呼出し/反復の状態を観測できる。サンプルの「正規表現と捕捉」では[M36の実行例](examples/m36/regular-expressions.pl)を試せる。「AUTOLOADとDESTROY」では[M35の実行例](examples/m35/autoload-destroy.pl)を試せる。「継承と共通メソッド」では[M34の実行例](examples/m34/inheritance.pl)を試せる。「シンボル表と関数への転送」では[M33の実行例](examples/m33/symbols-forwarding.pl)を試せる。「ビット演算とバイト列」では[M32の実行例](examples/m32/bytes.pl)を試せる。「for・do・スライス・範囲・繰り返し」では[M31の実行例](examples/m31/basic-syntax.pl)を試せる。「呼出元と診断フック」では[M30の実行例](examples/m30/diagnostics.pl)を試せる。ほかにclosureやmap/grep/sort、[レコード加工例](examples/m21/records.pl)、[リスト代入の例](examples/m22/lists.pl)、[packageとourの例](examples/m23/packages.pl)、[例外を捕捉して継続する例](examples/m28/exceptions.pl)、[初期化から終了までの例](examples/m29/phases.pl)を選べる。

会場に投影する場合は、同じサーバーで[発表用コンソール](http://127.0.0.1:8080/?stage)を開く。右矢印で解析完了まで進み、もう一度押すと同じ機械で実行を続ける。解析後に `N` を押すと次の OP の開始で止まる。OP ツリーの項目を選ぶと、日本語の解説と定数・変数・式が表示される。ステップ実行では開始する OP に選択が移り、その時点の引数や演算値を確認できる。ソースは起動前に編集できる。[実演候補と操作](docs/presentation-plan.md#投影用コンソールの試演)

右ペインの OP tree では、各 OP にマウスを合わせるか Tab キーで移動すると、日本語の説明と定数・変数名などが表示される。「次の OP」で止めた位置では、たとえば `ADD` なら加算する直前の左辺と右辺、`PRINT` なら出力する値を順に確認できる。Esc キーで閉じる。

[本番用の発表スライド](http://127.0.0.1:8080/?deck)を開くと、Z80Perl で発表ツールが動く。左右の矢印キーを押すと、Z80 上の [projection.pl](web/projection.pl) が入力を読み取り、次に映すスライドを決める。各スライドの HTML は初めて表示するときに Perl が出力し、ブラウザが描画する。画面下の発表タイマーは表紙からの経過時間と20分の持ち時間を表示する。キーを押していない間も毎秒、Z80 上の `projection.pl` が時計装置から時刻を読み、表示を更新する。挨拶、サブルーチン、アクセサの実演は「実行」を押すと始まる。コードはその場で編集でき、編集中も直前の出力が残る。編集欄では ⌘+Enter（Ctrl+Enter）でも実行できる。話している間も、同じ Z80 上で `projection.pl` がキー入力を待ち続ける。その間、右欄の OP は「—」になり、レジスタは更新を続ける。時計を読む処理、経過時間の計算、表示用の文字列を出力する `PRINT` は、タイマー用のコードの位置で判別し、右欄の OP ツリーから除いている。実演で取り上げる OP はサンプルのコードと一緒に表示する。

スライドの URL の末尾に `#12` のようにページ番号を付けると、そのページから開ける。スライドの順番は [deck.pl](web/deck.pl) で指定する。ビルド時に原稿を読み込んだ状態を保存しておき、上映時はそこから実行を再開する。以前のリンク `?deck=perl` でも本番用の表紙が開く。[従来版](http://127.0.0.1:8080/?deck=classic)では、スライド名を出力する `deck.pl` を OP 単位で実行できる。

サンプルを選ぶと、編集中のソース一覧・仮想媒体・標準入力が、その例の内容に入れ替わる。RAMや実行上限を自動で引き上げる例から通常の例へ戻ると、手入力した値に戻る。

既定RAMは256ページ（1 MiB）、実行上限は10億T-state。長い反復やsortには上限を増やす。「解析まで」「次のOP」「1 T-state」で止めて観測できる。表示は量を制限した部分結果であり、途中状態と完全な所有権検査を区別する。

B7では容量を広げた代償として、代表5入力の総T-stateが旧配置の約19〜42倍になった。B8の追加改善後、固定7入力はB7比で総T-stateが約4.37〜71.56倍、同じホストの実時間が約4.40〜71.02倍に改善した。全1,706原本でも総T-stateの増加はなく、改善の中央値は4.51倍だった。入力ごとの違い、旧配置との比較、残る管理費用は[完了レポート](docs/development/b8-completion.md)を参照。

「機械を保存」は対応する命令境界でCPU・メモリ・媒体・ソースと標準入力の位置をJSONへ保存する。「機械を復帰」は同じimageで再開し、「電源リセット」はCPUと入力を先頭へ戻す。「実行記録」は読取り専用の観測記録。実ブラウザで確認した範囲と制約は[B6記録](docs/development/bank-b6.md)を参照。

### GitHub Pages の更新

`main` に push すると、GitHub Actions がスライドと Web console をビルドし、成功したら両方を GitHub Pages に公開する。[公開状況は Actions で確認できる](https://github.com/yappo/z80perl/actions/workflows/pages.yml)。手元で同じ公開用ファイルを作るには `npm run build:pages` を実行する。出力先は `build/pages/`。

## CLIで実行する

```sh
npm run build:bank
node tools/bank/cli.mjs -e 'my $n=2; print $n+3;'
node tools/bank/cli.mjs examples/m21/records.pl --report build/result.json
node tools/bank/cli.mjs first.pl second.pl --ram-pages 512 --max-tstates 5000000000
```

同じ機械へ指定順にソースを渡す。各入力の字句解析・OP生成・実行はZ80が行い、前の単位が残したglobalやclosureを使用できる。主プログラムからrequire/useで呼ぶソースは、次のように別途登録する。詳細と保存・復帰の例は[B6契約](docs/memory-bank-b6.md)。

`--module NAME=FILE`で読込み用ソースを登録する。Z80が`@INC`（初期値は`lib`）で名前を検索し、require/useされた時に解析・実行する。useのimportは主プログラムの解析中に実行される。Webのサンプル「複数モジュールとimport」でも同じ例を試せる。

```sh
node tools/bank/cli.mjs examples/m26/modules.pl \
  --module lib/Counter.pm=examples/m26/lib/Counter.pm \
  --module lib/Answers.pm=examples/m26/lib/Answers.pm
```

この例は`Counter:5:42`と、読み込んだ2つのパスを出力する。Webで独自のモジュールを追加するときは入力の用途を「読込み用に登録」にする。ホストのファイルを実行途中に自動探索する仕組みではなく、必要な原本を事前に渡す方式である。M39でバージョン指定の検査を追加した。M40でstrict.pm原本を接続した。M41でwarnings.pm原本の設定を接続した。@INCフックは未対応。[M26の対応範囲](docs/m26-modules.md)を参照。

Webの「モジュールからアクセサを生成」は、2クラスから自作の生成モジュールをuseし、importがgetter/setterとコンストラクタを登録する例である。公開入力とCLIの再現方法は[M27統合記録](docs/development/m27.md)を参照。C::A::L原本の実行成功とは区別し、[原本に残る課題と後続案](docs/m27-cpan-gap.md)を別に記録している。

媒体は `--storage build/media.bin`、実行用標準入力は `--stdin build/input.bin` で設定します。`--storage-readonly` は書込みを禁止し、`--storage-out build/result.bin` は停止時の媒体を明示的に書き出します。Webでは「仮想ストレージ・標準入力」を開いて設定します。Perlの基本ファイル操作、行入力・標準ハンドル、ARGVの通常ファイル走査に対応します。@INCの各候補は登録済みソースを先に調べ、なければ仮想媒体からZ80が読み込みます。ホストの任意のファイルを実行中に探索する方式ではありません。

## 試験と記録

初回は上のWebコンソールの手順で固定Perlと依存パッケージを準備する。用途に応じて次のコマンドを選べる。

| コマンド | 検証する内容 |
|---|---|
| `npm test` | 現行版の短い動作確認。ソース解析、OP単位の実行、停止と再開、メモリからのレコード取得 |
| `npm run test:dependencies` | サブモジュールのCPUとアセンブラ |
| `npm run test:web` | Webコンソールと共有実行環境。過去の各段階の言語・保存復帰の試験も含む |
| `npm run test:current:integration` | 原本モジュールでの日本語設定の処理、全ファイルの照合、保存・復帰、書込み禁止媒体 |
| `npm run test:legacy` | 旧入口を含む回帰試験 |

260個の`END`を登録・実行・解放する容量試験は、過去の測定で約13分かかったため、通常の`npm test`・`test:bank`・`test:bank-b5`から分離している。登録処理・メモリ確保・所有権を変更した場合や、容量の受け入れ確認時に、次の専用コマンドで実行する。終了時の処理と解放は `npm run test:current:shutdown` で、短い `END` の順序や例外は `npm run test:bank-b5` でも確認できる。

```sh
npm run test:capacity:m29
# M31の長い定数列と260 ENDをまとめて確認する場合
npm run test:capacity:m31
```

## これまでの開発

[M53後の速度改善](docs/development/m53-optimization.md)と[追加改善](docs/development/m53-optimization-followup.md)では、名前・ハッシュ・メソッド検索、組込み関数の登録、配列アクセスとメモリ管理を改善しました。最初のM53版との比較で、`print "foo\n";`に必要なZ80の処理量は約71%減り、一般用途11入力の総量合計は51.60%、本文合計は17.40%減りました。原本モジュールの統合例は約20.7億から12.8億T-stateへ減っています。追加改善だけでは本文が増えた入力も2件あり、すべての入力が同じ割合で速くなる結果ではありません。少量RAMで終了時の回収を完了できない既存問題も記録しています。WebではM53時点の統合全体と、改善後の短いprintの正常終了を確認しています。各版で確認した範囲は記録で区別しています。

[改善済み版からの追加短縮](docs/development/m53-further-optimization.md)では、短いバッファ転送、文字列のバイト列の再利用、メソッド名の生成、終了時の不要な準備を改善しました。直前の改善済み版と同じアプリ内ブラウザで交互に各3回測り、文字列printは中央値4.234→3.136秒、ハッシュの例は10.143→8.924秒でした。**「前回からさらに半分」という目標は未達です。** 一般11入力の全体処理量合計は11.21%減、本文合計は3.02%減で、本文が6.01%増えた入力もあります。原本統合・保存復帰・読取り専用の失敗も、この段階のimageで確認しています。

[処理全般の追加点検](docs/development/m53-general-optimization.md)では、解析器・OP・変数・配列が共用する管理レコード取得と、通常の値の取得を短くしました。前段のf269d4d6から一般11入力の全体が追加で2.45%、本文が3.31%減り、変更後に追加したclosure・例外・Unicode・sortの4入力でも改善しました。原本統合は約12.28億から12.02億T-stateへ2.11%減。半減目標は未達で、低水準の既存試験で再現した不一致も記録しています。

**M49でファイル処理の警告と寿命、原本Config::Tinyとの統合を検証しました。** ABI59です。[開発記録](docs/development/m49.md)に結果と処理量の比較、[互換性棚卸し](docs/m49-compatibility-inventory.md)に残る差を記載しています。当時のASCIIファイル統合と、M50以降の文字対応の結果を区別して記録しています。

**M42の追加修正を実装・検証しました。** ABI54で、C::A::L・Carp・warnings・strictの無改変原本を含む統合入力が固定Perlと全文一致し、正常終了しました。[対応範囲](docs/m42-remaining-symbols.md)、[開発記録](docs/development/m42.md)、[現行仕様](docs/current-status.md)を参照してください。追加分はmainの`ba475e0`へコミット済みです。次の段階として[仮想ファイルI/Oの設計と試作](docs/m43-virtual-io-design.md)を行いました。[M43以降の計画案](docs/post-m42-implementation-plan.md)も参照してください。

M44では、[仮想ストレージと実行用の標準入力](docs/development/m44.md)をCLI/Webへ接続しました。媒体の読み書きはZ80のIN/OUTで行い、媒体の内容も機械の保存・復帰に含めます。M45でZ80のファイル管理、M46でPerlの基本操作を接続しました。

[M40後の点検と速度改善](docs/development/m40-optimization.md)では、解析・実行・メモリ管理・ホストの実行制御を調べ、重複処理を減らしています。一般用途5入力の全体処理量は合計0.46%減、解析は2.36%減です。宣言数やステップ操作による効果の違いと、次に改善すべきデータ構造も記録しています。この改善は`1ebf848`へコミット済みです。

[数値処理の改善](docs/development/m39-optimization.md)では、演算・変換・値の再利用を見直し、用途別の処理量を比較しています。

Webサンプル「warningsと警告制御」では、[warnings.pm原本と公開例](examples/m41/warnings.pl)を使い、警告の抑止・表示・FATALによる例外化を確認できます。原本の解析量に合わせ、このサンプルは実行上限を最低20億T-stateへ設定します。全警告の発生箇所に対応したわけではなく、未接続の例を[M41記録](docs/development/m41.md)に記載しています。

Webサンプル「strictとコンパイル時の設定」では、[strict.pm原本と公開例](examples/m40/strict-hints.pl)をZ80で解析・実行できます。

Webサンプル「64ビット数値とバージョン」で[M39の公開例](examples/m39/numbers-versions.pl)を試せます。64ビットIV/UV、小数、文字列の数値化をZ80命令で処理します。

my・制御構文・scalar・配列・ハッシュ・参照・sub/closure・引数と文脈・文字列関数・map/grep/sort・定数畳み込みをZ80で処理する。互換性の確認対象は **Class::Accessor::Lite 0.08（C::A::L）**。M40で原本の読込みと引数なしimportが正常終了した。M42ではアクセサ生成・更新と失敗時の診断を含む統合入力が一致した。M60で原本のTest::Moreを使い、C::A::Lの配布試験26項目が成功した。M22では`(undef, my @properties)=@_`などのリスト構文、M23では名前空間とour、M24では文字列名へのCODE登録・更新とlocal、M25ではオブジェクト、[M26ではモジュール読込み](docs/m26-modules.md)を追加した。strictはM40、warningsの設定と代表的な警告はM41で接続した。Carp経由の原本診断はM42で確認した。警告発生箇所の網羅には不足が残る。

## 発表に使う開発記録

2026-09-25 のユーザー指定により、過去版への後方互換性を維持しない。古い実装の挙動・ABI・機械語の一致や、現在の checkout で古い段階の試験が通ることは要求しない。過去の記録と保存成果物は残し、当時のソース・再現コマンドは次の Git コミットから参照する。

| 段階 | 当時のソースのコミット | 記録 |
| --- | --- | --- |
| M0・M1 | `bfea8df` | [仕様と手組み OP](docs/development/m1.md) |
| M2 | `60b7ed3` | [ソースから文字列 print](docs/development/m2.md) |
| Web console | `15e0309` | [観測環境](docs/development/web-console.md) |
| M3 | `9f681a2` | [変数と整数演算](docs/development/m3.md) |
| M4 | `7cdaa67` | [分岐とスコープ](docs/development/m4.md) |
| M5 | `a744243` | [反復](docs/development/m5.md) |
| M6 | `462f13f` | [warn・die](docs/development/m6.md) |
| M7 | `da8edc8` | [受け入れと再現確認](docs/development/m7.md) |
| CPU・ASM 更新 | `be07416` | [更新後の912件と当時のバイナリ一致](docs/development/dependency-refresh-2026-09-25.md) |
| M8 | `56641cc` | [複数変数の式と条件](docs/development/m8.md) |
| M9 | `7a39ac0` | [SV 所有権と寿命](docs/development/m9.md) |
| M10 | `45de754` | [文字列・引用・print](docs/development/m10.md) |
| M11 | `30d9646` | [名前付きsubと再帰](docs/development/m11.md) |
| M12 | `3b14355` | [クロージャと統合再現](docs/development/m12.md) |
| M13 | `72772b5` | [比較・論理・代入式](docs/development/m13.md) |
| M14 | `c8381b6` | [リストと配列](docs/development/m14.md) |
| M15 | `3670189` | [引数とリスト返却](docs/development/m15.md) |
| M16 | `66266f0` | [foreach・文修飾子・ループ制御](docs/development/m16.md) |
| M17 | `45ce2cc` | [ハッシュ](docs/development/m17.md) |
| M18 | `7d123c9` | [データ参照と入れ子](docs/development/m18.md) |
| M19 | `4a0d12d` | [文字列の検査と切り出し](docs/development/m19.md) |
| M20 | `cf69518` | [リストの加工と整列](docs/development/m20.md) |
| M21 | `c450633` | [統合検証とCPANへの接続](docs/development/m21.md) |
| M22 | `fe5bd38` | [リスト構文と評価順](docs/development/m22.md) |
| M26 | POD部分`f3ad0b7`、モジュール読込み`060c5fe` | [読込みとコンパイル単位](docs/development/m26.md) |
| M25 | `aedc9f0`へコミット済み | [オブジェクトとcaller](docs/development/m25.md) |
| M24 | `8d3bcc8` | [CODE登録とlocal](docs/development/m24.md) |
| M23 | `da60b4d` | [packageとour](docs/development/m23.md) |

現在の試験件数は旧段階の全試験の合計ではない。今も必要な契約・入力はM20で検証し、解除済みの制限を拒否する試験や過去バイナリ一致の試験は通常の試験から外している。当時の試験と数値は各記録に残す。

- [実装計画](docs/implementation-plan.md)・[M8〜M12 の計画](docs/post-m7-implementation-plan.md)
- [M12 後の計画案](docs/post-m12-implementation-plan.md)・[固定 Perl と CPAN 候補の参照調査](docs/development/planning/post-m12/README.md)
- [初期言語仕様](docs/language-spec.md)・[M8 の拡張](docs/m8-expressions.md)
- [技術と設計を選んだ理由](docs/design-decisions.md)
- [プレゼン計画](docs/presentation-plan.md)・[Z80 の使い方をまとめるための記録](docs/z80-implementation-notes.md)
- [M7 後の検討事項](docs/post-m7-backlog.md)
- [z80emuweb 再点検の対応状況](docs/reviews/z80emuweb-2026-09-25/report.md)

各 M の完了後にユーザーが確認し、OK を受けてから次の M に進む。参照 Perl を自動的に更新しない。

## M21当時の統合受け入れ

以下は旧ABI21の比較用コマンド。固定Perl5.44.0の構築が必要。現在の標準入口の成果と混同しない。

```sh
npm run reference:m21
npm run record:m21
npm run reproduce:m21
```

原本は版とSHA-256を検査してbuild以下へ保存する。自作の統合例をCPANモジュールとは扱わない。
