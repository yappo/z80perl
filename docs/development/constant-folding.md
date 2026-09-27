# M21後：定数畳み込みとreadonly差の修正

## 依頼と原因

ユーザーは、M19以来のreadonly差を具体的に説明せず「1件」と繰り返していた点を指摘し、修正を依頼した。さらに定数subも今回扱い、`use`は未実装のままにするよう指定した。今回の作業はその修正であり、M22開始・コミット・pushの承認ではない。M21の未コミット成果を保持する。

「1件」は保存していた入力が1件という意味だった。影響がその入力だけに限定されるという調査結果ではなかった。今後の報告では入力・実際の結果・期待する結果・未調査範囲を明示する。

```perl
print substr("ab"."cd", 1, 2, "X");
```

固定Perl5.44.0は`"ab"."cd"`をreadonlyの`OP_CONST`に畳み込み、変更を拒否する。修正前のZ80は`OP_CONCAT`を実行して可変の一時SVを作り、`bc`を出力していた。定数式の評価と、得られたSVの属性の双方が不足していた。

## 実装と判断の根拠

[契約](../constant-folding.md)と[D070・D071](../design-decisions.md)に範囲・制限・配置を記録した。

1. parser reductionで安全な定数実行列を確認し、既存のZ80 OPハンドラで評価する。結果は定数領域へ保存し、親OPをCONSTへ置き換える。
2. 動的SVプールとheapは解析時に表・コードとして使用中なので、コンパイル時の確保先を切り替える。lexerの先読みTOKEN_VALUEを保存・復元する。
3. 定数のreadonlyだけでなく、PerlがSvPADTMPを引数時に可変コピーすること、不変の真偽値をコピーしないことを実装した。
4. 空プロトタイプ、定数subの呼び出し置換、定義時点、コード参照経由のreadonly返却、再定義の警告を追加した。通常のsubや明示returnをインライン化しない。
5. 単項`+`を同一の値・lvalueを返す処理へ修正した。元の「新しい数値一時SVを作る」挙動では、定数のreadonlyと文字列の扱いがPerlから外れるため。
6. folded callの行番号、空リストを数値として畳み込まないことを追加検証した。ゼロ除算や非対応の数値変換は、到達した場合の実行時エラーとして残す。

固定Perlの一次資料は、取得済み5.44.0の以下の箇所と、同じ実行ファイルによるB::Concise・実行結果を使った。

- `op.c` S_fold_constants（5076行以降）、結果のSvPADTMP設定とOP_CONST生成（5273行以降）、Perl_ck_svconst（16054行以降）。
- `regen/opcodes`のOA_FOLDCONST相当の`f`フラグ。length/joinは対象、index/substrは対象外。
- `pod/perlsub.pod` Constant Functions（1819行以降）。空プロトタイプ、明示return、定義時点、参照経由の違い。
- `pp_hot.c` pp_entersubのSvPADTMPコピー（6467行以降）、foreachとgrepの同様の扱い。
- `op.c` Perl_report_redefined_cv（16782行以降）、const_sv_xsub（16910行以降）。

`use constant FOO=>1`は固定Perlの参照OPを観察しただけで、Z80で対応済みとは説明しない。ユーザーが挙げた`sub BAR {43}`は呼び出しのまま残り、`sub BAR () {43}`で定数へ置き換わることを実測した。

## 検証

**1913 / 1913試験が成功**（CPU/ASM397、現行回帰1506、M21統合10）。追加の集中試験は64件。固定Perlとの一致比較は**1248件**（回帰1234、統合7、既存CPAN機能別入力7）で、追加集中試験中の比較58件を含む。M19のreadonly入力は一致する通常の回帰試験へ変更した。これはPerl全機能が一致するという主張ではなく、今回実行した比較群の結果である。

保存先は[summary.json](results/constant-folding/summary.json)、[集中試験の観測](results/constant-folding/constant-folding-observations.json)、[固定Perlの8つのOP観測](results/constant-folding/native-optrees.json)、[全試験TAP](results/constant-folding/tests.tap)、[統合試験](results/constant-folding/integration.json)。CPAN原本を固定Perlで使う6ケースは上記の一致件数に含めない。Z80での原本実行は引き続き未対応。

機械語SHA-256は`d264096cf06f9ce57b8c082a60944ea0da806cf7dffae970f2d713bcabd9084d`。M19の32件、M20の34件、M21の12件の保存成果物は、それぞれ既存manifestのhashと一致した。変更した実行入力と新しい成果物は今回のsummary・manifestへ別に固定した。

```sh
node tools/constant-folding/record.mjs --save
```

このコマンドはCPU/ASM、現行全回帰、M21統合例、既存CPAN差分調査、固定PerlのOP観測を再実行する。M19・M20・M21の保存成果は上書きしない。修正前のM21の1849件・1189一致比較・新しいcheckoutでの再現結果は当時の記録として残す。今回の修正後については、新しいcheckoutからの再構築は実施していない。

動的heapや共有・解放を確認する従来の試験では、リテラルだけの連結が定数化されて試験目的を満たさなくなる。そこで変数を含む同じ長さの文字列生成へ入力を変え、確保・解放・容量不足の検査を維持した。最適化に合わせて期待するheap使用量を0へ下げるだけの変更にはしていない。

## 発表用の観点

同じZ80 OPハンドラが「解析中の定数評価」と「実行時の通常評価」を担う。解析後にはADD/CONCAT等がCONSTへ変わり、runtime traceから演算が消える。一方でreadonly、引数時のコピー、通常の変数の可変性は別の観測点になる。定数subの`()`の有無でもOP treeと呼び出しフレームの違いを実演できる。

単一の64 KiBマップを維持し、ソース・OP・SV・heap・CPUスタックの容量を縮めていない。追加コードは既存領域の余地へ配置した。領域の余裕と今回の実測はbuild reportに残し、バンクは追加していない。

### 実ブラウザでの確認

更新したWeb bundleを既存のローカルconsoleへ読み込み、次の入力で「解析まで」→「次のOP」→「続ける」を実際に操作した。

```perl
sub BAR () { 1 + 6 * 7 }
print BAR(), "\n";
print substr("ab"."cd",1,2,"X");
```

解析時点で26 OPを確保。表示された木ではBAR呼び出しがCONST 43、連結がCONST "abcd"になり、解析直後の実行履歴は0件だった。ステップでOP #14 MARKへ進み、継続後はstdoutが`43\n`、stderrが`Modification of a read-only value attempted at case.pl line 3.\n`、終了通知50、949,259 T-stateになった。ブラウザにこの確認用入力を残した。

### コード配置の測定

| 領域 | 使用量 | 領域容量 |
|---|---:|---:|
| 常駐 0100..2000 | 7921 B | 7936 B |
| frontend 2000..4000 | 8192 B | 8192 B |
| 解析拡張 4000..5000 | 4040 B | 4096 B |
| 5000..6000 | 4041 B | 4096 B |
| 表と定数subの解析コード D000..E800 | 6087 B | 6144 B |
| F000..F800 | 1996 B | 2048 B |

Bisonは407状態・203規則・競合0。解析表自体5738 B、アクションポインタ408 B。frontend領域は今回の配置で上限に達したが、他領域の余地へ追加helperを分け、データ容量を変えずに構築できた。将来のコード追加が同じ配置で収まる保証はしない。次の変更時は具体的な超過量を測って配置を判断する。

**実装・検証は完了、ユーザー確認待ち。M21の変更と今回の修正は未コミット。M22・pushには進んでいない。**

## 2026-09-27：承認と総点検への移行

ユーザーが M21 と本修正の通常コミットを承認した。コミット前に14保存成果物のhash、733実行入力のfingerprint、diff checkを再確認した。次のフェーズを開始せず、開発全体の総点検とレポート作成へ進む。上記の確認待ち・未コミットは承認前の記録。
