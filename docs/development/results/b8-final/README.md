# B8追加高速化の最終保存成果

[完了レポート](../../b8-completion.md)の根拠を保存する。採用済みの機械語は`ce6f84a`、ABI27、image SHA-256は`0cd712e1b3edd5395ad0407c36cf74737af7759030441108ab070eced57ff4ed`。

## 結果

- 別checkoutで4,452試験が成功。65生成物と35 ROMページが一致した。実行用ソースは1,006ファイル、fingerprintは`b38f0dc31b715ee6ea46dd9897583d18d216a2f521a0e518b7903a3fb98e763b`。
- 全1,706原本をB7と比較し、完全一致1,698件、参照識別番号の差2件、sortの比較回数の変更6件を確認した。6件は固定Perlの全出力・終了状態と一致する。未説明の差は0件。
- 固定Perlは完全一致1,516件、参照識別番号の差2件、相違・参照未完了188件。B7の分類から変わったのは上記6件だけ。
- 容量17原本のハッシュ集合はB7と同じで、固定Perlとの比較と所有関係の検査に成功した。
- 固定7入力は総T-stateで4.37〜71.56倍、実時間で4.40〜71.02倍に改善。全1,706原本の総T-stateは1.81〜43.48倍、中央値4.51倍、増加0件。

## 保存内容

| ファイル | 内容 |
|---|---|
| `manifest.json` | 結果、ソース一式のハッシュ、各保存物の圧縮前後のSHA-256 |
| `image.json.gz` | 最終機械語とデバッグ情報 |
| `corpus-0.json.gz`〜`corpus-3.json.gz` | 各原本、原本ハッシュ、全出力、終了状態、固定Perl、T-state |
| `corpus-summary.json.gz` | 旧ABI21との移行比較と固定Perlの分類 |
| `baseline-comparison.json.gz` | B7との直接比較。入力集合と原本の一致も確認 |
| `reviewed-differences.json.gz` | D152のsort変更6件を原本ハッシュ、比較回数、固定Perlの全出力で照合 |
| `capacity-comparison.json.gz` | 容量17件の原本、出力、所有関係 |
| `performance.json.gz` | 固定7原本の区間・総T-state、転送量、出力、所有関係。採用版stage48の測定を再利用 |
| `wall-performance.json.gz` | B7→B8→B8→B7の順で測った全サンプルと各2回の平均 |
| `reproduction/` | 別checkout、参照Perl再構築、全試験、生成物照合の報告とログ |
| `initial-limit-attempt.json.gz` / `attempts/` | 最初に上限を指定し忘れた試行。完了入力はなく、成功件数には含めない |
| `unadopted-stage52/` | 採用しなかった管理レコード内vectorの試作、差分ソース、部品試験、測定と失敗を含むログ |
| `archive-final.mjs.gz` | 保存時の照合・圧縮処理のソース |

**生の比較結果は書き換えていない。** `baseline-comparison.json.gz`の`passed: false`と`corpus-summary.json.gz`の`migrationUnresolved: 6`は、旧版とsortの比較回数が異なることを示す。その6件だけを個別に照合した結果が`reviewed-differences.json.gz`である。6件を旧版との完全一致に数えない。

保存テキストでは個人の作業パスと一時checkoutのパスを置換した。manifest内の各成果物の`sourceSha256`は、この置換後・圧縮前の保存内容のハッシュを指す。実行用ソースのハッシュは`source.files`に別途記録する。再構築は`ce6f84a`を基に、未コミットだった検証ツールを含む固定ソースを重ねて実施したため、baseCommitだけで検証対象を表したことにはしない。

## 再実行の入口

- 全試験と再構築：`BANK_REPRODUCTION_PHASE=B8 node tools/bank/reproduce.mjs build/bank/b8-reproduction-new`
- 原本比較：`tools/bank/compare-corpus.mjs`。保存時は4分割、`BANK_SCHEDULE=balanced`、B7の`corpus-summary.json.gz`を費用の目安とし、上限はB7と同じ`BANK_MAX_TSTATES=20000000000`を指定した。
- 集計：`tools/bank/report-corpus.mjs`と`tools/bank/compare-b8-baseline.mjs`。後者は`BANK_COMPARISON_DIRECTORY`で新しい保存先を指定できる。
- 実時間：`node tools/bank/measure-b8-final-wall.mjs build/bank/b8-wall-new.json`。他の開発試験を終えてから実行し、既存の結果には上書きしない。

全入力10倍を完了条件とする方針は終了した。stage52の部分的な試験成功を本番の件数に加えない。実ブラウザのfile picker復帰とdownload完了は未確認であり、再試行していない。
