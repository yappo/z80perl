# 現在の実装と記録の入口

更新: 2026-09-29。現在は **M21後の総点検修正、ABI21**。入口は `runtime/m20.asm`、文法は `grammar/perly-m20.y`。ファイル名のM20と実行形式の版は別である。

## 今読む文書

| 知りたいこと | 入口 |
|---|---|
| 今回の修正・検証・残る制約 | [修正作業の記録](development/review-corrections.md) / [対応結果](reviews/z80perl-2026-09-29/completion.md) |
| 対応する言語 | 下の対応表と[今回の契約変更](review-corrections.md) |
| なぜこの方式にしたか | [D072〜D078](design-decisions.md#d072-命令と解析表を縮め既存データ容量を維持する) |
| Z80命令とレジスタの使い方 | [Z80活用記録](z80-implementation-notes.md)の最新節 |
| 次の機能の提案 | [M22以降の計画](post-m21-implementation-plan.md)。実装は未着手 |
| Perl Computerの仮想ハードウェア基盤 | [メモリコントローラ設計](perl-computer-memory-controller.md) / [B0〜B7実施計画](memory-bank-plan.md)。[B3ページ・ID・バッファ](development/bank-b3.md)まで検証済み。B4以降を自律実施中 |
| 発表に利用できる材料 | [題材と根拠](presentation-plan.md) |

## 対応範囲

各Mの文書は**その段階の契約と当時の結果**を残している。現在の差分はこの表と[修正契約](review-corrections.md)を優先する。「確認待ち」「未コミット」も、その文書が作られた当時の状態である。

| 分野 | 現在の対応 | 詳細 |
|---|---|---|
| 値・名前 | undef、可変scalar、符号付き16ビットIV、不変PVバッファ、ASCII。myと非strictのglobal | [M0仕様](language-spec.md)、[M8](m8-expressions.md)、[M9](m9-ownership.md) |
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

**最新の指定:** B1〜B7を完了まで自律的に実装・検証し、段階ごとに通常コミットする。PR #2へ積み上げる。以下のB0確認待ちやB1未着手は以前の経緯であり、現在の停止条件ではない。B1〜B3を検証し、B4のPerlデータ移行へ進む。M22以降とPRのmergeは開始しない。

**2026-09-30の進捗:** B1は`248a34f`にコミット済み。B2で現行の全機械語と解析表を18物理ROMページへ移した。バンク52件・言語回帰1711件・875入力の移行前後比較が成功。B2用のABI22は`npm run build:bank`、`node tools/bank/run.mjs`から試せる。標準Web/CLIの切替とデータの移行は後続であり、現在の標準経路はまだABI21。B2は`ab424ac`へコミット済み。B3のZ80ページ・小レコード・32ビットID・バッファを実装し、150件の試験と20物理ROMページの再構築一致を確認した。B3の[契約](memory-bank-b3.md)と[記録](development/bank-b3.md)を参照。Perlデータの移行はB4で行う。

ユーザーが総点検修正計画R0〜R9と完成成果を承認した。作業ブランチは `codex/review-corrections`、基点はmain `42d1a4e`、修正コミットは `0386be1`。[PR #1](https://github.com/yappo/z80perl/pull/1)をユーザーがmergeし、指示によりmain `56ccc34`へ切替済み。検証の最終状態は[対応結果](reviews/z80perl-2026-09-29/completion.md)に集約する。

その後、メモリバンクの必要性を調査した。ユーザーから、当面の配置への最小変更ではなく、Perl Computerの将来の言語機能・複数モジュール・仮想装置を支える設計にするよう指定された。[設計](perl-computer-memory-controller.md)と[B0〜B7計画](memory-bank-plan.md)は、メモリコントローラに加えて、Z80側の永続ID・領域管理・複数単位の寿命・装置との境界を対象とする。4 KiB×16窓等は提案値。旧8 KiB一窓案は履歴に保存した。続くユーザー指示で実装開始とPR作成が承認された。`codex/memory-controller`でB0を実施し、[成果](development/bank-b0.md)を提示する。B1以降とM22は未着手。

最新の指定に従い、I/O機器は単純にし、切替の重要な処理をZ80側へ置く。装置内の複数窓一括更新・準備表・自動復旧の案を外し、各OUTが直接選択レジスタへ反映される設計へ変更した。切替途中の参照を避ける順序、検査、退避・復帰、将来の割り込み制御をZ80で扱う。経緯はD084。

B0ではZ80による順次切替・呼出/復帰・転送・ID解決を試作し、追加88件と既存2108件を検証した。30成果物の再生成が一致した。4 KiB窓とレコード案の理由・費用は[B0契約](memory-bank-b0.md)とD085/D086。通常の`npm start`は引き続き現行ABI21で、新しいバンク装置のWeb接続はB6で行う。

## 起動・測定・過去記録

- `npm start`: 現行処理系のWeb console。実行上限を入力できる。
- `npm test`: CPU/ASM、現行処理系、統合例、B0試作の回帰。
- `npm run test:bank-b0`: Z80によるメモリバンク試作の検証。
- `node tools/m21/record.mjs`: 現行の測定を `build/` へ生成。
- `node tools/m21/reproduce.mjs`: 上記測定と同じ入力で新checkoutを再構築。
- 保存する場合は各ツールに `--output 新しいディレクトリ`、または `--save` を指定する。`--save` は日時付きの新規保存先を作る。既存のディレクトリには上書きできない。

過去の段階を動かすときは、その段階の記録にあるGitコミットを使う。現在のnpm/Webの実行経路に旧版互換分岐は置かない。過去の開発Markdown・測定結果・対応コミットは情報源として保持する。
