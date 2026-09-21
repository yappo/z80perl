# Z80 Perl

最小の Perl 構文を Z80 アセンブリで解析し、OP tree を作って実行するプロジェクト。

**M0〜M2 と Web console は承認済み。M3 は実装・検証済み、ユーザー確認待ち。** `my`・undef・global・代入・16ビット四則演算・増減・print を、Perl ソース → Z80 lexer → parser → OP tree → runops の順に実行する。if/while は次の段階。

## Web console で試す

ユーザーの依頼により、M3 の前に M2 を試すブラウザ用の環境を追加した。ソース入力、実行・一時停止・停止、解析までの停止、OP ごとのステップ、stdout/stderr、OP tree、トークン、レジスタとスタックを表示する。

```sh
npm ci
npm run start:m3
```

[http://127.0.0.1:8080/](http://127.0.0.1:8080/) を開く。前提ツールは下の M2 と同じ。まず「解析まで」、続いて「次の OP」で木と実行を追う。「変数と一時値」を開くと pad/global の現在値を確認できる。[M3 の操作・検証結果](docs/development/m3.md)。既存 `npm start` は文字列 print の M2 を起動する。両版のビルド先は build/web で、最後にビルドした版を配信する。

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

変数のコピーと型の再代入、同名 my の右辺、途中演算の折り返しも含む。[配置・値の寿命・スコープの設計](docs/m3-runtime.md)。スコープ基礎は手組み OP で検証しており、if/while のソース実装はこれから。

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

構築済みなら最初のコマンドは不要。`npm test` は依存67件・M1 19件・M2 52件・Web 用実行セッション10件・M3 110件、計258件。`npm run test:m3` は M3 のみ、`npm run test:m2` は M2 のみ、`npm run test:web` は Web 用セッションのみ。

現在の成果と回帰確認は `npm run record:m3` で `docs/development/results/m3/` に保存する。M1/M2/Web console の既存の記録は当時のスナップショットとして保持する。

M1 の手組み OP のデモは `npm run demo:m1`。M1 の保存済み成果物は当時の記録として維持する。

既存の CPU とアセンブラは `z80emuweb` サブモジュールを使う。M1 で見つかった CPU 修正は `8b714b5` として上流へ統合済み。文書更新を含む参照 HEAD は `3c3fd8e`。現在の checkout にパッチを適用する必要はない。[発見から修正・文書更新までの記録](docs/development/z80-cpu-bugs.md)を参照。

- [実装計画](docs/implementation-plan.md)
- [言語仕様](docs/language-spec.md)
- [M3 の成果・検証・制限](docs/development/m3.md)
- [M2 の成果・検証・制限](docs/development/m2.md)
- [入力・lexer・parser・OP 生成の契約](docs/m2-frontend.md)
- [M1 の成果・検証・制限](docs/development/m1.md)
- [OP・SV・runops の実行形式](docs/runtime-abi.md)
- [技術と設計を選んだ理由](docs/design-decisions.md)
- [プレゼン計画](docs/presentation-plan.md)
- [M0/M1 の Git 管理対象と公開前の確認記録](docs/git-tracking-plan.md)

各 M の完了後にユーザーが確認し、OK を受けてから次の M に進む。参照 Perl を自動的に更新しない。
