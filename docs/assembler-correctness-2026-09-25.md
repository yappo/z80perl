# アセンブラの正確性改善（2026-09-25）

現在の状態: PR #31 は `5555ce6` として上流 main に統合済み。後続のユーザー依頼で z80perl の重複配置も解消し、912件の検証に成功した。[利用側の対応記録](development/dependency-refresh-2026-09-25.md)。以下は PR 作成時の判断と検証の記録。

## 対象と記録の置き場所

z80perl の開発を休止し、外部リポジトリ z80emuweb の ASM 改善と PR 作成を行う依頼への記録。
対象は [監査レポート](reviews/z80emuweb-2026-09-25/report.md) の ASM-01〜06。
CPU 修正を取り込んだ `5ec816a` から `codex/fix-assembler-validation` を作成した。

z80emuweb に入れるのは、そのアセンブラの実装・テスト・公開仕様だけ。
z80perl の段階名、監査番号、開発ルール、利用側の検証結果は本リポジトリで管理する。

## 変更と根拠

| 項目 | 変更 |
|---|---|
| ASM-01 | インデックス上位・下位と通常 H/L・メモリの混在を拒否。正しい `LD H,(IX+d)` 等はバイト列を維持 |
| ASM-02 | EQU / ENTRY の定義位置を保持し、`$` をその位置で評価 |
| ASM-03 | 配置に使う ORG / DS count は、その行までに解決できる定数・ラベルを参照。固定長命令・データと EQU の前方参照は維持 |
| ASM-04 | ディレクティブを含む入力エラーをファイル・行・列付き diagnostics として返す。失敗した binary/listing は空にする |
| ASM-05 | コメント・オペランド分割で引用符とエスケープの扱いを共用。AF'、文字式、文字列内のコンマ・セミコロンを区別 |
| ASM-06 | 出力区間を割り当て前に検査し、範囲超過・巨大な DS・重複を拒否。非重複で低いアドレスへ ORG を戻した場合は全出力を保持 |

命令の根拠は [Zilog Z80 CPU User Manual, UM008011-0816](https://www.zilog.com/docs/z80/um0080.pdf)
の印刷ページ71–87。インデックス上位・下位の未文書化構文は、既存のアセンブラ拡張として区別する。
ディレクティブの規則は CPU の仕様ではなく、z80emuweb の `docs/assembly-language-spec.md` に定義する。

## 選定理由と制限

- **配置と生成を分ける:** 各行のアドレス・長さを一度確定して保存する。ORG/DS を生成時に再評価する旧方式では、定数が解決できた前後で配置とラベル値が食い違った。生成時の数値マスクを追加するだけでは、この原因を解消しない。
- **前方参照の範囲:** ORG/DS の未解決な配置式を推測・反復計算する方式は採用しない。必要なサイズが未確定のまま後続ラベルを決める循環を避けるため。この制限は公開仕様へ記載する。EQU は定義位置を固定し、既知の値が増える間だけ未解決の式を再評価する。
- **割り当て前の区間検査:** 65536要素の使用済み領域表で配置を検査する。出力を作ってから検査する案と異なり、巨大な DS のメモリ確保を防ぐ。64 KiB はこのアセンブラの単一出力アドレス空間であり、将来のバンク対応を先行実装したものではない。
- **入力エラーと内部異常を区別:** AssembleError だけを行単位で diagnostics に変換する。内部の符号化長不一致などを正常な入力エラーとして隠さない。位置情報を CLI と Web の既存経路で表示できる。
- **検証方法:** 既存の Vitest 3.2.4 と Playwright を使用。新しい依存は追加しない。期待命令バイトをテストに明記し、CPU とアセンブラが相互に誤りを隠すことを避ける。
- **制限と見直し条件:** 配置式の前方参照を必要とする具体的なソース、別形式の出力、バンク配置の要求が出た場合は再検討する。今回は全 Z80 構文の厳密な互換性、既存 Web の RUN エラー復帰、重い Web テストの安定化まで完了したとは扱わない。

## ORG 重複についてのユーザー判断と利用側への影響

初回の利用側回帰で、z80perl の `npm test` は M2 のビルド時に停止した。

```text
file: runtime/m2.asm
line: 807
column: 5
message: Overlapping output at address 0000
```

M2 は M1 の reset vector を INCLUDE した後、末尾の `ORG 0` / `JP m2_boot` で上書きしている。
M3〜M6 にも同じ構成があることをソースで確認した。M2 で停止したため、今回 M3〜M7 の全試験を実行できたという意味ではない。

重複を警告にして従来の上書きを維持する案と、エラーにする案を提示したところ、ユーザーは
**「ORG の重複もエラーにする（z80perl 側の対応は別途必要）」** を明示的に選択した。
したがって重複拒否を維持し、z80perl のソース変更をこの ASM PR に混ぜない。
利用側を対応させる際は、reset vector を一度だけ定義する構成にし、M1〜M7 と Web console を再検証する必要がある。
この記録は z80perl の追加実装再開の承認ではない。

## 実行した検証

環境: macOS arm64、Node.js 25.5.0、npm 11.8.0。
以下は z80perl の Git ルートから実行できるコマンド。

| 検証 | 結果 |
|---|---|
| `npm --prefix z80emuweb test -w @z80emu/assembler-z80` | 135件成功（既存6件と追加129件）。CLI の入力エラー5件を含む |
| `npm --prefix z80emuweb run build` | 全 workspace 成功 |
| `npm --prefix z80emuweb run typecheck` | 全 workspace 成功 |
| `Z80EMU_SKIP_HEAVY_WEB_TESTS=1 npm --prefix z80emuweb test` | 781件成功。ASM 135件も含む |
| `npm --prefix z80emuweb run test:compat` | 70件成功。workspace の101件と重複する |
| `npm --prefix z80emuweb run test:e2e -w @z80emu/web -- assembler-validation.spec.ts` | Chromium で5件成功。入力エラー表示→修正→再アセンブルを確認 |
| z80perl の `npm test` | 依存273件、M1 19件成功後、M2 の上記重複配置で失敗 |

修正前は最初に追加した110件のうち69件が失敗し、既存6件と合わせて47件が成功した。
その後、巨大な DS、ENTRY/addressRange の境界、CLI とブラウザでの診断確認も追加した。
ログは `build/asm-pr/` に保存した作業用ファイルで、Git 公開対象には含めない。
重い Web テストは既存 CI と同じ指定で除外し、既存 E2E 全体を再実行したとは扱わない。

## PR 作成時点のコミットと状態

- z80emuweb の修正コミット: `e44d6c4473d64a7e6dfdfe0a3b4cad91e8b0ba4d`
- [PR #31](https://github.com/yappo/z80emuweb/pull/31) を作成し、レビュー待ち。マージは行っていない。
- [PR 用 CI](https://github.com/yappo/z80emuweb/actions/runs/36135614830) と
  [push 用 CI](https://github.com/yappo/z80emuweb/actions/runs/36135609265) は両方成功。
- PR の対象コミット・6ファイル・本文を公開後にも照合し、z80perl 固有の記述がないことを確認した。
- この記録は z80perl 側のローカルファイルとして保存。z80perl 自体のコミット・push・submodule の記録更新は行っていない。
