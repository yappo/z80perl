# M4：条件分岐とソースのブロック

2026-09-21。M4 の実行形式は **ABI 4**。参照 Perl は **5.44.0** 固定。実装範囲は if・elsif・else とそのブロック。while、裸のブロック、条件内の一般式は追加していない。[言語仕様](language-spec.md)を維持する。

## ファイルと既存段階の再現

- [perly-m4.y](../grammar/perly-m4.y)：M3 のスカラー文に条件・分岐・制御ブロックを加えた文法。
- [m4.asm](../runtime/m4.asm)、[m4-lexer.inc](../runtime/m4-lexer.inc)：Z80 lexer、表駆動 parser、キーワードと比較記号。
- [m4-actions.inc](../runtime/m4-actions.inc)：文の列・ブロック・分岐の OP 接続。
- [m4-values.inc](../runtime/m4-values.inc)：比較と分岐の Z80 handler。
- [m4-runtime.asm](../runtime/m4-runtime.asm)、[m4-abi.inc](../runtime/m4-abi.inc)：dispatch 表・追加定義。
- [shared](../runtime/shared/)：M3 から切り出した定義・runops・式の意味処理。M3 の値処理・名前解決 helper も共用。

M3 のコードを丸ごともう一組複製する方法を避け、変わらない箇所を INCLUDE で共有した。assembler 自体に機能を追加していない。M3 の機械語は保存済みのものと1バイトも変わらないことを回帰試験する。M2 の全 image と M1 runtime 部分も比較する。M4 の lexer/parser の入口は段階別に持ち、M3 はブロックを拒否する過去の実行対象として維持する。

## 文法と条件

```text
compound    : IF '(' condition ')' block alternative
alternative : empty
            | ELSE block
            | ELSIF '(' condition ')' block alternative
block       : '{' scope_enter sequence '}'
```

elsif を右側に続く条件分岐として構成する。最初に成立した枝を実行した後は、後続 elsif の条件も評価しない。else がなければ何も実行せず合流する。block 内も文の列なので、複数文・空文・空ブロック・ネストを扱う。`}` の直前とソース末尾のセミコロン省略も共通の sequence/tail 規則で扱う。

条件は以下だけに限定する。

- 変数一つ、文字列リテラル、符号付き整数リテラルの真偽。
- `$変数 == != < <= > >= 符号付き整数リテラル`。

条件の一般的な算術式、変数対変数、比較の連鎖、論理式、代入・宣言・増減、二重の条件括弧は受理しない。`else if` の代わりに `elsif` を使う。明示的な else ブロック内に if を書くことはできる。

比較記号は二文字を優先して読む。名前 `$if` 等は `$` の lexer 経路を使うのでキーワードと衝突しない。M3 の数値幅・ASCII・文字列規則を維持する。

## OP tree と実行用接続

OP レコードは16バイトのまま。以下を追加した。

| kind | OP | スタックと接続 |
| ---: | --- | --- |
| 17–22 | EQ / NE / LT / LE / GT / GE | 2値を消費、IV の0/1を一時 SV として積む |
| 23 | COND_EXPR | 条件値を1個消費。真なら next、偽なら operand の OP ID を返す |
| 24 | NULL | 分岐の合流点。値を残さず next を返す |

ENTER / LEAVE は M3 の15/16を使用する。kind・handler 対応の検査を拡張した。Perl 本体の番号・構造体配置とのバイナリ互換はない。Perl の `pp_cond_expr` は真に `op_other`、偽に `op_next` を返すが、こちらは **真=next / 偽=operand** と定義する。考え方を参照し、フィールドを同じだと説明しない。

```text
条件の実行入口 → 条件の値 → COND_EXPR
                               ├ 真 → ENTER → 本文 → LEAVE ────────┐
                               └ 偽 → else/次のelsif/合流点       │
                                           └──────────────────────┤
                                                               NULL → 次の文
```

木の root は COND_EXPR、その子の兄弟列を「条件の root・真の block root・代替 root（あれば）・NULL」とする。block の root は ENTER、子は本文の文 root の列と最後の LEAVE。NULL を明示するため、各分岐の終点を個別に後から書き換えるリストが不要になる。

M3 の「単一の大域的な文リストへ、その場で追加する」方式では、内側の文が外側に混ざる。M4 では各文・block・compound が `first/last/root/last-root` を意味値として返し、sequence の還元でつなぐ。最上位 program の還元だけが IMAGE_ENTRY / ROOT_PRINT に書く。全体が accept されるまで runops を始めない。

`next` だけを辿った一本の列は、M4 の実際の実行経路ではない。実際に選んだ順番は Z80 の OP 開始通知の trace に残る。Web console は入口と真偽の接続先を表示し、選択した OP の next と木の接続を別に示す。

## 符号付き比較と真偽

比較は M3 の `sv_number` を使い、undef は0、PV は型エラーとする。読み取りで undef の保存値を変えない。左右の符号が異なれば負側を小さいとする。同符号のときだけ16ビット減算の結果を使い、等しい・小さい・大きいを判定する。この順序により、`-32768` と `32767` の減算の折り返しで大小が逆転しない。

条件用の `+INT` / `-INT` は、そのトークンが持つ専用の定数 SV の16ビット値を解析時に確定する。INT 以外を単項符号の後ろに許す一般式ではない。M3 の一般演算式は引き続き POSITIVE/NEGATE OP を使う。

比較結果は一時 SV。COND_EXPR は真偽を読み、値スタックが空になったことを検査してから一時領域を回収し、選んだ OP ID を返す。これにより ENTER の時点で式の値は残らない。真偽そのものは M3 の `sv_truth` を使い、undef、IV0、PV空、PV `"0"` だけを偽とする。

## 名前解決と寿命

`{` の後の空規則 scope_enter で M3 の compile-scope helper を呼ぶ。block の還元でそのスコープの宣言を不可視にし、外側に戻す。lexer は名前を intern するだけなので、次の token が先に読まれていても、その時点で間違った束縛へ固定されない。

- 条件は本文の `my` が可視になる前に解析する。
- if の本文に宣言した名前は、elsif の条件・別の枝・block 後から見えない。
- `my $x=$x+1` の右辺は以前の束縛を使う。
- 実行した block だけが ENTER/LEAVE を通る。LEAVE はその scope の pad だけをundefへ戻す。外側の pad/global への更新を巻き戻さない。
- 未実行の枝も解析・名前登録・構文と部分集合チェックを受けるが、代入・出力・型エラー・ゼロ除算は実行されない。

実行時エラーで停止した場合、その時点の scope stack は観測用に残る。正常に LEAVE を通ったという意味ではない。新規実行では別の初期化済みメモリを使う。例外からの復帰・クロージャ・参照は引き続き未対応。

## メモリと観測

[M3 の配置](m3-runtime.md#メモリ配置)を維持し、M4 の還元処理用 scratch として `CA00–CA4F`（80バイト）を追加する。parser フレームは16バイトのまま。ブロックや分岐の意味値は parser スタックに置き、現在還元中の情報だけを scratch へコピーする。Z80 の CPU スタックを再帰 parser に使わない。

Bison 2.3 の解析表は1,100バイト、還元 handler 表130バイト、102状態、衝突0。M3 の表より大きいが予約2,048バイト内。branch OP と NULL、各 block の ENTER/LEAVE が増えるため、ソースが短くても OP の上限に先に達する場合がある。

同じ `if(1){ ... }` を入れ子にした試験では17重が成功（parser最大1,968バイト、実行scope最大34バイト）。18重は parser 上限2,048バイトで停止する。他の式・文を含む場合に常に17重まで保証する値ではない。容量エラーは解析中に返し、生成途中の OP を実行しない。

バンク切り替えは追加していない。OP の二つの実行先は引き続き16ビットの ID であり、resident の実アドレスは resolve helper で取得する。将来のバンク導入時には両方の接続先も同じ解決方式を使う必要がある。
