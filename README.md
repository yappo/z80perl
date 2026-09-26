# Z80 Perl

最小の Perl 構文を Z80 アセンブリで解析し、OP tree を作って実行するプロジェクト。

**M13はmainの `72772b5` にコミット済み。M14のリスト・配列を実装・検証し、ユーザー確認待ち。** `my`、undef、global、代入、16ビット四則演算、増減、if・elsif・else、while、print・warn・die、subとクロージャ、文字列と一般式に対応する。M14では配列の読み書き・コピー、負の添字、リスト代入、push/pop/shift/unshift、qwを追加した。lexer、parser、OP生成、runopsはすべてZ80命令で動く。

[式の仕様](docs/m8-expressions.md)・[SV所有権](docs/m9-ownership.md)・[文字列とprint](docs/m10-strings.md)・[sub](docs/m11-subroutines.md)・[クロージャ](docs/m12-closures.md)・[一般式](docs/m13-expressions.md)・[M14の配列](docs/m14-arrays.md)・[実施記録](docs/development/m14.md)。メモリバンクは実際に容量・配置に困ってから検討する。

[M12後の計画](docs/post-m12-implementation-plan.md)は、引数・配列・ハッシュを中心に言語を広げ、将来の **Class::Accessor::Lite 0.08** の実行へつなぐもの。M15以降とCPAN原本の実行は未着手。strict/warningsはユーザー指定により後段とし、今回の計画に含めない。

## Web console で試す

Node.js 22以降を想定（検証版25.5.0）、Python 3.9以降、GNU Bison **2.3** が必要。Bison の版を固定した理由は [D015](docs/design-decisions.md#d015m2-でも-bison-の圧縮解析表を-z80-から読む)。リポジトリルートで実行する。

```sh
git submodule update --init --recursive
npm ci
npm start
```

[http://127.0.0.1:8080/](http://127.0.0.1:8080/) を開く。`npm start` と `npm run start:m14` はM14を起動する。初期表示は[配列・コピー・捕捉の例](examples/m14/arrays.pl)。配列の長さ、要素SV、リストの区切りも「変数と一時値」で確認できる。名前付き・匿名sub、戻り値、再帰、連結・変数展開・q/qq・printの拡張も使える。

「解析まで」で Z80 が作った OP tree を表示し、「次の OP」で実行を追う。stdout/stderr、分岐先、実行履歴、レジスタとスタックを確認できる。「変数と一時値」では binding、SV ID・参照数、プールと文字列ヒープの使用量・回収を観測できる。「関数と呼び出しフレーム」では各subの木・復帰先OP・文脈・退避したpadの値を表示する。「実行記録」から入力と測定値を JSON で取得できる。

## 実演

```sh
npm run demo:m14
```

配列の例、短絡・更新・比較、独立したカウンタ、ブロック終了後の変数の保持、42の返却と再帰による階乗、フィボナッチ10項、保存する文字列とprint、コアの統合例、最後に `die 'hello'` の順に実行する。フィボナッチは次を出力する。

```text
0
1
1
2
3
5
8
13
21
34
```

`die 'hello'` は stderr に `hello at case.pl line 1.` と改行を出して停止する。終了通知35は Z80 側の識別値で、Perl の OS 終了コードを再現する値ではない。

## 試験と記録

比較用 Perl は **5.44.0** 固定。Cコンパイラ・make も必要。未構築なら最初に参照版を構築する。

```sh
python3 tools/m0/build_reference.py
npm test
```

`npm test` はCPU269件・ASM128件と、現在のM14処理系692件、合計1,089件。固定Perl534比較も含む。M14の試験だけなら `npm run test:m14`。

```sh
node tools/m14/record.mjs
```

現在のビルド・試験・OP tree・実行経路・使用量・T-state・ハッシュを `build/m14/` へ生成する。`npm run record:m14` は同じ処理に `--save` を付け、`docs/development/results/m14/` へ保存する。M0〜M13の保存先は更新しない。

M12では新しいローカルcheckoutで依存・参照Perlから作り直し、880件と19成果物の一致を確認した。[当時の再現結果と条件](docs/development/results/m12/reproduction.json)。M13/M14でこの独立checkoutの試験は実施していない。

CPUとアセンブラは `z80emuweb` サブモジュールを利用する。利用する版はGitのサブモジュール参照で管理し、依存更新時に回帰試験を行って参照を更新する。READMEに特定の依存コミットを恒久的な要件として重複記載しない。検証に用いたコミットと変更経緯は[CPU・ASM更新の記録](docs/development/dependency-refresh-2026-09-25.md)、現在の版はM14のbuild-report.jsonに記録する。

循環GC・弱参照・引数・シンボリックsub呼び出しは未対応。深いコード連鎖の解放にもCPUスタックの容量制限がある。[対応範囲と限界](docs/m12-closures.md)を参照。

## 発表に使う開発記録

2026-09-25 のユーザー指定により、過去版への後方互換性を維持しない。古い実装の挙動・ABI・機械語の一致や、現在の checkout で古い段階の試験が通ることは要求しない。過去の記録と保存成果物は残し、当時のソース・再現コマンドは次の Git コミットから参照する。

| 段階 | 当時のソースのコミット | 記録 |
| --- | --- | --- |
| M0・M1 | `bfea8df` | [仕様と手組み OP](docs/development/m1.md) |
| M2 | `60b7ed3` | [ソースから文字列 print](docs/development/m2.md) |
| Web console | `15e0309` | [観測環境](docs/development/web-console.md) |
| M3 | `9f681a2` | [変数と整数演算](docs/development/m3.md) |
| M4 | `7cdaa67` | [分岐とスコープ](docs/development/m4.md) |
| M5 | `a744243` | [反復](docs/development/m5.md) |
| M6 | `462f13f` | [warn・die](docs/development/m6.md) |
| M7 | `da8edc8` | [受け入れと再現確認](docs/development/m7.md) |
| CPU・ASM 更新 | `be07416` | [更新後の912件と当時のバイナリ一致](docs/development/dependency-refresh-2026-09-25.md) |
| M8 | `56641cc` | [複数変数の式と条件](docs/development/m8.md) |
| M9 | `7a39ac0` | [SV 所有権と寿命](docs/development/m9.md) |
| M10 | `45de754` | [文字列・引用・print](docs/development/m10.md) |
| M11 | `30d9646` | [名前付きsubと再帰](docs/development/m11.md) |
| M12 | `3b14355` | [クロージャと統合再現](docs/development/m12.md) |
| M13 | `72772b5` | [比較・論理・代入式](docs/development/m13.md) |
| M14 | 未コミット（実行入力のハッシュを保存） | [リストと配列](docs/development/m14.md) |

現在の試験件数は旧段階の全試験の合計ではない。今も必要な契約・入力はM14で検証し、解除済みの制限を拒否する試験や過去バイナリ一致の試験は通常の試験から外している。当時の試験と数値は各記録に残す。

- [実装計画](docs/implementation-plan.md)・[M8〜M12 の計画](docs/post-m7-implementation-plan.md)
- [M12 後の計画案](docs/post-m12-implementation-plan.md)・[固定 Perl と CPAN 候補の参照調査](docs/development/planning/post-m12/README.md)
- [初期言語仕様](docs/language-spec.md)・[M8 の拡張](docs/m8-expressions.md)
- [技術と設計を選んだ理由](docs/design-decisions.md)
- [プレゼン計画](docs/presentation-plan.md)・[Z80 の使い方をまとめるための記録](docs/z80-implementation-notes.md)
- [M7 後の検討事項](docs/post-m7-backlog.md)
- [z80emuweb 再点検の対応状況](docs/reviews/z80emuweb-2026-09-25/report.md)

各 M の完了後にユーザーが確認し、OK を受けてから次の M に進む。参照 Perl を自動的に更新しない。
