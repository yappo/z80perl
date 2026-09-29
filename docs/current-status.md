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

ユーザーが総点検修正計画R0〜R9を承認した。作業ブランチは `codex/review-corrections`、基点はmain `42d1a4e`。実装修正の後に文書を改善し、**完成した成果の確認を受けてからPRを公開する**。M22開始、push、PR公開を先行しない。検証の最終状態は[対応結果](reviews/z80perl-2026-09-29/completion.md)に集約する。

メモリバンクは今回の実装範囲に含めない。必要性の検討はユーザー指定のPR後の順序に従う。

## 起動・測定・過去記録

- `npm start`: 現行処理系のWeb console。実行上限を入力できる。
- `npm test`: CPU/ASM、現行処理系、統合例の回帰。
- `node tools/m21/record.mjs`: 現行の測定を `build/` へ生成。
- `node tools/m21/reproduce.mjs`: 上記測定と同じ入力で新checkoutを再構築。
- 保存する場合は各ツールに `--output 新しいディレクトリ`、または `--save` を指定する。`--save` は日時付きの新規保存先を作る。既存のディレクトリには上書きできない。

過去の段階を動かすときは、その段階の記録にあるGitコミットを使う。現在のnpm/Webの実行経路に旧版互換分岐は置かない。過去の開発Markdown・測定結果・対応コミットは情報源として保持する。
