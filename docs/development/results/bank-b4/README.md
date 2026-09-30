# B4の保存成果

このディレクトリは `tools/bank/record-b4.mjs` が、全入力・イメージ・試験結果を検査して保存した。実装の経緯と制限は [B4記録](../../bank-b4.md)、形式は [B4契約](../../../memory-bank-b4.md) を参照。

最終イメージ: `0ad94e9cd149c6775893aec834eebd8214b5eb8c1da8d318936d6e204e19e128`。33物理ROMページ。固定Perlは5.44.0。

## 実ソースの比較

| 比較 | 件数 |
|---|---:|
| 移行前と出力・終了が一致（内部status番号の対応後） | 1,703 |
| 参照表示の数値だけを同一性で比較 | 2 |
| 旧実装の誤りを固定Perlへ合わせたD119の修正 | 1 |
| 未解決の移行差 | 0 |
| 固定Perlとstdout/stderr・正常/異常の区分が一致 | 1,510 |
| 固定Perlとの参照の同一性比較 | 2 |
| 固定Perlとの相違・参照実行未完了 | 194 |

移行比較ではstdout/stderr、番号対応後のZ80 status、正常/異常の終了、machine faultを照合する。固定Perlとの比較ではstdout/stderrと成功/失敗の区分を照合し、Z80内部のstatus番号をPerlプロセスの終了番号と同じとは扱わない。生の各番号は報告に残す。

移行前との一致をPerl全体との互換性へ読み替えない。16ビット算術、暗黙の数値変換を拒否する仕様、未対応構文、診断文言、sort比較呼出し回数には既存の差がある。Perl内部エラーと参照側timeoutも一致に数えない。各原本・観測・分類は `acceptance-corpus-*.json.gz`、`acceptance-balanced-*.json.gz` と `corpus-summary.json.gz` に残る。

旧容量制限の17入力は別組で固定Perlと一致し、所有者検査も成功した。実行RAMは256ページ。部品の大容量試験とは件数を混ぜない。

## 同じ入力の性能

| 入力 | ABI21 T-state | B4 T-state | 倍率 | バンク選択byte書込み | CPU stack最大 B | 動的RAMピーク B |
|---|---:|---:|---:|---:|---:|---:|
| expression | 593,899 | 11,198,480 | 18.86 | 56,882 | 98 | 73,728 |
| constants-200 | 11,624,607 | 249,827,095 | 21.49 | 1,441,540 | 110 | 143,360 |
| string-update | 1,724,385 | 46,105,996 | 26.74 | 261,690 | 98 | 73,728 |
| closure-repeat | 1,981,097 | 57,539,506 | 29.04 | 331,274 | 102 | 77,824 |
| sort-64 | 84,813,608 | 3,571,046,368 | 42.10 | 18,427,958 | 98 | 90,112 |

T-stateは起動から終了までを含み、runopsだけの倍率ではない。phaseごとの値、RAM内訳、原本hash、ホスト壁時計時間は `runtime-cost-visibility-*.json.gz` にある。動的ピークに予約済み17ページは含めない。ホスト壁時計時間は並行試験と観測の費用を含む。CPUのtickを飛ばしたりホストでOPを代行したりしていない。

## 試験と履歴

| 試験ログ | 成功件数 | Z80イメージの先頭12桁 |
|---|---:|---|
| [all-before-lookup](all-before-lookup.log) | 1,537 | dbc820bfaf45 |
| [all-after-lookup](all-after-lookup.log) | 1,543 | bdfb6645a64e |
| [linked-components](linked-components.log) | 233 | 8259051b15ab |
| [diagnostic-location](diagnostic-location.log) | 8 | 8259051b15ab |
| [boot-after-diagnostic-fix](boot-after-diagnostic-fix.log) | 19 | 8259051b15ab |
| [visibility-and-diagnostics](visibility-and-diagnostics.log) | 46 | 0ad94e9cd149 |
| [definition-regression](definition-regression.log) | 185 | 0ad94e9cd149 |
| [op-boundary-ownership](op-boundary-ownership.log) | 15 | 0ad94e9cd149 |
| [comparison](comparison.log) | 4 | ホスト比較器 |
| [corpus-schedule](corpus-schedule.log) | 3 | ホスト比較器 |

表の異なるイメージを最新版の全体試験へ合算しない。修正前の失敗ログ、旧イメージ、停止時点のコーパス、上限に達した初回試験も保存した。旧イメージの停止結果は最終受け入れへ使用しない。最新版の当初8組は入力の完了境界で閉じ、未実行入力を重い順に再分配した。同じ最新版で完了した元8組と再分配8組の行を合わせ、重複なしで全1,706原本のhashを照合した。中断した組自体を完了した組とは数えない。再分配報告には除外元のファイルhashと割付を保持する。

最終版・ID検索改善版・診断修正版の生成assemblyも `rom-assembly-*.json.gz` に保存した。各ファイルは対応するimage hashを持ち、現在のビルドディレクトリに残った旧sectionを混ぜない。解析表の実byteは対応imageに含まれる。

同じcheckoutで別出力先へ再構築した全ページとimageは一致した。新checkout・標準CLI/Web・実ブラウザの基盤全体の受け入れは後続B5〜B7で実施する。

圧縮JSONは通常のgzipで読める。各成果物のSHA-256、検証時のソースhash、依存commitと版は `manifest.json` にある。原本のstdout/stderrを短縮せず保存し、ローカルのリポジトリ絶対パスだけをログから取り除いた。
