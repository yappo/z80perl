# Perl を実現する Z80 の使い方：制作中の記録

**現在の変更:** ABI21の総点検修正では解放のCPU再帰を反復へ変え、substrの一時退避にEXX/EX AF,AF'を追加した。末尾の「総点検修正」節を参照。以下の各M節の命令・容量・制限は当時の記録。

作成日: 2026-09-25。開発終盤に、Z80 の命令・レジスタ・割り込み・I/O をどう使って Perl の処理を実現したかを説明する文書へまとめる。現時点では、そのための根拠と題材を失わないための記録である。

## M17で追加した題材：ハッシュのキーと値をZ80で管理する

2026-09-26。[M17契約](m17-hashes.md)、[実施記録](development/m17.md)、D057・D058に対応する。

| 工夫 | Z80の使い方 | 根拠と代償 |
| --- | --- | --- |
| キーを長さとバイト列で比較する | HLとDEを二つの文字列、BCを残りの長さにして `CP (HL)` で比較 | ASCII・空文字・負数の文字列化を同じ規則で扱う。線形検索のため要素数に比例して遅くなる |
| 配列の管理コードを共用する | HVのベクタをkey ID・value IDの組にし、既存の確保・拡張・参照数解放を使う | SVは8B、OPは16Bのまま。hash専用のホスト側ストレージを作らない |
| 削除で後続の組を詰める | 残りの要素を `LDIR` で移す。移すのはIDであり、共有SVそのものではない | 別名とクロージャが保持する値を壊さない。移動量は残り要素数に比例する |
| 未存在要素を遅延参照する | HV IDとキーSV IDを持つtag7を確保し、書き込み時に再検索する | ベクタの再確保で変わるセルアドレスを保存しない。二つの所有者と追加検索を要する |
| 辞書の大きい表も圧縮する | `SRL H`・`RR L`で2項目の組を選び、16ビット値を復元する | 256種類を越える値でも表現できる。可逆性は全項目をZ80で実行して検査する |

割り込みとI/Oの役割は既存どおり。新しいポートとメモリバンクは追加していない。検索だけの試作と、SV確保を含む言語実装の測定を混同しない。

## M16で追加した題材：IYで反復の状態を保持する

2026-09-26、実装・検証済み、ユーザー確認待ち。[M16契約](m16-loops.md)、[実施記録](development/m16.md)、D055・D056を参照する。

| 工夫 | Z80の使い方 | 根拠と代償 |
| --- | --- | --- |
| OPとループを同時に参照する | IXは現在のOP、IYは32Bのループフレーム。`LD (IY+d),r`等で復元するSVや制御先を保存 | ホストにforeachの状態を持たせない。IYは内部補助処理で再設定する |
| CPUスタックとPerlのループを分ける | runopsへ次のOP IDを返す。last/next/redoは保存したscope/value/mark/call位置まで所有者を解放 | Z80のRETでPerlのループから抜けるのではない。別のフレーム領域が必要 |
| 木を壊さず実行順だけを循環させる | child/siblingとnextを別フィールドで保持。ITERや条件OPへnextを戻す | Webで構文木と反復経路を区別して示せる |
| 表の同じ4項目を共有する | `SRL H`・`RR L`でindexを4で割り、`AND 3`で内部位置を取り、辞書から16ビット値を読む | 286状態を保持したまま格納量を削減。間接参照の命令数は増える |
| 同時に使わない領域を共有する | 解析終了後に0x4000〜0x5000のヒープヘッダを初期化 | 解析表と実行時ヒープの寿命を分離。実行中に再解析する機能は未対応 |

割り込み、新規I/Oポート、メモリバンクは追加しない。メモリバンクは今回のユーザー指定により検討からも外す。T-state・使用量は検証記録に保存した。10・100・1000反復の例ではSV最大9個、ヒープ最大30B、ループフレーム最大96Bが一定だった。この入力での測定であり、任意のプログラムに対する保証ではない。

## M15で追加した題材：引数の共有と文脈をZ80で処理する

2026-09-26。[引数契約](m15-arguments.md)、[実施記録](development/m15.md)、D053・D054に対応する。M14の当時のソースは `c8381b6`。

| 工夫 | Z80の使い方 | 根拠と代償 |
| --- | --- | --- |
| 引数の所有権を移す | MARKが記録した値スタックのアドレス差をSBC HL,DE、SRL/RRで要素数へ変換し、AVへIDを書き込む | 呼び出し元の変数を更新でき、引数自体のコピーを省く。AVの確保は必要 |
| 未存在要素を遅れて作る | 8B SVにAV IDと添字を保存し、書き込み時に長さを確認する | 配列の再確保で無効になる実アドレスを保持しない。追加SVと参照解決の負荷がある |
| 実行時の文脈 | IX+1のflagとframe+12を調べ、同じAV/LIST OPでscalarとlistを切り替える | wantarrayと戻り値をホストに依存させない。compile時の選択とcall時の継承を区別する |
| Perlの再帰とCPUのCALLを分ける | 32B frameに復帰OPと以前の引数AVを保存。mark退避位置はSRL/RRを5回使って求める | Perlの呼び出しはrunopsへ入口OPを返す。CPUスタックは内部処理と破棄処理のために使う |
| 保持してから戻す | 戻り値をsnapshotへ移してからpadと引数の所有者をreleaseし、最後に値スタックへ返す | 末尾式のlexicalが先に解放されても返却値を失わない。list snapshot用の内部AVが必要 |

追加コードは上位メモリへ置いた。CPUスタックとpad退避容量がM14より減るため、深い破棄と再帰の限界も記録する。割り込み・新規I/O・バンク切り替えは追加していない。性能比較は未実施。

## M14で追加した題材：配列とlistを既存のレジスタ・スタックで扱う

2026-09-26。[配列契約](m14-arrays.md)、[実測](development/m14.md)、D051・D052と対応する。M13の当時のソースは `72772b5` に保存した。

| 工夫 | Z80の使い方 | 根拠と代償 |
| --- | --- | --- |
| 要素SVを動かさず配列を伸ばす | HL/DE/BCとLDIRで2BのIDベクタをコピーする。SV自体は固定プールに置く | 保持済みの保存先を再確保で失わない。移動前後のベクタを同時に確保する分のヒープが必要 |
| 先頭への挿入と取り出し | unshiftは重なる範囲をLDDRで後ろへ、shiftはLDIRで前へ移す | コピー方向を変えないと未処理のIDを壊す。先頭操作は配列長に比例する |
| 負の添字 | BIT 7,Hで負を判定して長さを加え、SBC HL,DEのcarryで範囲を判定する | 書き込みと単純読み取りをOP flagで区別。存在しない要素の読み取りは配列を伸ばさない |
| listの区切り | 値スタックの16ビットアドレスを別のmarkスタックへ積み、差分から出力・代入範囲を求める | Perlのpushmark/listの考え方を使う。一般listをSV型として確保しない |
| 更新先の保持 | IXが指すOPのflagで、bindingから求める保存先とスタック上の所有SVを選ぶ | RHSがshiftしても複合代入の対象は変えない。INC/DECとcopyの既存実装を使う |
| 配列の解放 | CPUスタックへベクタの走査位置・長さを退避してから要素をreleaseする | 解放がCODE→捕捉AVへ再帰しても走査状態を壊さない。循環自体の回収はしない |
| 表の幅を選ぶ | 1B表はADD HL,DEとLDで読み、FFだけFFFFへ戻す。必要な表は2Bのまま | Bisonの値域検査と全要素照合を実施。runtime/frontend/tableの残りは151/133/84B |

割り込みや新しいI/O装置は追加していない。stdout/stderr/実行観測のOUTと、既存のDI/HALTを継続する。上の工夫による実機速度の優位性や代案との性能比較は未測定。

## M13で追加した題材：選んだ値を残して次のOPを決める

2026-09-26。[契約](m13-expressions.md)、[実測](development/m13.md)、D048〜D050と対応する。M12の当時のソースは `3b14355`。

| 工夫 | Z80の命令・レジスタ | 根拠・代償 |
| --- | --- | --- |
| 短絡の分岐 | IX+0のOP種別をCPで判定し、左辺の真偽／型を調べる。選んだ枝のOP IDをHLに返す。代替先はIX+10/+11から読む | [general-expressions-runtime.inc](../runtime/shared/general-expressions-runtime.inc)のpp_logic。左辺を返す場合は所有権をスタックへ戻し、右辺へ行く場合だけreleaseする |
| 条件式の合流 | SELECTが真偽をAFへ退避し、条件SVをreleaseしてからJPで次OPを選ぶ。JOINは値スタックを消さず進む | 構文上の木と実行経路を分離。未選択のINCを飛ばす実ブラウザ確認を保存 |
| ASCIIの順序比較 | HL/DEで両文字列、BCで残り長さを持ち、CPとcarryで差を調べる。同じ接頭部ならSBC HL,DEで長さを比較する | 不変PVは直接読む。IV/コードの表示は共有scratchなので左辺だけコピー。両SVは比較が終わるまで所有する |
| 前置と後置 | flagsのbit2で式結果、bit1で後置を判別。後置だけ既存のcloneで更新前の値を保存する | bindingは解析時に一度決める。式結果が増えたため文末はDISCARDで消費する |
| 1Bの解析表 | ADD HL,DEでyycheckの要素を指し、1Bを読んでH=0にする。CP 255の時だけDEC HでFFFFへ戻す | 他の7表は16ビットのまま。生成時の値域検査と元のBison表との全要素照合を実施。解析表4011B、残り85B |
| myの可視化 | padの状態1Bを0/1/2で使い分け、文末に現在unitの2だけを1に変える | SVの寿命とは別の解析状態。文末の走査コストが増える |

短絡・文字列更新を1000反復してもSV最大5個、heap最大13B、値スタック最大4B。初期デモは112OP、値スタック最大14B、CPUスタック最大30B。CPUのSPとPerlの値スタックは別々に観測する。今回IY・別レジスタ群・割り込み・新しいI/O・バンクは追加していない。既存のOUT通知とメモリ観測で実行を追う。方式間の速度比較や実機性能は未測定。

## M12 で追加した題材：捕捉した変数を保持する

2026-09-26。[実施記録](development/m12.md)、[配置・所有権](m12-closures.md)、D045・D046と対応付ける。M11の当時のソースは `30d9646`。

| 工夫 | 命令・レジスタ | 根拠・代償 |
| --- | --- | --- |
| 名前解決と捕捉の伝播 | HL/DEでunit・bindingを読み、`SBC HL,DE`で比較。BCで捕捉一覧の残数を数え、親unitへたどる | [closure-actions.inc](../runtime/shared/closure-actions.inc)。捕捉128組成功・129組目停止。線形走査で、最適方式との速度比較は未実施 |
| OPからコード値を作る | IX+10のunitを読み、first fitヒープにunitと捕捉の組を配置。実行時のSVをretainする | [closure-runtime.inc](../runtime/shared/closure-runtime.inc)。同じOP本体から独立した二つのカウンタが生まれる |
| 捕捉padの接続・復元 | HL/DEで元padセルを退避し、捕捉SVを設置する。16Bのcall frame+8にコードアドレスを保存 | `$f`を実行中に上書きしてもframeがコードを保持する。Perlの呼出自体にはCPUのCALL再帰を用いない |
| 二層の所有数 | `INC DE` / `DEC DE` とゼロ検査でコード実体を数え、コード内SVの参照数と区別する | SVをstackへ積む操作と、コード値を別SVへコピーする操作で増える数が違う。OP境界で全所有者を照合 |
| 連鎖した解放 | `PUSH/POP`で走査位置と残数を保存し、コード→捕捉SV→次のコードへCALLで解放を伝える | 40/100段の解放でCPUスタック1132/2812B。150段は最大3968Bで残量検査が停止。有限スタックの費用を隠さない |
| コード参照の表示 | `RRCA`・`AND 15`で16ビットアドレスの各桁を作り、12Bの一時領域を通常の出力・文字列生成へ渡す | `CODE(0xhhhh)`のアドレスはZ80内の実体。ネイティブPerlのポインタとの数値一致は要求しない |

通常の生成・呼出・回収1000反復ではSV最大6、共有ヒープ最大31Bのまま。コード本体を複製しない一方、捕捉と実行中frameが必要な参照を保持する。循環GCは追加していない。割り込み・IY・別レジスタ群・新しいI/O・バンクの用途は増やしておらず、既存のOUT通知とメモリ読み出しで観測する。

## M11 で追加した題材：CPU の CALL と Perl の sub を分ける

2026-09-26。M10 のソースは `45de754`、M11 の実装と測定は [実施記録](development/m11.md)、採用理由と代案は [D043・D044](design-decisions.md)。

| 工夫 | 命令とレジスタの使い方 | 再現・制約 |
| --- | --- | --- |
| Perlの再帰をrunopsで進める | IXは現在OP。ENTERSUBが関数表の入口IDをHLへ返し、RETURNがframeの復帰IDをHLへ返す。既存の間接dispatchが次のOPを実行する | [sub-runtime.inc](../runtime/shared/sub-runtime.inc)。Perl呼び出しの深さに比例してCPUのCALLを積まない |
| 呼び出しフレームを明示する | HL/DEで16Bのframeと4Bのpad退避を走査。`LD E,(HL)` / `LD D,(HL)` で16ビットID・ポインタを読み、`SBC HL,DE` とcarryで容量を検査 | frame32段、pad退避2048B。双方の満杯と超過を試験。予約容量を総メモリの上限とは説明しない |
| 呼び出し元の計算を保存する | VALUE_FLOORに呼び出し開始時のVALUE_SPを置く。calleeのpopと文末検査はこの底を使い、下にあるcallerのSVを触らない | `3*f()+2*f()` と再帰中の文字列連結。return後に値・scope・pad退避の位置が戻る |
| 所有権を移す | padのSV IDを退避セルに移し、padを0にする。復帰時はcalleeのSVをreleaseし、保存IDを戻す。ID移動だけではretainしない | OPごとにbinding・退避・frame末尾値・値スタックの所有数を合計し、SV countと照合 |
| 戻り値を保護する | 値6BをLDIRで別SVへコピーし、PVバッファはretainする。calleeのscope/padを解放してからowned IDをcallerへpushする | sub内の文字列が復帰後も残る。返却後に同じglobalを変えても返却値は変わらない |
| Perlの比較偽値を表示する | IVの第2バイトbit0を検査し、数値0と文字列空を両立する。算術・更新後は通常IVに戻す | 偽のifがsub末尾だった場合の返却値を固定Perlと比較。PV→数値の暗黙castは追加しない |

実演の階乗は5段のframe80B、pad退避20B、CPUスタック最大30B。文字列を返すsubを10/100/1000回呼んでもframe最大16B・退避最大8B・heap最大7Bで、正常終了時のframe・退避・heapは空に戻る。速度最適化を目的に選んだ方式ではない。フィボナッチはM10の全体1,480,086→M11の1,529,510 T-state、OP実行638,814→671,257 T-stateになった。文結果と呼び出し文脈の確認にもコストがある。

割り込み・IY・別レジスタ群・新しいI/O装置・バンクは今回追加していない。既存のstdout/stderr/OP開始通知をそのまま使う。M12の捕捉・コード参照に進む際に所有権とpadの配置を見直す。未実装の引数・例外巻き戻し・循環参照回収を実現済みとは説明しない。

## ユーザー指定と今後の記録方法

各段階で、Z80 の機能を採用・変更したら次を追記し、当該段階の実施記録と設計判断からリンクする。

1. どの Perl の処理に使ったか。
2. 命令・レジスタ・フラグ・アドレスの具体的な役割。
3. その方法を選んだ理由と代案。未測定の速度差を断言しない。
4. 該当ソース、段階・コミット、再現入力、試験・トレース・T-state・使用量。
5. 未使用の機能とその理由、現在の制約、今後変更する条件。

終盤に、ソース解析→OP 構築→実行→出力という流れに沿って、命令例・メモリ図・実行例を含む説明に編集する。今は全章の完成を装わず、検証できた事実を蓄積する。Z80 を説明するためだけの機能追加はしない。

## M8 時点の題材

| 項目 | 現在確認できる使い方 | 根拠 |
| --- | --- | --- |
| IX と `(IX+d)` | 実行時は現在の OP の先頭。解析時は文法規則の右辺の parser frame または生成中の OP を指す。kind、handler、next、operand、行番号をオフセットで読む/書く | [runops](../runtime/shared/scalar-runtime.inc)、[式の意味処理](../runtime/shared/expression-actions.inc)、[OP 確保](../runtime/shared/compiler-support.inc) |
| HL・DE・BC、A とフラグ | 16ビットの値・アドレス計算、コピーの長さ、文字出力、符号判定・carry による桁処理などに使う。各ルーチン単位で具体化する | [算術と値](../runtime/m3-values.inc)、[符号付き比較](../runtime/m4-values.inc) |
| CPU の SP と Perl 側のスタック | CALL/RET と PUSH/POP の CPU スタックとは別に、parser・値・scope の領域とポインタを持つ | [配置](../runtime/shared/base.inc)、[補助状態](../runtime/m3-abi.inc)、[M8 使用量](development/m8.md) |
| 間接ディスパッチ | OP の handler アドレスを読み、`CALL call_handler` → `JP (HL)` で呼び出す。handler が返した次 OP ID を runops が解決する | [runops と call_handler](../runtime/shared/scalar-runtime.inc) |
| LDIR | 状態初期化、parser の意味値や SV のコピーに利用する。ホストで処理を肩代わりしない | [source parser](../runtime/shared/source-parser.inc)、[式の意味処理](../runtime/shared/expression-actions.inc)、[値コピー](../runtime/m3-values.inc) |
| 乗除算・十進表示 | シフトと加減算による乗除算、減算による十進桁の生成。16ビット折り返しと負数の除算は言語仕様の規則に従う | [算術・整数表示](../runtime/m3-values.inc)、[独立期待値と実行順の試験](../tests/m8/expressions.test.mjs) |
| OUT と I/O | F0=stdout、F1=stderr、F2=終了、F3/F4=OP ID、F5=段階、F6/F7=token/reduce の観測。接続側が出力サイクルを受け取る。装置はポートの下位8ビットをデコードする | [I/O 定数](../runtime/shared/base.inc)、[parser 観測](../runtime/m3-abi.inc)、[pin 接続](../tools/shared/pin-machine.mjs) |
| 割り込みと停止 | 起動時に DI。現行接続は INT/NMI を与えず、割り込み handler を使っていない。終了通知を OUT して HALT。Web の停止・ステップはホストが CPU の tick を進める範囲を制御する | [起動と終了](../runtime/shared/scalar-runtime.inc)、[pin 接続](../tools/shared/pin-machine.mjs)、[Web session](../web/session.mjs) |

### IX の観測で説明できること

2026-09-25、Web console で IX が頻繁に変わることについて質問を受けた。実行中は OP ごとに IX を設定し直すため、while では同じ一連の OP アドレスを巡る。解析中は parser frame と新しい OP を切り替えるので、指す領域自体も変わる。

M8 の OP は16バイトで、先頭は0x7800。kind は +0、handler は +2〜3、next は +4〜5、operand は +10〜11、行番号は +12〜13。IX を保持したまま HL/DE を計算に使えるという構造を、実行トレースと合わせて説明する。これは「全レジスタを最適に使い切った」という主張ではない。

## 一次資料と発表へのつなぎ方

Z80 の命令・フラグ・タイミングの意味は Zilog [Z80 CPU User Manual UM008011-0816](https://www.zilog.com/docs/z80/um0080.pdf) と実際のコード・試験を照合する。Perl の考え方は固定した5.44.0を参照する。[技術選定記録](design-decisions.md)、[発表計画](presentation-plan.md)、各段階の保存物を根拠として関連付ける。

割り込み・IN・IY・代替レジスタ等も終盤の確認対象とするが、未使用なら未使用と記す。将来の SV 所有権・文字列・sub/closure の追加によって役割が変わった場合は、当時の説明を消さず段階ごとの差を追記する。

## M9 で追加した題材：SV の保持と回収

[所有権の契約](m9-ownership.md)、[実測](development/m9.md)、選定理由 D040 を対応付ける。M8 のソースは `56641cc` で参照する。上の M8 節から共用ファイルへのリンクは現在のコードを開くので、当時の処理を確認するときは Git の該当版へ戻る。

| Z80 の使い方 | Perl の処理との関係 | 再現・根拠 |
| --- | --- | --- |
| `ADD HL,HL` を3回、`ADD HL,DE` | 動的 SV ID を8バイト枠のアドレスへ変換する。OP の binding ID とは別に解決する | `sv_pool_address` / `binding_slot` in [sv-ownership.inc](../runtime/shared/sv-ownership.inc) |
| `INC DE` と `LD A,D; OR E` | 16ビット参照数を増やし、0になったら書き戻す前に桁あふれ停止。言語の IV 演算の折り返しとは分ける | `sv_retain`。実際に65,534回 retain した後の overflow を [所有権試験](../tests/m9/ownership.test.mjs)で確認 |
| `DEC DE` と0判定、空き枠の payload | 最後の所有権を解放した SV を free list の先頭へ戻す。保持側が残る SV の値は消さない | `sv_release`。スコープ終了後42が残る→最後の release→同一枠再利用、512枠全解放の試験 |
| `PUSH/POP BC,DE,HL` | retain/release の呼び出し前後で参照IDや算術結果を保持する。IX は変更せず現在の OP を指し続ける | `sv_retain` / `sv_release` / `m9_pop_number`。フィボナッチのCPUスタック最大量は M8 の14 Bから22 Bへ増えた |
| `LDIR` の長さを8から6へ変更 | 代入でコピーするのは値だけ。末尾2バイトの所有数までコピーすると他の SV の寿命を壊すため除外する | `pp_sassign` in [m3-values.inc](../runtime/m3-values.inc)。自己代入、undef/IV/PVコピーと別々の更新で検証 |
| 値スタックと出力中の引数範囲 | pop で値を読んだ後 release、演算結果の確保時の所有権は追加カウントせずスタックへ渡す。出力中は引数範囲を処理側が所有する | [実行コア](../runtime/shared/scalar-runtime.inc)、[diagnostics](../runtime/m6-values.inc)。Web の `my $x=3;print $x,$x;` で refs 1→2→3→1を確認 |

確保・解放のために新しい I/O ポート、割り込み、IN、IY の用途は追加していない。観測は既存の OP 通知とメモリ読み出しを使う。Z80 側で SV を操作し、ブラウザは結果を読む。バンク切り替えの先行対応もない。

この方式の代償としてフィボナッチ10項の実行部分は378,196から591,216 T-stateへ増えた。全体の1,157,844→1,466,066には初期化・解析も含む。試験時のトレース OUT は有効なまま。一般の Perl プログラムの平均速度を表す測定ではない。

## M10 で追加した題材：文字列を組み立て、共有し、回収する

[実行契約](m10-strings.md)、[実測](development/m10.md)、D041・D042と対応付ける。M9 のソースは `7a39ac0`。現在のコードの最適性を主張する記録ではなく、どの処理をどの命令で実現したかの根拠である。

| Z80 の使い方 | Perl 側の処理 | 根拠と確認 |
| --- | --- | --- |
| HL/DE/BC と `LDIR` | 引数を長さ計測とコピーの2回走査し、完成した連結・引用文字列を作る。HLが読取元、DEが書込先、BCが長さ。長さ0ではLDIRを呼ばない | [string-values.inc](../runtime/shared/string-values.inc) の `m10_join`。保存後に元変数を変える試験、空文字、4092B境界 |
| `ADD HL,BC` のcarryと `SBC HL,DE` | 文字列長の桁あふれと最大長4092Bを検査する。IVのwrap規則を長さへ流用しない | `m10_measure`、`pv_alloc`。4094Bは通知38。構築前に止める |
| 16ビットのアドレス計算と物理順の走査 | 可変長blockをfirst fitで探し、残りを分割する。解放時は隣接した空きを併合する | [string-heap.inc](../runtime/shared/string-heap.inc)。全block境界と所有者照合、断片化の容量失敗、全解放後4096B |
| `INC DE` / `DEC DE` とゼロ判定 | PVを持つSVの個数を数える。SV自体へのスタック参照数と分ける | `pv_retain_value` / `pv_release_value`。Webで異なる二つのSVはrefs1、共有bufferのSV所有数2。最後に使用0 |
| `PUSH/POP` による保存 | 代入のcopy元・先とSV IDを保ちながら、retain→旧値release→6Bコピーを行う | [m3-values.inc](../runtime/m3-values.inc)。自己代入・自己連結・コピー元上書きでも値を失わない |
| `BIT 7,H`、符号反転、繰り返し減算 | -32768〜32767を十進文字列へ変換し、6Bのscratchで連結へ渡す。出力ポートへ直接送らない | `m10_iv_view` / `m10_iv_digit`。両符号・桁境界を固定Perlと比較 |
| Aによる字句状態、16ビットの深さカウンタ | q/qqのbrace入れ子、展開名とliteral部分を区別する。lexerがQSTART/部分/QENDを生成し、parserがOPを組む | [string-lexer.inc](../runtime/shared/string-lexer.inc)、[string-actions.inc](../runtime/shared/string-actions.inc)。未終端・開始行・escape・変数境界を比較 |
| IXを現在OPに保ったhelper呼び出し | INTERPOLATEはIX+10の部分数、CONCATは固定2個の引数を消費。結果をstackへ移し、`op_next` が次OPを読む | [string-values.inc](../runtime/shared/string-values.inc)。OPごとの所有数と実行順を試験 |

新しい I/O ポート・IN・IY・割り込み用途は追加していない。stdout の OUT も既存F0のまま。printが返す1はZ80内部のIVであり、ブラウザが成功値を注入するものではない。出力接続に失敗通知がないので、失敗戻り値は今回未実装とする。

フィボナッチはM9よりprint結果の生成・DISCARDが増え、OP実行591,216→638,814 T-state。新しい文字列サンプルではCPU stack最大26B、ヒープ最大32B。反復試験10/100/1000回でヒープ最大27Bのままという回収の実測と、処理コストの増加を両方示す。実機や一般入力の上界を測ったとは説明しない。

## M18：参照先の共有と解析・実行での領域共用

- SV_RVのpayloadは16ビットのSV ID。HL/DEでIDとSVアドレスを受け渡し、retain/releaseでコピー時と上書き時の所有数を管理する。配列拡張時のLDIRでベクタが移っても、参照先IDは変わらない。`runtime/shared/reference-runtime.inc`、[D059](design-decisions.md)。
- 添字OPはIXからフラグを読み、評価済みAV/HVを使って既存の要素処理へ入る。Z80のCPUスタックでコンテナの一時所有者を保持し、処理終了後にreleaseする。Perlの値スタックとCPUのCALLスタックは別の役割である。
- 表の上下バイトを別々のブロック列にし、SRL/RRとADDで同じ項目の上下を読む。元のsigned16を組み直すため、状態番号254を超えても値を切り詰めない。
- 解析中の0xD000以降を表、実行中はSV・call・pad退避に使う。解析専用の0x4000〜0x5000は実行中のヒープになる。SVプールの初期化を解析前からbootへ移した。メモリバンク、追加I/O、割り込みによる処理は導入していない。[D060](design-decisions.md)。
- 解放の再帰はCPUスタックを使う。参照数0からの連鎖にもSPと下限を比較する検査を入れた。50段の回収と100段の保護停止を、無制限のGCと説明しない。[D061](design-decisions.md)、[実測](development/m18.md)。

## M19：文字列の検査・切り出し・結合

- `CP (HL)`によるバイト照合と`INC HL`／`INC DE`でindexの候補を走査する。探索中の文字列をホストへ渡して検索させない。位置と比較残数は16ビットで保持する。
- substrの負の位置は符号bitと`ADD HL,DE`で末尾基準へ変換する。正の長さは残長と`SBC HL,DE`で比較してから加え、位置計算のoverflowを避ける。通常のIV演算の折り返しと、容量計算を分ける。
- `LDIR`は旧部分の保存、置換後のprefix・replacement・suffix、joinの完成バッファへのコピーに使う。BC=0ではLDIRを実行せず、65536回コピーする事故を避ける。
- IXは現在のOPを指し、index/substrの引数数を`(IX+10)`から読む。値スタックの所有者を保持して構築し、最後にreleaseする。最初のIV/RV/CODE文字列表現は既存の32 B scratchへ退避し、2番目の文字列化による上書きを防ぐ。
- 解析専用のloop/hash/argumentアクションを実行時ヒープと共用する領域へ移した。現行の容量を縮めず、バンクを追加しない。I/Oや割り込みの新しい利用はない。stdout/stderr/終了通知は既存のOUT経路を使う。
- 採用理由はD062〜D064、容量・時間・所有数の実測は[M19記録](development/m19.md)。検索方式の最速性やUnicode互換は主張しない。

## M20：リストのブロックを反復して実行する

- IXは現在のOP、IYはmap/grep/sortの32 B制御フレームを指す。IYの相対アドレスで入力AV・退避binding・位置・結果AVを扱う。subから戻った後はフレームを解決し直し、Z80のCALLスタックにPerlの反復状態を積み続けない。
- LIST_STEPが次のブロックのOP IDをHLで返し、共通runopsへ戻る。比較も通常のOP列なのでブラウザの「次のOP」で追える。JavaScriptに比較を委譲しない。
- sortの交換はSV IDをBC/DEへ読み出し隣接2セルへ書き戻す。参照数を増減せず、vector内の所有者の位置だけを変える。同値では交換しない。数値の符号とゼロを調べ、負数の順序をunsigned扱いしない。
- 標準sortは文字列順序helperを共有する。IV/RV/CODEの文字列化scratchが上書きされる問題を、既存の最初のビューの退避規則で防ぐ。
- 解析表とアクションのポインタ表を別配置にし、実行開始後に不要になる領域をヒープ等として利用する。OP・SV・ヒープ・制御スタックの容量は縮めていない。
- 新しい割り込み・I/Oポート・バンク機構は使っていない。stdout/stderr/終了通知とOP traceは既存のOUT経路。理由はD065〜D067、実測は[M20記録](development/m20.md)。

## M21：統合例で命令とデータの接続を観測する

新しいCPU命令の使い方を追加した段階ではなく、既存の機構を同時に使う受け入れ段階。処理系はM20 ABI20。

- [records.pl](../examples/m21/records.pl)のsort比較とmap callbackは、IXで現在OPを読み、IYの制御フレームとsubの呼出フレームを経由して共通runopsへ戻る。比較・加工をホストで計算していない。ソース、トークン、reduce履歴、OP tree、OP traceを[integration.json](development/results/m21/integration.json)に保存する。
- 解析段階と実行段階の領域共用により、単一プログラムの容量を確保してきた。一方、将来の実行途中のrequireでは解析用領域が再度必要になる。これはZ80の命令数や状態番号の制限とは異なる、現在の配置設計に由来する課題。[CPANとの差分](m21-cpan-gap.md)へ記録した。
- SV/CODE/PVの所有数とCPUスタックの最大使用量を、sub・closure・AV/HV/RV・map/grep/sortを同時に使った入力で測る。実測値は[M21記録](development/m21.md)から参照する。ホスト時間をZ80のT-stateと取り違えない。
- 既存のOUTによるstdout/stderr・OP通知を観測した。新規I/O、割り込み、バンクの利用は追加していない。

## M21後の修正：解析中にもZ80 OPを評価する

定数式はparser reductionで検査し、実行列のハンドラを`CALL`→`JP (HL)`で呼び出す。IXは通常のrunopsと同じOPレコードを指し、VALUE_BASEの値スタックも再使用する。FOLD_ACTIVEが有効な間、sv_alloc/pv_allocは定数領域へ確保する。これにより、解析中の4000..5000のコードやD000..E800の表を動的データで破壊せず、同じ16ビット演算・文字列処理で結果を作る。

定数subはunitフラグのBIT/SETで識別する。unit+6は解析中の定数IDから実行時のCV所有ポインタへ用途を変えるため、DJNZで全unitの該当欄をクリアする。静的SV+6の属性を使い、引数・反復の入力で必要なときだけSVをコピーする。動的SVの参照数と混同しない。

実演候補は`sub BAR {43}`と`sub BAR (){1+6*7}`のOP tree、`substr("ab"."cd",...)`のreadonly診断、引数として渡す場合の可変コピー。追加の割り込み・I/O・バンクは使っていない。[契約](constant-folding.md)、[理由D070・D071](design-decisions.md)、[実測と制限](development/constant-folding.md)からたどれる。

## 総点検修正で変えた使い方（ABI21、2026-09-29）

[契約](review-corrections.md)、[D072〜D078](design-decisions.md)、[実測](development/review-corrections.md)に対応する。命令の仕様は上記Zilog一次資料、値・名前の意味は固定Perl5.44.0を参照する。

| 工夫 | 実際の命令・状態 | 根拠と代償 |
|---|---|---|
| 近い分岐を短くする | 同条件のJPをJRへ置換。無条件/Z/NZ/C/NCだけを対象にし、assemblerが最終相対距離を検査する | JRは2 B、JPは3 B。値・flagsは変えないがT-stateは変わる。P/M/PE/POや間接JPを同様には置換しない |
| 平坦listへ追記する | IX/IYでLISTの末尾子と実行末尾を読み、nextとsiblingを別々に接続する | MARK消費が平坦要素数に比例しなくなる。文脈境界は残す |
| 解放をループで進める | DEC後の0を判定し、SV+6を待ちリストの次IDへ転用する。外側が取り出すまでpayloadを残す | 150段のAV/RVはCPU最大40 B。Perlの参照数による解放を維持し、循環検出を追加したわけではない |
| 入れ子substrでscratchを保護する | `substr-alias-state.inc`でEXXとEX AF,AF'を使い、46 BをPUSH/POPする | 主BC/DE/HLとIX/IYを保持し、戻りアドレスを別AFへ一時退避。別レジスタ使用中は他helperを呼ばない。DIの現行契約が前提。入れ子に応じCPU領域が必要 |
| 静的PVを前へ詰める | 元のアドレスの小さい順にHL=source、DE=destination、BC=lengthでLDIR | 未コピー領域を壊さない方向で移す。ゼロ長はLDIRへ渡さない。SV ID順では再利用後のバッファ順が逆になるため不適切 |
| 表をbit単位で保持する | yyr2のnibbleとyytable高位の2 bitをshift/rotate・maskで復号し、16ビットの表値へ戻す | 表の値の上限を狭めず、実際の値域を生成時に検証する。全表値をZ80 readerで再照合。読み出しの命令数は増える |
| 解析と実行で状態欄を使い替える | C976/C978は解析時の空き枠接続、実行開始時に初期化して解放待ちへ転用 | 同時に使わないという段階契約が前提。将来requireの再解析ではそのまま共有できない |

IXは現在のOP、SV、コンパイラ中間レコードのindexed accessに引き続き使う。IYは制御フレームや走査対象に使う。CPUのSP、Perlの値スタック、parser、MARK、call/loop/pad退避は別々の構造で、CPUのPUSH一つをPerl変数宣言と同一視しない。

I/Oはstdout/stderr/終了/観測のOUT、停止はDI/HALTを継続する。IN・EI・割り込みハンドラ・メモリバンクは今回追加していない。以前の「EXX未使用」は総点検前のlistingの記録であり、ABI21には適用しない。実機と別CPU実装での照合は未実施。

## B0：メモリバンク試作（2026-09-29）

[B0契約](memory-bank-b0.md)、[実施記録](development/bank-b0.md)、D085/D086に対応する。以下はZ80試作での利用。現行Perlのlexer/parser/runopsの移行はこれから行う。

| 命令・レジスタ | 試作で行う処理 | 実測・制約 |
|---|---|---|
| IN/OUT | 現在のページ選択を読み、下位/上位byteを順に書く | 各OUTの中間状態が実際に見える。ホストのatomic更新はない |
| EXX / EX AF,AF' | 行先の記述を読む間は引数を、復帰中は戻り値を主レジスタから退避 | 全256通りのflagsで照合。別レジスタは呼出をまたぐ保持先にしない |
| PUSH / RET | 常駐復帰先と行先を積み、主レジスタを保ったままRETで別bankへ入る | 通常のCALL直後に4 Bの記述を置く。汎用2窓の空RET往復は743 T-state |
| IX/IYとCPU SP | 比較用入口ではIXでフレームを読み、ID表引きではIYでIDの桁を読む。CPUスタックは常駐RAMに置く | 既存substrの退避helperはスタック残量を変えてRETするので、bank入口では包まず常駐させる |
| LDI / LDIR | 両側の境界と残量をZ80で比較し、ページ内のまとまりを転送 | 4097 BはLDI方式348734 T、LDIR方式88179 T。0長をLDIRへ渡さない |
| ADD HL / DJNZ | IDの1byteを4倍して表の項目へ進み、4段を引く | 32 bitは1196 T、16 bitの比較案は680 T。allocatorや表の異常検査はB3 |

I/Oの実アドレスは上位byteも記録し、装置の下位8ビットの選択とは区別する。試作はDI、割り込み入力なし。NMIをDIで止めたとは説明しない。永続snapshotは検証した命令境界だけを対象とし、getState/loadStateで命令途中が復元できるという前提を置かない。

## B1：Z80バスから単純なページ選択レジスタへ接続する

[B1記録](development/bank-b1.md)・D087。IN/OUT、絶対アドレスのLD、窓の末端からの16 bit読出しを実CPUで検証した。低位・高位のOUTを順に出すため、255→0→256の中間値も実際の読出し先になる。誤って実行中のコードを切り替えると、次の命令は変更先から取られる。装置による保護や復旧はない。

1 T-state単位のpauseでもWR取引は1回だけ反映し、IN取引の読出し値を保持する。snapshotは割り込みなしの命令境界へ限定する。全16窓の両端とNode/ブラウザ用bundleの一致は試験済み。現行Perlのバンク移行はB2以降であり、B1の装置試験と混同しない。

## B2：CALL/RETとレジスタ交換をバンク間の復帰へ使う

[B2記録](development/bank-b2.md)・D088/D089。常駐gateがCALL直後の4 Bを行先として読み、EXXとEX AF,AF'で主レジスタを保存している間に、INで旧配置を取得しOUTで順に変更する。行先をCPUスタックに積み、RETで主レジスタを保ったまま入る。戻り先は常駐コードで、復帰時に旧配置を戻す。

末尾JP用のgateは現在のフレームを増やさず、行先だけを変える。そのため、同じページ内のCALLにも復帰情報を用意する。条件付きRETを含めてAFの全256値、再帰、複数ページからの戻りを実測する。JRは配置による距離の変化を避けてJPへ、DJNZはフラグを変えない局所分岐とJPへ組み替える。

途中のページ番号が見えている間もCPUは常駐命令を実行し、CPUスタックも常駐RAMだけへ書く。変更中の2000〜3FFFを参照しないことをバストレースで確認した。ROM内のtable readerを呼び出す場合も同じgateを使い、全Bison要素をZ80で読んで原表と照合した。

従来コードの「戻りアドレスをPOPして親を飛び越える」処理を、増減結果とデリファレンス字句解析で明示分岐へ直した。scratchをCPUスタックへ残す対だけは常駐させ、直接CALLする。リンカは482入口のPUSH/POP経路を検査する。割り込みは有効化しておらず、I/O機器によるatomic反映も行わない。

## B3：bitmap、32ビット計算、ページをまたぐLDIR/LDDR

[B3契約](memory-bank-b3.md)・[実施記録](development/bank-b3.md)・D090/D091。ページのbit位置はSRL/RRとANDで求め、ページ内の空き枠をZ80が探索する。小レコードのoffsetはclassに応じたADD HL,HLで計算する。1024 BのID表はキーを1byteずつ読み、4倍したoffsetから次の物理位置を取得する。

32ビットの長さ・位置・参照数は16ビット2語を用いる。ADD/ADCとSUB/SBCのcarryを接続し、IVの16ビット折り返しとは異なり、範囲外と桁あふれをエラーにする。65,535→65,536の参照数、32ビット上限での拒否、65,537 Bの転送を実CPUで確認した。

転送は入力・出力を別の窓に写し、両者のページ残量と全体の残量を比較してBCを決める。同じバッファ内の後方への重複コピーはLDDRで末尾から、他はLDIRで先頭から処理する。0長でBC=0の反復転送を実行しない。窓5の表引きが窓6/7の転送先を変えず、最後にINで保存した選択値をOUTで戻す。

カーネル2,959 BはROM `8012–8013`へ配置した。内部CALLは同じROMのまま、外からの入口はB2の常駐gateを使う。公開処理の復帰でEXX/EX AF,AF'を使って結果を退避するが、その間に呼ぶのは別レジスタを触らない小さなmap helperだけである。代表測定のCPUスタック最大は34 B。割り込み入力は引き続きない。ページの一括切替や自動巻き戻しを装置へ追加していない。
