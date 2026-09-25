# M11: 名前付きサブルーチン（ABI 11）

参照する実装・文書・比較実行は Perl 5.44.0。M10 は `45de754` にコミット済み。ユーザーは M10 のコミットを先に行った後の M11 開始を承認した。M12 の捕捉・コード参照は含めない。

## 構文と範囲

`sub name { ... }`、引数なしの `name()`、式中の呼び出し、`return expression` / `return` / `return()` を扱う。返すのは単一スカラー。宣言名は既存ASCII識別子（予約語を除く）。引数・prototype・signatures・`@_`・裸の呼び出し・コード参照は未対応。裸ブロックもM12に残す。

名前付きsubは解析時に登録する。呼び出しが定義の前にあってもよく、if/whileの未実行部分・別のsubの中にある定義も登録する。同名subの最後に完了した定義を採用し、strict/warningsを暗黙に有効化しない。変数とsubの同じ名前は独立した名前空間。定義による通常の実行OPは作らない。

呼び出しごとに、その定義に属するpadのSVを退避して空にする。myは実行時に新しいSVを作る。再帰から戻ると以前の呼び出しのSVを復元する。外側の可視myを参照しようとした場合は、globalに読み替えず解析時に未対応として拒否する。宣言なし変数のglobalへの接続は従来どおり。

## 戻り値と文脈

- 明示したreturnはif/while内からも現在のsubを抜ける。返すスカラーを確保してからcalleeの一時値・pad・scopeを後始末し、呼び出し元の計算途中の値を保つ。
- 空return/空subはスカラー文脈ではundef。値を捨てる呼び出しでは実際の返却値を保持しない。現行の式文DISCARD接続のため、void呼び出し完了後のスタックには共有undefを一つ置く。
- returnがなければ最後に実行した文の値を返す。式、my/代入、前置/後置増減、print/warn、if/elsif/elseを対象とする。後置増減は更新前の値を返す。未設定値の後置++は数値0、後置--はundefになる（固定Perlのpp.c、S_postincdec_common）。
- 偽のifにelseがなければ条件の偽値を返す。真の空ブロックはundef。比較で作る偽値は数値として0、文字列として空文字というPerlの真偽値の表示を持つ。IVの第2バイトbit0でこの形式を表し、算術・更新後は通常のIVへ戻す。これはPVから数値への暗黙変換ではない。
- Perlの `perlsub` は末尾がwhile等のループの戻り値を **未規定** としている。今回の固定Perlの実測も `while(0)` と実際に反復した比較条件では表示が異なった。M11は独自の戻り値を与えず、スカラー結果が必要なまま末尾whileから抜けた場合に通知44で停止する。明示return、ループ後の値の文、値を捨てる呼び出しは使用できる。
- 一般のlist/wantarrayは未対応。式の呼び出しはscalar、単独call文はvoid、subの末尾にあるcall文と単独callを返すreturnは呼び出し元のscalar/voidを引き継ぐ。

## OP・定義・実行フレーム

既存の表駆動parserをBison2.3の `perly-m11.y` へ更新する。追加OPはENTERSUB=30、RETURN=31、LEAVESUB=32。定義の本体は通常のmainの実行接続とは独立し、関数表のentry/rootから参照する。

| 領域 | 配置 / 内容 |
| --- | --- |
| 関数表 | 0xCE00〜0xD000、64件×8B。name ID / entry OP / root OP / 定義単位ID |
| 呼び出しフレーム | 0xCC00〜0xCE00、32段×16B |
| pad退避スタック | 0xC000〜0xC800。padのSVセルのアドレスと元のSV IDを4Bで保存 |
| sub状態 | 0xCB40〜0xCB90。現在のVALUE_FLOOR、各領域のポインタ・高水位、解析中の定義単位等 |

各フレームはreturn OP、呼び出し元VALUE_FLOOR、scope位置、pad退避位置、関数ID、最後の文のSV、scalar/void、末尾ループの印、呼び出したOPを持つ。再定義を別のレキシカルな定義として識別するため、padの+7に0=main、1〜255=解析した定義単位IDを持つ。関数表の名前IDとは分ける。

Z80 の SP はアセンブリhelperのCALL/RETに使用し、Perlの再帰そのものでは積み増さない。ENTERSUBは本体の先頭OPをrunopsへ返し、RETURN/LEAVESUBはフレームから読み出した復帰OPを返す。割り込み・I/O・バンクの追加はしない。

### 所有権

padから退避スタックへの移動・復元は同じ所有権の移動で、SV countを増減しない。calleeの値スタックはVALUE_FLOORより上だけを消費する。最後の文のスカラーはフレームがスナップショットを所有し、次の文の結果と置き換えたら古い値をreleaseする。返却前にスカラーを独立させ、PVの不変バッファはretainして共有する。callerの後続処理が同名globalを変更しても、既に返した値は変わらない。

returnでcalleeの全padをreleaseして退避値を復元し、scopeポインタを保存位置へ戻す。通常のLEAVEで既に外れたpadは0なので二重解放しない。callerの未消費オペランドとSV所有権は残す。die・その他の致命的エラーでは従来どおり巻き戻さず、呼び出しフレームも観測用に残る。再実行時はZ80が初期化する。

## 診断と容量

| 通知 | 意味 |
| ---: | --- |
| 39 | 未定義subを実際に呼んだ。Perlと同じ `Undefined subroutine &main::name called`＋位置 |
| 40 | sub外でreturnを実際に実行。`Can't return outside a subroutine`＋位置 |
| 41 | 呼び出し32段を超える |
| 42 | pad退避2048Bを超える |
| 43 | 関数64件または定義255単位を超える |
| 44 | 値が必要な末尾whileの未規定な戻り値 |

OP/pad/SV/文字列/解析スタックの既存上限も適用する。関数の定義数と実際の呼び出し深さ、予約領域と実測高水位を分ける。最終の測定・制限は [実施記録](development/m11.md)、理由は [D043・D044](design-decisions.md)。
