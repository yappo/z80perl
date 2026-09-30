# B4：Perlの値・OP・保持者の移行（完了）

所要時間の事後分析は[メモリ基盤の開発に時間がかかった理由](memory-bank-work-duration.md)。段階ごとの経過時間、重い検証、手戻り、中断を区別している。

2026-09-30開始。B3は`f269b26`へ通常コミットし、PR #2へpushした。ここでは[B4計画](../memory-bank-plan.md#b4perlの値とopを新しい保存方式へ移す)に従い、実際のPerl処理系を移す。メモリ部品が動いたことだけでこの段階を完了とはしない。

## 最終結果（2026-09-30）

Z80の管理値・全94 OP入口・148種類の意味処理・lexer/parser・定数評価を接続した。新しい常駐入口は旧処理系を含まないABI23で、33 ROMページ。標準CLI/WebはB6の切替までABI21のままである。[実行契約](../memory-bank-b4.md)と[判断理由D092以降](../design-decisions.md)を参照する。

| 検証 | 現在の結果 | 対象 |
|---|---|---|
| 検索改善前の全体 | 1,537件成功 | DBCイメージ |
| 検索改善後の全体 | 1,543件成功 | BDFイメージ。後の名前/診断修正前 |
| 分割ROMの部品 | 233件成功 | 825イメージ |
| 旧容量制限の17入力 | 固定Perlと17件一致、所有者検査成功 | 最新版0ad。以前のDBC結果も保存 |
| 名前解決・公開順・診断 | 46件成功、うち42件は固定Perl比較 | 最新版0ad |
| 最新版の全言語比較 | 1,706原本を完了、未解決の移行差0 | 0ad。同じイメージ・原本hashを照合 |
| 最新版の性能比較 | 代表5入力を測定済み | 0ad。同じ原本の出力も一致 |
| 最新版の関数・定数評価 | 185件成功 | 0ad |
| 最新版のOP境界の所有者検査 | 15件成功 | 0ad。実ソースの通常実行と定数評価 |
| 最新版の構築再現 | 別出力先の全33ページとimageが一致 | 同じcheckout。新checkoutはB7 |

イメージの完全なSHA-256と失敗・再検証の経緯は下に保存する。途中結果は最終成功へ合算しない。検索改善後でも64要素sortは旧ABI21の約42.1倍のT-stateが必要だった。容量と意味の正しさに加え、速度の代償も受け入れ記録へ残す。

[最終保存成果](results/bank-b4/README.md)に全原本・生観測・イメージ・版別の試験ログ・再構築のhashを固定した。移行前との出力と終了の一致1,703件、参照表示の同一性による比較2件、D119による旧誤りの修正1件。固定Perlとの出力・正常/異常の一致は1,510件、参照同一性2件、相違または参照実行未完了194件であり、全Perl互換とは説明しない。旧容量制限17件は別組で固定Perlと一致した。

B4の完了条件を満たしたので通常コミットし、B5〜B7へ自律継続する。標準CLI/Webの切替と新checkout受け入れは計画どおりB6/B7。以下は実装開始時からの履歴であり、各節の「現在」「未接続」はその時点を指す。

## 開始時の接続順序

1. **部品検証済み:** OP・SV・フレーム等に使う汎用レコード管理。32ビットIDで確保・解放し、指定したデータ窓へ一時的に実体を表示する。
2. **作業中:** SVの属性・32ビット参照数・PV/AV/HV/RV/CODE/各別名の保持者を接続する。短いPVにB3の専用ページバッファを無条件に作らず、小レコードによる保存と長いbyte列を分ける。
3. OP・定数・binding、値/MARK/scope/call/loop/saved-pad等の状態を移す。番号の固定範囲による種別判定を属性へ置き換える。16ビットの言語IVと管理用のID/長さを区別する。
4. parserの意味値・コンパイラactions・定数評価を新しいOP/値へ接続する。ソース読取りそのもののページ化と複数単位の解析はB5へ渡す。
5. 実言語の試験・固定Perl比較とOP境界の所有者検査を更新し、全範囲を検証する。容量由来の期待値と、言語の意味の期待値を分けて扱う。

現時点の`runtime/bank/record.inc`は部品であり、現行の`resolve_sv`/`resolve_op`へはまだ接続していない。標準のPerl実行経路は変更していない。

## 移行で取り除く現行の前提

| 現在のコードで確認した前提 | 移行で必要な処理 |
|---|---|
| SVの1〜256が定数、257〜768が動的枠 | 定数/readonly/所有者を属性で持ち、IDの数値範囲と切り離す |
| `resolve_op`がID×16、`resolve_sv_raw`がID×8でアドレスを作る | 32ビットID表を引き、使うデータ窓に写す |
| 値・引数・AV等の要素が16ビットID | 所有する参照は32ビットとして読み書き・転送する |
| `IX`のOPや保存済みSV pointerが常に同じ実体を指す | 窓を書き換える呼出しを越えて一時pointerを使わず、必要なIDから解決し直す |
| parser/call/loop等がbase/endの範囲内だけで増える | 管理するレコード列またはページ列で伸ばし、容量と失敗を記録する |
| 解析と実行で管理欄やRAM領域を重ねる | 単位・コンパイル文脈・実行文脈ごとの保持者を明確にし、B5の中断・追加解析へ接続する |

これらは`runtime/shared/scalar-runtime.inc`、`sv-ownership.inc`、`array-runtime.inc`、`runtime/m3-compiler.inc`、`runtime/m20-abi.inc`を読んで確認した。B0の全参照一覧も併用する。旧ABIの動作を残すための恒久的な変換層を追加する方針ではない。

## 作成中のレコード管理

名前空間の12 Bにレコード幅と予約欄を加え、16 Bを常駐させる。実レコードとID表はページ内へ置く。`record_new`は小レコードを確保・ゼロ初期化してIDを公開し、ID表の確保に失敗した場合は実レコードも回収する。`record_delete`は指し先の子を自動解放しない。SV/OP等の所有者処理が先に子を解放する。

`record_view`は窓5〜13の指定を受けて一時アドレスを返す。窓0〜3の実行コードとE/Fの常駐領域をこの入口で切り替えない。これはソフトウェアAPIの範囲検査であり、装置に保護を追加するものではない。窓の変更・所有者の解放後は返却pointerを使わない。名前空間のIX自体は常駐領域を指す契約とする。

部品試験は`tests/bank-b4/record.test.mjs`。幅1/16/24/32/64/1024、容量不足時の回収、上位wordを含むID、窓5を含む復帰、他の表示窓の保持を実Z80で確認する。B4全体の受入れ結果ではない。

## 検証の記録

最初の汎用レコード部品10件が成功した。以後の接続変更後に再実行し、最終結果と測定はB4完了時に別の保存先へ残す。SV・OP・parser・言語回帰の新方式への移行はまだ未検証。

### 短いPVへ向けた保存先（作業中）

B3の測定ではバッファごとに4段のページ索引を持つため、小さい値を多数作る際の費用が大きかった。B4では長さ1〜1024 Bのpayloadをsmall allocatorの枠へ置く経路を追加した。descriptorのflags bit 0が立つ場合、root欄は索引ではなくpayloadの物理位置を表す。所有する丸ごとのデータページがないためpage countは0。長いbufferと公開ID/参照数/copyの入口は共通である。

64 Bのバッファ300本を同時に保持し、個別の内容をZ80で読み戻して全解放した。使用量は10ページ（descriptor 3、payload 5、ID表2）。丸ごとの空きページが0でも、すでに確保したclassの空き枠を使って新しい短いbufferを作れる。幅の境界1〜1025 Bを含め、現時点のB4部品34件が成功した。

これはB3の保存成果を書き換えずに行うB4の変更である。`kernel.version`を2にし、短い形式に対応する観測用読出しを更新した。実PerlのPVへはまだ接続していない。B3のバッファ試験はこの変更に合わせて再検証する。

### 値の所有権部品（作業中）

`runtime/bank/value.inc`に新しいSVの確保・表示・保持・解放と、IV/PV/RVの構築を追加した。既存PerlのOP handlerはまだこの入口を呼んでいない。

B0案のSV 24 Bに、解放待ちの32ビットリンクと予約欄を加えて論理32 Bとした。small allocatorで24 Bも32 Bクラスを使うため、物理的なclassは増えない。参照数が0になった値の解放は、CPU再帰ではなくSV内の待ちリンクを処理するループで進める。子の解放は待ちリストへ追加し、外側の処理が取り出す。

13件の部品試験で、65,537 BのPVの保持と回収、1000段のRVの全回収、共有された参照先の保持、ID上位word、参照数のcarry/borrow/上限、構築失敗後の元の所有者を確認した。これは新保存方式の所有権部品の試験であり、AV/HV/CODE/引数別名/substrの移行、言語の実行・定数畳み込みの接続は続けて行う。

### 現時点の統合部品検証

`npm run test:bank`でB1/B2/B3の現行試験とB4部品を合わせて197件が成功した（`/tmp/bank-b4-progress-tests.log`）。新しいカーネルにrecord/valueの入口を組み込み、従来のPerlの代表入力も引き続き動く。これはまだPerlの各OPが新しいSVを使って実行した検証ではない。B4完了時の証拠は、全接続後に改めて保存する。

### 可変長の表・配列・ハッシュ

`vector.inc`は、幅1/2/4/8/16/32/64 Bのレコード列を32ビットの添字で管理する。初回の拡張は16要素、以後は2倍にし、要素数×幅の桁あふれを検査する。新しいbufferの確保・ゼロ初期化・元の要素の転送が済んでからdescriptorを更新する。容量不足の場合は新しい確保だけを回収する。縮小した部分をゼロにし、同じ容量内で伸ばした時に古い要素を露出しない。

AVは幅4 BのSV ID列を所有し、HVは幅8 Bの「key buffer ID、SV ID」列を所有する。HVのキーは可変SVのアドレスではなく、確定した不変byte列で比較する。探索は現行の線形探索を引き継ぎ、長さの一致を確認してから全byteを比較する。大きなHVの探索時間の改善は、この移行でhash関数を追加したことにはしない。

`av32_set`/`hv32_set`は要素の所有者を入れ替える内部操作であり、Perlの通常代入を直接表す入口ではない。`av32_ensure`/`hv32_ensure`は既存SVの同一性を保ち、必要な時だけ可変undefを作る。通常のscalar代入には`sv32_assign`を使い、参照先として保持されているSVのIDと参照数を変えずにpayloadを更新する。readonlyは更新前に検査する。

部品試験では65,537要素の配列、上位wordを持つ要素ID、256段のAV、128段のHV、共有値の保持・最後の回収、ハッシュの削除による所有者の移譲、容量不足時の元の長さと所有者を確認した。解放時はページ内の連続要素をまとめて読み、子をSVの解放待ちリストへ加える。深い入れ子をCPUの再帰呼出しに置き換えない。

### PVの範囲・連結・置換と遅延した要素の別名

`string.inc`のPV入口は、言語側の文字列化と符号付きsubstr範囲の調整を終えた「buffer ID、開始位置、長さ」を受け取る。sliceは不変bufferの所有者を増やす。連結・置換は新しいbufferへ範囲を転送してから結果を公開する。32ビットの範囲加算を検査し、65,537 Bの元文字列と境界をまたぐ置換、slice同士の処理、範囲外・容量不足での元データ保持を18件で確認した。これだけではPerlのsubstr OPと更新可能なsubstrの移行完了ではない。

`element-alias.inc`はAV/HVと添字・確定済みキーを保持し、読むだけで未存在要素を作らない。書く際に要素を作り、既存要素のSVを更新する。負の添字は現在の32ビット配列長から引いて解決する。要素番号65,536、参照経由の同一性、要素を削除した後の再作成、readonlyの拒否を6件で検証した。CODE、substr別名、引数やforeachのOPへの接続は引き続き未完了。

### ソフトウェアカーネルのROM分割

値管理コードが増えたため、確保・ID・buffer・recordをROM `8012–8013`、vectorとPerlの値操作を`8014–8015`へ配置した。現在はそれぞれ3,538 Bと4,439 B、形式は`kernel.version=3`。入口にはCPUアドレスだけでなく配置ページを記録する。旧Perl側の18ページは移行途中のまま保持しており、image全体は22ページである。

別の組へのCALLは常駐gateを通す。別の組への末尾分岐も「gateで呼ぶ、元の組へ復帰する、RETする」というZ80列にし、同じ組の通常CALLを直接実行できるようにした。窓5の選択・読戻しだけは、裏レジスタに結果を退避している復帰経路から呼ばれるため、同じ短い原本から各組へ配置する。そこへgateを挟んで裏レジスタを破壊しない。理由はD094。

実際のimage・常駐gate・分割したROMを使って、AV/HV/IV/PV/RV・コピー・連結/置換・要素別名の59件を再実行し、成功した（`/tmp/bank-b4-linked.log`）。通常の部品fixtureは独立した連続ROM上の試験なので、この配置試験と区別する。両方を維持し、全接続後の言語試験へ進める。

その後、B4部品の全118件を同じ分割ROMでも再実行して成功した（`BANK_B4_LINKED=1 node --test tests/bank-b4/*.test.mjs`、`/tmp/bank-b4-linked-all.log`）。通常の`npm run test:bank`はB1/B2/B3とB4を合わせて268件成功（`/tmp/bank-b4-current-tests.log`）。118件は同じ部品入力を別配置で検証した数であり、異なる言語入力118件を追加したという意味ではない。

### OP・コンパイル単位・CV・値スタックの所有権部品

`unit.inc`で64 Bのコンパイル単位record、32 BのOP、16 Bのソース位置を追加した。単位が可変長のID列を所有し、OP間の辺は借用する。OPの+28は所有列内のslot番号で、定数畳み込みによる個別解放で別unitのOPを消さないよう、slotに保存されたIDを照合する。unit/locationの一時表示には作業窓Bを使い、今後の解析・実行文脈の窓Cを書き換えない。

リテラルpoolは元のscalarからreadonly snapshotを作り、tokenの所有者とunitの所有者を分ける。未使用の定数を外す入口も追加した。RVをこのpoolへ入れると、CVからunitへの保持と組み合わさって不要な管理上の循環を作り得るため、現行の定数畳み込み対象であるundef/IV/PVだけを受理する。

`code.inc`ではCVをSV subtypeにし、Perlのコード参照をそのCVへのRVとして表す。CVはコンパイル単位と捕捉したSVを保持する。捕捉した値をコピーせず、同じscalarを更新して読み直せる。CVの解放も共通のSV待ちリストへ接続し、256段の捕捉されたコード参照をCPU再帰なしで回収した。CVのENTRYが別unitのOPだった場合は、所有者を増やす前に拒否する。

`value-stack.inc`の値スタックは、私有AVが所有するSV ID列である。borrowed pushは所有者を増やし、owned pushは成功後に呼出し側の所有者を移す。popは所有者を返し、peekは借用する。floor・距離・要素数は32ビットとし、要素位置65,536の上下限と、300個の値の順序・tailの回収を検証した。

OPの大容量試験では2,050個（本体だけで65,600 B）を保持した。1億T-stateでは2,024個までだったため、上限を250,000,000として計測を続けた。確保102,138,895、全解放まで175,471,807 T-state。解放するID列をページ内でまとめて読む変更後は総143,615,716 T-stateで、最大CPUスタックは46 Bだった。これは独立ROMの部品試験の値であり、Perlソースの解析・実行時間ではない。分割ROMでの値は別に測定する。

以上は現在の処理系へ接続するための部品。CVの呼出OP、parser/定数評価、scope/call/loop/contextの実使用と、全言語の回帰は引き続き未完了。選定の理由と単位単位でOPを保持する代償はD095に記録した。

OP/unit/CV/値スタックを加えた時点の通常試験は290件成功（`/tmp/bank-b4-op-components.log`）。この追加部分22件は分割ROMでも成功した（`/tmp/bank-b4-unit-code-stack-linked.log`）。同じ2,050 OP試験の分割ROMでは、確保120,301,465、全解放まで166,251,276 T-state、最大CPUスタック64 Bだった。独立ROMとの差にはgateと生成した分岐命令の費用を含む。ROMは現在24ページ、カーネルは3組（3,538 B、4,778 B、2,051 B）である。

分割ROMの検証を`npm run test:bank:linked`でも実行できるようにした。通常の`npm run test:bank`も、独立ROM側に続いて同じB4部品を分割ROMで検証する。

新しい3組のimageで`npm run test:bank:linked`を実行し、B4全140件の成功を確認した（`/tmp/bank-b4-op-linked-all.log`）。新しいCV解放が既存AV/HV/RVの解放と相互に呼び合う配置も、この再実行に含む。

### この後の実経路への接続順

1. 現行94種のOPについて、新しいOP recordから32ビットの次OPを返すrunopsとhandlerへ移す。値スタックの位置、call/loop/scope等は可変長record列で扱い、固定のCPUアドレスを保存しない。16ビットIV計算のhelperは管理IDの計算と分ける。
2. 字句解析の意味値、32 B parser frame、compiler actions、binding、unitの関数metadataを接続する。B4中のソース取得自体は現行の1ページ入力から移行し、ページをまたぐ取得と追加解析の完全な接続はB5で行う。名前・位置をOPと区別する。
3. readonly・定数畳み込み・unused OP/定数の回収を新しいunitの所有者へ接続する。CODEの保存部品だけでsub呼出しやclosureの言語試験が済んだとは扱わない。substr別名、引数、foreach、再帰、map/grep/sortの既存挙動をすべて検証する。
4. 現行の言語oracleを使い、OP境界の所有者観測を新ABIへ更新する。旧固定容量に固有の試験は、意味の試験と分けて新しい容量・明示上限・失敗入力の証拠へ更新する。
5. 実Perl経路の接続・性能測定・検証・記録を完了してからB4をコミットする。部品だけを終点にせず、移行中の旧固定配置を最終実装として残さない。

### 新しいrunopsとscalar OPへの接続（作業中）

`scalar-access.inc`で、管理SVからの数値読み出し、真偽判定、文字列化、stdout/stderrへの出力を接続した。要素別名を読み取ってから値を解釈し、文字列から数値への暗黙変換は追加しない。undefは数値0・偽・空文字列、真偽値のfalseは通常の整数0と異なり空文字列になる。PVは保存された開始位置と長さを全32ビットで検査し、ページ内のbyteをOUTで出す。窓5/6とIX/IYの保持を検証した。23件は独立ROMと分割ROMの両方で成功した。

`execution-context.inc`の16 B recordが、状態の1ページ・unit・値スタックAVを保持する。状態ページを窓Cへ写し、終了時に元のページへ戻す。OPのkind/辺/operandはこのページの32 Bへコピーしてからhandlerを呼ぶ。短いhelperが別のSV/OPを表示しても、実行中のOPの情報は失われない。式の一時値は4つの所有欄へ置き、正常時とエラー時の両方で回収する。

`runops.inc`と`scalar-ops.inc`の接続済み入口は、定数・固定引数数のprint・四則演算・符号・数値/文字列比較・短絡・not/defined・条件選択・連結・length・discard/dup・文終了等の35種。94種全体の移行は継続中で、残りは明示エラーの入口へ置いている。可変引数listのprint、条件のcall/list結果、scope/loop/sub/aliasの接続前に現行言語全体が動くとは扱わない。

最初の準備済みOP 50件は独立ROMで成功し、分割ROMでも装置28件と合わせて78件が成功した。その後、文字列比較・連結・lengthを接続した。固定Perlの`pp_length`と現行実装を照合し、`length undef`がundefのまま後続のdefinedへ渡る試験を加えた。大きな長さの保存と、16ビットIVとしての戻り値を区別する。

準備済みOPの試験も、unit/定数/OP/実行文脈の確保と接続をZ80が行ってからrunopsを呼ぶ。ホストが実行するのはアセンブリの構築とCPU/装置の駆動・観測だけである。ただし、これらはPerlソースをlexer/parserへ渡した試験ではない。次に残るOPとcompilerを同じ入口へ移す。

OP IDの観測にはF8/F9の上位2 byteを加えた。F3/F4の確定時に全32ビットを記録し、ID `80010000` 以上の実行でも符号付きJavaScript数値への切詰めをしない。F6/F7は字句とreduceの既存観測に残す。snapshot形式2は途中のtrace byteも保存し、復帰後のtrace・CPU・RAM・出力が一致する試験を追加した。理由・代償はD096。

この接続中の`npm run test:bank`は、通常389件と分割ROMのB4全238件が成功した（`/tmp/bank-b4-runops-all.log`）。その後、固定Perlでのlength/undef照合、失敗した文脈の再実行、readonly、二つの独立実行、文脈確保の途中でIDが枯渇するrollbackの試験を整理した。最新のrunops79件は独立ROM・分割ROMの両方で成功した（`/tmp/bank-b4-runops-final.log`、`/tmp/bank-b4-runops-final-linked.log`）。前者の全体件数を後者の実行で再計数したとは扱わない。

現在のカーネルは4組で、8012–8013が3,538 B、8014–8015が4,778 B、8016–8017が2,476 B、8018–8019が2,740 B。imageは移行中の旧Perlコードを含めて26ページ。実行文脈のために取得した状態ページはZ80がゼロ初期化し、作成失敗では値スタック・unitの追加所有者・未公開record/pageを回収する。言語の全接続後に旧固定保存経路を取り除く。

### binding・pad・global・scopeの接続

unitが宣言情報を所有し、名前bufferを保持する`binding.inc`を追加した。実行padは疎なID列を持つ内部SV、globalは共有可能なHVとした。読み取りだけでは未設定globalを作らず、書込み時に可変undefを作る。DECLAREは毎回新しいSVをpadへ入れ、代入は既存SVの同一性を保持する。scope退出はpadの所有者だけを外す。外に保持されたRVがあればscalarは残り、再度DECLAREを実行した値とは別のIDになる。

variable OP 8入口を加えて43入口まで接続した。binding 5件とvariable OP 17件を含む全415件と、分割ROMのB4全264件が成功した（`/tmp/bank-b4-current-all.log`）。カーネルはこの時点で3,538 / 4,791 / 3,802 / 3,539 B。解析時のPerl padの実物配置を同じにしたとは説明せず、選定理由と違いをD097へ記録した。

### MARKとlistの接続・試験配置の変更（作業中）

実行文脈へ可変長のMARK列を追加し、scalar/list文脈、固定数またはMARKを使うprint、更新先の取得とSTORE、RHSを保存するFREEZEを接続している。MARKの位置はCPU pointerではなく32ビットの値スタック添字。call/loopの移植では、同じ列の深さとfloorを退避・復帰へ使う。

コード増加により、旧来の部品fixtureへrunops全体と70段scopeの試験driverを置くと、連続ROMの16 KiBを超えた。実装の容量を縮めず、全runopsの試験を`tests/bank-runtime/`へ分け、本番imageと常駐gateで実行する。狭い部品試験は`tests/bank-b4/`で独立ROM・分割ROMの両方を継続する。これは試験用配置の変更であり、Perlの入力や言語の上限を下げる変更ではない。

MARK/list・STORE/FREEZEの23件と、MARK vectorの確保失敗時のrollback 1件が成功した（`/tmp/bank-b4-list-tests-final.log`、`/tmp/bank-b4-mark-rollback.log`）。位置65,536を使う試験は、512 KiBで容量不足を返す場合と1 MiBで完了する場合の両方を保持した。原因は値vectorの倍増時に旧bufferと新bufferが一時共存すること。容量不足時に元の値スタックと文脈を破壊せず、最後に全体を解放することを確認した。理由はD098。

配列の読み出し・宣言・要素・末尾添字・pop/shiftの5入口も接続した。追加21件が成功（`/tmp/bank-b4-array-ops-final.log`）。負のIV添字は現在の32ビット要素数から引き、要素数65,537でも末尾を読み出せる。未存在要素の別名を渡して読むだけでは配列を伸ばさず、STOREした時にmutable scalarを作る。scope再宣言前のAVを外側のRVが保持する例も確認した。

shiftはバッファ内のID列を移動し、最後の重複slotを消してから要素数を縮める。通常のPerlのAV先頭pointerを進める方式とは異なり、残る要素数に比例して転送する。データ配置の選択理由と性能上の代償をD099へ記録した。

現在は53/94のOP入口を接続済み。新しい配列処理を含むカーネルは3,538 / 4,950 / 3,889 / 4,922 B。imageは26ページのまま。連続ROM fixtureから移したruntime試験101件は分割ROMで成功した（`/tmp/bank-b4-runtime-linked.log`）。これは新しい言語入力101件の追加ではなく、既存の準備済みOP試験の配置変更である。

この接続後の`npm run test:bank`は460件と、分割ROMで再実行する部品163件が成功した（`/tmp/bank-b4-list-array-all.log`）。460件の内訳には、本番imageのみで動かすruntime146件を含む。runtimeを連続ROM側へ重複実行していない。B4全体の完了条件であるPerlソースからの全言語回帰・固定Perl比較・実経路の容量/性能測定は、この結果とは区別し、残るOPとparserの接続後に実行する。

### list代入・push/unshift・hash OPの接続

`collection-transfer.inc`は、私有collectionの所有者をZ80で移す入口である。元が参照数1、同じ型、別のSVであることを検査する。全体代入は一時collectionとvectorを交換し、targetのSV IDを保持したまま旧内容を解放する。push/unshiftは新しい値だけをsnapshotにして、増設成功後に既存要素と新しい要素のID列を転送する。既存要素のSVは作り直さない。元AVは空になり、同じ要素を二度解放しない。

`list-assignment.inc`のLASSIGNはRHS保存→LHS評価→代入の順を維持する。scalar結果はRHS数、list結果は全代入終了後のLHSの値である。同じscalarや配列がLHSに複数回ある場合も、途中の値を先に戻り値へコピーしない。結果を私有AVへ保持して元のstack範囲を外し、結果の所有者を値スタックへ移す。配列とHVは残るRHSをすべて受け取る。

部品11件、scalar・配列の準備済みOP 24件が成功し、その後に65,536→65,537要素のpush、旧要素への参照、readonly AVへの空引数を含む8件を追加して成功した。512 KiBで増設に失敗する場合は旧vectorを保持し、1 MiBでは内部の32ビット長と返す16ビットIVを区別した。readonly AVへの空のpushは成功、空のunshiftは失敗する固定Perlの差を反映した。理由はD100。

`hash-ops.inc`で、読み書き・keys/values・exists/delete・HVへのlist代入を接続した。ハッシュ用の名前とキーbufferは別の所有者として保持する。`scalar32_key`は、元PVがsliceならその範囲だけを別bufferへコピーし、全bufferなら共有する。hash runtimeの20件と、奇数RHSのvaluesを更新する例・64 KiB境界のsliceをキーにする2件が成功した。canonical keyの部品4件では、最後のSV確保が失敗した時に中間bufferと文字列化の所有者を回収した。理由はD101。

現在は62/94のOP入口まで接続済み。残る入口にはsub/call、引数、loop、参照/匿名collection、文字列組み込み、map/grep/sort、診断がある。parserと全言語の受け入れも引き続き未完了。ソフトウェアカーネルの4組は3,538 / 5,488 / 3,889 / 7,139 B、imageは26 ROMページである。

今回の接続後、`npm run test:bank`は529件（本番imageのruntime 200件を含む）と、分割ROMの部品178件が成功した（`/tmp/bank-b4-collections-all.log`）。runtime 200件を部品の再実行178件へ含めて二重に数えていない。差分検査も成功した。標準Perl経路は引き続きABI21であり、この実行は新ABIのPerlソース解析を完了した証拠ではない。

### データ参照・匿名collectionの接続（作業中）

RV2SV/AV/HV、REFGEN、ANONAV/HV、REF、AINDEX/HINDEX、REXISTS/RDELETEの11入口を移し、73/94入口を接続した。参照は32ビットのSV IDを所有する。要素への参照を保持してから元AV全体を入れ替える例、元HV要素をdeleteした後に同じキーを作り直す例で、古い要素と新しい要素を区別できる。匿名collectionはscalarをコピーし、RVの内側は共有する。強い循環を明示的に切ってから全所有者を解放する試験も含む。

コードが増えたため、参照handlerを5組目のROM801A–801Bへ置いた。間接dispatch表は同じ組内のstubを指し、その先を既存のbank gateで呼ぶ。OP recordにCPUアドレスを入れない。現在の5組は3,538 / 5,488 / 3,889 / 7,320 / 660 B、移行中の旧コード込み28 ROMページ。根拠と代案はD102。

最初の準備済みOP36件が成功した（`/tmp/bank-b4-reference-tests.log`）。続いて、RV→CVの型名とscalarとしての拒否、自動生成の途中でIDが枯渇した時の回収、匿名collectionの入れ子、遅延した配列要素の更新を追加した。関連するscalar部品・list代入・hashの81件も成功した（`/tmp/bank-b4-reference-regression.log`）。これらはZ80のdriverが管理値とOPを構築して実行する試験であり、新parserへのPerlソース入力ではない。

移行中に、未設定の配列全体を読む例の既存差を確認した。`my $r;print defined scalar @$r,ref $r;` は旧経路で`1ARRAY`、固定Perl5.44.0では空出力。旧`m18_deref_value`は全体の読取りにもAVを作る。新handlerは全体の読取りと、要素アクセス・collection lvalueを区別した。`$r->[2]`では中間のAV参照を作り、最後の要素を作らない。B4の新parserでもこのOP flagの区別を保持して、ソース入力による比較を加える。

残る入口にはsub/call・引数・loop・名前付きCODEREF・index/substr/join・map/grep/sort・診断がある。標準実装の切替、根の最終配置、現行言語全体の比較・性能測定は未完了であり、この接続数だけでB4をコミットしない。

参照接続後の`npm run test:bank`は572件（runtime243件を含む）と、分割ROMの部品178件がすべて成功した（`/tmp/bank-b4-reference-all.log`）。43件の参照試験には、生成途中のwrapper確保失敗で元のundefを維持し、新しいreferentを回収する3種の試験を含む。旧ソース経路でも全体hashの同じ差を再現した。`my $r;print defined scalar %$r,ref $r;` は旧経路`1HASH`・固定Perl空出力であり、要素read `my $r;print defined $r->[2],ref $r;` は両方`ARRAY`だった。

### 文字列展開とjoinの接続（作業中）

INTERPOLATEとJOINを追加して75/94入口へ進んだ。二走査で長さを測ってから結果bufferを作り、各PVの範囲をページ転送する。途中で変換用SVの確保に失敗しても、原引数は値スタック、結果は一時所有欄にあるので通常の終了処理で回収できる。Perlの一次実装との対応・代案・二回変換する費用はD103へ記録した。

最初の32件（`/tmp/bank-b4-join-tests.log`）、容量別の追加2件（`/tmp/bank-b4-join-capacity.log`）、関連するscalar/list回帰103件（`/tmp/bank-b4-join-regression.log`）が成功した。65,537 Bを二回連結する同一OPは、RAM64ページでは容量エラー1を返して所有者を回収し、128ページでは131,074 Bを出力する。65,537 Bのseparator、位置65,535からの2 BのPV slice、空list、外側MARK、コピー開始後の確保失敗も確認した。

この時点の5組は3,538 / 5,488 / 3,889 / 7,345 / 1,283 B。参照接続後に成功した全体572件・部品178件は直前の版の結果であり、今回の差分は対象試験で検証した。差分検査は成功。後続はindex/substrと更新可能なsubstr別名、sub/call・引数・loop等を接続し、compiler・readonly最適化・標準経路の移行と全回帰を続ける。

### indexとsubstrの値・4引数置換（接続中）

INDEXはページ内の先頭byteをCPIRで走査し、一致候補だけを全範囲比較へ渡す。50件が成功（`/tmp/bank-b4-index-tests.log`）。65,536以降の位置も検索し、戻り値だけを16ビットIVとして折り返す。切替前の窓6は正常時・エラー時に復帰する。

SUBSTRの共通範囲計算は、32ビットの絶対値と符号flagを使う。固定Perlの1,878組を12 batchで比較し、u32の境界を7件追加した19件が独立ROM・分割ROMの双方で成功した（`/tmp/bank-b4-substr-range.log`、`/tmp/bank-b4-substr-range-linked.log`）。最初の検証ではPerlへ渡すJSON配列出力の書き方を修正した。oracleの行数を確認するassertも加え、不完全な比較結果を合格にしない。

読み出しと4引数置換の54件を実行し、最初は比較用Perlソースの数値と連結演算子の間に空白が足りない7件が失敗した。修正後の長いPVの7件は成功（`/tmp/bank-b4-substr-long.log`）。残る47件は元の試行で成功している。全体の再実行でまとめて再確認する。元PVを共有する別SVと、返却する旧部分文字列を変更せず、新しいPVを元のscalarへ代入する。

現在のdispatch表では77入口に実装が接続されているが、SUBSTRの更新先を保持するbit 0はまだ明示エラーであり、この入口の全移植を完了とはしない。5組の実サイズは3,538 / 5,488 / 3,889 / 7,361 / 2,683 B。理由・代案・計算量はD104。

次の別名移植では、対象SVを所有するtag 9に、32ビットoffset/lengthの絶対値と符号、読み出しキャッシュを保持する。読み出すたびに元のSVの現在値へ範囲規則を適用し、普通の値コピーはPV snapshotにする。入れ子の読取り・書込みは管理vectorへ途中状態を置く構成で進め、CPUのCALLだけに深さを持たせない。書込みはreplacementを先に保存し、内側へ反映する新PVと位置/長さの変更を準備してから元の値へ反映する。既存の要素別名の解決とreadonly検査、反復解放へ接続する。これは続く実装方針であり、実行済みとは扱わない。

INDEX/SUBSTR接続後の`npm run test:bank`は729件（runtime381件を含む）と、分割ROM部品197件がすべて成功した（`/tmp/bank-b4-index-substr-all.log`）。修正した比較用Perl入力を含むSUBSTR54件も、この再実行で成功した。

その後の別名準備で、負のoffsetの履歴がある絶対値0の扱いを固定Perlで確認した。`my $s="abc";my $r=\substr($s,-1,1);$$r="";print "[$s][$$r]";$$r="X";print "[$s][$$r]";` は `[ab][][Xab][b]` となる。`translate_substr_offsets`は履歴flagだけでなく数値が負かを検査するため、絶対値0は先頭位置0として扱う。共通範囲helperと内部境界の期待値を修正し、19件を独立ROM/分割ROMで再実行して成功した（`/tmp/bank-b4-substr-range-zero.log`、`/tmp/bank-b4-substr-range-zero-linked.log`）。全729件の再実行はこの最後の小変更前である。5組目は2,707 Bになった。

別名の保持形式・反復するread/write・接続点と、このoffset 0の例を[継続用の具体化](bank-b4-substr-alias-notes.md)へ保存した。これは更新可能なsubstrを完了した証拠ではない。B4全体の条件を満たすまで実装・検証を継続する。

### 更新可能なsubstrの保持・反復処理（接続中）

tag 9のSVへtargetとread cacheの所有者を持たせ、更新先としてのSUBSTR、STORE、RV2SVとLVALUEの型名へ接続した。位置・長さは32ビットの絶対値と符号で保存する。読取りは対象chainを管理vectorへ置いて逆順にsliceを作り、書込みは新PVと各段のmetadataを準備してから最後の通常scalarへ代入する。targetとcacheの破棄は既存の反復解放へ渡す。理由と代案はD105。

最初の21件では、試験driverにAVREFとSTOREの番号を取り違えた箇所、元変数の変更に再宣言OPを使った箇所を修正した。現実装の変更と試験の誤りを混同せず、修正後に21件すべての成功を確認した（`/tmp/bank-b4-substr-alias-tests3.log`）。その後の28件の準備済みOPと部品10件も成功した（`/tmp/bank-b4-substr-alias-more.log`）。追加の生成失敗・通常scalarの拒否・RAM量の差の4件が成功（`/tmp/bank-b4-substr-alias-capacity.log`）。この最後の型検査を含めた全体の再検証は続行中。

未存在AV/HV要素のsubstringを読むだけでは要素を作らず、書込み時に作る固定Perlの挙動を比較した。scopeから抜けても保持した参照は元のscalarを更新する。4引数substrで別のsubstringの一部分を置き換える例も、双方の範囲metadataを更新する。65,537 Bの置換をした後でも、正のlengthと負のoffsetを保存する値は16ビットへ折り返さない。

部品試験では8段と128段のsubstring chainの読取り・更新・全解放が独立ROMで成功した。CPUスタック使用量は双方40 Bで、T-stateはそれぞれ7,851,486と97,970,488（最終の入口型検査を加える前）。これは言語の再帰呼出しの測定ではない。入力元と置換値が各65,537 Bの例は、RAM64ページでは容量エラー1で元の内容を保ち、一時所有者を回収した。RAM128ページでは131,073 Bの結果を作り、終了後に全領域を回収した。

SV fixtureは、本物の文字列・scalar変換・範囲・別名の依存を共通入口で追加する。小さいfixtureの実装を省くstubは導入していない。既存の値・コピー・要素別名25件も独立ROMで成功（`/tmp/bank-b4-substr-components.log`）。新parserとcall/引数/foreach等への全接続、他の未移行handler、根の配置・全言語比較・実経路の測定は引き続きB4の残作業である。

前述の接続版では全体771件・分割ROM部品211件が成功した（`/tmp/bank-b4-substr-alias-all.log`）。その後、負のoffset・省略lengthに空文字を繰り返し代入する追加調査で、保存する位置が正側へ移る固定Perlの挙動を確認した。`"abc"`の末尾1文字を空へ替えると位置0になり、さらに空へ替えてから元変数を`"abcdef"`へ替えると、aliasは`"cdef"`を読む。最初の移植のu32 underflowエラーでは一致しなかった。

そこで、負で作られた履歴bit 0とは別に現在の符号の反転をbit 3へ保存した。`offset - removed + replacement`の最終値が負なら絶対値と符号を保存し、範囲計算へ渡す時だけ有効な符号へ変換する。4通りの連続置換を独立ROMで固定Perlと比較して成功した（`/tmp/bank-b4-substr-sign.log`）。正側から負側へ戻る追加1件と、変更後の全体回帰を続行している。これは範囲型を16ビットへ戻す変更ではない。

符号の反転と戻りを含む最終版の`npm run test:bank`は、**全体776件（runtime409件を含む）と分割ROM部品216件**が成功した（`/tmp/bank-b4-substr-alias-final.log`）。今回のsubstr追加は準備済みOP28件・部品19件。8/128段の連鎖は、独立ROMでは7,867,253 / 98,027,775 T-state、CPUスタックはいずれも40 B。本番の分割ROMでは9,199,154 / 116,435,246 T-state、CPUスタックはいずれも66 Bだった。gateの退避分は増えるが、入れ子の深さによってCPUスタック使用量は増えない。

この版の5組は3,538 / 5,568 / 3,889 / 7,365 / 4,443 B、imageは28 ROMページ。差分検査も成功した。77/94入口のうちSUBSTRの更新先保持を接続したが、Perlソースを新parserで処理する経路、call/引数/loop等はまだ移植中である。B4のコミット条件を満たしたとは扱わない。次のcall移植で取り落としてはいけない初回捕捉・別名引数・文脈・所有者を[継続メモ](bank-b4-call-migration-notes.md)へ記録した。

### 関数情報と管理frameによる呼出し

D106に従い、unitが所有する64 Bの関数情報を追加した。名前・親・本体・捕捉するbinding・定義位置と、実行中のCV/捕捉SVを分ける。unitはCVを強く持ち返さない。関数情報17件、呼出しの準備済みOP52件、計69件が成功した（`/tmp/bank-b4-call-complete.log`）。この52件の入力はZ80のfactoryが作るOPであり、ホストのPerl parserではない。

CALLREFは64 Bの管理frameへ呼出し元のpad/CV/引数AV/末尾値を移す。calleeの入口OPをrunopsへ返すので、Perlの再帰中にZ80のCALLを残さない。RETURN/LEAVESUBは結果を保持してからpad等を解放し、呼出し元のunit・文脈・値stackのfloor・scope/MARK・`@_`を戻す。正常時だけでなく、入れ子の実行エラー後も全所有者を解放した。

引数はscalarと遅延要素/substringの別名を保持する。readonly literalと畳み込まれた可変一時値を区別し、定数CVの返却属性も維持する。末尾の式・代入・前置/後置増減、scalar/list/void、wantarray、トップレベルの`@_`を接続した。ANONCODEは現在のpadを捕捉し、別のfactory呼出しで作るクロージャは独立した値を持つ。親から引き継いだ捕捉値もさらに内側へ渡せる。

| 準備済みOPの再帰深さ | CPUスタック使用量 | T-state |
| --- | ---: | ---: |
| 3 | 84 B | 17,086,014 |
| 40 | 84 B | 121,608,606 |

これらは初期化・OP/CV構築・実行・全解放までの本番分割ROM測定。RAMの増加に伴う無制限の性能を示す数値ではない。6組のコード量は3,538 / 5,617 / 5,090 / 7,563 / 4,389 / 2,371 B、移行中の旧処理系を含むimageは30物理ROMページである。関数呼出し群は801C–801D。dispatchは83/94入口まで接続したが、COND_EXPRのmap用capture flag、名前付きsub、loop/map/grep/sort、WARN/DIE、parser/定数解析からの接続は残っている。根のF領域仮配置と標準ABI21も移行途中のままである。

### 名前付きsubと初回捕捉の接続

D107の`named-ops.inc`を追加した。ENTERSUB/CODEREFを名前で共有環境のRV→CVへ解決し、unitからCVを所有し返さない。初回値は一時padでbindingごとに共有した後、rootまたは親CVの初回padへ渡す。匿名prototypeのlocalを捕捉するnamed subは独立した初期値を持つ。呼出しframeの追加に成功してから親CVの初回padを実行文脈へ移す。

追加23件の準備済みOPが成功した。ログは`/tmp/bank-b4-named-tests.log`（8件）、`/tmp/bank-b4-named-seeds.log`（6件）、`/tmp/bank-b4-named-failures.log`（8件）、`/tmp/bank-b4-named-frame-failure.log`（1件）。反復した宣言、親の二回目の呼出し、兄弟、匿名の親、再定義された親、未呼出しの親、AV/HV、途中のID枯渇を含む。

名前付き接続前の全体試験は845件（runtime461件、B4部品233件、その他151件）と分割ROM部品233件が成功した（`/tmp/bank-b4-call-all.log`）。この数字を名前付き接続後の全回帰として扱わない。dispatchは名前付き2入口を加えて85/94入口。6組のコード量は3,538 / 5,617 / 5,117 / 7,626 / 4,389 / 4,287 B。WARN/DIE、loop/map/grep/sort、COND_EXPRのmap用capture、parser・コンパイラ・定数解析、根の最終配置と実ソース全比較を引き続き行う。

名前付き接続後の`npm run test:bank`は**868件（runtime484件、B4部品233件、その他151件）と分割ROM部品233件**が成功した（`/tmp/bank-b4-named-all.log`）。再帰3段/40段のCPUスタックは双方84 B、T-stateは17,177,208 / 122,182,724となった。直前のD106測定値は名前付き準備を接続する前の記録として保持する。

続いて、共有環境へ別unitが同名のsubを登録し、外部の古いCVが前のunitを保持する準備済みOP1件が成功した（`/tmp/bank-b4-named-units.log`）。最初のunitの実行文脈を破棄してから二つ目を作り、保存した古いCVは1、新しい名前付きCVは2を返し、最後に全ページを回収した。ソースの追加解析はB5で検証する。

scalar文脈の空sub・空return・空blockが返すundefを引数として書き換える比較では、固定Perlは可変一時値を渡す。途中のhandlerが共有readonly undefを返した差を修正した。calleeの解放前に返却用SVを確保する。新しい3件と関連8件が成功した（`/tmp/bank-b4-call-empty-return.log`）。上記868件はこの最後の変更前の全体結果である。最新のcall組の再検証結果を下に追記する。ROM6組は3,538 / 5,617 / 5,117 / 7,626 / 4,389 / 4,324 B。

最後の返却値修正後、call組**79件すべてが成功**した（`/tmp/bank-b4-call-final.log`）。初回捕捉・別unit・異常終了時の所有者も再確認した。再帰3/40段は双方84 Bで、40段のT-stateは122,186,496。B4全体の最後の検証ではなく、この接続部分の確認結果として保存する。

### WARN/DIEと診断位置の接続

D108の`diagnostic-ops.inc`を追加した。評価済みの引数をページ上の値から順番に出力し、最後のLFと出力の有無を分けて記録する。位置recordのunitを検査し、そのunitの名前bufferとu32行番号を使う。WARNは末尾値1、DIEは状態35でrunopsから通常復帰する。旧方式のようにCPUのSPをリセットしてbank gateを飛び越えない。

診断43件・リンカ1件が成功（`/tmp/bank-b4-diagnostic-tests.log`）。sub文脈のWARN三種とDIEの所有者保持の4件も成功（`/tmp/bank-b4-diagnostic-calls.log`）。65,537 Bのメッセージ、4,097 Bの名前、行0〜4,294,967,295、空文字/undef/CR/LF、再実行時の重複出力防止、位置のunit不一致を含む。大きい行番号はformattingの試験で、同じ行数のソースを解析した試験ではない。

試験用factoryで`buf_retain`がIDを返すと誤って仮定していた箇所と、NULの比較入力をPerlで別の文字列にしていたescapeを修正した。これらはdriverの問題である。一方、リンカが引用された診断文のコロンをラベルとして拒否した問題は構築ツールの実装を修正した。引用符の中のコメント記号やsymbol名も除外して検査する。

### while/foreachと制御移動の接続

D109に従い、64 Bの管理frameにscope/MARK/値stackの位置、call深さ、各OP辺、iteratorの退避SV、入力AVを保持する。新しいROM組801E–801Fにloop処理を置いた。裸ブロックの直接本体、while/untilの条件、文修飾のframeを区別する。途中のsubを戻す`last/next/redo`と、RETURN・明示的な実行文脈破棄でiteratorを先に戻す処理を接続した。

loop組32件と、subをまたぐ制御・RETURN/DIEの5件が成功（`/tmp/bank-b4-loop-tests.log`、`/tmp/bank-b4-loop-calls.log`）。foreachのglobal/lexical、空リスト、readonly literal、substr、直接指定した未存在AV/HV要素、配列全体の穴、取り除かれた要素の保持、modifierを飛ばす制御、確保失敗を含む。直接指定した要素は入力評価のlvalue flagで作るが、配列全体の穴は遅延別名にし、代入・増減で解決する。新parserでもこの区別を生成する必要がある。

| 準備済みOPのloop段数 | frame本体 | CPUスタック使用量 | T-state |
| --- | ---: | ---: | ---: |
| 3 | 192 B | 68 B | 3,518,433 |
| 80 | 5,120 B | 68 B | 35,209,737 |

初期化・OP構築・実行・全解放までの測定で、80段ではframe列がページをまたぐ。Perlソース解析の測定とは区別する。dispatchは91/94入口まで接続した。残る3入口はLIST_ENTER/LIST_STEP/LIST_CAPTUREであり、COND_EXPR/WARN/ENTER等のmap用flagとsortの特殊なreturn文脈も接続する。その後にparser・コンパイラ・定数解析、根の最終配置、実ソース全比較を行う。B4は未完了・未コミットであり、自律実施を継続する。

この変更後の全体回帰（`/tmp/bank-b4-diagnostic-loop-all.log`）は957件中951件が成功し、call組の6件が失敗した。原因は試験間で共有した文末OPへの`next=null`の書込みで、後続の本体が途中終了していた。各試験でOPをコピーし、共用定義を変更不可にした。修正後はcall組88件すべて（`/tmp/bank-b4-diagnostic-loop-calls.log`）と分割ROM部品233件（`/tmp/bank-b4-diagnostic-loop-linked.log`）が成功した。残る869件は先の全体実行で成功している。これは957件の単一コマンドを修正後に再実行したという記録ではない。

### map・grep・sortの接続（作業中）

`list-block-ops.inc`で管理loop frameを共用し、入力AV、退避した`$_`、結果AV、ブロックの返却値、外側の値stackの底を保持する。mapは返却値をsnapshotへコピーし、grepは選ばれた元要素への別名を保持する。通常のENTER、COND_EXPR、WARNの末尾値もcaptureへ接続した。

map/grepの準備済みOP30件と、DIE・callをまたぐ制御・foreach内RETURNの関連6件が成功した（`/tmp/bank-b4-list-block-tests.log`、`/tmp/bank-b4-list-block-call-regression.log`）。空入力・list/scalar/void・複数返却・元変数の更新・`$_`の復帰・別名と値コピーの違い・確保失敗を含む。この段階ではsortと追加の入れ子検証は未完了である。

sortは続けて実装・検証中。安定な挿入ソートをZ80で行い、比較ブロックはrunopsへ戻す。比較内のreturnとwantarray、`$a`/`$b`の保存・復帰、通常のloop制御を越えない境界を接続する。準備済みOPの検証をPerlソースからの解析完了とは扱わない。

D110の接続後、map/grep/sortの70件、call接続4件、追加の入れ子3件を確認した。最初のsort試験では、loop制御のOP番号、十分なID空きがある場合の期待値、入れ子のprintのMARKを試験側で修正した。修正後の全体`npm run test:bank`は**1,034件と分割ROM部品233件がすべて成功**した（`/tmp/bank-b4-list-sort-all.log`）。比較内RETURNが内側map/loopを解放する経路、list文脈のsubの中でもwantarrayがundefになる経路、比較から実際に呼んだsubのscalar文脈も含む。

この版の7組は3,538 / 5,617 / 5,117 / 7,797 / 4,391 / 5,049 / 3,936 Bで、imageは32物理ROMページ。全94種のOP入口を接続したが、parser/コンパイラ/定数解析はまだ旧保存方式である。次に32 Bの可変長parser frameと、独立したコンパイル状態ページから移行する。B4は未完了・未コミットである。

### 解析状態とBisonのshift/reduce（接続中）

D111のcompiler contextは、unit・状態ページ・parser vector・scope vectorを所有する。32 Bのframeは状態番号と7個のu32意味値を保持する。RHSは専用scratchへコピーしてから処理し、reduce後に元のstateへ戻してgotoで新しいframeを追加する。初期状態を消す要求や範囲外のRHSを拒否し、増設失敗時は公開済みのframeを保持する。

context部品23件が成功（`/tmp/bank-b4-compile-context-tests.log`）。4/301 frameのCPUスタックはいずれも74 Bで、総T-stateは1,806,526 / 15,203,523。301 frameは9,632 B。別々の状態ページを選び直してもstateと意味値が残ること、容量不足とID枯渇の回収も確認した。これだけで二つのPerlソースの解析が完成したとは扱わない。

新parser用にBisonの全表を11,976 Bのsigned16列として3物理ROMページへ保存する。最初のimage読込み試験は、従来の配置検査が全sectionを8 KiB以下のコード組と仮定していたため失敗した。dataのページ列を明示した配置を追加し、重複・欠損・不正な長さを拒否する。修正後は表の全5,988要素と境界の検査、装置回帰を含む68件が成功（`/tmp/bank-b4-compiler-storage-tables.log`）。

`parser-engine.inc`はtoken要求・意味処理要求・受理を明示して進む。生成されたBison C parserを試験用にnative実行し、準備済みtoken列のshift/reduceを比較した。字句解析と意味処理を省いたparser算法の試験であり、native parserは本番から呼ばない。構造化した分岐・loop・sub・list演算と90段の括弧、構文エラー、呼出し順の誤りを含む。最後の`tests/bank-compiler/*.test.mjs`は**55件すべて成功**（`/tmp/bank-b4-compiler-final.log`）。

8組目のcompiler codeは1,565 B、imageは37物理ROMページ。全体1,034件＋233件の実行はこのcompiler追加前なので、追加後の全言語回帰として報告しない。次はlexer、名前/宣言/関数の意味処理、OP生成・定数解析、根の配置へ接続する。[frontendの継続事項](bank-b4-frontend-notes.md)に必要な境界を記録する。
### ソースreaderとlexerの接続

D112に従いcompilerがsource bufferの所有者を持つようにした。位置・行・列はu32で、全入力のASCII検査後に先頭へ戻す。reader部品を含む78件が成功した。その後、lexerで整数・演算子・変数名・予約語・引用構文・文脈依存の分類を接続し、最初の71件が成功した（`/tmp/bank-b4-source-reader-tests.log`、`/tmp/bank-b4-lexer-tests.log`）。

tokenの名前と文字列はunitが保持するreadonly PVへコピーする。scratchはcompiler-owned vectorで、256 Bずつ予約し、Z80が窓8へbyteを書き込む。公開したtokenとscratchはbufferを共有しない。4,095/4,096/4,097 Bの文字列、4,097 Bの名前、unitがsource所有者を手放した後の読取り、途中のSV/vector/buffer/位置ID枯渇を検証した。位置試験では65,539 Bのソースの最後の整数をbyte位置65,538・列65,539として取得した。

最初の長い入力試験は105件中104件が成功し、残る1件は1.8億T-stateの上限へ達した（`/tmp/bank-b4-lexer-source-tests.log`）。上限を広げた実行では301,782,751 T-stateで成功した。空白・コメントの走査をreaderと同じROM組に置き、空白消費時の重複peekを外した後は170,509,987 T-stateだった。初期化・入力の確保と書込み・全入力検査・lex・解放を含む。メモリ容量の増加を速度の向上と説明せず、今後のソース全体の測定へこの費用を残す。

Bisonとの照合はreduce列だけでなく、次のtokenを要求する順序にも広げた。デフォルトreduceの状態ではlexerを先に呼ばないようにし、native Bisonとの14件が成功した（`/tmp/bank-b4-parser-order-tests.log`）。ここで使うC parserは試験用で、本番では呼ばない。

### 管理OPをソースから作る入口（移行中）

`compiler32_step/parse`、`semantic-core.inc`と文法actionの対応表を追加した。token供給、意味処理、parserのreduce完了をZ80でつなぐ。未移行actionは明示エラーへ渡し、空処理として受理しない。実ソースのprint・四則・比較・単項演算・引用・文字列連結からOPを生成して実行する30件が成功し、うち17入力の出力を固定Perl5.44.0と比較した。除算と16ビット折返しは明示した独自制約として別の期待値で検査した（`/tmp/bank-b4-semantic-tests.log`）。

この接続後のcompiler組は**190件すべて成功**（`/tmp/bank-b4-frontend-tests.log`）。入力を組み立てる試験driverを短くした後の集中21件も成功し、sourceを保持してからcompilerの作成が失敗する3条件で全回収を確認した（`/tmp/bank-b4-input-fixture-tests.log`）。前者はこのdriver変更と、その後の変数の意味処理の追加前の結果である。

scalar変数の名前解決、myの文末での可視化、代入・増減を続けて接続中。scope・関数・collection・制御構文・定数解析の意味処理、根の最終配置、標準起動入口と全ソース回帰は残っている。B4全体の完了やコミットとは扱わない。
scalarの追加後、意味処理組**47件すべて成功**（`/tmp/bank-b4-symbols-tests.log`）。このうち追加14入力は固定Perlとも出力が一致した。未設定のglobalのread→undef、最初の代入、複数変数の演算、既存値を読むmy初期化、同名my、増減の前置/後置、変数展開、代入式、名前が途中まで同じ場合、binding/bufferの枯渇を含む。unitのbinding metadataを作る処理と、実行時にSVを作る処理は別である。

この版のimageは41物理ROMページ。10組は3,538 / 5,617 / 5,117 / 7,797 / 4,391 / 5,049 / 3,936 / 2,851 / 4,038 / 3,441 B。文法actionの148種類中43種類を接続し、残る105種類は明示エラーへ渡す。対応表と中間形式の理由はD113へ記録する。B4のphase完了ではなく、scope・sub・collection・制御・定数解析を含む残りの意味処理へ進む。

### scope・文脈・collection・関数のソース接続

D114に従い、構造のchild/siblingと実行先を分けた。LOOP_ENTER・ITER・LIST_STEPが本体をsiblingから読んでいた箇所をchildへ移し、後続文による上書きを防ぐ。変更時にwhileの条件OPからnextを読む4 Bの加算も誤って除いたが、準備済みloop試験で検出して修正した。scope/controlの追加33件を含む**277件が成功**（`/tmp/bank-b4-control-tests.log`）。追加の26入力は固定Perlと出力比較した。条件内myの拒否、32ビットID、スコープ外のloop制御も含む。

文脈の伝播はOP IDとmodeの8 B frameを持つ管理vectorで行う。scalar/void/list・呼出元からの継承、lvalue・引数の別名・foreachの要素、末尾の返却値を区別する。LISTの前の要素をvoidにする処理と、三項式の選択先へlist文脈を渡す処理をつないだ。短絡・複合代入・print省略・warn/dieもソースから実行した。

最初の文脈試験は24件中22件成功で、成功例に含めた`scalar()`と`my $_`は試験入力が誤りだった。後者は固定Perl5.44.0も拒否する。配列/hashまで追加した次の51件は50成功・1失敗で、同様に`my %_`がPerlで拒否される入力だった（`/tmp/bank-b4-expr-context-tests.log`、`/tmp/bank-b4-collections-tests.log`）。保護された`$_`・`@_`・`%_`のmyを拒否し、通常のglobal参照は維持する。修正と参照・push/pop/shift/unshiftの**23件は全件成功**（`/tmp/bank-b4-reference-tests.log`）。

substrの最初の20件では、引数数をCPで比較したcarryをエラーとして返してしまい8件が失敗した。条件付きCALLを明示分岐へ直し、foreachまで追加した35件では34件成功・1件失敗だった。残る1件は単独の引用文字列を不要なINTERPOLATEへ変換し、直接substr代入の定数検査から外していたためである。単独の文字列定数をそのまま使う旧仕様へ合わせた。数値文字列への暗黙変換は許可せず、substrの算術更新は型エラーという既存契約で別に試験する（`/tmp/bank-b4-string-tests.log`、`/tmp/bank-b4-foreach-string-tests.log`）。

sub/closureの接続では、名前付き呼出し用の未定義metadataと、各定義のmetadataを別に持ち、名前による最終定義の選択を既存runtimeへ渡す。sub_beginの空規則は直前のparser frameを検査付きで読む。外側の関数IDと定義IDはparserの意味値へ保存し、入れ子から戻す。捕捉するbindingを所有関数までの各関数へ登録し、実際のSV保持はCV生成時に行う。

関数を含む集中74件は73成功・1失敗（`/tmp/bank-b4-sub-tests.log`）。同じ外側変数を二度参照すると、捕捉登録の「既存」通知を解析失敗としていた。compiler側で登録済みを成功として扱うよう直した。引数のsubstr更新、再帰、戻り値のlist/scalar/void、匿名closure、名前付きclosureとコード参照を含む。修正後の再検証とmap/grep/sortのソース接続は継続中である。

この時点のbuildは45物理ROMページ、12組は3,538 / 5,617 / 5,117 / 7,797 / 4,391 / 5,049 / 3,932 / 2,907 / 4,038 / 6,380 / 4,942 / 1,398 B。148種類中145種類を接続したが、定数sub用の3種類と、式の定数畳込み・回収・全言語回帰は残る。標準入口・根の最終配置・性能・B5〜B7も未完了であり、B4の通常コミットはまだ行わない。

### 定数式・定数sub・解析後の回収（2026-09-30、検証継続中）

直前のsub・map/grep/sortの再検証は54/54成功した（`/tmp/bank-b4-list-compiler-tests.log`、218,879.5775 ms）。名前付きsubの同じ捕捉の二回目を重複エラーとして返していた扱いを修正し、25 sub入力と22 list演算入力、準備済みOPの7件を確認した。

定数評価を通常のrunopsと専用実行contextへ接続した。基本24件が成功（`/tmp/bank-b4-fold-basic.log`、32,089.689166 ms）。続く定数式・定数sub・readonlyの65件は全成功（`/tmp/bank-b4-folding-tests.log`、209,307.576625 ms）。この段階では再定義警告と受理後の回収をまだ検証していなかった。試験fixtureを分ける際に`save`のimportを落とした最初の起動はReferenceErrorで失敗し、importを補って65件を実行した。

警告と受理後の回収を接続した後、算術・定数sub・map・captureとprototype/定数再定義の11件が成功（`/tmp/bank-b4-fold-gc-focused.log`、50,156.64275 ms）。prototype mismatchは閉じ括弧、定数sub再定義は定義開始の行を示す。専用contextから結果を取り出し、unitの定数poolへ移す。受理後の走査でprogram/各関数に必要なOPと定数を残す。理由と代償はD115。

集中試験の後、回収開始時にunitのCPU viewをhelper越しに使っていた箇所を点検で見つけ、entry/rootの8 Bを先にcontextへコピーする形へ修正した。定数評価の結果をpop後に内部stack検査で失敗する場合も、取り出した所有者を解放して復帰するようにした。これらを含む全compiler組を`/tmp/bank-b4-compiler-complete.log`へ実行中。全組の成功はまだ主張しない。

意味処理は148/148種類の入口を持つ。現在のimageは旧コードを含む47 ROMページ、管理コード13組。標準のCLI/WebはまだABI21であり、入口の切替・根のE領域への移動・全言語の比較・OP境界の所有者検査・性能測定を終えてからB4を通常コミットする。

全compiler組の途中で、200項の定数式が400,000,000 T-stateの試験上限へ達した。128項の回収・出力試験は成功している。`tools/bank/measure-compiler.mjs`で、入力fixture初期化、parser入口、回収入口、受理後を分けて測定する。上限の変更だけを改善として報告しない。残りのcompiler試験も同じ実行で継続している。

200項の分離測定は、fixture準備4,997,103、parser/意味処理332,312,699、受理後回収96,107,280 T-state、受理時点合計433,417,082 T-stateだった。測定入口は`COMPILER32_PARSE`、`COLLECT32_FINISH`、`LIVE`。最大CPUスタック100 B、受理時点bank書込み1,692,138回。結果は`build/bank/compiler-cost-200-before-sweep.json`、image hashも保存した。これは解析と最終回収の測定で、200項の実行出力まで比較した結果ではない。fixture終了後は全ページ回収を確認した。

collectorのsweepでは、所有するvectorを連続chunkで読み、OP recordにある所有slotを照合してから所有者を外す形へ変更した。定数poolはundef/IV/PVに限定されることを再確認してreleaseする。次のslotを読む前に窓Dを保存した物理ページへ必ず戻し、destructorが別窓を使ってもCPU pointerをそのまま参照しない。APIの`op32_delete`と`unit32_forget_constant`は外部からの検査付き削除として残す。変更版は`build/bank/sweep-runtime/`へ分離し、同じ200項を測定中。標準imageを変えて進行中の全compiler試験へ異なる機械語を混在させない。

### 回収の再検証とABI23の常駐入口

全compiler組は470件中468成功・2失敗で終了した（`/tmp/bank-b4-compiler-complete.log`、1,100,559.056541 ms）。一方は前記の200項の時間上限、もう一方は`print $x+$y*$z`のOPをlexical読取り3と期待した試験の誤りだった。宣言のないglobal読取りは4であり、期待値を訂正した。

最適化した回収で同じ200項の受理時点は365,090,948 T-state、bank書込み1,449,182回、memory書込み10,660,327回、CPU stack最大100 Bだった。回収のみ27,781,146 T-stateで、元の96,107,280から約71.1%減った。解析332,312,699 T-stateは変わらない。別imageでの再検証は13/13成功し、128/200項の正しい出力・不要なOPと定数の回収・最終全ページ解放を含む。200項の上限400,000,000は変更していない。

管理rootをEページへ移し、試験driverの保存先はE800以降へ移した。旧runtimeを含まないABI23を構築し、常駐271 B、管理コード14組と解析表3ページの計33物理ROMページになった。新bootで`print 7;`のソースを入力FIFOからZ80が読み、解析・OP生成・実行して`7`を出力した（5,952,082 T-state、診断接続前の版）。入力装置はbyte単位であり、確保・転送・解析はZ80で行う。D116に理由を記録した。

入力とsnapshotを含む32/32件（`/tmp/bank-b4-device-input.log`）、常駐gate・RAM割当て・9種のソース実行等35/35件（`/tmp/bank-b4-resident-tests.log`）が成功した。旧配置を維持する検査は新配置へ置き換えた。旧解析表readerの試験は新parser組の全5,988要素照合へ統合し、B2の記録は保存した。旧linkerの不正なcross-page参照・stack不均衡の検査はまだ残る。

保存済みの修正後言語コーパス1,723入力から、旧固定容量を期待する入力を別分類し、残りを新imageと固定Perl5.44.0で比較中。status番号の移行は明示対応表で比較し、stdout/stderr/正常異常は比較を省かない。`tools/bank/compare-corpus.mjs`は原本hash、image hash、T-state、bank書込み、CPU stackも保存する。実行中のimageは各process起動時に固定しており、その後のbuildと混在しない。旧容量の入力は未検証を成功として扱わない。

`tools/shared/bank-inspect.mjs`は物理directoryを読むだけの観測器である。OP境界ではSV/unit/bufferの所有辺を実際のフィールドから数え、recordに格納されたrefcountと比較する。windowの変更やFIFO消費は行わない。最初の変数・算術入力は全OP境界で成功し、配列/hash/参照/引数/closure/foreach/map/grep/sort等を継続検証する。B4全体は引き続き未完了・未コミット。


所有者検査の12入力は全件成功（`/tmp/bank-b4-owner-all.log`、152,975.594917 ms）。配列/hash/参照・引数・再帰・closure・substr・foreach・map/grep/sortと逃がしたlexicalを含み、各OP前の安定した状態でSV/unit/bufferの参照数を所有辺と照合した。Z80診断・入力打切り・最小RAMでの失敗も19件成功（`/tmp/bank-b4-boot-diagnostics.log`、42,696.817084 ms）。これらはこの入力群の結果であり、全コーパスの成功としては数えない。

二変数加算の区間測定は正常終了した。総15,328,678 T-state（旧593,899）、解析開始1,218,377、受理12,526,034、実行開始13,159,855、正常終了15,328,490。bank書込み56,882、memory書込み473,478、CPU stack98 B、動的RAMピーク18ページだった。現在の測定toolの最初の起動は、初期化式内でまだ代入されていないmachine変数をcallbackが参照して失敗した。machineの生成とrunを別にして修正後の結果を保存した。ホスト測定の失敗をZ80実装の失敗や成功へ混ぜない。


定数評価中のrunopsにも所有者照合を広げ、3入力の解析中・通常実行中の全OP境界で成功した（`/tmp/bank-b4-fold-owners.log`、36,658.22975 ms）。この追加ファイルは進行中の全体試験開始後に作成したため、同じ全体試験の件数へ自動合算せず、独立結果として扱う。

最初のコーパス比較で1,000反復の引数更新が10億T-stateの上限に達した。これは出力確認未完了の差として保持する。`measure-runtime.mjs`に同じ処理の10/100/1000反復を追加し、解析・実行の時間と空きページの最小値を分離して測定する。10反復は出力`10`、118,620,632 T-state、動的ピーク22ページ、終了時空き220ページ、CPU stack110 Bで成功した。100/1000の結果はまだ未確定であり、線形時間やメモリ使用量一定と先に結論しない。

### 長時間検証とID読取りの測定

引数更新100反復は出力`100`、813,104,036 T-stateで成功した。10反復と同じく動的ピーク22ページ、終了時空き220ページ、CPU stack110 Bだった。1,000反復は別測定で継続中であり、100までの結果で代用しない。旧容量制限の配列2,047要素も、固定Perlと同じ`2047`を返して所有者検査を通った。残る旧容量条件は別組で検証中。

観測側では、保存上限を超えたI/Oログと観測callbackのないmemory-writeで、不要なCPU状態・mappingのコピーを作らないようにした。`traceLimit=0/3/4096`とbus観測の有無の6組で、変更前後のCPU状態・入出力・書込み先RAM20・書込み集計・trace・phase・入力cursorが一致した。各2,740,038 T-state、busイベントhashは`fdac8f33ae08e23ea30b601de02894e23f5e392c0f5002e95a3b0c1607be2397`。関連32件も成功。これはホスト側の観測費用の削減で、Z80命令数の削減ではない。進行中の全体試験とコーパスの一部は変更前の観測器を読み込み済みであり、その結果を変更後の全回帰と記載しない。

二変数加算の実行区間2,168,635 T-stateを命令fetchで分類すると、ID管理表が1,169,936（53.95%）、常駐gateが370,888（17.10%）だった。ID検索は4段の表を読む際に、追加失敗や削除で必要な経路までRAMへ記録している。読取りではこの経路を使わないため、表形式・ID幅・窓復帰を維持する読取り専用の試作を別ディレクトリで測定した。詳しい判断はD117。

試作の1,000検索は3,891,528から1,554,528 T-state、全probeのmemory-writeは147,918から67,374へ減った。bank-writeは11,298のまま、CPU stackも18 Bのまま。key 0、255/256、65535/65536、上位byte、最大u32、欠落、削除後の欠落と全branch回収、IY・窓5復帰を検証した。試作イメージの二変数加算は11,198,258 T-state、実行部分1,442,959 T-state、動的ピーク18ページ。現在の回帰が使うイメージは変更していない。試作の成功を本番移行済みとは扱わず、全体結果を保持した上で採用・再検証する。

その後、directory全13件と、分割ROMを使うrecord/value stack全13件が成功した。測定結果と前後の検索assemblyを[性能実験](planning/bank-b4-performance/README.md)へ保存し、検証した読取り実装を`runtime/bank/id-directory.inc`へ採用した。変更前の全体試験は組立済みイメージを固定して継続し、改善版は別イメージ（SHA-256 `bdfb6645a64ef0fe32e3df57378c7c601ce6a5180c997d3a3a4820cccd823e73`）と同一ソースで全体を再検証中。前後を混ぜて単一の成功件数とはしない。

変更前の全体試験は**1,537/1,537件が成功**した（`/tmp/bank-b4-abi23-all.log`、2,944,562.864792 ms）。イメージは`dbc820bfaf459cb7b06de9e24d22cb668319243e31d5b2eca8db53b2deee4355`で、改善版の成功件数として流用しない。定数評価時の所有者3件と比較器2件はこの起動後に追加したため、この1,537件には含まれない。

### ソース比較で見つかった複数行の診断位置

入力`\n# comment\nwarn\n "message",\n 12;\nprint "ok";`で、新処理系は`message12 at case.pl line 4.`、移行前と固定Perlは`line 3.`を返した。`semantic32_diagnostic`が引数の意味値を選んだ後、その位置をWARN/DIEのOPへ使っていた。引数のOPの位置は保持し、WARN/DIE自身にはparser frameのkeyword位置を選ぶよう修正した。

修正前の集中試験は同じ不一致を再現した（`/tmp/bank-b4-diagnostic-location-before.log`）。修正後はwarn/die・複数行・undefの既定文言・sub内・末尾改行の8入力を固定Perl5.44.0と比較し、stdout/stderr・正常/異常終了・所有者検査が全件成功した（`/tmp/bank-b4-diagnostic-location-after.log`、35,778.72825 ms）。新しい標準bankイメージはSHA-256 `8259051b15ab27310bebcdcac025858fe426266bf2d1d3166fc84f6c2b3bda8e`。検索改善版の全体試験は前のイメージを固定して継続する。差を見つけたこと・修正前の結果も保持する。

初回比較で上限に達した長い反復と、この診断差を、改善後のイメージで再検証し始めた。初回の10億T-stateでの失敗記録は残し、再検証は200億T-stateを上限に実測時間を記録する。引数更新10/100回の測定と、ID検索の削減量を根拠に完了までの検証枠を別に設けたもので、失敗を単に成功へ書き換えたり、速度の代償を消したりしない。

修正後の版に比較対象を統一するため、旧イメージのコーパス3本は168/153/160件を終えた時点で停止した。481件の途中結果は`build/bank/initial-corpus-0.json`〜`2.json`へ保存し、未完了であることを明記した。停止したものを1,706件の成功とは数えない。修正後の全1,706入力は、先に再検証している7入力と、8組に分けた残る1,699入力として新しく実行する。上限は200億T-state、実測を全入力で記録する。旧容量17入力は別組のまま。この分担は入力の省略ではなく、同じ入力の重複実行を避けるためで、最終集計時に原本hashの集合を照合する。

修正後の起動・診断・打切り19件も全件成功（`/tmp/bank-b4-final-boot.log`、78,787.496542 ms）。代表入力の最新版測定では、200項の定数式が出力`200`、249,827,033 T-state、動的ピーク143,360 B、最大CPU stack110 B。文字列10回更新は46,105,694 T-state、73,728 B、98 B。closure10回は57,446,371 T-state、77,824 B、102 Bだった。いずれも通常終了し、元のABI21と同じ出力だった。64要素sortと1,000反復の測定は継続中である。


本番の分割ROMの部品233件も全件成功した（`/tmp/bank-b4-final-linked.log`、745,020.804792 ms）。修正後イメージ`8259051b…`での結果であり、旧版の全体試験とは分ける。初回の上限に達したclosure100回は改良後697,933,727 T-stateで正常終了し、固定Perlと一致した。配列100回の再検証も815,519,600 T-stateで一致した。

改良前の64要素sortは5,116,014,666 T-state、旧ABI21は84,813,608 T-stateだった。前者の解析受理276,881,129、実行開始277,531,059、終了5,116,014,478。動的ピーク90,112 B、CPU stack98 B、bank書込み18,427,958回。改良後の同一入力を測定中であり、この値を最新版と表示しない。

観測費用の再実行toolでは、初回の書込み先1ページの比較から全物理RAM/ROMと窓のsnapshotまで比較を広げた。6条件すべて成功（`/tmp/bank-b4-observation-final.log`）。各2,740,038 T-stateとbusイベントhashは初回と同じ。D118に比較・保存方式を記録し、元の観測器・初回driver・初回結果を性能実験ディレクトリへ保存した。全言語の最終集計は引き続き実行中である。

### 次のB5へ渡す入口の点検

検証待ちの間に、単位・compiler・executionの所有者を再確認した。以下はB5の実装済みという意味ではない。

- `machine32_start`は常駐rootと全namespaceを初期化する一度限りのbootである。追加単位の入口から再度呼んではならない。`input32_unit`の結果を現在のrootへ上書きする前に、以前のunit/実行context/共有globalの所有者を整理する必要がある。
- `compile32_new`はunitに加えてsource buffer自体も保持する。unit側のsource所有者を外した後も、未完了compilerが入力を読める設計だが、B5で実ソースの継続と回収を検証する。名前はbinding/functionの別buffer、診断の入力名はunitのname bufferにある。
- `compiler32_step`は一つの同期処理を行い、終わる際にbusyを解除する。追加解析の試験はこの境界で外側を保ち、内側を解析・実行してから`compile32_view`で復帰できる。helperの途中へ割り込む方式とは異なる。現時点の交互context試験はparser frameの保存までであり、B5の実ソース入れ子解析の代用にはしない。
- `exec32_new`は`X32_GLOBAL_INPUT`で既存HVを借り、成功後は自ら保持する。globalのkeyは永続名buffer、CVはunitを保持する。B5ではこの経路を3単位以上のソースへ接続し、旧unitのrootを外してもclosureを実行でき、最後のglobal/closure所有者を解放すれば回収できることを確認する。
- 現在のcompilerの名前付き関数・prototype検索は、そのコンパイル単位の完了した定義を対象とする。共有global経由で他単位のCVを実行できることと、`require/use/BEGIN`を解析途中に実行して定義を公開する意味は区別する。B5の内部入口による追加解析をmodule意味互換の完成として説明しない。後者はM26の言語契約で確定する。

同じcheckoutの別出力ディレクトリへ再構築した33 ROMページとイメージ全体は一致した（`build/bank/rebuild-b4.json`、`/tmp/bank-b4-rebuild.log`）。新checkoutによる再現確認はB7で別途行う。


### 完了した定義と可視レキシカルの優先順位の再検査

固定Perl比較の分類を読み直し、`sub F (){F(1)}`を旧ABI21と新経路がともに誤って拒否することを確認した。さらに入れ子の同名subは定義の作成順と完了順が逆になる。`sub F {sub F {2}1}print F();`の旧/新の`2`に対し固定Perlは`1`だった。既存結果と一致することだけを正しさの根拠にせず、D119の公開順へ修正している。

完了順の初回修正イメージは`9b08f4e90b219ff0a1d822431a2b25620847f7844b1c2043f3782f4f00b673e5`。部品19件とソース15件の34件を試し、33成功・1失敗だった（`/tmp/bank-b4-definition-focused.log`）。残った失敗は同じ定数SVを参照する再定義の警告だった。固定Perlのproxyと完全なCVの条件を確認し、コード参照取得前後・forward call・同じboolean・別SVの等値を追加して検証中。これらの変更前から動いているコーパスは8259051bのイメージを固定しており、最新版の全比較と扱わない。

コーパスではさらに`my $x=0 and $x=7;print $x;`と`or`版の名前解決差を発見した。宣言文の右辺でglobalが作られても、次の文からはmyのレキシカルを優先すべきところを、作成順の逆順検索がglobalを選んでいた。D120の候補保持で修正し、scope・capture・collectionへ検証を広げた。元の失敗行は比較結果から削除しない。

`++(1+2);`等の拒否は終了codeと可否が合っていたが、診断が「unsupported assignment target」から汎用の「unsupported syntax」へ変わっていた。compiler contextに診断の種類を残し、Z80の表示側で代入先の拒否理由を復元する。行番号や出力をホストで置換して一致させない。


レキシカルの修正前12件は3成功・9失敗だった（`/tmp/bank-b4-lexical-before.log`）。修正後イメージ`e2205270972b46814e9bc8fd1fb27dcaa263b5a9780a414bdb6ac11b11043e80`では12件すべて固定Perlと一致した。関数公開と合わせた32件は31成功・1失敗で、boolean定数がPerlでは共有SV、新方式では個別SVである差による再定義警告不足が残った（`/tmp/bank-b4-visibility-focused.log`）。boolean由来の属性を定数SVへ保存する修正を加え、再検証している。拒否診断の12件は成功した（`/tmp/bank-b4-diagnostic-target.log`）。

修正後ID検索版8259051bの64要素sort測定が完了した。3,571,045,898 T-state、bank書込み18,427,958、memory-write94,244,638、最大CPU stack98 B、動的ピーク90,112 B。旧ABI21の84,813,608 T-stateに対し約42.1倍、検索改善前の5,116,014,666から約30.2%減った。機能が成立したこととこの大きな速度費用を分けて報告する。最新の関数/名前修正はこの測定には含まれず、最終版の再測定を別途行う。


D119/D120と診断修正後のイメージは`0ad94e9cd149c6775893aec834eebd8214b5eb8c1da8d318936d6e204e19e128`。診断12件、レキシカル12件、関数定義22件の**46/46件が成功**（`/tmp/bank-b4-visibility-final.log`、324,806.576083 ms）。代入先拒否の4件を除く42件は、固定Perl5.44.0とのstdout/stderr・成否比較も行った。全件の所有者検査も成功。関数部品・呼出し・既存定数評価の回帰と、この版の代表性能測定を開始した。

コーパスには旧実装が誤って拒否した`sub F (){F(1)}`も含まれる。比較器は元の拒否結果を残し、この原本に限り、修正後の空出力・正常終了が固定Perlの実測とも一致した場合をD119による修正として別集計する。参照の数値表示の正規化や移行前との完全一致には数えない。出力・終了・原本・参照実行が異なれば不一致のままになることを含む比較器3件が成功した。


検索改善版BDFの全体試験は**1,543/1,543件成功**（`/tmp/bank-b4-lookup-all.log`、4,948,761.690625 ms）。開始時の予定1,542件に、実行待ちだった比較器ファイルへ追加したD119判定の1件が加わった。Z80イメージはBDF、独立ROMのsourceは同時点の保存ディレクトリを指定しており、最新版0adの全回帰とは数えない。現在の新しいソース比較は0adに揃えた1,706件を別起動したもので、修正前825の比較は入力境界で途中保存して停止する。

検索改善前DBCの引数更新1,000回も正常終了した。出力`1000`、7,861,003,621 T-state、bank書込み29,467,438、memory-write225,194,324。最大CPU stack110 B、動的ピーク90,112 B、最終空き220ページで、同じ系列の10/100回と一致した。旧ABI21は144,754,573 T-state。実行時間の代償が大きい一方、この系列では繰返し回数に比例して生存メモリが増える漏れを認めなかった。永久的なIDの消費までゼロという意味ではない。

最新版0adは同じcheckoutの別ディレクトリでも全33ページとイメージ全体のbyteが一致した（`build/bank/rebuild-visibility.json`）。新checkoutの再現はB7で実施する。


### B6へ渡す観測要件の事前点検

全言語比較の待ち時間に現行Webとの接続箇所を読んだ。以下はB6の実装済みという意味ではない。

- `web/session.mjs`は旧`PinMachine`、連続64 KiBの`result.memory`、16ビットのstack/OP位置を前提にする。新しい`PerlComputer`と物理ページ/管理IDの観測に置き換える。CPUアドレスと32ビットIDを表示でも区別する。
- 新しい`inspectBankRecords`と`checkBankOwnership`は、公開済みdirectoryと完了したOP境界を対象とする厳格な試験用readerである。任意T-stateでは多byteの管理情報の更新途中も観測しうる。UIからそのまま全recordを展開して例外終了させず、整合する範囲と途中の生byteを区別する必要がある。byte列/vectorの長さをそのまま巨大なホスト配列確保へ使わず、実搭載範囲と表示量を検査する。
- 表示用の状態読取りと永続snapshotは別である。B1契約では永続復帰は割り込みのない命令境界のみ。解析完了やOPのI/O通知を検出した瞬間は、そのOUT命令の途中の場合があり、保存可否を別に表示する。
- `web/worker.mjs`の短いT-state sliceと非同期pumpを維持すれば、重いZ80処理でもpause/stopを受け取れる。観測のためにI/O入力を消費したり窓を変更したりしないことは、CLIと同じ機械で検証する。


最新版0adの関数情報部品・呼出し・定数評価の回帰は**185/185件成功**（`/tmp/bank-b4-definition-regression.log`、1,428,443.042084 ms）。独立ROM部品も同じ時点のassembly保存先を指定した。1,706入力の全比較は別途継続中で、この185件を全言語比較の完了へ置き換えない。

参照比較の整理では、`sub f { @a=(); $_[0]=7; } @a=(1,2); f($a[1]); print scalar @a;`で固定Perlが`panic: attempt to copy value 7 to a freed scalar`を出すことも再確認した。これは[M15記録](m15.md)と総点検で既に扱った対象であり、Z80は保持した別名を通じて正常終了し`0`を返す。参照側内部エラーを再現すべき互換動作とはせず、集計では`reference-panic`として相違へ残す。参照側timeoutや出力上限も一致数へ加えない。


参照表示の比較器を保存原本と照合したところ、`code-text`の文字列内には実際の改行byteがあり、比較器はbackslashと`n`の2 byteで条件を記述していた。処理系の出力差ではなく、許可する原本2件のうち1件に比較条件が一致しない不具合だった。保存済み原本を直接読む回帰を加え、原本どおりの改行へ修正した。比較器4件は成功し、原本の別表記や任意文字列へ正規化を広げていない。停止済みDBCの生結果はそのまま保存し、集計時に参照同一性による比較として区別する。


旧825版の比較停止の補足: 初期7入力の再試験のうち2プロセスは、後から加えた入力境界の停止handlerを読み込む前に起動していた。SIGTERMで終了code143となり、最終JSONは出なかった。完了済みJSONLの1件/0件をそのまま取り出して、`interrupted: true`、終了code、未報告原本hash、JSONLのhashを持つ報告へ保存した。処理中だった入力の結果は不明で、成功とは数えない。最新版0adでは同じ入力を含む全1,706件を別に実行している。新しいhandlerを持つ旧コーパスは入力境界で途中報告を保存する。


最終版0adの`source-ownership.test.mjs`と`folding-ownership.test.mjs`は**15/15件成功**（`/tmp/bank-b4-ownership-visibility.log`、227,939.829125 ms）。Z80がソースから生成したOPについて、通常runopsおよび定数評価用runopsの完了境界ごとに保持者を検査した。通常組にはAV/HV/RV、引数別名、再帰、closure、更新可能なsubstr、foreach、map/grep/sortを含む。通常組では観測前後の窓選択・入力位置も不変だった。


### 最終版の代表測定

イメージ0adで同一原本を測り、5入力は移行前と同じstdout/stderr・正常終了を確認した。T-stateは入力の受取り・解析・実行を含む全体値で、runops単体の比較ではない。

| 入力 | T-state | ABI21に対する倍率 | CPU stack最大 B | 動的RAMピーク B |
|---|---:|---:|---:|---:|
| expression | 11,198,480 | 18.86 | 98 | 73,728 |
| constants-200 | 249,827,095 | 21.49 | 110 | 143,360 |
| string-update | 46,105,996 | 26.74 | 98 | 73,728 |
| closure-repeat | 57,539,506 | 29.04 | 102 | 77,824 |
| sort-64 | 3,571,046,368 | 42.10 | 98 | 90,112 |

生の値は`build/bank/runtime-cost-visibility-short.json`と`runtime-cost-visibility-sort.json`。5入力とも同じイメージの結果である。物理ページとIDの参照にかかる費用は残り、容量拡張が成立したことを処理速度の改善とは説明しない。


最新版0adで旧容量条件の**17/17原本が固定Perlと一致し、所有者検査も成功**した（`build/bank/capacity-visibility.json`、`/tmp/bank-b4-capacity-visibility.log`）。以前のDBC版と原本hash集合が同一であることも照合した。RAM256ページ。reference-pool-capacityは1,157,051,056 T-state・最終空き188ページ、functions-65は369,508,874 T-state・213ページ、saved-pads-partialは266,212,068 T-state・210ページだった。最終空きと動的ピークを混同しない。

旧825版の式更新1,000回も、停止要求後に4,641,730,995 T-stateで正常終了した。その組は94入力で境界停止し、`interrupted: true`で保存された。版が異なるため、この結果は最新版0adの全言語受け入れへ足さない。

最終版0adの64要素sortは**3,571,046,368 T-stateで正常終了**した。解析受理186,480,107、実行開始187,050,167、正常終了通知3,571,046,180 T-state。選択byte書込み18,427,958回、memory-write94,244,662回、CPU stack最大98 B、動的ピーク90,112 B、最終空き218ページ。出力は旧ABI21と一致した。旧825版の測定は別の記録として残す。これで代表5入力の最新版測定が完了し、残るB4受け入れは全1,706原本の比較と成果の固定である。

履歴の追跡用に、最終版0ad・検索改善版BDF・診断修正版825の生成assemblyも保存対象へ追加した。各版の常駐1セクションとカーネル14セクション、計45件を固定assemblerで再構築し、生成した全byteが対応image内の配置と一致した（`build/bank/rom-assembly-check.json`、`/tmp/bank-b4-assembly-history.log`）。古いB2のsectionがビルドディレクトリに残っていても、manifestが指定するファイルだけを対象にする。これは旧版のソース実行を再試験した件数ではなく、記録の機械語を再構築した検証である。

最終版0adの全言語比較では、引数の別名更新1,000回が5,424,497,786 T-stateで正常終了し、固定Perlと同じ`1000`を出した。CPU stack最大110 B、最終空き220ページ、bank書込み29,467,916回、memory-write139,777,309回。原本hashは`0785b65ad07305776d2657ee19106752b452b3349bf617779b36f611c56d5f06`。この実行ではピーク計測のcallbackを付けていないため、旧版で計測したピークを最新版の実測として流用しない。全1,706件の完了は引き続き待つ。

同じ版でclosureの作成・呼出し1,000回も6,758,313,568 T-stateで正常終了し、固定Perlと同じ`1000`を出した。最大CPU stack102 B、最終空き220ページ。この入力の途中結果と初回の時間上限到達は以前の版として保存し、最終版の成功とは別にたどれるようにする。

### B7の比較実行へ渡す測定情報

現在の全比較は原本の順番を8組へ等分しているが、短い拒否入力と数十億T-stateの反復を同じ1件とするため、終わる時刻に偏りがある。B7では今回保存する入力ごとの実測T-stateを使い、重い入力を先に実行する割付を検討する。各入力は独立した機械でbootするため順序を変えられるが、原本集合・固定Perl・イメージ・全T-stateの実行・最終集計条件は維持する。これは次段階の検証手順の準備であり、今回の途中結果を完了扱いにしたり、未実行の入力を省く理由にはしない。

### 残る入力の再分配

その後、B4自体の残りにもこの分配方法を採用した。最新イメージの元8組のうち2組は全件を終了し、残り6組へ入力の完了境界で停止する通知を送った。各組のJSONが閉じるまで待ち、完了した原本だけを除いて、未実行入力を旧T-stateの大きい順に8組へ配る。実行中の入力を捨てて短縮したり、反復回数を減らしたりしない。旧イメージの結果は除外判定に使わない。

`corpus-schedule.mjs`の3試験で、原本の全件保持と重複なし、旧方式の割付維持、同じ費用の決定順、空の組を確認した。初回の試験では最後の10の費用を誤った組へ期待して1件失敗した。最小合計の組へ配る仕様に沿って手計算を修正し、3件成功した。分配後の報告は除外元の8報告のhashと原本ごとの割付を持つ。最終保存は、元の組と再分配組を合わせて重複なしの1,706原本を検査する（D118続報）。

原本を集める19ファイルは名前で明示的に並べ、ファイルシステムの列挙順へ依存しないようにした。現在の実行環境では元の列挙も同じ順序だったことを確認したため、実行中の割付と原本の選択は変わらない。

成果の事前点検で、保存toolがTAPだけを想定し、Nodeのspec形式だった旧診断8件・旧起動19件の成功ログを読めない点を見つけた。元ログを変換せず、両形式についてtests/passとfail/cancelled/skipped/todoを一意に読み、全件成功を要求する形へ直した。保存対象10ログの件数を再確認した。ホスト比較器4件はTAP形式でも再実行し、4件成功（218.700458 ms）。Z80の試験結果やイメージを変更する修正ではない。

最新0adの`array-plateau-1000`は7,945,628,625 T-stateで正常終了し、出力1000が固定Perlと一致した。CPUスタック最大110 B、最終空き221ページ。前記の引数・closure反復と同じく、古いイメージの動的ピークをこの入力の最新版の測定へ流用しない。

## 最終受け入れと保存

残る`loop-plateau-1000`は9,616,353,600 T-stateで正常終了し、固定Perlと同じ`1000`を出した。最大CPU stack110 B、最終空き220ページ。内側のfor/while、next/last/redoを含む186 Bの原本を短縮していない。続く27入力も完了し、元8組の1,084入力と再分配8組の622入力で全1,706原本となった。

`node tools/bank/record-b4.mjs`は、原本の重複・欠落なし、全件が最終0adイメージ、移行差の未解決0、容量17件、代表性能5件、各版の試験ログ10本と再構築hashを検査して、[保存成果](results/bank-b4/README.md)を作成した。固定Perlの194件の相違/未確認は、出力差96、Z80側のみ拒否55、双方拒否で診断差39、参照未完了3、参照内部エラー1。これらは新しい移行差ではなく、原本・観測・分類を保存し、許容した仕様差と未確認を成功へ置き換えない。

最終版のruntime assembly 71ファイルは試験開始時の保存原本と全hashが一致した。B5の入口案は無視対象の作業用コピーで準備し、本段階のソース・イメージ・成果へ混ぜていない。B4の通常コミット後にB5の追加単位・中断した解析の復帰を接続する。

公開前の検査で保存76成果物と検証時205ソースのSHA-256一致、変更対象261ファイルの機密情報パターンなし、Markdownの相対リンク616件の参照先あり、`git diff --check`成功、依存submoduleの差分なしを確認した。長い参照出力を含む圧縮報告6本は約4.7〜5.4 MBで、出力原本を短縮せず保存した。

登録後の差分検査では、失敗ログの空白だけの行とvector末尾の余分な空行が検出された。失敗ログ5本はbyteを変えずgzip保存へ変更し、vectorは末尾の空行だけを除いた。成果manifestの保存形式と該当ソースhashを更新し、再検査する。
末尾空行の除去後に別出力先へ再構築し、最終イメージ0adの全byte一致を再確認した。保存76成果物・205ソースのhashも一致した。
