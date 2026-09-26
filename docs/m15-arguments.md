# M15：引数と呼び出し文脈の契約

参照はPerl5.44.0。実装・検証済み、ユーザー確認待ち。[実施記録](development/m15.md)と[選定理由](design-decisions.md)を合わせて読む。

## 対応する構文

```perl
sub inc { $_[0]++; }
my $n=3;
inc($n);                    # $n は4になる

sub pair {
    my ($a,$b)=@_;          # 呼び出し元から値をコピーする
    if (wantarray) { return ($a,$b); }
    return $a+$b;
}
my @pair=pair(7,9);
my $sum=pair(7,9);
my $callback=sub { my $x=shift; return $x+1; };
print $callback->(3);
```

- `foo(...)`、`$callback->(...)`、`foo->(...)`。引数はlist文脈で評価し、配列を展開する。コード参照を先に評価し、その後で引数を評価する。
- 呼び出しごとに`@_`を作り、復帰時に外側の`@_`を戻す。`$_[i]`はその配列要素、`$_`自体は別のscalarである。
- sub内の裸のshift/popと`shift()`/`pop()`は`@_`を対象にする。sub外の引数省略形は`@ARGV`が未実装のため拒否する。明示した配列の操作は従来どおり。
- 変数・存在する配列要素は同じSVを参照する。単純コピーやmyリスト代入は値のコピー。`@_`全体への代入は以前の別名参照を外す。
- 定数への書き込みは通知50で停止する。計算結果は一時値として扱う。未存在要素は渡しただけでは伸ばさず、引数経由の書き込み時に作る。
- 明示returnと末尾式は呼び出し元の文脈を受け取る。listでは0個以上、scalarでは1個の値を返す。空returnはlistで空、scalarでundefとなる。
- `wantarray`/`wantarray()`はlistで真、scalarで偽（文字列表示は空）、voidでundef。sub外もundef。
- クロージャの`@_`は定義元の引数を捕捉しない。引数をmy変数へコピーして捕捉した場合はその値が残る。

prototypes、signatures、`&foo`による引数継承、任意の裸の関数呼び出し、`@ARGV`、lvalue sub、evalによる例外復帰は対象外。末尾whileの未規定の戻り値は従来どおり明示returnを促す。strict/warningsは追加しない。

## Z80のデータと所有権

ABI15。OP64をWANTARRAYとし、既存のENTERSUB/CALLREF/RETURN/LEAVESUBを拡張する。lexer/parser/OP生成/引数処理はすべてZ80で行う。

| データ | 形式と役割 |
| --- | --- |
| 呼び出しframe | 32B。先頭16Bは復帰OP、値スタック底、scope/pad退避底、CODE、最後の値、文脈、呼び出し元OP。+16は以前の`@_`の所有SV ID。残りは未使用 |
| 引数配列 | 通常のAVと同じ2BのSV IDベクタ。値スタックから所有権を移す。元の変数のSVをコピーしない |
| 遅延要素参照 | tag5の8B SV。+2は対象AVの所有ID、+4は添字。読み取りは要素を作らず、書き込みは現在のAVで保存先を解決する |
| 戻り値 | scalarはスナップショットSV、listはスナップショットを所有する内部AV。scope/pad/引数を解放後、値スタックへ返す。listを言語上の参照値として公開しない |
| `@_` binding | 予約ID513で現在の引数AVセルを参照する。一般のlexical捕捉表には入れない |
| 文脈 | frameは0=void、1=scalar、2=list。call OPはscalar/void/継承/listを指定。配列・LISTは静的list bit6と動的継承 bit5を持つ |

所有者のretain/releaseにはSV自身を解決する`resolve_sv_raw`を使い、値の読み取りは遅延参照をたどる`resolve_sv`を使う。読み取り対象のSVと、参照を所有しているSVを混同しない。書き込みは`m15_writable`で定数と遅延要素を判定する。

## 容量と診断

単一64KiBマップを継続する。追加コードは`0xF000..0xF800`、CPUスタックは`0xF800..0xFFFE`（2046B）。callは32段×32B、pad退避は1024B。その他のSV・OP・heap・source等の容量はM14を継続する。M14のCPUスタック4094B・pad退避2048Bから減っており、以前成功した深い解放や多数のpadを伴う再帰が容量診断になる場合がある。

この割当はZ80の総メモリの上限ではない。実際の用途で困った入力と使用量が揃った段階で再配置やバンクを検討する。今回、バンク用の参照形式やI/Oは追加しない。
