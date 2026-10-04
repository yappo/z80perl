# B4のID検索の比較実験

2026-09-30。フェーズ全体の受入結果ではなく、性能上の主因を調べた実験を保存する。採用理由と未確認事項は[D117](../../../design-decisions.md#d117-id管理表の読取りでは変更用の経路を保存しない)、経緯は[B4記録](../../bank-b4.md)。

| 同一入力の測定 | 変更前 | 読取り専用の試作 |
|---|---:|---:|
| 1,000回の32ビットkey検索 | 3,891,528 T-state | 1,554,528 T-state |
| probe全体のmemory write | 147,918 | 67,374 |
| probe全体のbank write | 11,298 | 11,298 |
| probeの最大CPU stack | 18 B | 18 B |
| 二変数加算の起動から終了 | 15,328,678 T-state | 11,198,258 T-state |
| 同じ加算の実行区間 | 2,168,635 T-state | 1,442,959 T-state |
| 加算の動的RAMピーク | 73,728 B | 73,728 B |

`directory-cost-*.json`は独立ROMの検索probe、`runtime-cost-*.json`は実ソースからの起動・解析・実行。`runtime-profile-*.json`は同じ実行区間の命令fetchをコードごとに集計した結果である。ホスト壁時計時間は他の試験との同時実行の影響を受けるため、CPU命令数の改善根拠には用いない。

変更前の検索実装は`id-directory-before.inc`、試作は`id-directory-prototype.inc`。表形式・32ビットkey・4段の検索・追加削除時の回収は同じであり、検索時だけ経路の保存を省く。試作の本番組込みと全回帰の結果は、後続のB4記録を参照する。

## 検索probeの再実行

生成済みの`build/bank/tools.mjs`を使う。保存した2種類のソースを別ディレクトリに置き、同一probeを組み立てる。

```sh
mkdir -p build/bank/lookup-before build/bank/lookup-prototype
cp runtime/bank/*.inc build/bank/lookup-before/
cp runtime/bank/*.inc build/bank/lookup-prototype/
cp docs/development/planning/bank-b4-performance/id-directory-before.inc build/bank/lookup-before/id-directory.inc
cp docs/development/planning/bank-b4-performance/id-directory-prototype.inc build/bank/lookup-prototype/id-directory.inc
node tools/bank/measure-directory.mjs build/bank/lookup-before build/bank/lookup-before.json
node tools/bank/measure-directory.mjs build/bank/lookup-prototype build/bank/lookup-prototype.json
```

この再実行は呼出し側allocatorを現在のソースから取る。後日allocator自体を変更した場合、ここに保存した当時の総時間との一致は保証しない。測定JSONの検索実装hashと、使用した周辺ソースの版を区別する。

## ホストの観測費用と同値性

`perl-computer-before-observation.mjs`は不要な状態コピーを省く前の原本、`check-observation-original.mjs`は最初の検証driver、`observation-equivalence-original.json`は当時の6組の結果。元driverは`build/bank/`の比較用bundleを読み、書込み先のRAM20ページを比較した。現在の再実行toolは同じZ80 probeに加えて、全物理RAM/ROMと窓を含むsnapshotを比較する。

```sh
node tools/bank/compare-observation.mjs \
  docs/development/planning/bank-b4-performance/perl-computer-before-observation.mjs \
  build/bank/observation-equivalence-final.json
```

保存した原本をesbuildの読み込み時に差し替え、同じ周辺コードから前後のAPIを作る。runtimeのファイルを上書きしない。出力には前後の原本hashを含める。将来の装置API変更でこの古い原本が実行不能になった場合は、B4のGit版で再実行する。ホストのコピー削減であり、Z80のT-stateを減らす最適化とは区別する。
