# M30: 呼出元と診断の基盤

## 目的と範囲

承認済みの長期計画に従い、Z80側でcallerの深さと詳細項目、`__FILE__`・`__LINE__`、診断に必要な特殊変数、`$SIG{__DIE__}`・`$SIG{__WARN__}`、その要素のlocal、空のdieによるPROPAGATE呼出しを実装する。CPUとASMは変更しない。

## 実施順序

1. 固定Perl 5.44.0の原本と実行結果から、普通のsub、匿名sub、eval、require、import、各実行時期の呼出元を検証する。ファイル名と行番号は生成時の位置を使う。
2. callerの詳細を管理フレームから取得する。呼び出された関数の名前、引数の有無、要求された文脈を、呼出元の状態と区別する。深さが範囲外の場合はscalarでundef、listで空リストとする。
3. 診断フックの呼出しと復帰をZ80の管理フレームへ接続する。warnの通常出力抑止、dieの捕捉・再送出、同種・異種フックの再入、フック内の例外とlocalの復帰を比較する。
4. 空のdieで例外オブジェクトのPROPAGATEを呼び、その戻り値と失敗を固定Perlと比較する。
5. 所有者、解放、保存復帰、CLI/Webの表示を検証し、原本の不足機能を再点検する。

pragma由来のcaller項目は将来のM40/M41へつなぐ。未実装の状態を単なる固定値で完成扱いしない。実装途中の制限は開発記録に明記し、M30の完了条件を縮めない。

## 一次資料と検証

固定原本`build/m0/reference/perl-5.44.0/`の`pp_ctl.c`（Perl_caller_cx・pp_caller）、`util.c`（Perl_invoke_exception_hook）、`pp_sys.c`（pp_die）、`pod/perlfunc.pod`と`pod/perlvar.pod`を参照する。参照プログラムもこの固定Perlで実行する。実測と仕様説明の違いは記録する。

長時間容量試験は通常の確認では実行しない。登録・確保・所有権の変更が容量経路へ影響する場合に必要性を判断し、既存の260ブロックを短縮した結果で代用しない。

## 実装する返却値と保存先

- `caller`の引数なしlistはpackage・file・lineの3項目。深さを指定したlistはsubroutine・hasargs・wantarray・evaltext・is_require・hints・warning bits・hint hashを含む11項目。scalarはpackageを返す。負または範囲外の深さはscalarでundef、listで空リスト。
- 普通のsub、匿名sub、ブロックeval、require、import、use/noに相当するBEGIN、各実行時期とそれを保護するevalを区別する。`__FILE__`と`__LINE__`は字句解析時に元の位置から定数を作る。先読み後の行を使わない。
- 特殊変数の格納には既存の共有global表を使う。`$@`は既存の例外処理と接続し、`%SIG`はmainの共有ハッシュとして扱う。対応するフックは`__WARN__`と`__DIE__`。OSのシグナル配信や特殊変数全般のmagicを実装する範囲ではない。
- `local $h{key}`は通常のハッシュ要素にも対応する。local中に元の要素の別名を更新した場合、元のSVの更新を保つ。元の要素が存在しなければ、復帰時に一時的なキーを削除する。
- 位置レコードは32 B、local保存行は16 B、call frameは64 B。ABI37の保存と観測を同時に更新する。

## 段階の境界

文字列evalはM38、pragma本体とwarning bits／hint hashの実設定はM40/M41で扱う。`$^S`などの追加の特殊変数、OSのsignal、Perlのmagic全般はこの段階の対応一覧には含めない。必要になった変数を普通の可変globalで代用しない。

構文エラーの本文と終了コードの数値は既存どおりZ80固有である。固定Perlとの比較はstdout・stderr・正常/異常終了を区別し、数値の終了コードまで等しいとは説明しない。
