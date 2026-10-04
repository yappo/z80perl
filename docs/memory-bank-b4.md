# B4: 管理IDを使うPerl処理系の実行契約

2026-09-30、ABI23のB4実装と受け入れを完了した。[進捗と失敗の記録](development/bank-b4.md)、[最終保存成果](development/results/bank-b4/README.md)、[基盤全体の計画](memory-bank-plan.md)を参照する。標準CLI/Webの切替はB6で行う。

## 機械と起動

CPUに見える64 KiBを4 KiBの16窓に分ける。搭載する初期構成はRAM256ページ（1 MiB）とROM64ページ（256 KiB）。物理ページの選択は16ビット、ポート80〜9FへZ80がlow/highを順次書く。装置にallocator・OP・SV・原子的切替はない。

| CPU領域 | 現在の用途 |
|---|---|
| 0000〜1FFF | 常駐reset、bank gate、搭載量descriptor |
| 2000〜3FFF | 選択中の管理コード組 |
| 4000〜4FFF | Bison表 |
| 5000〜5FFF | allocator・directory |
| 6000〜7FFF | byte bufferの二つの読取り窓 |
| 8000〜8FFF | byte bufferの書込み窓 |
| 9000〜9FFF | OPの短いview |
| A000〜AFFF | SVの短いview |
| B000〜BFFF | その他recordの短いview |
| C000〜CFFF | 選択中のcompilerまたは実行context |
| D000〜DFFF | vectorの短いview |
| E000〜E7FF | resident rootとhelper scratch。E000の識別値5038、E002のABI23、E006のphase |
| E800〜EFFF | 現時点の予約余裕。試験driverが結果を保存する場合もある |
| F000〜F01F | bank gateの状態 |
| F800〜FFFE | CPU stack |

RAM0〜15は各窓を戻した時の固定ページとして予約する。RAM16は割当てbitmap、17以降がallocatorの対象。ソフトウェアが受け付けるRAMページ数は17〜32768だが、最小数でPerlの解析が成功するという意味ではない。B4の標準測定は256ページである。ROMの実配置はimage manifestに含め、各コード組8 KiB以下、表は3ページの11,976 B。32ビットのIDとCPUの16ビットアドレスは別の値である。

最新版`0ad94e9c`の配置は、常駐271 B、14組の機械語61,078 B、解析表11,976 Bで、使用する内容は合計73,325 B。ページの端と組の余白を含む33ページは135,168 Bを占める。最大のコード組は7,801/8,192 Bであり、この組へ追加できる量とROM全体の空きは別である。全64 ROMページのうち31ページは未配置。現在の内容が1つのCPUアドレス空間へ同時に見えるという意味ではない。配置変更後はmanifestから再計測する。

起動時にZ80がnamespaceを初期化する。入力ポートE0は1 byteの消費、E1は残りがあるかの0/1を返す。ソフトウェアの入力recordは、名前長u32、ソース長u32、名前byte列、ソースbyte列の順。Z80がbufferを確保して原本を転送し、unitとcompilerを作る。受理後はcompilerを解放し、実行contextを作ってrunopsを呼ぶ。ホストはこの原本byte列とROM imageを供給し、Perlの解析・評価をしない。

phaseは1が解析開始、2が解析受理、3が実行開始、4が正常終了。異常時はエラーになった段階と所有者を残す。F0はstdout、F1はstderr、F2は終了code、F3/F8/F9/F4はu32のOP観測ID、F5はphase。行番号とbyte位置もu32。内部status番号は旧ABI21とは異なり、比較試験は番号対応と出力・意味の比較を分ける。warn/dieとその他の診断の本文・名前・行番号はZ80で出力する。

## 保存形式と所有者

u32はlittle endian。ID 0は所有するrecordがないことを表す。公開済みIDは再利用せず、32ビットの枯渇は明示エラーになる。CPU viewは次の該当窓の切替までの借用であり、呼出しを越えて保持するIDとは異なる。

| 対象 | record幅 | 主な内容・所有者 |
|---|---:|---|
| SV | 32 B | tag、flags、参照数、payload、範囲、解放queue用欄。AV/HV/CV/pad等もSVとして参照数を持つ |
| buffer | 32 B | 参照数、長さ、容量、物理directory。短いpayloadはsmall allocatorを使う |
| vector | 32 B | 要素数、容量、buffer ID、要素幅。bufferを一つ所有し、格納した言語値の所有は呼出し側が管理する |
| unit | 64 B | OP/位置/定数/binding/関数の保持、source/name buffer、entry/root |
| OP | 32 B | kind、flags、next、child、sibling、operand、位置、aux、unitの所有slot |
| 位置 | 16 B | unit、行、byte位置、byte列 |
| binding | 32 B | 永続名、scope、function、flags、所属unit、所有slot、compilerの可視性 |
| function | 64 B | unit、永続名、親関数、entry/root、捕捉binding、prototype/定数属性、位置 |
| compiler | 32 B＋状態1ページ | unit/sourceの保持、parserとscope vector、字句・意味処理・定数解析の状態 |
| execution | 32 B＋状態1ページ | unit、値AV、pad、global、scope/MARK、call/loopの状態 |
| parser frame | 32 B | Bison stateと7個のu32意味値 |
| call/loop frame | 各64 B | 復帰先、保存したpad/CV/引数/値、loop/list演算の状態 |

SVの参照数とbuffer/unitの参照数はu32であり、加算のoverflowと不正な減算を拒否する。言語のIVは従来どおり符号付き16ビット、演算ごとに折り返し、除算はゼロ方向へ丸める。内部の長さ・添字・位置を言語IVの折返しで処理しない。

- AVはSV ID列、HVはkey buffer/value SVの組を所有する。RVは参照先SVを所有する。要素別名はcontainerを保持し、書くまで未存在要素を作らない。
- CVはunitと捕捉したSVを所有する。unitのfunction情報は実行中のCVを所有しない。padはbinding IDと所有SVを対応させる。
- substr別名はtargetと読取りcacheを所有する。入れ子の読書きは管理vectorを使い、CPU CALLの深さを増やさない。
- call/loop/list演算の保存値は管理frameへ移す。Perlの再帰がCPUのCALLを積み続ける方式にはしない。
- 最後の所有者を解放すると、SVの連鎖は作業queueで反復解放する。循環参照のGCは追加しない。

## 初期量・増設・上限

vectorは空で作り、最初の増設で16要素を確保し、その後は倍増する。幅は1/2/4/8/16/32/64 B。要素数×幅がu32を越える前に失敗する。新旧bufferを同時保持してコピーし、成功後に公開するため、増設途中のピークを必要とする。失敗時には元の値と長さを保持する。最大要素数は幅と搭載RAMにも制約され、「u32だから43億要素使える」とは主張しない。

OP/位置/binding/function/定数、pad、引数、call/loop/parser等を旧固定CPU配列へ保存しない。各namespaceのdirectoryも物理RAMへ置く。名前探索とHV探索は現段階では線形である。scopeとframeの列も管理vectorである。CPU stackには一時的なZ80 helper呼出しが残り、bank gateは深さ96とF800境界を検査する。このCPU側の上限と、言語のcall frame数は分ける。

定数畳み込みは通常のOP handlerを専用contextで評価する。解析中のtoken・意味値が借りるrecordはunitが保持し、受理時にprogram/関数のグラフに不要なOPと定数を外す。位置recordと解放済みvector slotはunitの寿命まで残る。中間領域の容量ピークは旧版より増える。この回収は実行中のSVの循環GCではない。

## 検証と速度

部品の大容量試験と、実ソースの言語比較を分けて残す。`tools/shared/bank-inspect.mjs`は物理directoryを読み、OP境界で所有者を数える。観測による窓の切替と入力の消費は行わない。

移行比較はstdout/stderr、旧番号から対応付けた内部status、正常/異常の終了、machine faultを照合する。固定Perlとの比較はstdout/stderrと成功/失敗の区分を照合し、Z80の内部status番号とPerlプロセスの終了番号の数値同一性を求めるものではない。両者の生の番号は保存する。参照アドレスの同一性で比較する2原本と、旧実装の誤りを固定Perlへ修正した原本は別の件数にする。

現時点の短い二変数加算では総T-stateが旧593,899から新15,328,678へ増えた。新方式の入力読取り・確保も含むため、この値だけをrunopsの倍率とはしない。新phaseごとの測定は解析開始1,218,377、受理12,526,034、実行開始13,159,855、正常終了15,328,490 T-state。最大CPU stack98 B、動的RAMのピーク18ページ（73,728 B）で、固定予約17ページはこの動的量へ含めない。`tools/bank/measure-runtime.mjs`が区間と内訳を保存する。他の代表入力と全回帰は継続検証中であり、この文書だけでB4完了とは扱わない。

その後、ID読取りで使わない変更用の経路保存を省き、同じ加算は総11,198,258 T-state、実行区間1,442,959 T-stateへ減った。動的RAMピークは18ページのまま。この改善もZ80の命令列によるもので、ホストのID変換を追加しない。前後の実装・実測は[性能実験](development/planning/bank-b4-performance/README.md)に保存した。

設計理由はD092〜D117、具体的な成功・失敗と残作業は[B4実施記録](development/bank-b4.md)を参照する。

### 完了条件と検証入口の対応

以下は試験の責務の対応表である。成功した版と件数は開発記録へ分けて保存し、試験ファイルがあることを実行済みの証拠にはしない。

| B4の条件 | 検証入口と確認する内容 |
|---|---|
| 全言語の移行 | `tools/bank/compare-corpus.mjs` / `report-corpus.mjs`。旧保存入力の原本とhash、stdout/stderr、終了、固定Perlを照合する |
| OPごとの所有者 | `tests/bank-runtime/source-ownership.test.mjs` / `folding-ownership.test.mjs`。実ソースの通常実行と定数実行の境界で、保持辺の数とrefcountを別々に読む |
| 複数ページと大きい内部ID | `tests/bank-b4/unit.test.mjs` / `vector.test.mjs` / `string.test.mjs`。OP本体64 KiB超、u32 ID、ページをまたぐ値・転送を扱う |
| 引数・closure・再帰 | `tests/bank-runtime/call-ops.test.mjs`。引数別名、初回捕捉、別unitのCV、管理frameとCPU stackを確認する。ソースからの言語比較は上記コーパスにも含む |
| substrの更新先 | `tests/bank-b4/substr-alias.test.mjs` / `tests/bank-runtime/substr-alias.test.mjs`。入れ子、負の位置、再代入、失敗時の元値と所有者を確認する |
| foreach・list演算 | `tests/bank-runtime/loop-ops.test.mjs` / `list-block-ops.test.mjs` / `sort-ops.test.mjs`。反復変数の復帰、mapのコピー、grep/sortの別名、制御移動を確認する |
| 共有AV/HV/RVと解放 | `tests/bank-b4/array.test.mjs` / `hash.test.mjs` / `code.test.mjs` / `tests/bank-runtime/reference-ops.test.mjs`。外部保持者、非循環の深い解放、途中失敗を確認する |
| 可変性・readonly・16ビット算術 | scalar/value-copy、compilerのfolding、名前の公開順の試験とコーパス。容量増加によって言語IVの幅を変えない |
| 旧容量条件 | `tools/bank/compare-capacity.mjs`。旧容量エラー17原本を別枠にし、新方式の出力と固定Perl、所有者を照合する |
| 速度と容量の代償 | `tools/bank/measure-runtime.mjs`。同一原本の起動・解析・実行のT-state、選択書込み、CPU stack、動的RAMのピークを保存する |

部品や準備済みOPだけの試験にはソース解析が含まれない。逆にコーパスの終了時の出力一致だけでは全所有辺を保証できないため、両方を必要とする。新checkout・標準CLI/Webの全体受け入れはB7の条件である。


### 定義と名前の可視性の補足（D119・D120）

unit+44とfunction+40は定義完了順の借用リンク。function flagsのbit 4は、非インライン呼出し・コード参照が完全な名前付きCVを必要とした記録で、定数再定義の診断へ使う。未完了の定義はprototypeを公開しない。名前付きCVの実行準備にも完了順を用いる。

可視レキシカルは同名globalより優先する。myの文末可視化までに作られたglobalが、その後のレキシカル参照を奪わない。compilerのC448に検索中のglobal候補、C44Cに診断の種類を保存し、これらは現在のコンパイルcontextに属する。

定数SV flagsのbit 4はboolean由来を表し、Perlの共有true/falseと同じ再定義診断を選ぶために使う。管理SVは通常の参照数による回収を続ける。


## B4の受け入れ結果

2026-09-30、全1,706原本の同一イメージ比較を完了した。未解決の移行差0、旧容量制限17入力の固定Perl比較と所有者検査、OP境界15件、代表性能5入力、同じcheckoutの33ページ再構築一致を確認した。版別の全体試験と修正後の集中試験は[保存成果](development/results/bank-b4/README.md)で区別する。固定Perlと相違/参照未完了の194入力を一致へ含めない。速度は旧ABI21の約18.9〜42.1倍の総T-stateを要した。追加単位、標準CLI/Web、新checkout/実ブラウザの基盤全体受け入れはB5〜B7へ続ける。
