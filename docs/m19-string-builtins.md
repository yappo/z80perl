# M19：文字列の検査と切り出しの契約

**これはM19時点の契約。** 現在は[ABI21](review-corrections.md)で2/3引数substrの代入先・引数・foreach・参照経由の更新にも対応する。末尾の対象外・未検証の記述はM19当時のもの。

参照版はPerl 5.44.0、ABIは19。[M18](m18-references.md)へlength・index・substr・joinを追加する。lexer、parser、OP生成、実行処理はZ80命令。ホストはビルド・試験・観測を担う。[実施記録](development/m19.md)、[計画](post-m12-implementation-plan.md)。

## 対応する構文

```perl
my $a = "abcd";
my $b = $a;
my $old = substr($a, 1, 2, "X");
print $a, ",", $b, ",", $old; # aXd,abcd,bc
print length($a), index($a, "X");
print substr($b, -2), substr($b, 0, -1);
my @parts = ($a, $b, $old);
print join(" / ", @parts);
```

| 関数 | 引数の文脈と結果 |
| --- | --- |
| `length EXPR` / `length(EXPR)` | scalar。undefならundef、それ以外は文字列化した長さ。引数省略・`length()`は`$_` |
| `index STR, SUBSTR [, POSITION]` | 各引数はscalar。最初の一致位置、不一致は-1。開始位置省略は0。負は0、末尾を超える位置は末尾へ丸める |
| `substr EXPR, OFFSET [, LENGTH [, REPLACEMENT]]` | 各引数はscalar。2・3引数は部分文字列、4引数は対象を書き換えて旧部分を返す |
| `join EXPR, LIST` | 区切りはscalar、残りはlist。配列・subからのlist返却を展開。要素間に区切りを置く。要素がなければ空文字列 |

index・substr・joinも括弧付き／括弧なしで利用できる。固定引数の中の括弧付きcomma式はscalarとして評価する。lengthの複数引数は拒否するため、comma式を渡す場合は`length(scalar(1,23))`のように明示する。

文字列はASCII。UTF-8は追加しない。文字列を扱う引数は既存のIV/undef/CODE/RVの文字列化を使う。位置・長さの数値引数は既存のIV/undefのみで、PVからの数値変換は診断する。通常の算術は16ビットで折り返すが、バッファ容量計算は折り返さない。

## substrの境界と所有権

- 負のOFFSETは末尾基準。LENGTHの省略は末尾まで、明示的な0/undefは長さ0、負のLENGTHは末尾からその分を除いた位置まで。
- 範囲の一部が文字列と重なるときは重なる部分を返す。開始位置がちょうど末尾なら空文字。開始位置が末尾を超える、または指定範囲が開始より完全に前なら、読み出しはundef、4引数置換は通知53と`substr outside of string`で異常終了。
- warnings未有効の固定Perlに合わせ、範囲外の読み出しで警告を追加しない。pragmaの実装は後段。
- 置換対象は既存の変数、AV/HV要素、デリファレンス、引数の別名等につながる。subの返却値や実行時に生成する一時値も処理する。直接の読み取り専用定数への置換は通知50で拒否する。
- バッファを共有する別のSVは変更しない。新しいPVを作って対象SVの値を置き換える。参照経由で同じSVを見ている所有者には変更が見える。
- 元の文字列、返却する旧部分、新しい文字列が同時にヒープ上に必要な場合がある。最終文字列だけが収まっていても途中の確保で容量エラーになり得る。

## OPとZ80での処理

追加OPは88 LENGTH、89 INDEX、90 SUBSTR、91 STRING_JOIN。既存の制御フロー合流OP_JOIN=49と区別する。OPサイズ16 B、SVサイズ8 Bは維持する。index/substrはoperandに引数数、joinは既存のMARKを使う。結果を確保し終えるまで値スタックが引数を所有し、完了時に全引数をreleaseする。

indexは候補位置ごとにバイト比較する。joinは全長を計算して一度確保し、次の走査でコピーする。substrは切り出しと置換後のPVを別々に作る。IV等の文字列化に使う小さなscratchは最初の値だけ保護し、次の文字列化で上書きしない。技術選定はD062〜D064。

M18の単一メモリマップを継続し、解析専用のアクションを解析中だけ使う領域へ移す。ソース4096 B、ヒープ4096 B、SV512個、OP512個を維持する。バンクは追加しない。

## 既知の差・対象外

`print substr("ab"."cd",1,2,"X");` は固定Perlが定数の連結を解析時にまとめるため読み取り専用エラーとなる。一方、M19時点では連結OPを実行して可変の一時値を作るため`bc`を返す。M19時点では定数畳み込みによる読み取り専用属性の再現が未実装で、この入力は一致比較に含めなかった。2026-09-27のユーザー依頼で[定数畳み込みを修正](constant-folding.md)し、現在は読み取り専用エラーを検査する回帰試験へ変更した。変数へのコピーと実行時の一時値の可変性も別途検証する。

`substr(...) = ...`という代入先形式、substrの遅延lvalue、正規表現、split、sprintf、Unicode、pragmaは対象外。固定Perlと全診断文が同じとは主張しない。新しいcheckout・実機Z80での検証は未実施。
