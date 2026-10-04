# 全体10倍のための追加調査

本番B8イメージ `d51dd1d5d7f67641c1e32573059a99283d3504be51b0be87b02ad62f1d07038a` を使った実験。CPU本体・ROM・本番の接続処理は変更していない。計画は [B8の続き](../../../b8-tenfold-plan.md)。ここに全回帰や10倍達成の結果は含まれない。

## 内容

- `targets-and-analysis.json`: 保存済みB7/B8の7原本から算出した上限と区間費用、新方式の設計予算、ホスト試作の中央値、sortの説明用モデル。予算とモデルは実測の改善値ではない。
- `host-probe.json` / `host-probe.mjs.gz`: 2原本、3方式、各3反復の18実行。公開CPU APIを使い、状態取得をイベントへまとめた通常実行の試作。終了時の比較対象の状態と出力が全件一致。debugger/snapshot/全命令の検証ではない。
- `management-counts.json` / `management-counts.mjs.gz`: 4原本の命令fetchを観測し、管理処理の入口を数えた。総T-stateと原本の全出力hashが一致。観測中の実時間は性能比較に使わない。
- `boot-costs.json` / `boot-costs.mjs.gz`: 原本の短い式で、処理先頭のfetchから復帰先fetchまでの費用を計測。`mm_init` に `id_cache_reset` 1回が含まれるため、重複して加算しない。
- `perl-sort-comparisons.json` / `perl-sort-comparisons.mjs.gz`: 固定Perl 5.44.0で逆順64要素の比較回数63を確認。比較カウンタを加えた調査用コードであり、性能原本ではない。Z80の挿入ソート2,016比較はコードからの算出。
- `before-halt-check-host-probe.*`: 最初のホスト試作の失敗。HALT検出が4 T-state遅れ、Rが1増えた。修正後の18成功に含めない。公開ログのworkspace絶対パスは `<workspace>` に置換した。元のローカルログはignoredのbuild以下に残す。
- `manifest.json`: 実験JSONとスクリプト・失敗ログのhash。READMEは対象外。

## 再実行

プロジェクトrootで `npm run build:bank` を実施し、保存スクリプトを `build/bank/b8-followup/` に展開する。相対importはその配置に対応する。例えばPythonでgzipを展開する。

```python
import gzip
from pathlib import Path
origin = Path('docs/development/results/b8-tenfold-investigation')
target = Path('build/bank/b8-followup')
target.mkdir(parents=True, exist_ok=True)
for name in ('host-probe', 'management-counts', 'boot-costs', 'perl-sort-comparisons'):
    (target / (name + '.mjs')).write_bytes(
        gzip.decompress((origin / (name + '.mjs.gz')).read_bytes()))
```

それぞれ `node build/bank/b8-followup/<name>.mjs` で実行する。Perl比較は、既に構築した `build/m0/reference/perl-5.44.0/perl` と同じ `lib` を使う。出力はbuild以下へ書かれ、保存成果を上書きしない。初回失敗スクリプトは通常の再実行対象に含めない。

`createBankMachine` のCPU依存はbuild時の参照先を使う。保存値はz80emuweb `5555ce695c44b7c66ee4031f27ace641b07b0567`、Node v25.5.0、RAM256ページ。CPUの版が異なれば同一環境の再現とはしない。実時間はOSの他の活動を制御していないので、別の実行で同じmsになることは保証しない。
