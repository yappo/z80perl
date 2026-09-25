# M12 後の計画のための参照調査

日付: 2026-09-26。実装計画は [M13〜M21](../../../post-m12-implementation-plan.md)。**ホストの Perl5.44.0 による調査であり、新しい Z80 機能の実装・検証ではない。**

## ユーザーの方向指定

調査後の決定: ユーザーが Class::Accessor::Lite を対象として選んだ。取得済みの0.08と原本hashを基準にする。M12と計画のコミット、その後のM13開始も承認された。下記の対象未定・未承認は調査時点の記録。

- 引数・配列・ハッシュを中心に言語を広げる。
- 将来は何らかの Pure Perl CPAN モジュールを動かしたい。対象は未定。
- strict/warnings は発表までの後段の目標。続く指定で「本当に最後の方の計画でいい」「今回の計画に含まれない」とされたため、M13〜M21 には入れない。前倒しの案は採用しない。
- この調査と計画作成を、M13 開始・commit・push の許可とは扱わない。

## 固定 Perl で実行した例

[reference-cases.json](reference-cases.json) に24件のソース、終了状態、stdout、stderrを保存した。保存後に全24件をもう一度実行し、保存結果と一致した。Perl はリポジトリの `build/m0/reference/perl-5.44.0/perl` と同梱 `lib` を使用し、PATH 上の別版へ代替していない。環境の `PERL*` を除き、LANG/LC_ALL=C、入力名は `case.pl`。strict/warnings をコマンドから追加していない。

各例の `phase` は計画上の関連付けであり、その段階だけで例の構文すべてが使えるという宣言ではない。例えば foreach の例には後段の join も使用した。`later` は今回の範囲外の local/eval/正規表現の挙動を調べた記録で、追加実装の要件ではない。

比較で確かめた主な違い:

| 論点 | 結果 |
| --- | --- |
| `0 \|\| 7` と `0 // 7` | 7 と0 |
| 配列とカンマ式を scalar で評価 | 長さ3と最後の値6 |
| `$_[0]++` と引数からコピーした変数の更新 | 前者だけ呼び出し元を更新 |
| 未存在の配列要素を引数に渡す | 読むだけでは長さ0、書くと必要な長さへ伸びる |
| list/scalar/void の wantarray | 真／偽／undef を区別 |
| foreach の変数 | 要素の別名になり、終了時に以前の変数を復元 |
| ハッシュの exists と defined | 存在する undef と未存在を区別 |
| 参照が保持する要素 | 元の配列を再代入しても元の SV の値が残る |
| map の `$_` | 元の要素を書き換えられる |
| sort の通常形式と数値比較ブロック | `1,10,2` と `1,2,10` |

再実行するときは固定 Perl を構築したうえで、JSON の各 `source` を一時ディレクトリの `case.pl` に書き、`invocation` の `<reference>` をその固定 Perl のディレクトリに置き換える。終了値だけでなく stdout/stderr も比較する。readonly 引数の例は意図した失敗で終了255。

## CPAN の原本調査

[cpan-candidates.json](cpan-candidates.json) に取得 URL・版・SHA-256・バイト数・利用例と結果を保存した。MetaCPAN の版付き source API から `.pm` を取得し、原本を一時的なモジュールパスに置いて固定 Perl で実行した。CPAN クライアントによるインストールや配布物全体の試験は行っていない。ここにはモジュール原本を転載していない。

- **Class::Accessor::Lite 0.08:** `import` は引数をハッシュへ受け、sort/keys/defined/ref とコード参照呼び出しを使う。`__m*` はアクセサのクロージャを作り、型グロブで呼び出し元 package に登録する。通常経路に文字列 eval と正規表現は見当たらない。`use strict`、`no strict 'refs'` を使い、`croak` の失敗経路では `require Carp` を実行する。「依存が一切ない」とは扱わない。コンストラクタと rw アクセサの利用例は stdout `1\n2\n`、終了0、stderr空。
- **Object::Tiny 1.09:** `import` は map/join でソースを生成して文字列 eval へ渡す。名前検査に正規表現、親クラスの設定にシンボリック配列参照を使う。短い本体だから実装対象も少ないとは判断できない。生成アクセサの利用例は stdout `3\n`、終了0、stderr空。
- ファイル内のライセンス記載は、前者が Perl5.8.6 以降と同条件、後者が Perl 自身と同条件。将来再配布する場合は配布物の LICENSE も確認して保持する。今回は `.pm` の読み取りと参照実行のみ。
- 両方とも Z80 では実行していない。後段の候補であり、今回の機能一覧へ package・モジュール・pragma を暗黙追加しない。

## 一次資料と設計へのつながり

参照はすべて [reference-perl.json](../../../../reference-perl.json) に固定した Perl5.44.0。同梱ソースを読んだうえで、次の版付き文書と対応付けた。

| 資料 | 確認した内容 |
| --- | --- |
| [perlsub](https://perldoc.perl.org/5.44.0/perlsub) と `pp_hot.c` の pp_entersub/pp_leavesub | 引数の別名、myへのコピー、文脈別の戻り値、呼び出しごとの保存・復元 |
| [perldata](https://perldoc.perl.org/5.44.0/perldata) | 配列／リスト、scalar/list 文脈、flatten、リスト代入 |
| [perlop](https://perldoc.perl.org/5.44.0/perlop) | 短絡評価と返すオペランド、優先順位 |
| [perlsyn](https://perldoc.perl.org/5.44.0/perlsyn) | foreach の別名、反復変数の復元、制御移動 |
| [perlref](https://perldoc.perl.org/5.44.0/perlref) | 参照と入れ子、循環、シンボリック参照 |
| [perlfunc](https://perldoc.perl.org/5.44.0/perlfunc) | map/grep/sort の別名と文脈、sort の安定性、substr の置換、use の require/import |
| `lib/strict.pm`、`lib/warnings.pm`、`perl.h`、`toke.c` | pragma は lexical なヒント／警告設定と実際の検査を持つ。今回の実装範囲外 |
| `pp_ctl.c` の Perl_die_unwind と [perlre](https://perldoc.perl.org/5.44.0/perlre) | 後段の eval は巻き戻しが必要。正規表現の優先順位とバックトラックも別課題 |

本調査は AV/HV の配置・検索方式や正規表現エンジンを選定したものではない。実装方式の比較は各段階で行い、[D047](../../../design-decisions.md#d047m12-後はリスト配列を引数の土台にして言語を広げる)から後続の採用理由を追えるようにする。
