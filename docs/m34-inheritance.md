# M34: 継承と共通メソッド

## 承認範囲

M33をmainの`39a6863`へコミットして開始した。長期計画に従い、`@ISA`、既定の深さ優先・左から右への探索、多重継承、`SUPER`、UNIVERSALの共通メソッド、CODE参照をメソッドとして呼ぶ形式をZ80へ実装する。C3・mro.pm全体、AUTOLOAD・DESTROYはこの段階に含めない。

VERSIONの呼出しと取得を整え、比較可能な整数を検査する。小数・versionオブジェクトの解釈はM39の数値仕様判断へ接続し、対応していない値を成功扱いしない。

## 一次資料

- [Perl 5.44.0 perlobj](https://perldoc.perl.org/5.44.0/perlobj): 継承順、SUPERの起点、共通メソッド、CODE参照。
- 固定ソースの`mro_core.c`の`S_mro_get_linear_isa_dfs`、`gv.c`のメソッド検索、`universal.c`の`XS_UNIVERSAL_isa`・`XS_UNIVERSAL_can`・VERSION。
- `build/m0/reference/perl-5.44.0/perl`を使った同一入力の実行比較。

## 設計方針

探索はZ80で行う。現在の@ISAとCODEスロットを読むことで、親の入替え、local、型グロブ経由の変更、メソッド差替えを次の呼出しへ反映する。初期実装ではメソッド検索結果をキャッシュしない。変更通知を取りこぼして古いメソッドを呼ぶ構造を避け、必要な場合に測定に基づいてキャッシュを追加できる入口を分離する。

SUPERの起点は呼出しを書いたpackageであり、実行中のオブジェクトのクラスではない。既存METHOD OPのpackage情報を利用する。

共通メソッドも通常のCODE参照として取り出し、別名化・差替え・local・保存復帰を扱える形式にする。ホスト側で名前を判定してPerlの意味処理を代行しない。

## 受け入れ

菱形、多重継承の順序、循環、実行中の親変更、SUPER、CODE参照、isa/can/VERSION、既存メソッド呼出しを固定Perlと比較する。所有権、確保失敗、保存復帰、全回収、CLI/Webの公開例を確認する。失敗と修正後の試験件数は分けて記録する。

## 実装した構造

- `method-resolution.inc`は管理AVに探索順、幅8 Bの管理vectorに「クラス名のIDと次に読む親の位置」を持つ。探索中・探索済みのクラスをHVで区別し、菱形の共有祖先を一度だけ探索する。Z80のCALLを継承の深さだけ積む方式にはしない。
- メソッド検索では自身のCODEスロットを先に調べ、その後に既定のDFS、最後にUNIVERSALとその親を調べる。名前の正規化は既存の名前空間処理へ通す。
- `@ISA`のAVと要素SVにはflags bit 4で変更監視の印を付ける。変更したOPではbit 5も立て、同じAVや要素を参照するクラスと子孫の循環を検査する。別名を全て確認した後、正常・異常のどちらでも二度目の走査で変更の印を消す。通常のOPではこの走査をしない。コピーした値に監視の印は移さない。
- 循環の検出と、エラーに表示する名前は別に扱う。PerlのDFSには深さ100を超えた時の診断がある。Z80では循環を見つけた時点で止め、循環内の位置から診断名を計算する。正規の深い継承にも同じ深さの上限を設ける。
- `UNIVERSAL::isa`・`can`・`VERSION`は機械起動時に通常のCODEスロットへ登録する。CVのflags bit 6と+20の番号でZ80ルーチンへ分岐し、CODE参照・別名・local・差替えの寿命は既存のGV/GP/RVで管理する。定数式の評価専用環境へは登録しない。
- 空の`package A;`もpackage表へ登録する。一方、存在しないクラスへの`can`だけでpackageを作らない。
- ABI42。文法はM33と共通で、新たなOP番号は追加しない。既存METHODから継承探索へ接続する。表示にはnative CVの名前も含める。

## VERSIONと残る範囲

`VERSION`はクラス自身の`$VERSION`を取得する。比較する場合は0〜32767のIV、または同じ範囲を表す1〜5桁のASCII十進文字列に対応する。`"003"`を取得した結果も`"003"`のままで、数値化した`3`へ置換しない。負数、小数、versionオブジェクト、桁数・範囲を超える値は未対応エラーにする。これはVERSION内の限定的な変換であり、一般の暗黙の数値変換を追加したものではない。

今回登録する共通メソッドは`isa`・`can`・`VERSION`の3つ。`DOES`は未実装である。PerlのDOESはユーザー定義isaを呼ぶため、isaと同じ探索を直接実行する代案では正しくない。M35で動的な呼出しとその戻り先を整える際の接続対象として記録する。

C3、mro.pm全体、AUTOLOAD、DESTROY、過去に記録したpackage表全体の別名化は今回の対応に含まれない。未定義メソッドの既存の汎用診断文はM35のAUTOLOADと通常の探索失敗の区別と併せて整える。これらをPerl一致の成功件数には含めない。

## 試す

Webの「継承と共通メソッド」から[公開例](../examples/m34/inheritance.pl)を選ぶ。親のコンストラクタ、SUPER、isa/can、CODE参照によるメソッド呼出し、localによる親の一時的な変更を含む。

```sh
npm run build:web
node tools/bank/cli.mjs examples/m34/inheritance.pl
node --test --test-concurrency=3 tests/bank-b6/m34-*.test.mjs tests/bank-b5/m34-release.test.mjs
```

結果と修正途中の失敗は[実施記録](development/m34.md)へ分けて残す。
