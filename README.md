# Z80 Perl

最小の Perl 構文を Z80 アセンブリで解析し、OP tree を作って実行するプロジェクト。

**現在はM21後の総点検修正（ABI21）。** [現行仕様・検証・承認状態の入口](docs/current-status.md)にまとめた。修正内容は[対応結果](docs/reviews/z80perl-2026-09-29/completion.md)、実行契約は[ABI21の変更](docs/review-corrections.md)。

my・制御構文・scalar・配列・ハッシュ・参照・sub/closure・引数と文脈・文字列関数・map/grep/sort・定数畳み込みをZ80で処理する。将来の対象は **Class::Accessor::Lite 0.08（C::A::L）**。原本はまだ動かず、[M22以降の計画](docs/post-m21-implementation-plan.md)は未着手。strict/warningsは後段の目標。

## Web console で試す

Node.js 22以降を想定（検証版25.5.0）、Python 3.9以降、GNU Bison **2.3** が必要。Bison の版を固定した理由は [D015](docs/design-decisions.md#d015m2-でも-bison-の圧縮解析表を-z80-から読む)。リポジトリルートで実行する。

```sh
git submodule update --init --recursive
npm ci
npm start
```

[http://127.0.0.1:8080/](http://127.0.0.1:8080/) を開く。`npm start` と `npm run start:m20` は現行処理系を起動する。初期表示は[リストの加工と整列の例](examples/m20/list-operators.pl)。サンプルから「統合例: レコードの抽出・整列・加工」も選べる。「変数と一時値」でRVから参照先SVへの接続、共有するAV/HV、所有数を確認できる。OP treeとステップ実行、stdout/stderr、引数・ループ・クロージャの観測も利用できる。

実行前に「実行上限（T-state）」を設定できる（既定2千万）。正常な長い処理が上限で止まる場合は、設定を変えて再実行する。手動停止とPerlの異常終了は別に表示する。

「解析まで」で Z80 が作った OP tree を表示し、「次の OP」で実行を追う。stdout/stderr、分岐先、実行履歴、レジスタとスタックを確認できる。「変数と一時値」では binding、SV ID・参照数、プールと文字列ヒープの使用量・回収を観測できる。「関数と呼び出しフレーム」では各subの木・復帰先OP・文脈・退避したpadの値を表示する。「実行記録」から入力と測定値を JSON で取得できる。

## 実演

```sh
npm run demo:m20
```

文字列の検査・切り出し・結合、参照と入れ子、ハッシュ、foreachと制御移動、引数と文脈、配列、短絡・更新・比較、独立したカウンタ、ブロック終了後の変数の保持、42の返却と再帰による階乗、フィボナッチ10項、保存する文字列とprint、コアの統合例、最後に `die 'hello'` の順に実行する。フィボナッチは次を出力する。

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

`npm test` はCPU・ASMと現行処理系・統合例を検証する。最新の件数・固定Perl比較・新checkoutの再現結果は[対応結果](docs/reviews/z80perl-2026-09-29/completion.md)を参照。

```sh
node tools/m21/record.mjs
node tools/m21/reproduce.mjs
# 保存する場合は未作成のディレクトリを指定する
node tools/m21/record.mjs --output docs/development/results/my-new-run
```

測定は `build/m20/` と `build/m21/` へ生成する。`--save` または `npm run record:m21` は日時付きの新規保存先を作る。既存ディレクトリは検証開始前に拒否する。途中失敗した保存に完了manifestは付けない。過去の結果を再測定結果で置き換えない。

M0〜M21・定数修正の当時の記録は `docs/development/` とGit履歴に残す。旧段階を実行する場合は対応するコミットを使う。現在のnpm/Webは旧ABIの選択・互換維持を行わない。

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
| M14 | `c8381b6` | [リストと配列](docs/development/m14.md) |
| M15 | `3670189` | [引数とリスト返却](docs/development/m15.md) |
| M16 | `66266f0` | [foreach・文修飾子・ループ制御](docs/development/m16.md) |
| M17 | `45ce2cc` | [ハッシュ](docs/development/m17.md) |
| M18 | `7d123c9` | [データ参照と入れ子](docs/development/m18.md) |
| M19 | `4a0d12d` | [文字列の検査と切り出し](docs/development/m19.md) |
| M20 | `cf69518` | [リストの加工と整列](docs/development/m20.md) |
| M21 | 現在の作業ツリー（統合受け入れ・未コミット） | [統合検証とCPANへの接続](docs/development/m21.md) |

現在の試験件数は旧段階の全試験の合計ではない。今も必要な契約・入力はM20で検証し、解除済みの制限を拒否する試験や過去バイナリ一致の試験は通常の試験から外している。当時の試験と数値は各記録に残す。

- [実装計画](docs/implementation-plan.md)・[M8〜M12 の計画](docs/post-m7-implementation-plan.md)
- [M12 後の計画案](docs/post-m12-implementation-plan.md)・[固定 Perl と CPAN 候補の参照調査](docs/development/planning/post-m12/README.md)
- [初期言語仕様](docs/language-spec.md)・[M8 の拡張](docs/m8-expressions.md)
- [技術と設計を選んだ理由](docs/design-decisions.md)
- [プレゼン計画](docs/presentation-plan.md)・[Z80 の使い方をまとめるための記録](docs/z80-implementation-notes.md)
- [M7 後の検討事項](docs/post-m7-backlog.md)
- [z80emuweb 再点検の対応状況](docs/reviews/z80emuweb-2026-09-25/report.md)

各 M の完了後にユーザーが確認し、OK を受けてから次の M に進む。参照 Perl を自動的に更新しない。

## M21の統合受け入れ

`npm test`はCPU/ASMと現在の処理系・統合例を検証する。固定Perl5.44.0の構築が必要。CPAN調査を含めた記録は次の順に作る。

```sh
npm run reference:m21
npm run record:m21
npm run reproduce:m21
```

原本は版とSHA-256を検査してbuild以下へ保存する。自作の統合例をCPANモジュールとは扱わない。
