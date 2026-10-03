# 現在の実装と記録の入口

更新: **承認されたB8の追加改善を実装中。** [設計と実施順序](b8-tenfold-plan.md)、[追加改善の開発記録](development/bank-b8-tenfold.md)を参照する。ABI27で管理表・解析領域・パッド位置・IV更新・完成PVの受渡しを変更し、標準CLI/Webと表示・検査も含めて検証している。単純な比較式の安定マージソート、ホストの状態取得とWorker実行区間の改善も接続した。一般の比較ブロックもPerl 5.44.0の並べ替え手順へ移した。残る解析・管理処理の費用と、全入力の10倍の受け入れは継続中。前回のB8の受け入れ結果（ABI24）と今回の途中結果は区別する。入口は`runtime/bank/`と`tools/bank/cli.mjs`、文法は`grammar/perly-m20.y`。

追加改善のstage48はABI27/image `0cd712e1`。文字列更新、変数名の再利用、ページ全体の初期化を改善した。集中190件・解析中の保存復帰1件・CLI/Web26件と固定7原本を確認し、全bank1,980件・分割ROM249件が成功した。短い式4.52倍、文字列更新6.12倍、クロージャ4.37倍であり、10倍目標への改善は続行する。理由はD154〜D156、詳細は[開発記録](development/bank-b8-tenfold.md)。

追加改善のstage38はABI27/image `7d0a5f23`、全bank1,948件・分割ROM243件・CLI/Web26件が成功。固定7原本の出力・終了状態・所有関係、追加63原本のB7との出力・終了状態を確認した。一般のsortの比較順と入れ子での保存復帰、単一戻り値の受け渡しを改善した。[今回の途中成果](development/results/b8-tenfold-sort-continuation/README.md)に根拠を保存する。10倍目標を満たす固定原本は4/7であり、全体の完了ではない。

追加改善のstage29はABI26/image `63cebb49`、全bank1,880件・分割ROM243件・CLI/Web26件が成功。固定7原本は4原本が総T-stateの10倍目標を満たし、短い式・substr更新・クロージャは続行する。[途中成果](development/results/b8-tenfold-known-rom/README.md)に、追加63原本の比較（B7と出力・終了一致、速度低下0件、2.52〜79.53倍）と各試作の失敗も保存した。

## 今読む文書

| 知りたいこと | 入口 |
|---|---|
| 全入力10倍へ進める方法 | [B8続行案](b8-tenfold-plan.md)。区間ごとの予算、pad・sort等の根拠、追加実験を記録。実装・検証を開始 |
| 今回の実装・検証・残る作業 | [B8改善と検証](development/bank-b8.md) / [B7受け入れ記録](development/bank-b7.md) / [B6の起動・観測契約](memory-bank-b6.md) |
| 対応する言語 | 下の対応表と[今回の契約変更](review-corrections.md) |
| 開発に時間がかかった理由 | [作業時間の事後分析](development/memory-bank-work-duration.md)。経過時間と検証・手戻り・中断を区別 |
| なぜこの方式にしたか | [技術選定](design-decisions.md)。メモリ基盤はD080以降 |
| Z80命令とレジスタの使い方 | [Z80活用記録](z80-implementation-notes.md)の最新節 |
| 次の機能の提案 | [M22以降の計画](post-m21-implementation-plan.md)。実装は未着手 |
| Perl Computerの仮想ハードウェア基盤 | [メモリコントローラ設計](perl-computer-memory-controller.md) / [B0〜B7実施計画](memory-bank-plan.md)。B0〜B7を完了。全体の受け入れ結果はB7記録を参照 |
| 発表に利用できる材料 | [題材と根拠](presentation-plan.md) |

## 対応範囲

各Mの文書は**その段階の契約と当時の結果**を残している。現在の差分はこの表と[修正契約](review-corrections.md)を優先する。「確認待ち」「未コミット」も、その文書が作られた当時の状態である。

| 分野 | 現在の対応 | 詳細 |
|---|---|---|
| 値・名前 | undef、可変scalar、符号付き16ビットIV、共有中のPVはコピーを保持、ASCII。myと非strictのglobal | [M0仕様](language-spec.md)、[M8](m8-expressions.md)、[M9](m9-ownership.md) |
| 算術・式 | 複数変数の四則、演算ごとの折り返し、ゼロ方向の除算、比較、短絡、三項、代入・増減 | [M13](m13-expressions.md) |
| 出力・文字列 | print、warn、die、連結、変数展開、q/qq/qwの対応済み区切り | [M6](m6-diagnostics.md)、[M10](m10-strings.md)、[M14](m14-arrays.md) |
| 制御 | if/elsif/else、while/until、foreach、last/next/redo、修飾子、裸ブロック | [M16](m16-loops.md) |
| sub | 名前付き・匿名sub、コード参照、捕捉、引数別名、list/scalar/void、wantarray | [M12](m12-closures.md)、[M15](m15-arguments.md) |
| 配列・ハッシュ・参照 | AV/HV、要素、対応済み組み込み関数、デリファレンス、入れ子、参照数による解放 | [M14](m14-arrays.md)、[M17](m17-hashes.md)、[M18](m18-references.md) |
| 文字列関数 | length/index/substr/join。substrの2/3引数は代入先・引数・foreach・参照経由でも更新可能 | [M19](m19-string-builtins.md)、[今回の追加](review-corrections.md) |
| list演算 | map/grep、安定なsort。平坦なカンマ列は要素数に比例してMARKを消費しない | [M20](m20-list-operators.md)、[今回の追加](review-corrections.md) |
| 定数 | 対応式のZ80上の畳み込み、空プロトタイプの定数sub、属性を区別したコピー、中間領域の再利用 | [定数契約](constant-folding.md) |

全Perl構文を受理するという意味ではない。UTF-8・浮動小数・文字列から数値への暗黙変換・正規表現・循環GC・package/our/local・モジュール読込・strict/warningsは未対応。Class::Accessor::Lite 0.08（C::A::L）の原本はまだ動かない。原本を加工した試作を原本の実行実績と数えない。

## 現在の進行

ユーザーの自律実施指定に従い、B1〜B7の実装・検証・記録を完了した。その後の指示でB8の既存改善、機能検証、成果の保存を完了した。さらに「未達ではなく、達成する方法を検討」という指示を受け、全入力10倍へ向けた[続行案](b8-tenfold-plan.md)を調査・記録した。その案はユーザーが承認済みであり、Z80実装と標準CLI/Webへの接続を進めている。既存のB8は通常コミット `c90346b` で[PR #2](https://github.com/yappo/z80perl/pull/2)へ反映済み。ブランチは`codex/memory-controller`。M22以降とPRのmergeは今回の範囲に含めない。

| 段階 | 現在の状態と証拠 |
|---|---|
| B0 | 試作88件・既存2108件と30成果物一致。[記録](development/bank-b0.md) |
| B1 | 装置を実装し`248a34f`へ通常コミット・push。[記録](development/bank-b1.md) |
| B2 | コード/表を18 ROMページへ移行。52件・言語1711件・875入力比較。`ab424ac`へ通常コミット・push。[記録](development/bank-b2.md) |
| B3 | Z80のページ・小レコード・ID・buffer管理。150件と20 ROMページ再構築一致。`f269b26`へ通常コミット・push。[記録](development/bank-b3.md) |
| B4 | 全94 OP入口と148種類の意味処理を管理値・管理状態へ接続し、実ソースから解析・実行。1,706原本の比較で未解決の移行差0、旧容量17件・代表性能5件・所有者検査を完了。[記録](development/bank-b4.md) |
| B5 | ABI24で追加51件・関連210件、長いソース/3単位/未完了parserへの復帰を検証。[記録](development/bank-b5.md) / [保存成果](development/results/bank-b5/README.md) |
| B6 | 標準CLI/Web、bounded観測、命令境界保存。23件+関連74件と実ブラウザの確認範囲を[記録](development/bank-b6.md)・[保存成果](development/results/bank-b6/README.md)へ保存 |
| B7 | 新checkoutの4,105試験・59生成物と33 ROMページの一致、旧容量17原本・性能7入力が成功。全1,706原本の未解決の移行差は0。[記録](development/bank-b7.md)。実ブラウザ/CLIの統合例は全観測一致、固定Perlとも出力一致 |
| B8 | 選択済みの窓の再利用、専用値スタック、parser frameと引用文字の連続処理、常駐ROM配置を実装。別checkoutの全4,129件、59生成物・31 ROMページ・955実行入力ファイルの一致、性能7入力・容量17入力・実ブラウザを確認。全1,706原本でB7との出力・終了状態が完全一致。総T-state約1.57〜11.64倍、実時間約1.61〜12.18倍改善。全入力10倍は未達。[設計](memory-bank-b8.md) / [記録](development/bank-b8.md) |

B8の[保存成果](development/results/bank-b8/README.md)に最終版の原本比較・測定・再構築・失敗履歴を残した。固定Perlとの分類はB7と同じ1,510一致・識別子の差2・相違/参照未完了194である。

B8の標準imageはABI24、31物理ROMページ、常駐部7,829 Bである。B7の33ページの受け入れ記録は当時の結果として残す。字句解析、構文解析、OP生成、実行、メモリの割当てと所有権管理はZ80命令で行う。メモリ装置は各byteのOUTを直接反映する選択レジスタ、入力装置はbyte FIFOであり、Perlの値や参照数を解釈しない。

B7では、旧容量制限17原本と性能測定7入力が固定Perlと一致し、所有者検査にも成功した。同一の代表5入力は、旧ABI21に対して総T-stateが約19.07〜42.11倍である。65,537 BのPVを解析した入力の動的RAMピークは360,448 Bだった。新checkoutの4,105試験と生成物一致、全1,706原本の比較を完了した。移行前との出力・終了一致1,703件、参照の識別子の差2件、旧誤りの修正1件で、未解決の移行差は0。固定Perlは一致1,510件、識別子の差2件、相違/参照未完了194件で、全互換とは扱わない。測定の定義と生結果への入口は[B7記録](development/bank-b7.md)を参照する。

最終の[保存成果](development/results/bank-b7/README.md)に原本・測定・再構築・初回失敗の記録を残した。実ブラウザのファイル選択による復帰とdownload完了は未確認で、CLI/共有codec/Workerの検証済み範囲と区別する。

B4の各imageの試験件数・途中の不具合・性能は[B4記録](development/bank-b4.md)と[保存成果](development/results/bank-b4/README.md)に残す。過去のimageでの成功数を、現在のABI24の結果へ繰り越さない。

直前の言語仕様はPR #1からmain `56ccc34`へ統合済み。修正の最終結果は[対応結果](reviews/z80perl-2026-09-29/completion.md)。メモリ基盤の目的・範囲と完了条件は[設計](perl-computer-memory-controller.md)・[実施計画](memory-bank-plan.md)を参照する。

## 起動・測定・過去記録

- `npm start`: 現行処理系のWeb console。実行上限を入力できる。
- `npm test`: CPU/ASM、現行処理系、統合例、B0試作と新しいbank経路の回帰。
- `npm run build:bank` / `node tools/bank/run.mjs 'print 7;'`: ABI24の構築と実ソース実行。
- `npm run test:bank`: 新しい装置・管理部品・parser/runopsと分割ROMの試験。
- `npm run test:bank-b0`: Z80によるメモリバンク試作の検証。
- `node tools/bank/cli.mjs`: 標準CLI。名前付きの複数ソース、構成、観測JSON、保存/復帰に対応。
- `node tools/m21/record.mjs`: 旧ABI21の比較用測定を `build/` へ生成。
- `node tools/m21/reproduce.mjs`: 上記測定と同じ入力で新checkoutを再構築。
- 保存する場合は各ツールに `--output 新しいディレクトリ`、または `--save` を指定する。`--save` は日時付きの新規保存先を作る。既存のディレクトリには上書きできない。

過去の段階を動かすときは、その段階の記録にあるGitコミットを使う。現在のnpm/Webの実行経路に旧版互換分岐は置かない。過去の開発Markdown・測定結果・対応コミットは情報源として保持する。
