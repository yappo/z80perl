# 初回監査の検証記録

2026-09-25、z80emuweb `3c3fd8e68cc45d12998f946d3515dced50296856` を対象に実行。
環境は macOS arm64、Node v25.5.0、npm 11.8.0、Vitest 3.2.4。
Playwright の Chromium は 145.0.7632.6。

## 1. 既存のコマンド

下記の表のコマンドは z80emuweb ディレクトリで実行した。
Git ルートから再現するコマンドは [report.md](report.md#10-再現手順) に記載。

| コマンド | 終了コード | 結果 |
|---|---:|---|
| `npm ci --offline --ignore-scripts` | 0 | ローカルキャッシュから依存導入。lockfile 変更なし |
| `npm run build` | 0 | Web および各 package の build 成功 |
| `npm run typecheck` | 0 | 全 workspace 成功 |
| `Z80EMU_SKIP_HEAVY_WEB_TESTS=1 npm test` | 0 | 下記 445 件成功。CI と同じ除外条件 |
| `npm run test:compat` | 0 | 70 件成功。上の firmware-monitor 101 件にも含まれる |
| `npm run test -w @z80emu/web` | 1 | 44 件成功表示、unhandled error 1 件。合格扱いにはしない |
| `npm run test:e2e` | 1 | 35 件中 33 成功・2 失敗、約 2.2 分 |

CI 条件の内訳:

| Package | テスト数 |
|---|---:|
| web | 5 |
| assembler-z80 | 6 |
| core-z80 | 63 |
| firmware-monitor | 101 |
| lcd-144x32 | 5 |
| machine-chipsets | 5 |
| machine-pcg815 | 260 |
| 合計 | **445** |

firmware-z80-basic 自体の test スクリプトは `No tests yet` と出力する。
ただし machine-pcg815 の 260 件には実際の Z80 BASIC 経路の試験が含まれる。
そのため「ファームウェアが一切テストされていない」という意味ではない。

ローカルの詳細ログは `build/z80emuweb-audit-2026-09-25/` に保存した。
このディレクトリは既存の `.gitignore` により追跡対象外。
公開可能な記録として、この文書と必要な抜粋、入力・結果の JSON を別途残している。

## 2. Web 全体テストの失敗

```text
Error: [vitest-worker]: Timeout calling "onTaskUpdate"
Test Files  2 passed (2)
     Tests  44 passed (44)
    Errors  1 error
  Duration  146.50s
```

現象は確認したが原因は未確定。ブラウザ試験と同時に走った時間がある。
CI の Node 20/Linux 上で同じ結果になるかは未確認。

## 3. E2E の失敗

### ORG/ENTRY のテスト

```text
tests/smoke.spec.ts:384
Expected pattern: /0300:/i
Received string:  "0200: 3E0176"
```

入力は `ORG 0x0200`。期待するアドレスが異なる。

### 3D サンプルのテスト

```text
tests/smoke.spec.ts:590
Expected pattern: /RAY_COUNT/i
```

`Load 3D Sample` で読み込む現在のソースに、このシンボルがない。
命令実行に進む前のソース内容の検査で失敗した。

```text
2 failed
33 passed (2.2m)
```

最初の E2E 試行ではサンドボックスが localhost:4173 の listen を拒否した。
実行環境の制限として分離し、必要な権限で再実行して上記 35 件を実行した。
最初の `listen EPERM` をプロダクトの不具合には数えていない。

## 4. 独立した再現

- [reproduce.mjs](reproduce.mjs) を実行し、[observations.json](observations.json) を保存。
- アセンブラから独立した生バイト列で CPU を検査。
- 8bit `ADD/ADC/SUB/SBC/CP` は計 458,752 入力を比較。`ADC/SBC` 各 256 入力で不一致。`ADD/SUB/CP` は検査した公開フラグと A の範囲で不一致なし。
- CPU 計測は WAIT=false、実行キューの空境界間の tick 数。
- checked-in BASIC ASM と include から得た binary は、checked-in ROM bytes と一致。
- [web-reproduce.mjs](web-reproduce.mjs) はブラウザでエラー後の二つのボタンが disabled のままになることと、STOP による復帰を確認。[結果](web-observations.json)に記録。
- 二つの `.mjs` の `node --check` 成功。

JSON の不一致をそのまま CI の成功テスト数に加算していない。これらは不具合の観測であり、実装修正後に回帰テストへ移すための材料。

## 5. 変更範囲

作成物は `docs/reviews/z80emuweb-2026-09-25/` のレポート・検証記録・再現スクリプト・JSON のみ。
検証による node_modules、dist、テストログ等は生成したが、z80emuweb の追跡済みファイルの差分はない。
CPU、アセンブラ、Web、既存テスト、z80perl の実装には変更を加えていない。
commit、push、PR、外部への投稿は行っていない。

## 6. 修正後の追記

CPU/ASM の修正は `5555ce6` に統合済み。[report.md](report.md)の状態表と [after-fixes.json](after-fixes.json)を参照。元の再現スクリプトで CPU/ASM の36観測が期待値と一致した。利用側の互換対応後は [912件の回帰検証](../../development/dependency-refresh-2026-09-25.md)も成功。上記1〜5節は初回監査の数値・変更範囲のまま保持する。
