# Z80 Perl

最小の Perl 構文を Z80 アセンブリで解析し、OP tree を作って実行するプロジェクト。

**M0〜M6 と Web console は承認済み。M7 は580件の通し検証と新しい checkout での再現確認を完了し、コミット済み。** `my`・undef・global・代入・16ビット四則演算・増減・print を、Perl ソース → Z80 lexer → parser → OP tree → runops の順に実行する。M4 で if・elsif・else とブロックのスコープを接続した。M5 で while と反復ごとの変数初期化に対応した。M6 で warn の継続と die の異常終了に対応した。

次の開発は [M8〜M12 実施計画](docs/post-m7-implementation-plan.md)。式・値の寿命・文字列・サブルーチン・クロージャを段階的に追加する計画で、実装は未着手。メモリバンクは実際に容量・配置に困ってから検討する。

2026-09-25、CPU・ASM の修正を含む依存へ更新し、リセットベクタの重複配置を解消した。更新後の912件が成功し、M1〜M6 の機械語は保存済みのものと一致する。[再点検の対応状況](docs/reviews/z80emuweb-2026-09-25/report.md)と[利用側の対応・検証記録](docs/development/dependency-refresh-2026-09-25.md)。

## Web console で試す

ユーザーの依頼により、M3 の前に M2 を試すブラウザ用の環境を追加した。ソース入力、実行・一時停止・停止、解析までの停止、OP ごとのステップ、stdout/stderr、OP tree、トークン、レジスタとスタックを表示する。

```sh
npm ci
npm run start:m6
```

[http://127.0.0.1:8080/](http://127.0.0.1:8080/) を開く。前提ツールは下の M2 と同じ。まず「解析まで」、続いて「次の OP」で木と実行を追う。「変数と一時値」を開くと pad/global の現在値を確認できる。M5 では真偽それぞれの分岐先、LEAVE の戻り先、実際の反復履歴も確認できる。M6 では WARN/DIE と引数数、stderr、die による異常終了も表示する。[M6 の操作・検証結果](docs/development/m6.md)。`npm run start:m5` は M5。`npm run start:m4` は M4。`npm run start:m3` は M3、既存 `npm start` は文字列 print の M2 を起動する。各版のビルド先は build/web で、最後にビルドした版を配信する。

## M7 の統合デモと再現確認

```sh
npm run demo:m7
```

[統合デモ](examples/m7/core.pl)で undef、変数、演算、分岐、反復、スコープ、警告後の継続を確認し、最後に `die 'hello'` を実行する。同じ M6 の Z80 バイナリを使う。[受け入れと新しい checkout からの再現手順](docs/m7-acceptance.md)、[M7 の実施記録](docs/development/m7.md)。

```sh
node tools/m7/record.mjs
```

参照 Perl の構築など前提は後述。このコマンドは現在の試験・デモ・測定を `build/m7/` に生成する。保存済みの M7 記録を維持するため `--save` は付けない。M7 当時の新しい checkout での再現結果と手順は、上の受け入れ文書を参照。

## M6 の実演

```sh
npm run demo:m6
```

[警告デモ](examples/m6/diagnostics.pl)で反復・分岐と warn 後の実行継続を確認し、最後に [die の例](examples/m6/finale.pl)を実行する。`die 'hello'` は stdout が空、stderr に次を出して終了通知35で停止する。

```text
hello at case.pl line 1.
```

35 は Z80 側の識別値で、Perl の OS 終了コードの再現ではない。Web では「最後の実演: die」を選んで「解析まで」→「次の OP」で追える。[出力・終了の契約](docs/m6-diagnostics.md)。

## M5 の実演

```sh
npm run demo:m5
```

[examples/m5/loops.pl](examples/m5/loops.pl) を Z80 で解析・実行する。

```text
n=0, fresh=[], zero
n=1, fresh=[], one
n=2, fresh=[], two
total=3, n=3
```

毎回の条件判定と if/elsif/else、反復ごとに undef から始まる `my`、反復後にも残る global の更新を確認できる。[ループと寿命の設計](docs/m5-loops.md)。実行上限による停止は言語の正常・異常終了と区別して表示する。

## M4 の実演

```sh
npm run demo:m4
```

[examples/m4/branches.pl](examples/m4/branches.pl) を Z80 で解析・実行する。

```text
negative, inner=11
outer=10, n=7
string 00 is true
```

内側の `my` が外側を壊さず、外側の変数への更新は残る。条件で選んだ枝だけを実行する。[分岐とスコープの設計](docs/m4-control-flow.md)。

## M3 の実演

```sh
npm run demo:m3
```

[examples/m3/variables.pl](examples/m3/variables.pl) を Z80 で解析・実行する。

```text
unset=[]
n=11, square=121
Z80, copy=11, global=1
wrap=-16384, division=-1
```

変数のコピーと型の再代入、同名 my の右辺、途中演算の折り返しも含む。[配置・値の寿命・スコープの設計](docs/m3-runtime.md)。M3 のスコープ基礎は手組み OP で検証し、M4 で if のソースへ接続した。M3 単体では if/while は未対応。

## M2 を動かす

Node.js 22以降を想定（検証版25.5.0）、Python 3.9以降、GNU Bison **2.3** が必要。Bison の版を固定した理由は [D015](docs/design-decisions.md#d015m2-でも-bison-の圧縮解析表を-z80-から読む)。リポジトリのルートで実行する。

```sh
git submodule update --init --recursive
npm ci
npm run demo:m2
```

[examples/m2/hello.pl](examples/m2/hello.pl) を Z80 が解析して、次を出力する。

```text
Hello from Z80 Perl!
lexer -> parser -> OP tree -> runops
```

生成物は `build/m2/`。`demo-result.json` には同じ入力の token・OP tree・実行順・出力・使用量がある。ホストはソースの原バイト列を配置し、CPU のメモリ／I/O を接続して観測する。

## 試験と記録

比較用 Perl は **5.44.0** 固定。未構築の場合は先に [M0 の再現手順](docs/development/m0.md#7-再現手順)に従う。Cコンパイラ・make も必要。

```sh
python3 tools/m0/build_reference.py
npm test
```

構築済みなら最初のコマンドは不要。`npm test` は依存397件・M1 19件・M2 52件・Web 用実行セッション10件・M3 110件・M4 81件・M5 61件・M6 69件・M7 113件、計912件。依存試験は CPU 269件と ASM API 128件。`npm run test:m7` は最終コアの受け入れ・依存との接続試験のみ。`npm run test:m6` は M6 のみ。`npm run test:m5` は M5 のみ。`npm run test:m4` は M4 のみ。`npm run test:m3` は M3 のみ、`npm run test:m2` は M2 のみ、`npm run test:web` は Web 用セッションのみ。

現在の成果と回帰確認は `node tools/m7/record.mjs` で `build/m7/` に生成する。M1〜M7/Web console の既存の記録は当時のスナップショットとして保持し、今回の依存更新の記録は `docs/development/results/dependency-refresh-2026-09-25/` に分けている。`npm run record:m7` は `--save` を付けて既存 M7 記録を更新するコマンド、`npm run reproduce:m7` も再現結果を同じ保存先へ書くため、通常の回帰確認には使わない。

M1 の手組み OP のデモは `npm run demo:m1`。M1 の保存済み成果物は当時の記録として維持する。

CPU とアセンブラは `z80emuweb` サブモジュールを利用する。`git submodule update --init --recursive` で、このリポジトリに記録された依存コミットを取得する。利用する版は Git のサブモジュール参照で管理し、依存更新時に回帰試験を行って参照を更新する。

検証に用いたコミットと修正経緯は開発記録に残す。[M1 時点の修正記録](docs/development/z80-cpu-bugs.md)と[CPU・ASM 再点検後の対応記録](docs/development/dependency-refresh-2026-09-25.md)を参照。

- [実装計画](docs/implementation-plan.md)
- [言語仕様](docs/language-spec.md)
- [M7 後の検討事項：変数の寿命・クロージャ・print・引用構文](docs/post-m7-backlog.md)
- [M7 の受け入れ・再現・測定結果](docs/development/m7.md)
- [仕様と証拠の対応・再現手順](docs/m7-acceptance.md)
- [M6 の成果・検証・制限](docs/development/m6.md)
- [M5 の成果・検証・制限](docs/development/m5.md)
- [M4 の成果・検証・制限](docs/development/m4.md)
- [M3 の成果・検証・制限](docs/development/m3.md)
- [M2 の成果・検証・制限](docs/development/m2.md)
- [入力・lexer・parser・OP 生成の契約](docs/m2-frontend.md)
- [M1 の成果・検証・制限](docs/development/m1.md)
- [OP・SV・runops の実行形式](docs/runtime-abi.md)
- [技術と設計を選んだ理由](docs/design-decisions.md)
- [プレゼン計画](docs/presentation-plan.md)
- [M0/M1 の Git 管理対象と公開前の確認記録](docs/git-tracking-plan.md)

各 M の完了後にユーザーが確認し、OK を受けてから次の M に進む。参照 Perl を自動的に更新しない。
