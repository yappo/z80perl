# M29: 初期化・終了処理とno

## 目的と範囲

M28はmainの`6c50fb1`へコミットした。承認済み長期計画に従い、BEGIN・UNITCHECK・CHECK・INIT・ENDと一般の`no Module ...`をZ80で実装する。CPUとアセンブラは変更しない。

## 固定Perlの根拠

参照はPerl 5.44.0。取得済み原本の`pod/perlmod.pod`「BEGIN, UNITCHECK, CHECK, INIT and END」、`op.c`の特別な名前のCV登録、`perl.c`の`Perl_call_list`、`pp_ctl.c`のrequireによる解析とUNITCHECK実行を調べる。実行例でも順序・失敗・値の寿命を照合する。

| 構文 | 実行時期・順序 |
|---|---|
| BEGIN | ブロックの解析が完了した直後。後続の解析より先 |
| UNITCHECK | その解析単位の解析が終わった時点。登録と逆順 |
| CHECK | 最初の主プログラムの解析終了時。登録と逆順 |
| INIT | 最初の主プログラムの実行開始前。登録順 |
| END | プログラム全体の終了時。登録と逆順。実行中の未捕捉dieでも実行 |
| no Module LIST | 解析中にrequireを行い、Moduleのunimportへ引数を渡す。明示した空リストでは呼ばない |

実行開始後のrequireや追加入力で定義したCHECK/INITは実行しない。UNITCHECKはそのファイルごとに実行し、ENDは追加入力を含む全体の終了まで保持する。固定Perlの実行ファイルでは初回解析の失敗時にも登録済みのUNITCHECK・CHECK・ENDが動く入力があるため、実測した順序に合わせる。requireの失敗時には、その子単位の未実行UNITCHECKを捨てる。ブラウザの一時停止・強制停止・T-state上限をPerlの正常終了とは扱わない。strict/warningsのpragma本体はM40/M41で扱う。

## 実装方針

既存のuseは、Z80の解析処理を中断し、生成したOP列を既存の実行環境で実行してから解析へ戻る。BEGINもこの境界を使う。ブロック本体はCVとし、既存の引数・ローカル変数の退避・参照数・例外処理を使う。

後で実行するCVはZ80の管理領域に保持する。ホスト側で順序を計算したり、Perlの処理を代行したりしない。解析単位、実行段階、CVの所有者を区別し、保存復帰と所有者検査にも接続する。

## 確認項目

- 各段階の順序、入れ子、package、lexical変数の捕捉、void文脈、return。
- use/require/noの入れ子、読み込み済みのモジュール、import/unimport省略、追加入力。
- BEGIN/UNITCHECK/CHECK/INIT/ENDでの失敗と、未捕捉die後のEND。
- 解析中・待機中・実行中の保存復帰、確保失敗、全所有者の回収。
- CLI/Webの同じプログラム、OPとソース位置の表示。

## 具体的な形式と境界

`BEGIN { ... }`と`sub BEGIN { ... }`の両形式に対応する。他の四種類も同様。本文はvoid文脈で呼び、returnによる値は捨てる。名前付きsubの中に書いても、そのsubを呼ぶたびに登録するものではなく、解析した時に登録する。

一般の`no A;`と`no A qw(x y);`は、Aを読み込み、Aのunimportへクラス名と引数を渡す。`no A ();`は読込みだけを行う。unimportがない場合は呼出しを省略する。useと同様、バージョン指定の構文はM39、strict/warnings本体はM40/M41の範囲である。

固定PerlのCHECK中に読み込んだファイルのCHECKは、そのCHECK列へ追加される。一方、その時点で追加されたINITは実行しない。この境界を「初回主プログラムの解析が終わったか」と「本体の実行が始まったか」の二つで区別する。

END内で言語上のdieが発生しても、残りのENDを処理する。資源不足などの内部障害は実行を打ち切る。終了結果は従来のZ80固有コードを使い、Unixの終了status数値と同一であるとはしない。構文エラー本文も既存のZ80診断を維持する。

`${^GLOBAL_PHASE}`、`$?`による終了statusの操作、`exit`、`Foo::BEGIN`のような修飾名を使った特別なsub定義は今回の対応範囲に含めない。callerの詳細と特殊変数の基盤はM30以降の計画を参照する。

実行結果と検証範囲は[実施記録](development/m29.md)にまとめる。
