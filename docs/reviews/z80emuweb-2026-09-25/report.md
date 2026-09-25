# z80emuweb 再点検レポート

調査日: 2026-09-25。z80perl の M7 までの開発を踏まえた、改善判断のための調査。

## 現在の対応状況（2026-09-25 更新）

**CPU-01〜06 と ASM-01〜06 の12項目は、確認した不具合の修正を上流 main に取り込み済み。**
状態保存の STATE-01/02、Web の WEB-01、検証基盤の QA-01/02 の5項目は未対応。

| 対象 | 修正コミット・PR | main への統合 |
|---|---|---|
| CPU-01〜06 | `baa241b`・[PR #30](https://github.com/yappo/z80emuweb/pull/30) | `5ec816a` |
| ASM-01〜06 | `e44d6c4`・[PR #31](https://github.com/yappo/z80emuweb/pull/31) | `5555ce695c44b7c66ee4031f27ace641b07b0567` |

統合済みの `5555ce6` で元の再現スクリプトを再実行し、CPU/ASM の36観測が期待値と一致した。
[修正後の観測](after-fixes.json)を初回の [observations.json](observations.json) と分けて保存している。
これは36件の観測であり、12項目や上流の回帰テスト数とは数え方が異なる。
STATE-01 の命令途中・EI 遅延、STATE-02 のバンク復元の不一致は引き続き再現する。
Web の RUN 失敗後の復帰と QA の2項目は今回再検証していないため、対応済みにはしない。

z80perl 側では重複する reset vector を解消し、更新後の CPU/ASM で912件を再検証して全件成功した。M1〜M6 の機械語は保存済みの成果物と完全一致した。
対応内容・検証結果・新しい計測値は [依存更新の実施記録](../../development/dependency-refresh-2026-09-25.md)。
CPU の修正理由は [CPU 記録](../../cpu-correctness-2026-09-25.md)、ASM の修正理由は [ASM 記録](../../assembler-correctness-2026-09-25.md)。
z80perl 固有の記録はこのリポジトリで管理する。

## 初回監査の結論と読み方

以下の不具合の入力・修正前の観測・調査時の試験結果は、初回監査対象の `3c3fd8e` に対する記録。
当時は CPU・アセンブラ・状態保存・Web に再現できる問題があり、445件の既存試験の成功だけでは検出できなかった。
各項目に現在の対応状況を追記し、当時の数値とソース参照を保持する。
「再現済み」は初回の事実であり、「現在も未修正」を意味しない。
初回監査自体は調査のみだったが、その後ユーザーの指示で上記 CPU・ASM 修正と利用側への反映を行った。

## 1. 初回監査の対象と証拠

| 項目 | 今回の対象 |
|---|---|
| z80emuweb | `3c3fd8e68cc45d12998f946d3515dced50296856`、ローカル `main` |
| 参照元 z80perl | `5848cca`、M7 完了後の計画まで |
| 実行環境 | macOS arm64、Node `v25.5.0`、npm `11.8.0`、Vitest `3.2.4` |
| ブラウザ | Playwright の Chromium `145.0.7632.6`、headless |
| CPU の仕様基準 | Zilog **Z80 CPU User Manual, UM008011-0816** |
| 調べた層 | core-z80、assembler-z80、machine-chipsets、machine-pcg815 の状態保存、Web の実行制御、既存テスト・CI・資料 |

初回監査ではリモートの最新状態を取得し直す操作は行っていない。修正前の結論は上記 commit のチェックアウトについてのもの。現在の統合先は冒頭の表を参照。

### 残した成果物

- [再現スクリプト](reproduce.mjs): CPU はアセンブラを通さず生の命令バイトで実行。独立した 64 KiB メモリを使い、PC-G815 のファームウェアによる影響を除く。
- [再現結果](observations.json): 入力、期待値、観測値、一致の有無。`matchesExpected: false` は不一致の再現を意味し、テスト成功という意味ではない。
- [Web 再現スクリプト](web-reproduce.mjs)と[ブラウザの観測結果](web-observations.json)。
- [既存検証の記録](validation.md): コマンド、成功・失敗の内訳、重要なエラー抜粋。

再現スクリプトは、z80perl に導入済みの esbuild で対象 TypeScript ソースを直接読み込む。古い dist を誤って検証することを避け、調査のための新しい依存も増やさないために選んだ。Web は z80emuweb の既存 Playwright を使い、実際の DOM とボタン操作から確認した。

コードの参照先は対象 commit に固定した GitHub リンク。仕様のページ番号は、以下では PDF ビューアのページ番号ではなく**冊子に印刷されたページ番号**を使う。

## 2. 改善候補の一覧

優先度「高」は、正しいソースでも結果が変わる、または誤ったバイナリを成功扱いで出す問題。「中」は、特定の機能利用時の破損・操作不具合・検証環境の問題。規模は設計上の見積もりで、工数の確約ではない。

| ID | 確認した問題 | 優先度 | 改善規模の目安 | 現在の状態 |
|---|---|---|---|---|
| CPU-01 | `LDI/LDD/LDIR/LDDR` が S/Z フラグを消す | 高 | 小 | 対応済み・PR #30 |
| CPU-06 | 8bit `ADC/SBC` の境界値で P/V が逆になる | 高 | 小 | 対応済み・PR #30 |
| CPU-02 | `NEG` の H フラグ判定が誤る | 中 | 小 | 対応済み・PR #30 |
| CPU-03 | 命令の T-state 数が仕様と異なる | 高 | 大。実行キューの設計に関係 | 対応済み・PR #30 |
| CPU-04 | INT の保持、RESET 後のモード、NMI の IFF2 に誤り | 中 | 中 | 対応済み・PR #30 |
| CPU-05 | BUSRQ に対しマシンサイクル途中で BUSAK を出す | 中 | 中。CPU-03 と設計を合わせる | 対応済み・PR #30 |
| ASM-01 | 表現できない LD オペランドを受理して別の命令を生成 | 高 | 中 | 対応済み・PR #31 |
| ASM-02 | `EQU` 内の `$` が常に 0 として評価される | 高 | 小〜中 | 対応済み・PR #31 |
| ASM-06 | 64 KiB を超える配置をラップして成功扱いにする | 高 | 中 | 対応済み・PR #31 |
| ASM-03 | `ORG/DS` で前に定義した定数が使えない | 中 | 中 | 対応済み・PR #31 |
| ASM-04 | 一部の入力エラーが diagnostics ではなく例外になる | 中 | 小 | 対応済み・PR #31 |
| ASM-05 | `EX AF,AF'` の後ろにコメントを書けない | 中 | 小〜中 | 対応済み・PR #31 |
| STATE-01 | CPU 状態の保存・復元で命令途中状態と EI 遅延が消える | 中 | 中〜大 | 未対応 |
| STATE-02 | マシンの保存・復元で非選択 RAM バンクと ROM 選択が失われる | 中 | 中 | 未対応 |
| WEB-01 | アセンブル失敗後、実行・アセンブルボタンが復帰しない | 中 | 小 | 未対応 |
| QA-01 | 既存 E2E の期待値 2 件が現在の入力・サンプルと不一致 | 中 | 小 | 未対応 |
| QA-02 | Web 全体テストが RPC timeout で終了コード 1 | 中 | 要切り分け | 未対応 |

以下の節の「改善案」「受け入れ条件」は初回監査時の提案。CPU/ASM の実際の変更と検証は冒頭の修正記録を参照。未対応の項目は引き続き提案として扱う。

## 3. CPU の問題

### CPU-01: ブロック転送が比較結果を破壊する 【対応済み・PR #30】

**再現済み。** `F=C1h`（S/Z/C が 1）、`BC=1`、`HL=2000h`、`DE=3000h`、`[2000h]=42h` で各命令を実行した。コピーは成功するが、S/Z/C を取り出すと期待 `C1h` に対し実際は `01h`。`LDI/LDD/LDIR/LDDR` の 4 種類で一致して再現した。

- 原因: [`decodeBlockTransfer()`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/core-z80/src/z80-cpu.ts#L2066) が旧フラグの C だけを残す。
- 根拠: [Zilog マニュアル](https://www.zilog.com/docs/z80/um0080.pdf)、pp.130–137。S/Z は保持する。
- 影響: 転送前の比較結果を使う `JP Z` / `JP M` 等の分岐が変わる。
- 改善案: 命令ごとに保持・更新するフラグを明示する。
- 受け入れ条件: S/Z/C の各組み合わせと、BC の終了・反復条件を含めて比較する。コピー先・HL/DE/BC だけで合格にしない。

### CPU-06: `ADC/SBC` の符号付きオーバーフローが誤る 【対応済み・PR #30】

**再現済み。** A と B の全 256×256 通り、carry-in の 0/1 を独立した数式で比較した。

| 命令 | 入力数 | A または公開フラグが不一致となった入力数 |
|---|---:|---:|
| `ADD A,B` | 65,536 | 0 |
| `ADC A,B` | 131,072 | 256 |
| `SUB B` | 65,536 | 0 |
| `SBC A,B` | 131,072 | 256 |
| `CP B` | 65,536 | 0 |

比較したフラグは S/Z/H/PV/N/C。未文書化の X/Y、他のオペランド形式、タイミングはこの全数検証の対象外。

- `A=00h, B=7Fh, C=1; ADC A,B` → A は `80h`。P/V は期待 1、実際 0。
- 同じ初期値の `SBC A,B` → A は `80h`。P/V は期待 0、実際 1。
- 原因: [`applyAlu8ToA()`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/core-z80/src/z80-cpu.ts#L2287) が overflow 判定へ `right + carry` を渡し、元オペランドの符号を変えている。
- 根拠: [Zilog マニュアル](https://www.zilog.com/docs/z80/um0080.pdf)、p.67 の符号付き範囲の定義、pp.151–156 の命令説明。p.156 の P/V 文には `reset` の重複誤記があるため、それ単独には依存していない。
- 改善案: carry を含む演算結果と、元の左右オペランドから判定する。
- 受け入れ条件: 今回の 458,752 入力の比較に加え、即値・メモリ経路が同じ意味になる代表例を確認する。

### CPU-02: `NEG` の半桁借りが誤る 【対応済み・PR #30】

**再現済み。** `A=10h; NEG`（`ED 44`）で A=`F0h` は正しいが、H は期待 0、実際 1。

- 原因: [`decodeED()`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/core-z80/src/z80-cpu.ts#L1799) が `A != 0` を H の条件にしている。下位 4bit の借りとは異なる。
- 根拠: [Zilog マニュアル](https://www.zilog.com/docs/z80/um0080.pdf)、p.176。
- 影響: H を参照する処理、後続の BCD 補正。
- 改善案・受け入れ条件: A の全 256 通りで値と公開フラグを確認し、特に `00/10/80/F0h` を含める。

### CPU-03: T-state の計数は実機の命令時間と一致しない 【対応済み・PR #30】

**再現済み。** WAIT を入れず、命令キューが空の境界から次の空の境界までを測った。

| 命令 | 仕様の T-state | 観測した tick 数 |
|---|---:|---:|
| NOP | 4 | 5 |
| LD B,C | 4 | 6 |
| LD A,1 | 7 | 8 |
| INC BC | 6 | 6 |
| ADD HL,BC | 11 | 6 |
| PUSH BC | 11 | 14 |
| JP nn | 10 | 12 |
| JR e | 12 | 14 |
| DJNZ（分岐する） | 13 | 14 |
| DJNZ（分岐しない） | 8 | 8 |
| LDI（BC=1） | 16 | 17 |

- 原因: [`enqueueFetchOpcode()`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/core-z80/src/z80-cpu.ts#L401) が一律 5 tick を積み、レジスタ更新などをさらに独立した tick として追加する。一方、必要な内部待機時間が不足する命令もある。
- [`timing-definitions.ts`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/core-z80/src/timing-definitions.ts#L46) は全 opcode に同じバスサイクル集合を与えている。定義の存在確認だけでは命令時間を保証できない。
- 根拠: [Zilog マニュアル](https://www.zilog.com/docs/z80/um0080.pdf) の各命令表。例: NOP p.180、PUSH p.115、ADD HL p.188、JP p.262、JR p.265、DJNZ p.278、LDI p.130。
- 影響: クロック周波数から計算する速度、タイマー・割り込みとの同期、ソフトウェア待機ループ。一定倍率の補正では直せない。
- 改善案: CPU の内部処理を実機の各 T-state へ割り当て直す。単に fetch を 5→4 にするだけでは不足する。
- 受け入れ条件: 分岐成立/不成立、繰り返し最終回/途中、prefix、WAIT、割り込みを含む時間表と、代表命令のピン波形の両方で検証する。

### CPU-04: 割り込みの三つの相違 【対応済み・PR #30】

**いずれも再現済み。**

1. **INT が撤回されても後で受理する。** `DI; EI; NOP; HALT` に対し、IFF1=0 の最初の 1 tick だけ INT を active にし、その後解除。期待は `PC=0004h, SP=FFFFh` で HALT。実際は `0038h` のハンドラへ入り `PC=0039h, SP=FFFDh`。[`tick()`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/core-z80/src/z80-cpu.ts#L205) は `pendingInt` を立てるだけで、入力解除時に消さない。
2. **RESET 後が IM1。** `Z80Cpu.reset()` 後の `im` は 1。仕様では 0。[該当箇所](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/core-z80/src/z80-cpu.ts#L181)。
3. **多重 NMI で IFF2 が消える。** IFF1/IFF2=1 から NMI を受理し、EI/DI を挟まずもう一度 NMI。IFF2 は期待 1、実際 0。[`scheduleNmi()`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/core-z80/src/z80-cpu.ts#L542) の `iff2 = iff1` が二度目に 0 を上書きする。

根拠は [Zilog マニュアル](https://www.zilog.com/docs/z80/um0080.pdf)、p.6、pp.18–19 の割り込み状態表。これらを個別の回帰例にする。IM1 を必要とするマシン起動処理は CPU の RESET 初期値と分離して考える必要がある。

### CPU-05: BUSRQ に対する応答が早すぎる 【対応済み・PR #30】

**再現済み。** NOP の最初の fetch tick の直後、2 tick 目に BUSRQ を active にすると即座に BUSAK=1 となる。実行中のマシンサイクルが完了していない。

- 原因: [`tick()` の BUSRQ 分岐](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/core-z80/src/z80-cpu.ts#L210) がキューの位置にかかわらず処理を停止する。
- 根拠: [Zilog マニュアル](https://www.zilog.com/docs/z80/um0080.pdf)、pp.6,11。
- 影響: DMA や外部バスマスターを接続した場合の転送境界。
- 改善案・受け入れ条件: 要求の検出とバスの明け渡しを分け、各サイクルの途中から要求する試験で開始時点を確認する。現在の「止まる・再開する」試験だけでは不足する。

## 4. アセンブラの問題

アセンブラ固有の文法は、同 commit の [assembly-language-spec.md](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/docs/assembly-language-spec.md) と公開 API を基準にした。

### ASM-01: オペランドの組み合わせを検証せず prefix を混ぜる 【対応済み・PR #31】

**再現済み。すべて `ok=true` で出力する。**

| 入力 | 出力 | 問題 |
|---|---|---|
| `LD IXH,(IX+1)` | `DD 66 01` | この機械語は `LD H,(IX+1)`。IXH は変更しない |
| `LD (HL),IXH` | `DD 74` | 変位バイトがない。次の命令の先頭が変位として消費される |
| `LD H,IXL` | `DD 65` | 現コアでも変更先は H ではなく IXH |

原因は [`parseReg8()` と LD の prefix 統合](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/assembler-z80/src/assembler.ts#L1013)。独立に認識した二つのレジスタを、組み合わせの制約なしに結合している。

以前直した CPU の indexed H/L 問題とは別で、**アセンブラが意味の異なる機械語を作る問題**。IXH/IXL 自体は本アセンブラが提供する拡張として調べており、未文書化 opcode 全体を今回の CPU 合否対象にしたわけではない。`DD 66 d` の H は [Zilog マニュアル](https://www.zilog.com/docs/z80/um0080.pdf) p.75 で確認できる。

改善案は、有効なオペランドの組み合わせを明示し、表現できないものを診断として拒否すること。正しい `LD H,(IX+d)` 等が引き続き同じバイト列を出すことと、上記の拒否を対で検証する。

### ASM-02: `EQU` の現在アドレスが 0 【対応済み・PR #31】

**再現済み。**

```asm
ORG 0x100
START: DB 1,2,3
SIZE EQU $-START
DW SIZE
```

期待は SIZE=3、バイト列 `01 02 03 03 00`。実際は SIZE=-256、`01 02 03 00 FF` を成功扱いで出力する。

原因は [`EQU` 評価の `currentAddress: 0`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/assembler-z80/src/assembler.ts#L1551)。定数定義時の位置を保持していない。バッファサイズやテーブル長の算出に直接影響する。定義位置を記録して評価し、前方・後方参照を含む位置依存定数で検証する案。

### ASM-03: 配置指定で既定義定数を使えない 【対応済み・PR #31】

**再現済み。** `BASE EQU 0x100` の後の `ORG BASE` が Unknown symbol になる。`COUNT EQU 4` の後の `DS COUNT` も失敗する。

[`最初の配置計算`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/assembler-z80/src/assembler.ts#L1435) で空のシンボル表を使うため。DS の例では出力バイトが 5 バイトある一方、後続 NEXT の値は 0 のまま。ただしこの場合 `ok=false` なので、成功した誤バイナリとは区別する。

配置に必要な式と配置後に解決できる式を分け、最低限、前に定義した定数を使えるようにする案。循環定義・解決不能な前方参照は場所付きで拒否する。式とラベルの配置を一体で見直すため、ASM-02 と合わせて設計するとよい。

### ASM-04: 入力エラーの返し方が不統一 【対応済み・PR #31】

**再現済み。** `assemble('ORG')`、`assemble('DB 256')`、`assemble('DS 1,256')` は結果オブジェクトを返さず例外を投げる。

仕様にある file/line/column 付き diagnostics にならない。[ディレクティブ側](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/assembler-z80/src/assembler.ts#L1435) の引数数・値域検査が、命令側のようなエラー捕捉の外にある。[CLI](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/assembler-z80/src/cli.ts#L124) もこの呼び出しを捕捉していない。

利用者の入力間違いは共通形式へ変換し、内部の実装異常と区別する案。Web・CLI・ライブラリの三経路で同じ位置情報が得られることを受け入れ条件にする。

### ASM-05: シャドーレジスタの `'` が文字列開始扱いになる 【対応済み・PR #31】

**再現済み。** `EX AF,AF'` は受理するが、`EX AF,AF' ; swap registers` は `Unsupported EX operands` となる。

[`stripComment()`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/assembler-z80/src/assembler.ts#L163) が AF' の `'` を引用符とみなすため。文字列内のエスケープ処理との共通化も検討し、AF' と文字リテラルとコメントを区別する字句処理にする案。

### ASM-06: 64 KiB を超えても配置が先頭へ戻る 【対応済み・PR #31】

**再現済み。** `addressRange={start:0,end:0xFFFF}` で `DS 65537,0xAA` を処理すると `ok=true`、binary は 65,536 バイト、listing は 65,537 バイト。配置が先頭へ戻り、同じアドレスに重ねて書く。

原因は [`writeByte()`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/assembler-z80/src/assembler.ts#L1606) と、各バイト出力後の `& 0xFFFF`。CPU のアドレス演算のラップと、アセンブル時の配置上限の検査は別の責務。

z80perl と BASIC ROM 生成は 64 KiB の addressRange を使うため、この入口に関係する。配置サイズをラップ前に検証し、メモリ重複を診断する案。65,536/65,537 境界、ORG 変更による重複、巨大な DS の早期拒否を検証する。**これを理由にメモリバンクを追加する提案ではない。**

## 5. 状態保存と復元

### STATE-01: レジスタを戻しても実行は続きから再開しない 【未対応】

**再現済み。** `3E 04 76`（`LD A,04h; HALT`）の 3 tick 後に状態を取得し、新しい CPU へ `loadState()` する。

| 経路 | A | B | PC |
|---|---:|---:|---:|
| 元の CPU を続行 | 4 | 0 | 3 |
| 保存状態をロードして続行 | 0 | 1 | 3 |

保存時 PC=1、queueDepth=5。復元時に残りキューが消え、即値 `04h` を `INC B` として fetch する。[`loadState()`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/core-z80/src/z80-cpu.ts#L259) がキューを空にしている。

さらに **命令境界だけに制限しても不十分**。EI の直後、queueDepth=0 の状態を保存してから INT を入れると、元 CPU は NOP 後の PC=2 で受理するが、復元 CPU は PC=1 で受理する。EI の遅延状態が保存されないため。

改善案は二択になる。

- 任意 tick での保存を提供するなら、命令途中の作業値・キュー・入力のエッジ状態・バスの latch まで保存可能なデータ構造にする。
- 命令境界でのみ提供するなら、その制約を API で検査し、EI 遅延等の境界を越える内部状態も保存する。境界まで勝手に実行して I/O 副作用を進めない。

後者の方が小さい変更になりやすいが、デバッガの用途次第。受け入れ条件は、連続実行と保存→復元実行のレジスタ・メモリ・I/O 列の一致。

### STATE-02: RAM バンク内容と ROM 選択を保存しきれない 【未対応】

**再現済み。** RAM bank0 の 4000h に 11h、bank1 に 22h を保存し、bank1 選択中に snapshot を作る。新しいマシンへ復元すると bank0/bank1 の両方が 22h になる。port19=21h で選択した system ROM bank2 も、復元先では bank0 になる。

[`createSnapshot()/loadSnapshot()`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/machine-pcg815/src/machine.ts#L938) は選択中の `mainRam` だけを保存し、全 RAM バンクへ同じ内容を戻す。`exRomBank` は保存されない。

改善案: 既存のバンクと選択状態を個別に保存する形式を設計し、旧 SnapshotV1 の読み込み方針を明記する。全バンクに異なる値を入れた往復試験が必要。新しいバンク機能の追加ではなく、既存状態の保存漏れの問題である。

timer、割り込み mask、LCD の内部制御状態等も保存対象と照合する必要がある。今回それぞれの実行結果まで検証したわけではないため、追加の確定不具合として数えていない。

## 6. Web の操作と検証

### WEB-01: 構文エラー後に RUN/ASSEMBLE が使えなくなる 【未対応】

**Chromium で再現済み。**

1. ASSEMBLER タブに `ORG 0x0200` と `THIS_IS_NOT_AN_OPCODE` を入力。
2. `RUN` を押すと `Assemble failed` になる。
3. `HALT` を含む正常なソースに直しても RUN/ASSEMBLE が両方 disabled のまま。
4. `STOP CPU` を押すと RUN が復帰する。ページ例外は発生しない。

[`runAsmProgram()`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/apps/web/src/main.ts#L3423) は先に `setAsmRunInFlight(true)` を呼ぶが、アセンブル失敗の早期 return で戻さない。`finally` も `!asmRunInFlight` の条件があるため後始末しない。

改善案: 実行準備に失敗した経路を必ず非実行状態へ戻す。受け入れ条件: エラー→編集→再実行が STOP/リロードなしで成功し、成功実行中の二重起動防止は維持されること。

### QA-01: E2E が現行の入力・サンプルと食い違う 【未対応】

**35 件中 33 件成功、2 件失敗。どちらも現在の失敗地点はアプリの動作不良を示さない。**

- [`smoke.spec.ts:384`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/apps/web/tests/smoke.spec.ts#L384): `ORG 0200h` を入力して `0300:` の dump を期待。実際の `0200: 3E0176` は入力に対応している。
- [`smoke.spec.ts:590`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/apps/web/tests/smoke.spec.ts#L590): 読み込んだ現行 3D ソースにない `RAY_COUNT` を期待し、実行前に失敗する。

現行の目的に沿って期待値を直し、BASIC/ASM の起動・エラー復帰を短い CI のブラウザ試験へ含める案。現在の CI workflow は `test:e2e` を呼んでいない。

### QA-02: CI で除外した重い Web テストの実行が不安定 【未対応】

**観測済み。** 除外なしの `npm run test -w @z80emu/web` は、44 テストが成功したと表示した後、`Timeout calling "onTaskUpdate"` の unhandled error 1 件で終了コード 1。実行時間は約 146.5 秒。

[`vitest.config.ts`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/apps/web/vitest.config.ts#L4) は環境変数で `asm-doom-like-repro.test.ts` を除外する。CI はこの除外を有効にしている。通過した 445 件にこのファイルは含まれない。

原因の確定まではしていない。長時間の同期的な CPU 実行で worker の通信が遅れる可能性があるが、これは推測。今回はブラウザ試験と同時に走らせた時間があり、Node 20/Linux の CI 環境とは異なる。

改善案: 時間の長い入力群を小さな単位に分け、短い代表例を通常 CI、全シーン比較を別 job にする。単に timeout を伸ばす前に worker の停止時間を測る。終了コード 0 と unhandled error なしを受け入れ条件にする。

## 7. 検証と保守の改善案

### 7.1 CPU とアセンブラが相互に正しさを保証したことにしない

CPU は生バイトから期待する状態へ、アセンブラは文字列から仕様上のバイト列へ、それぞれ独立に検証する。両方を同時に使ったプログラムの成功だけでは、相互に整合した誤りを見落とす。

既存にも値・メモリ・フラグを検証するテストはある。ただし、[LDIR のテスト](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/core-z80/tests/z80-cpu.test.ts#L457) はコピーと BC を検証し、S/Z の保持を見ない。全 opcode を例外なく実行できる試験、timing 定義が存在する試験、波形に M1/RFSH が含まれる試験も、それぞれ有用だが結果や所要クロック数の保証とは異なる。

今回使った符号付き整数の数式を期待値にする方法は、CPU と同じ XOR 式をテストへコピーしないために選んだ。将来、外部のテストベクトルを採用する場合も、生成元・対象チップ・未文書化仕様・ライセンスを記録してから導入する。

### 7.2 BASIC の互換コーパスと Z80 経路を区別する

`test:compat` の 70 件は [PcG815BasicRuntime を直接呼ぶ試験](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/packages/firmware-monitor/tests/compat-corpus.test.ts#L16)。既定の Z80 ファームウェア経路を通すものではない。

一方、machine-pcg815 には **Z80 上で実行する 72 コマンドの正負例 144 件**などがあり、Z80 経路の検証がないわけでもない。共通に対応する観測ケースを両 backend に流し、コーパスがどちらの保証なのか表示する案。PC-G815 実機との厳密互換は今回検証していない。

### 7.3 生成した ROM とソースの対応を CI で確かめる

現在の build は TypeScript の生成済み ROM を使い、ASM の再生成は別コマンド。今回、checked-in `kernel.asm` と include をアセンブルした bytes は checked-in ROM と一致した。現時点の不一致は検出していない。

将来の更新忘れを検出するため、生成後に差分がないことを CI で検査する案。今回の比較は既存の生成済み font include を使っており、font の生成処理全体まで検証したものではない。

### 7.4 説明資料を CPU・マシン固有の仕様に分ける

- CPU の仕様書にある「I/O ポートは 8bit」は、現在の CPU pin が保持する 16bit アドレスと区別して書く必要がある。
- `BasicChipset` はデバイスに渡す前に上位 8bit を落とす。`OUT (F0h),A; A=41h` は CPU pin では 41F0h、chipset の `IoDevice` には F0h。この相違は再現済みだが、PC-G815 が下位ポートだけをデコードする設計自体をバグとは判定しない。
- 汎用の別マシンを接続する需要があるなら、マシン固有のアドレス解釈をデバイス側へ寄せる案。現時点で抽象化やバンク設計を先回りして追加する必要はない。
- opcode 空間の走査を「すべて実機互換」と読み替えない。公式命令・本プロジェクト独自の拡張・未確認の未文書化挙動を資料上で区別する。

### 7.5 Web の処理時間と HALT の扱いは設計事項

コード上、CPU 実行は UI と同じスレッドで行われ、通常の 1 回の実行上限は約 89 万 tick、キー解放経路には 400 万 tick の呼び出しがある。遅い端末での操作遅延は今回測定していない。

z80perl の console で行った「短い単位で実行して制御を返す」方式や Worker 化は候補になる。先に実行時間と停止ボタンの遅延を測り、必要な場合に選ぶ。大きな tick 数だけでフリーズすると断定しない。

また [`syncAsmRunStatus()`](https://github.com/yappo/z80emuweb/blob/3c3fd8e68cc45d12998f946d3515dced50296856/apps/web/src/main.ts#L4068) は HALT を検出すると firmware へ戻す。HALT を終了に使うサンプルには便利だが、割り込み待機を行う通常の Z80 プログラムの実行契約とは異なる。HALT を待機として扱う用途を支援するかは、UI 側の仕様判断として残す。

## 8. z80perl への関係と改善の順序案

z80perl では LDIR、8/16bit の算術、prefix、正確なアセンブル結果を基盤として使っている。ただし **今回の CPU の不具合から、M7 のどの Perl プログラムが誤出力になるかまでは確認していない**。LDIR は実コードに存在するが、後続でフラグを再設定する箇所もあり、使用の存在だけで影響確定とはしない。

今回の全数検証は 8bit `ADC/SBC` であり、16bit `ADC/SBC HL,rr` の不具合を意味しない。CPU の途中保存に関しても、z80perl の現在の一時停止は同じ実行インスタンスを保持する方式で、今回の `loadState()` 復元問題と同一ではない。

既存の開発記録は T-state をエミュレータの計数として記録している。CPU-03 を修正した後は、過去の数値を黙って書き換えず、CPU commit とともに新しい結果を記録する必要がある。

初回に提示した改善順序案（現在は CPU 全項目と ASM 全項目を対応済み）:

1. **演算と転送のフラグ**（CPU-01/02/06）。変更範囲が比較的小さく、基礎的な実行の正しさを回復できる。
2. **アセンブラの意味・配置・診断**（ASM-01〜06）。誤出力と入力エラーを分け、生成物を信用できる状態にする。
3. **Web の復帰と短い自動検証**（WEB-01、QA-01/02）。再実行しやすくし、通常検証を確実に通す。
4. **CPU の時間・割り込み・バス境界**（CPU-03/04/05）。時間の設計方針を先に決め、各問題を個別の変更単位にする。
5. **状態保存の契約と形式**（STATE-01/02）。命令境界のみか任意 tick かを決めてから実装する。

各変更では今回の再現例を正式な回帰テストへ移し、該当パッケージ→マシン/Web→z80perl の既存試験の順に影響を確認する。段階ごとに結果を提示して、ユーザーの確認を待つ。この初回の順序案に対して、その後 CPU 全項目、ASM 全項目、z80perl 側の互換対応の順で承認を受けた。残る STATE/WEB/QA の実装開始は今回の依頼に含まれない。

## 9. 未確認の範囲

- 全 Z80 命令・全 flags・全ピン位相の厳密互換を網羅した監査ではない。
- DDCB の未文書化形式、IM2 の奇数ベクタ、RETI の追加内部挙動等は今回の確定不具合に含めていない。
- PC-G815 実機、実 ROM、他機種のハードウェアとの一致は測定していない。
- 低速端末、モバイル、Safari/Firefox、実機キーボードの操作性は未確認。
- Node 20/Linux 上で今回の再現・Web timeout を確認したわけではない。
- 依存パッケージの脆弱性監査、公開サイトの侵入試験、外部サービスや GitHub Actions の実行履歴調査は対象外。

## 10. 再現手順

すべて **z80-perl の Git ルートから**実行する。ネットワークが使える環境では通常の `npm ci` でよい。今回だけはキャッシュが存在したため submodule の依存を `--offline --ignore-scripts` で導入した。

```sh
npm ci
npm ci --prefix z80emuweb
node docs/reviews/z80emuweb-2026-09-25/reproduce.mjs
```

再現結果は `build/z80emuweb-audit-2026-09-25/observations.json` へ出力する。スクリプトは不一致を収集する調査用で、不一致の数を終了コードにはしていない。例外・実行不能は別途失敗する。エミュレータのソースと既存テストは変更しない。

既存の検証:

```sh
npm --prefix z80emuweb run build
npm --prefix z80emuweb run typecheck
Z80EMU_SKIP_HEAVY_WEB_TESTS=1 npm --prefix z80emuweb test
npm --prefix z80emuweb run test:compat
npm --prefix z80emuweb run test -w @z80emu/web
npm --prefix z80emuweb run test:e2e
```

Web の個別再現は、別ターミナルでサーバーを起動してから実行する。Playwright の Chromium が未導入ならブラウザのインストールが別途必要。

```sh
npm --prefix z80emuweb run dev -- --host 127.0.0.1 --port 4173
```

```sh
node docs/reviews/z80emuweb-2026-09-25/web-reproduce.mjs http://127.0.0.1:4173/
```

結果は `build/z80emuweb-audit-2026-09-25/web-observations.json`。同梱した JSON は今回の観測を固定した記録で、再実行時には上書きしない。
