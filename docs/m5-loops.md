# M5：while の実行経路と反復ごとの寿命

2026-09-22。M5 の実行形式は **ABI 5**。参照 Perl は **5.44.0**、Bison は **2.3** に固定する。[M4 の実行形式](m4-control-flow.md)に while を加えた。条件の範囲と変数規則は [言語仕様](language-spec.md)を維持する。

## 文法と実装

[perly-m5.y](../grammar/perly-m5.y) の compound に次の規則を加えた。

```text
WHILE '(' condition ')' block
```

- [m5.asm](../runtime/m5.asm)：Z80 lexer/parser の入口。M4 の入口を基に、while の意味処理と M5 の解析表を接続。
- [m5-lexer.inc](../runtime/m5-lexer.inc)：予約語表に while を追加。キーワード照合と比較記号のコードは M4 と共用。
- [m5-actions.inc](../runtime/m5-actions.inc)：ループの OP 接続を作る Z80 の還元処理。
- [m5-runtime.asm](../runtime/m5-runtime.asm)：M3/M4 と同じ handler 群。runops 自体に while 専用のホスト処理はない。

新しい OP kind は追加しない。CONST/PADSV/GVSV・比較・COND_EXPR・ENTER/LEAVE・DECLARE・NULL の組み合わせで表現する。ABI 5 は段階の識別で、M4 と同じ16バイト OP、SV・メモリ領域を使う。実行時の分岐をブラウザや Node が選ぶことはない。

## 木と実行用接続を分ける

```text
                     ┌─────────────────────────────────────────┐
                     ↓                                         │
条件の入口 → 値の取得 → 比較（あれば）→ COND_EXPR                │
                                      ├ 真 → ENTER → 本文 → LEAVE
                                      └ 偽 → NULL → 次の文
```

毎回、比較 OP だけではなく **条件の最初の値取得 OP** へ戻る。これにより変数の変更や型の変更も次の判定へ反映される。定数条件も同じ経路で再評価し、最適化による除去はしない。空の真の本体でも ENTER → LEAVE → 条件を繰り返す。

構文を表す child/sibling は循環させない。COND_EXPR の子を「条件の root → 本体 ENTER → NULL」という兄弟列にする。本体の最後の LEAVE の **next だけ**を条件入口へ戻す。compound が返す実行入口は条件入口、終端は偽側の NULL、木の root は COND_EXPR。M4 の sequence・if・block の接続処理をそのまま使って前後の文やネストへ接続する。

Web の木は child/sibling を表示し、反復で同じ OP ID が再び実行される様子は履歴に残る。M5 では分岐先に加えて各 LEAVE の next もボタンに表示する。if の LEAVE も表示するため、すべてがループの戻り先という意味ではない。過去時点の変数へ巻き戻す機能ではなく、変数表示は現在値。

## 名前解決と変数の寿命

解析時のスコープは M4 と同じで、while 条件を本文の宣言前に解決する。本文の my は次の条件評価からも外側の文からも見えない。同名でも別の pad として確保する。

実行時は、各反復で ENTER が scope ID を積み、DECLARE が対応する SV を undef にしてから初期値をコピーする。LEAVE が当該 scope の pad を解放状態へ戻し、scope ID を一つ取り除く。その後、条件の先頭へ戻る。`my $x; $x++;` は毎回1になり、初期化式付きの宣言も毎回評価される。`my $x=$x+1` の右辺は以前の束縛を読む。外側 pad と global への更新は LEAVE で巻き戻さない。

pad・OP・定数・名前表は全ソースの解析時に確保し、同じ反復で再利用する。PV のバイト列は不変で、コピーした SV は LEAVE 後も同じ定数文字列を参照できる。一時 SV は文と条件の終わりで回収する。1,000回の実測は [M5 記録](development/m5.md)を参照。

異常終了やホストによる途中停止では、その時点の scope を観測用に残す。例外から復帰する仕組みではない。新規実行は初期化したメモリから開始する。

## Perl との対応と相違

固定したソースの [perly.y](https://github.com/Perl/perl5/blob/v5.44.0/perly.y) の `bare_statement_while` と、[op.c](https://github.com/Perl/perl5/blob/v5.44.0/op.c) の `Perl_newWHILEOP` を参照した。Perl は条件と本体から OP_AND を組み立て、実行接続を条件側へ戻し、ENTERLOOP/LEAVELOOP と redo/next/last の接続も持つ。

今回は last/next/redo/continue、ラベル、条件内宣言、特殊な入出力条件を対象にしていないため、それらの loop context は追加しない。既存 COND_EXPR の真偽分岐と LEAVE の戻り接続で、合意した while を実装する。Perl の全 OP 配置や最適化と同一ではないが、handler が返した次の OP を runops が実行する構成を維持する。詳細な選定理由は [D030〜D032](design-decisions.md)。

## 容量と停止

追加のデータ領域はない。M4 の CA00–CA4F を還元処理中の scratch として使う。Z80 の CPU スタックにループ回数ぶんのフレームを積まない。Bison の解析表1,144バイトと還元 handler 表132バイト、107状態・衝突0。予約2,048バイト内。

ホストの T-state 上限は言語の終了処理と区別する。CLI と Web の既定は20,000,000、長い測定では明示的に60,000,000へ増やす。これは反復回数の上限でも、無限ループの自動判定でもない。有限のプログラムも予算を使い切れば timeout になる。停止時に exit 通知や言語の stderr を捏造しない。

実行履歴の保存は既定で先頭4,096件まで。実際の OP 数は traceCount で数え続け、traceTruncated で省略を示す。1,000反復の試験では実行21,013 OPなので、全履歴を保存したとは報告しない。これはホストの観測上限であり、Z80 の実行が4,096 OPで止まる意味ではない。

バンク切り替えはまだ実装しない。ループの戻り先も16ビットの OP ID として resolve helper を通る。将来のバンク対応では前進・分岐・戻りのすべてを同じ解決規則に保つ必要がある。
