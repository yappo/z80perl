# 総点検後の修正結果

2026-09-29。対象は承認された[修正計画R0〜R9](repair-plan.md)。作業ブランチは `codex/review-corrections`、基点はmain `42d1a4e2388e597cdc80a775de05bdde3d754eea`。

## 先に読む要約

**R0〜R9の実装修正、文書改善、発表用の題材・証拠の追記を完了した。成果のユーザー確認待ちで、push・PR公開はまだ行っていない。** 実行形式はABI21。M22を開始したという意味ではない。

- **リストと寿命:** 65要素で止まっていた平坦なlistを128要素でも実行できるようにし、深い非循環参照の解放をCPU再帰から反復処理へ変更した。AV/RVの150段でもCPUスタック最大40 Bで解放できる。
- **Perlの意味:** 動的真偽値と定数subのreadonly・コピー、substrの引数/参照から元文字列を更新する動作、quote-like名の誤解釈、prototype警告を修正した。
- **解析と実行環境:** 畳み込み途中のOP・SV・PVを再利用し、129項で失敗した加算を200項でも処理できる。WebではT-state上限を設定できる。現在のCLI/Webの観測経路と成果保存を整理した。
- **検証:** 全 **2108試験成功、固定Perl 5.44.0との1417比較一致**。新しいcheckoutから再構築して同じ2108件に成功し、34成果物のhashが一致した。実ブラウザでも確認した。
- **残る課題:** コードの空きは各領域15〜54 Bで少ない。同じsort入力は約5.06%遅くなった。追加解析・モジュール読込の成立条件は後続計画へ明記した。C::A::L原本はまだZ80で動かない。

過去の保存結果は変更していない。今回の結果は[専用ディレクトリ](../../development/results/review-corrections-2026-09-29/manifest.json)へ新規保存した。現在の仕様を読む入口は[こちら](../../current-status.md)。

## 1. 再現した問題と修正後の動作

| 対象 | 修正前 | 修正後 | 実装と証拠 |
|---|---|---|---|
| 平坦なカンマ列 | 65要素でMARK不足 | 同じ列へ追記し、64/65/128要素・40組HVが成功。文脈・副作用・別名を保持 | `array-actions.inc`、arrays/hashes/review-corrections試験、D073 |
| 非循環参照の解放 | AV/RV100段でCPUスタック保護停止 | 解放待ちリストを反復処理。150段まで正常解放、最終SV/heapは0 | `sv-ownership.inc`、references/closures試験、D073 |
| 動的真偽値 | 引数等からreadonlyの値を書き換えられた | 比較/defined/not/exists/wantarrayの属性を保持し、代入・増減・置換を拒否 | 値生成・コピーhelper、review-corrections試験、D074 |
| 定数subの真偽値 | 許される引数の可変コピーも拒否した | 直接の真偽値と、定数CVが返してコピーされる値を区別 | constant-subroutines、引数/loop処理、D074 |
| substrの更新先 | 引数を更新しても元文字列へ届かない | target SVと範囲を保持し、直接代入・引数・foreach・参照から更新 | substr-alias一式、70試験、D075 |
| quote-like名 | m/s/tr/y/qrを通常subとして実行できた | 演算子の位置では未対応として解析停止。有効な名前文脈は保持 | keyword-scan等、D077 |
| prototype警告 | 再定義時の警告不足 | 空prototypeの有無に応じ、定数警告より先に正しい行番号で出力 | constant-selection等、D077 |
| 中間定数 | 129項加算で静的SV枠不足 | 不要になったOP/SV/PVを解析途中から再利用。200項で成功 | compile-collection、D076 |
| Webの実行時間上限 | UIから2千万T-stateを変えられない | 利用者の設定をworker→実行sessionへ渡し、timeoutとPerlの終了を区別 | Web/session、D078 |
| 現行経路・結果保存 | 旧ABIの継承と固定保存先の上書き | 現行input/inspectを共用。新規保存先のみ許可、完了manifestは最後に生成 | current-input/current-inspect/evidence、D078 |

各ファイルは `runtime/shared/` または `tools/shared/`、試験は `tests/m20/` にある。実装判断・代案・一次資料・制約は[D072〜D078](../../design-decisions.md#d072-命令と解析表を縮め既存データ容量を維持する)、作業順と途中の検証は[開発記録](../../development/review-corrections.md)。

### substrの確認例

```perl
my $s = "abc";
sub change { $_[0] = "X"; }
change(substr($s, 0, 1));
my $r = \substr($s, 1, 1);
$$r = "YZ";
print $s;                     # XYZc
```

元SV、範囲、最後に読んだ値をそれぞれ所有し、単なる値コピーは元SVへ書き戻さない。負の範囲、元変数の変更、繰り返し更新、入れ子、スコープを越える参照も検証した。一般のmagicやUTF-8を実装したという意味ではない。[契約](../../review-corrections.md)。

## 2. 総点検のF番号ごとの扱い

| 指摘 | 結果 | 残る制約・追跡先 |
|---|---|---|
| F01 動的真偽値のreadonly | 修正・比較済み | 全Perl演算子の実装を意味しない |
| F02 定数subの属性 | 修正・比較済み | 一般prototypeやuse constantは未実装 |
| F03 再定義警告 | 修正・比較済み | 現行の通常/空prototypeの範囲 |
| F04a 未対応字句の誤解釈 | 修正・有効/無効文脈を確認 | 正規表現は明示拒否 |
| F04b substrの更新 | ユーザー選択に従い実装・検証 | 直接の定数を代入先にする診断文はPerlと完全一致させていない |
| F05 中間定数の枠消費 | 再利用を実装・200項で検証 | 保守的markにより余分な値が残る可能性と、走査時間はある |
| F06 不要なMARK入れ子 | 修正・128要素等で検証 | 本物の構文の入れ子には有限の容量がある |
| F07 コード配置 | 今回の修正を全て収め、範囲・重複検査成功 | 容量リスク自体は残る。下記実測を参照 |
| F08 追加解析・モジュールの前提 | 将来の成立条件として計画へ反映 | 未実装。M23/M26で永続名前、解析と実行の共存、unit所有権、失敗後の復帰を確認 |
| F09 深い非循環解放 | CPU再帰を除去・150段等で検証 | 循環GCではなく、実体数やヒープ容量は有限 |
| F10 Web上限・性能 | 上限設定・停止・観測を修正 | sort/HV/heapの算法は維持。時間の代償を下記に記載 |
| F11 文書の現在/履歴の混同 | 現行入口・契約・D番号索引を追加 | 過去記録の当時の数値・判断は保存 |
| F12 分野別検証の不足 | 通常回帰、追加比較、所有者検査、8分野の再確認を実施 | 網羅証明・実機/別CPU検証ではない |
| F13 保存と現行経路の混在 | コード側と文書索引を整理 | 歴史的ファイル名は残るが、現在の起動経路に旧ABI選択を置かない |

F08を修正完了と呼んだり、F07の容量上の懸念を消えたと扱ったりしない。メモリバンクの必要性の検討は、指定されたPR後の順序で行う。

## 3. 検証結果と件数の内訳

### 自動試験

| 対象 | 成功 / 実行 |
|---|---:|
| CPU・アセンブラ | 397 / 397 |
| 現行処理系・ホスト接続 | 1701 / 1701 |
| 統合受け入れ | 10 / 10 |
| **合計** | **2108 / 2108** |

skip・todo・cancel・failureは0。[summary](../../development/results/review-corrections-2026-09-29/summary.json)、[処理系TAP](../../development/results/review-corrections-2026-09-29/tests.tap)、[統合TAP](../../development/results/review-corrections-2026-09-29/integration.tap)。

修正前1913件との差は195件。修正の横断試験115、substr70、保存helper1、session9を追加した。既存配列試験に128要素を1件追加し、対応済みに変わったsubstr直接代入の「未対応として拒否」試験を1件外したので、その2件は相殺する。旧来の深い解放やMARKの容量エラー期待は、正常完了と所有数の期待へ変更した。旧版を再試験して数を増やしていない。

### 固定Perlとの比較

現行回帰1403、統合7、CPAN部品7の計**1417**比較。固定5.44.0、pragmaなし。stdout/stderr/正常異常を基本とし、試験が指定する未対応診断・実装固有エラーの条件は個別のまま扱う。数値幅・暗黙変換の意図した差を通常Perlとの一致と数えない。

`referenceKnownDifferences: 0`はこの回帰集合の既知差台帳の値であり、全Perl互換の主張ではない。たとえば直接定数をsubstrの代入先にするケースは、両者の解析時拒否を確認し、診断文の完全一致は要求していない。原本のCPAN試験6件は固定Perl側の実行であり、Z80の原本実行数ではない。

substrの反復参照で固定PerlがSIGABRTとなる1入力は比較から除外し、Z80専用の所有者・最終解放試験とした。入力と限界は[開発記録](../../development/review-corrections.md)に明記した。

### 定数以外も含めた8分野の再確認

追加点検で使った同じ64入力を修正後にも実行した。名前/寿命8、式/評価順8、呼出/別名8、AV/HV8、参照/所有権8、制御/list8、文字列8、字句/診断8。[入力](broad-inputs.json)、[修正後の生結果](../../development/results/review-corrections-2026-09-29/broad-results.json)。

厳密な出力・診断・終了一致は57/64。残る7件のうち3件は明記済みの未対応（三項代入先・追加引用区切り・配列展開）、1件は固定Perlのpanic、3件はs/tr/qrの未対応診断である。この3件は修正前の「別の意味でsubとして正常実行」から「解析時に拒否」へ変わった。Perlの正規表現やその診断まで実装して一致数を増やす修正ではない。1417件へこの57件を重複加算しない。

### 所有権・実ブラウザ・再現

- listの6入力、substrの10入力と反復入れ子参照はOP境界ごとに所有者を数えた。既存のAV/HV/RV/CODE・引数・ループの検査も継続し、substrの元SV/キャッシュ/descriptorを検査器へ加えた。
- ブラウザで解析のみ、OPステップ、実行、stdout/stderr、更新先の表示、readonlyエラー、上限の変更、不正な0、pause/stopを操作した。[操作記録](../../development/results/review-corrections-2026-09-29/browser-check.json)。画面は視認したが、スクリーンショットファイルは保存していない。
- 新しいローカルcheckoutでnode_modules、固定Perl、Bison表、Z80機械語、Web、受け入れ結果を再構築した。**2108件成功、34決定的成果物がhash一致**。[再現結果](../../development/results/review-corrections-2026-09-29/reproduction.json)。
- 新checkoutは同じmacOS arm64と既存のツール版を使う。npmキャッシュ、hash検証済みPerl原本archiveとC::A::L原本を再利用した。別OS・別CPU・実機・ネットワークからの新規取得の検証ではない。

## 4. 容量と実行時間

### 最終コード配置

| 領域 | 使用 / 予約 | 空き |
|---|---:|---:|
| 常駐runtime | 7921 / 7936 B | 15 B |
| frontend | 8166 / 8192 B | 26 B |
| compile extension | 4064 / 4096 B | 32 B |
| loop code | 4049 / 4096 B | 47 B |
| extension | 1994 / 2048 B | 54 B |
| table region | 6119 / 6144 B | 25 B |

合計の空き199 Bは分散していて連続領域ではない。JP→JRの短縮と解析表の可逆圧縮で修正を収めた。文法は407状態・競合0、表5246 B、actionポインタ408 B。parser readerは全要素をZ80で復元して照合した。

ソース4096 B・実行時heap4096 B・静的SV256・動的SV512・OP512の予約容量を縮めていない。[build report](../../development/results/review-corrections-2026-09-29/build-report.json)、[memory map](../../development/results/review-corrections-2026-09-29/memory-map.json)。

### 解放と中間値の実測

| 入力 | 修正前 | 修正後 |
|---|---|---|
| AV/RV50段の作成と解放 | CPU最大1822 B、正常終了 | CPU最大40 B、SV/heap最終0 |
| 同100段 | CPU最大1928 Bで保護停止 | CPU最大40 B、SV/heap最終0 |
| 同150段 | 既存試験では保護停止を期待 | CPU最大40 B、SV/heap最終0 |
| CODE40/100/150段 | 深い場合は保護停止 | 各CPU最大70 B、heap/CODE最終0 |
| 混合AV/HV/RV/CODE10/25/50段 | 今回の追加試験 | 各CPU最大58 B、SV/heap/CODE最終0 |
| 200項の定数加算 | 129項で静的SV不足 | 最大SV枠6・OP枠4、出力200 |
| 定数CVを保持しながら200個の文字列連結 | 中間PVの放置が容量を消費 | 定数PV最大806 B・最終404 B、保持したCVも正常 |

深さによるCPUスタック増加を除いたが、無限のデータを保持できるわけではない。再帰subや入れ子substrには引き続きCPUスタックを使う。

### 同じ入力での時間比較

修正前の入力をそのまま使い、traceLimit=0で再測定した。[入力・前後・位相別の測定](../../development/results/review-corrections-2026-09-29/resource-comparison.json)、[実行スクリプト](../../development/review-corrections/final-probes.mjs)。

| 入力 | 修正前 | 修正後 |
|---|---:|---:|
| AV/RV50段の作成から全解放まで | 4,502,571 T | 4,898,382 T |
| 64要素の逆順sortをjoinして表示 | 81,481,406 T | 85,602,745 T |

sortは約5.06%増。修正後は実行準備完了まで966,843 T、その後終了まで84,635,902 T。SV最大71、heap最大318 B、CPU最大38 B。全変更を合わせた差であり、個別のJR化・表圧縮・回収処理だけに原因を帰属させる比較ではない。

Web/sessionの設定試験はjoinなしの入力で85,180,326 T、14902 OP通知。トレース保存には上限があり、全通知を保持したわけではない。Z80のT-stateとホスト壁時計時間・描画負荷は区別する。今回の受け入れは時間上限の制御を改善し、sort等の算法の置換は行っていない。

## 5. 文書・履歴・成果保存

- [現在の入口](../../current-status.md)と[ABI21契約](../../review-corrections.md)を追加し、過去段階の「未コミット」「未実装」を今の状態と読まない構成にした。
- [D番号の索引](../../decision-status.md)を追加し、継続・置換・当時の履歴を区別した。D072〜D078には理由・代案・一次資料・実測・代償・見直し条件を残した。
- [Z80活用記録](../../z80-implementation-notes.md)へJR、EXX/EX AF,AF'、LDIR、反復解放、表readerの根拠を追加した。未使用の割り込みを活用済みとは扱わない。
- [後続計画](../../post-m21-implementation-plan.md)へF08を反映した。sourceを指す名前の永続化、解析コード/表と生存値の共存、複数unitの所有権、追加解析失敗時の復帰がM23/M26の前提である。
- [発表計画](../../presentation-plan.md)へ8題材と根拠を追加した。資料の採否・構成はユーザーが決める。
- 過去24 manifestの516 hashが一致し、既存の追跡結果546ファイルは変更していない。[検査記録](../../development/results/review-corrections-2026-09-29/historical-evidence.json)。新規52成果物とmanifestを別のディレクトリへ保存した。

機械語SHA-256は `9fb238830e3763e9c8c8bb94adf2a8572e55d942b406f185432c8790cd03de92`。実行入力fingerprintは `ee31bf729a579cb5c1035e3abb8e8d92e24c76c9dd8c4bf8e3d24ac7f7523be4`。保存時点で未コミットのコードもファイルごとのhashに含むため、基点commitだけを実行内容の同定に使わない。

最終の差分検査でASM3ファイルの末尾の余分な空行だけを削除した。再アセンブルし、機械語・listing・symbolsを含む34決定的成果物が検証済みのhashと一致することを確認した。全試験を空行削除後にもう一度実行したという記録にはしない。差分がこの3件だけである検査と最終fingerprint `c9103bb013c9c2cdafa4b16fc7397966f96a209fc1cf79660e6c50b1fa5ed447` は[最終ソース照合](../../development/review-corrections/final-source-check.json)に保存した。

## 6. 残す判断と次の手順

今回確認した修正は、Perlの値・所有者・文脈をZ80上で扱う既存方式へ接続できた。一方、全Perlの互換性、容量不足の解消、追加解析がそのまま成立することを証明したわけではない。

優先して追跡するのは、少ないコード余裕、保守的な静的回収の時間/取り残し、入れ子処理のCPU容量、モジュール読込時の永続名前と領域の共存である。循環GC・一般magic・正規表現・package/our/local・require/use・strict/warningsは今回追加していない。C::A::L 0.08原本は6801 Bで現行入力領域より大きく、容量以外にも未対応機能がある。

この成果をユーザーへ提示し、**承認後にpush・PR公開**を行う。その後、特段のフィードバックがなければメモリバンクの必要性を検討し、必要な場合に実装計画を提示する。M22やバンク実装を自動開始しない。
