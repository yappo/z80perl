# Perl を実現する Z80 の使い方：制作中の記録

作成日: 2026-09-25。開発終盤に、Z80 の命令・レジスタ・割り込み・I/O をどう使って Perl の処理を実現したかを説明する文書へまとめる。現時点では、そのための根拠と題材を失わないための記録である。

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
