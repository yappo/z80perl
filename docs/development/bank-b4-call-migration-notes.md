# B4の次の接続：sub・引数・呼出し文脈の確認事項

2026-09-30。D106の関数情報・管理call frame・CALLREF/RETURN/LEAVESUB/WANTARRAY/ANONCODEと引数・末尾値を接続し、関数情報17件と準備済みOP52件が成功した。その後D107の名前付きsub・初回捕捉を実装し、追加23件を確認した。B4全体の完了条件と自律実施の承認は変わらない。以下では実装した所有者配置と、残るloop/parser等の接続を区別する。

## 現行実装から引き継ぐ意味

- `runtime/shared/sub-runtime.inc:pp_entersub`と`m12_enter_code`は、呼出し元OP、値stackのfloor、scope、pad退避、実行中CODE、末尾値、文脈、以前の`@_`を保持する。新方式でも呼出し中のCODE所有者が必要で、呼出し元変数を上書きしても実行中の本体を失わない。
- `argument-runtime.inc:m15_pack_range`は値コピーと引数の別名を区別する。引数の`@_`は存在する変数を同じSVで参照し、未存在AV/HV要素とsubstrは更新先を保持する。readonly定数と可変の一時値の扱いは、総点検の定数対応を含めて維持する。
- scalar/list/voidと動的文脈、wantarray、明示returnと末尾の式を扱う。`call32_record`/`call32_collect`で暗黙・明示の末尾値を保存した。COND_EXPRのmap用capture flag、WARNの末尾値、map/grep/sort内の文脈は後続の接続で必要になる。
- call/loop/MARK列は共有してよいが、復帰先ごとのfloorと所有者を管理する。returnは現在のsubまで巻き戻す。last/next/redoは、固定Perlと現行`loop-runtime.inc:m16_control_target`のとおり、対象loopまで途中のsubを抜ける場合もある。この差を同じ制限で塞がない。CPUのCALL列をPerl再帰の深さにしない。

## 名前付きsubの捕捉を通常の匿名subと混同しない

[M12契約](../m12-closures.md)と`closure-runtime.inc:m12_prepare_named`、`m12_capture_value`を確認した。名前付きsubは解析後に最終定義の固定CODEを作る。親がmain/名前付きsubなら捕捉対象の初回SVを用意し、親の最初の実行へ渡す。後の再宣言や次の呼出しで新しいSVを作っても、名前付きsubは初回SVを保持する。親が匿名subのローカルなら独立したundefを保持し、その匿名subの各実行と共有しない。

`DECLARE`は初回用padに値がある時だけそのSVへ初期化し、その欄を消費する。以後はfresh SVを作る。匿名subは生成時点の現在のbindingを捕捉する。準備済みOPで両方を検証した。既存の`tests/m20/closures.test.mjs`等と固定Perl比較を、新parserのsource経路へ接続して再実行する。

## すでにある管理部品と不足分

`code.inc`のCVは共通SVのtag 3、capture vectorの各要素はbinding IDとowned SV ID。CVはコンパイルunitを所有する。言語上のコード参照はRVからCVを所有する。`unit.inc`の+20は`function.inc`の64 Bレコードを所有するvectorになった。名前buffer・捕捉するbinding ID列・本体OP・親関数・定義位置を保持する。

名前付きCODEと初回値は、D107の環境・CV・実行文脈へ保持する。unitがmetadataとOPを保持し、CVがunitを保持する現在の向きを守る。unitからlive CVを強く持ち返さない。以後の変更もD108以降とB4記録へ根拠・代案・代償を記録する。

固定Perl5.44.0の`pp_hot.c:pp_entersub`・`pp_leavesub`、`pp_ctl.c:pp_return`、`pad.c:Perl_pad_push`を再確認した。対応箇所はD106を参照。


## D107で接続した名前付きsubの所有者配置

1. 関数名で共有global HVからRV→CVを取得する。変数のキーはsigilを含むため、裸の関数名と衝突しない。unitからlive CVを所有しない。ENTERSUBとCODEREFを同じ名前解決へ接続する。
2. 一つのunitの最終定義だけを準備するため、関数vectorを末尾から走査し、一時HVに未登録の名前だけを追加する。新しいunitの定義は前のglobal定義を置き換えるが、外部RVが所有する古いCVとunitは存続する。解析時の再定義警告/定数判定は別に扱う。
3. CVを全て作った後、名前付き捕捉を設定する。一時seed padでbinding IDごとに初回SVを共有する。bindingの所有関数が匿名の場合は、既存契約どおり各named CVへ独立したundefを渡し、匿名の実行instanceと結び付けない。
4. 初回SVを、rootの初回用padまたはそのbindingを宣言する現行named CVの初回用padへ振り分ける。親の名前が再定義されて別の関数になっている場合は、新しい関数へ古いbindingを渡さない。一時seed padを解放した後も子CVの捕捉が値を保持する。
5. CVの予約欄+28を初回用padの所有者にした。common SVの+24は解放待ちリンクなので使わない。unitとの管理上の強い循環は作らない。CV破棄時には初回用padも既存の反復解放列へ渡す。
6. 最初の呼出しは初回SVを新しい実行padへ共有し、CVから初回用padの所有者を実行文脈へ移す。frameの+48には呼出し元の未初期化分のpadを保持する。次の呼出しでは新しい値を作る。切替前の確保失敗ではCVの初回所有者を奪わない。
7. DECLAREとAV/HVの宣言は、現在の初回用padに値がある時だけそのSVへ初期値を代入し、初回用padからその欄を外す。同じ宣言の再実行はfresh SVを作る。匿名subは実行padから実際の現在値を捕捉する。

mainの宣言前のnamed呼出し、最初/二回目の親呼出し、宣言の再実行、兄弟、匿名の内側のnamed sub、再定義された古い親、AV/HVの初回値、未呼出しの親、途中の確保失敗を追加23件で検証した。別unitの名前上書きと古いCVの存続、新parserの関数・捕捉・畳み込みmetadata生成、WARN/DIE、loop/map/grep/sortとの復帰は残作業である。自律作業を継続し、成立しない条件が見つかった場合は理由と修正を記録する。

## 最新の検証と次の接続

名前付き接続後は全体868件と分割ROM部品233件が成功。その後の別unitでの名前上書きと古いCVの保持を含め、最後の空scalar return修正後にcall組79件が成功した。空の返却でもscalar文脈なら可変undef一時値を作り、literalや定数CVのreadonlyと区別する。dispatchは85/94。詳細と当時の測定はB4記録へ保存した。

その後D108〜D110でWARN/DIE、loop/map/grep/sortを接続した。OP+20の位置IDとunit+28の名前bufferから診断位置を取り、行番号は32ビットで扱う。DIEはbank gateの通常復帰で状態35を返す。last/next/redoは途中のsubを戻せる。COND_EXPR/WARN/ENTERのcapture flag、比較内RETURNとwantarrayも接続済みである。

全94種の入口を接続した版の全体1,034件と分割ROM部品233件が成功した。次の接続はparser/意味処理/定数解析と最終起動入口であり、prepared OPの結果だけで言語全体の移行完了とはしない。詳細は[B4記録](bank-b4.md)へ継続する。
