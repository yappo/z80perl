# 総点検修正後の実行契約（ABI21）

2026-09-29、承認されたR0〜R9による変更。Perl **5.44.0**を参照する。[現在の入口](current-status.md)、[作業記録](development/review-corrections.md)、[修正計画](reviews/z80perl-2026-09-29/repair-plan.md)。

## 値の内容とreadonly

動的な比較・not・defined・exists・wantarrayの結果は、引数・foreach・map/grep・参照を通してもreadonlyを保つ。変数へ値をコピーすれば書き換え可能になる。0/1という数値自体を禁止する規則ではない。wantarrayのvoid結果はreadonly undefであり、未存在の引数要素とは区別する。

空プロトタイプの定数subが返す真偽値は、引数やforeachへ渡すときにPerlと同様の可変コピーを作る。直接の比較結果、直接のリテラル、畳み込んだ普通の式、定数subの結果を一律に扱わない。[定数契約](constant-folding.md)も参照。

## 更新可能なsubstr

```perl
my $s = "abc";
sub change { $_[0] = "X"; }
change(substr($s, 0, 1));
print $s;                    # Xbc
substr($s, 1, 1) = "YZ";
print $s;                    # XYZc
my $r = \substr($s, 1, 2);
$$r = "-";
print $s;                    # X-c
```

2/3引数substrの直接代入、引数の別名、foreach、参照による読み書きを扱う。対象は対応済みの変数・AV/HV要素・デリファレンス・引数等。4引数形式は変更前の部分文字列を返す既存契約のまま。

- 普通の値コピー `my $x=substr(...)` は切り出した値だけを保存する。
- 更新先を保持する値は元のSVを所有する。元のlexical scopeを出ても、参照が生きていれば更新先は生存する。
- 読むたびに元のSVから取り出す。負のoffset・lengthと省略lengthは末尾基準の意味を維持する。正のlengthは置換後の長さへ更新する。元変数を別途書き換えた後も同じ範囲規則で読む。
- 元のSVとは別にPVバッファを共有するコピーは変更しない。書き込み用の新しいバッファを作る。
- readonlyは従来どおり拒否する。直接の定数への代入先は解析時の未対応代入先、引数等から定数を変更するときは実行時のreadonly診断になる。全診断文の完全一致は主張しない。
- 入れ子のsubstrも扱う。固定Perl自体がSIGABRTとなる反復参照の1入力は一致数から除き、Z80側の正常停止・所有者・解放を別途検証する。入力は[作業記録](development/review-corrections.md)に記載する。

一般のmagic、正規表現、UTF-8、文字列から数値への暗黙変換は追加しない。

## 平坦listと参照の解放

カンマでつながる同一listの実行列に要素を追記する。list/scalarの文脈境界を消さず、空listやsubの返却値、左から右の副作用を保持する。65/128要素の配列と40組のハッシュは、平坦な列であることを理由にMARK上限へ達しない。本物の入れ子には有限のMARK容量がある。

参照数0のSVを解放待ちリストへ入れ、外側のループから子を解放する。AV/HV/RV/CODE/substrの深さに比例してCPUのCALLを積まない。未切断の循環は回収しない。ヒープ・SV数そのものが足りない場合は引き続き容量エラーになる。

## 字句と警告

未対応の `m/s/tr/y/qr` はquote-like演算子の位置で解析エラーとし、通常のsub呼び出しへ読み替えない。sub定義名、`\&name`、変数、fat commaの左辺、ハッシュキーでの同じ文字列の使用は保持する。既存のq/qq/qwにも同じ名前文脈の区別を適用する。

空プロトタイプと通常subの再定義では、pragmaなしの固定Perlと同じprototype mismatch警告を出す。必要なら、その後にconstant subroutine redefined警告を出す。前者は新定義の閉じ波括弧行、後者は定義の開始行を使う。

## ABIと解析中の再利用

レコード契約の変更を示すため **ABI20→21** とする。新しいMを開始した意味ではない。OP16 B・SV8 B・16ビットIDは維持する。

| 項目 | 配置・意味 |
|---|---|
| SV tag9 | 更新可能なsubstr。+2は8 B descriptorへのポインタ、+4は読み出しキャッシュSV ID、+6は参照数 |
| descriptor | target SV ID / signed offset / signed length / arity（各2 B） |
| tag9 flags bit0 | offsetが0へ移った後も負の末尾基準だったことを保持 |
| 静的SV tag255 | 再利用可能な枠。+6は次の空きID。生存SVの+6はreadonly等の属性、+7は解析中の一時mark |
| OP kind0 | 再利用可能な枠。+4は次の空きID |
| カンマLIST +10/+14 | 最後の子OP / その子の実行末尾。通常のoperandを持つ他OPには適用しない |
| C976/C978 | 解析中はSV/OP空きリスト。実行準備後は解放待ちSVと解放中flagへ使い替える |
| C97A/C97C | 定義末尾行 / 定数バイト列の最大使用位置 |
| CBC0..CBED | 文字列処理のscratch。入れ子substrがCPUスタックへ退避する |

成功した定数畳み込みの子OPを空きリストへ戻し、残るCONST OP、定数unit、字句先読み、parserの意味値が保持する静的SVを残す。parserスタックは全wordを保守的にmarkするため、たまたまIDと同じ数値があると不要な値が一時的に残る。一般の到達可能性解析や全未到達OP除去ではない。

非空の静的PVは個別バッファという現行不変条件に基づき、古いアドレス順に前へ詰める。ID再利用後はID順とバッファ順が一致しない。将来、異なる静的SVで同じ非空バッファを共有する場合はこの処理を改める。

`IMAGE_OP_COUNT` / `IMAGE_SV_COUNT` は確保した枠数の最大値。現在の生存数は `compileAllocation.liveOps/liveStaticSVs`、最大定数バイト量は `constantPeakBytes`、最終量は `constantBytes`として観測する。OP枠数から到達する木の大きさを推定しない。

## ホスト側の実行と記録

Webの実行上限は正の安全な整数T-stateで指定する。既定2千万。実行途中は変更できず、再実行時に反映する。ホスト上限・手動停止とPerlのdieを区別して表示する。これはZ80の実行時間予算であり、壁時計時間の保証ではない。

CLIとWebは `tools/shared/current-input.mjs` と `current-inspect.mjs` を共用する。ホストにPerlの意味処理を移さない。保存先は新規ディレクトリだけを受け付け、成功したコピーの最後にmanifestを作る。過去段階の保存結果は書き換えない。
