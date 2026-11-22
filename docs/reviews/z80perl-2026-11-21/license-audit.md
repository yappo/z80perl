# z80perlのソース、ROM、Web配布物のライセンス調査

調査対象はz80perlのコミット `43e1d64` と、その作業環境にある標準Web consoleの生成物。ROMのSHA-256は `a7745bc67581a25e6d4531208b48c0e363f0d9cda989e76ef5849afe33f29db0`。以下の「配信」は、リポジトリ付属のサーバーで利用者に渡る内容を指す。

## 調査後の対応

以下の表は修正前の記録です。調査後、権利者の指定に従い、z80perlの独自コードはPerl版Artistic LicenseまたはGPL v1以降から利用者が選べる形にしました。z80emuwebについては作者から今回の対応対象外との指示がありました。[z80perlのライセンス](../../../LICENSE)

固定版のコピー元、著作権表示、許諾本文、ソートの変更内容と対応ソースを整理しました。Web consoleには「ライセンス・出典」を追加し、ROMの付属文書、機械の保存ファイル、書き出せるサンプル媒体にも含めています。新しく準備するM59・M60の試験媒体には収録したファイルごとの出典一覧が入ります。既存の試験結果は作成当時の記録として保持しています。[配布物別の現行の案内](../../../THIRD-PARTY.md)・[試験記録の出典](../../development/results/m59/NOTICE.md)

配布物を生成して次の点を確認しました。

| 確認したもの | 結果 |
|---|---|
| Webサンプルの外部モジュール | 個別サンプルと媒体の両方から取り出し、5本すべてが固定した原本のSHA-256と一致。 |
| 設定ファイルのサンプル媒体 | CLIとWebの初期ディスクはバイト単位で一致。14ファイルのうち6本が著作権表示・出典・許諾文。 |
| ROMとWebで配るソース | CLIとWebのROMは調査時と同じSHA-256。HTTPで取得したソートの生成器・アセンブリは作業ツリーと一致。 |
| M59・M60の媒体 | 原本、生成したライブラリ、自作の試験を含む入力255本に出典が付き、許諾文書を加えた262ファイルを4 MiBの媒体から読み戻せた。この確認は媒体の生成・照合まで。 |
| Config::TinyとClass::Accessor::Liteの統合実行 | 固定Perlと出力・標準エラーが一致し、正常終了。実行後の全15ファイルの内容、途中からの保存復帰、読取り専用媒体の保護も確認。 |
| 回帰試験 | ライセンス・サンプル・保存復帰の8件、Carp・Test2の再現例や設定パーサーを含む別の44件が成功。M22・M27・M48のサンプルは固定Perlと出力が一致。 |

## 調査結果の要約

| 優先度 | 見つかったこと | 対応案 |
|---|---|---|
| 高 | GitにあるPerlモジュール5本はすべて原本と同一。Webでも5本を利用者に渡すが、Gitに保存したライセンス文書は標準サーバーから読めない。サンプルの仮想ディスクにも入っていない。 | 原本はそのまま保つ。Web画面から著作権表示・許諾原文・版付きソースへ進めるようにし、単体で書き出せるサンプル媒体にも、その中身に対応する文書を入れる。 |
| 高 | ROMの文字特性や大小文字変換にはUnicode 17.0.0のデータが使われている。著作権表示と使用許諾文をGit・標準Web配布物で確認できなかった。 | Unicodeの著作権表示と許諾原文をROMの付属文書に含め、Webにも同じ文書を同梱する。[Unicodeの配布条件][unicode-license] |
| 高 | Z80版のソートはPerlのC実装からの移植であることを生成器自身に明記している。生成したアセンブリとROMにも入るが、原作者、適用条件、変更内容が一か所で分からない。 | 生成器と生成したソースに移植元・権利表示・変更内容と時期を残す。ROMを渡す際は、採用した条件に従って対応ソースと許諾文も渡せるようにする。[移植元][pp-sort] |
| 要判断 | WebのWorkerにz80emuwebのCPU実装が入り、ソースマップから元のTypeScript 4本も取得できる。調べたz80emuwebの版に、第三者への再配布条件を示す文書を確認できなかった。 | CPUのソースとビルド結果を、どういう条件で配布できるか権利者に確認する。z80perl自身のコードにどの条件を設定するかは別の判断。[調査したz80emuweb][emu] |
| 中 | `warnings.pm` と `utf8.pm` の案内先に、説明どおりの著作権欄がない。テストにはCarpをもとにしたコードがあり、保存した失敗記録にはTest2に由来する複数段落の英文もある。 | モジュールの案内先をPerl配布物のREADMEと許諾原文に直す。移植・抜粋・長い診断文には、該当箇所から版付き原典をたどれるようにする。 |

最も明確に条件と現物が食い違うのはUnicodeの表である。Unicodeはデータのコピーまたは付属文書に著作権表示と許諾表示を載せるよう定めている。Perlモジュールについては、原本にある表示の保持、別添文書の有無、誤った案内を個別に判定した。「固定URLを付ける」は、誰でもコピー元を確かめられるようにするための本プロジェクトへの提案である。URLを載せるだけでは、原文が求める表示や付属物を補えない。[Unicode License v3][unicode-license]・[Perl 5.44.0の配布条件][perl-readme]・[同梱版Artistic License][artistic]

## 1. 原本をそのまま含む5ファイル

各行の「コピー元」は対象版のファイルそのものを指す。5本とも、ローカルの固定配布アーカイブから取り出したバイト列と一致した。

| Gitでの配置 | コピー元と適用条件 | 現在の表示と不足 |
|---|---|---|
| [M40のstrict.pm](../../../examples/m40/lib/strict.pm) 1.14 | [Perl 5.44.0のstrict.pm][strict]。Perl配布物の表示はLarry Wall and others、1993–2026。配布元はGPL v1以降か同梱のArtisticを選べる。[Perl README][perl-readme] | [M40のNOTICE](../../../examples/m40/NOTICE.md)はこの原本をArtisticで再配布すると明記し、取得先・版・ハッシュ・[許諾原文](../../../examples/m40/Artistic)がある。Gitで最も情報が揃っている。共通の著作権表示とWeb・媒体への添付を補う。 |
| [M41のwarnings.pm](../../../examples/m41/lib/warnings.pm) 1.78 | [Perl 5.44.0のwarnings.pm][warnings]。同じPerl配布条件。このファイルは上流の[regen/warnings.pl][warnings-regen]が生成したもの。 | [M41の説明](../../../examples/m41/README.md)は末尾のCOPYRIGHTを案内するが、そこに該当欄はない。配布物READMEとArtisticを案内し、原本自体と生成元の表示を保つ。 |
| [M51のutf8.pm](../../../examples/m51/lib/utf8.pm) 1.29 | [Perl 5.44.0のutf8.pm][utf8]。同じPerl配布条件。後述のUnicodeデータには別の許諾がある。 | [M51の説明](../../../examples/m51/README.md)には正しいソースURLがあるが、著作権や許諾を確認できると書かれた末尾はSEE ALSOで終わる。このファイル用のNOTICEもM51にはない。配布物READMEと許諾原文を案内する。 |
| [Class::Accessor::Lite](../../../examples/m53/lib/Class/Accessor/Lite.pm) 0.08 | [作者配布版のLite.pm][lite]。Kazuho Oku、2008–2010。PODはPerl 5.8.6、または利用者が選ぶそれ以降のPerl 5と同じ条件と明記。 | 原本内の表示はGitにもWebにも残る。[M53のNOTICE](../../../examples/m53/NOTICE.md)は取得先をM21の記録に委ねている。ここから版付き原本と[配布アーカイブ][lite-dist]へ直接リンクする。アーカイブに独立したLICENSEはなく、許諾の一次資料は原本のPOD。 |
| [Config::Tiny](../../../examples/m53/lib/Config/Tiny.pm) 2.30 | [作者配布版のTiny.pm][tiny]と[同じ配布物のLICENSE][tiny-license]。著作権欄はAdam Kennedy、2002–2011。Ron Savageは保守担当者。許諾はPerlと同じ条件。 | 原本のPODが参照する[LICENSEの完全なコピー](../../../examples/m53/Config-Tiny-LICENSE)がGitにあり、NOTICEにはアーカイブURLとハッシュもある。Webに入る仮想ディスクには対応するLICENSEがない。書き出した媒体単体からも読めるようにする。 |

M40で選択済みのArtisticについては、原本ソースをそのまま配る場合の第1項が元の著作権表示と関連する免責表示の複製を求めている。Perl配布物のREADMEには著作権表示と無保証の説明があるので、該当部分も付属文書に保持する。変更して配る場合の第3項と実行形式を配る場合の第4項には、それぞれ複数の選択肢がある。移植したソートを含むROMについては、どの選択肢に従うかも配布方法に合わせて記録する。[PerlのREADME][perl-readme]・[同版のArtistic][artistic]

照合に使ったアーカイブは次の3件。原本内に独自の著作権欄がないモジュールには、配布物の表示であることを明記する。以下のハッシュはアーカイブ全体の値である。

| 配布物 | SHA-256 |
|---|---|
| [Perl 5.44.0][perl-dist] | `3b855066b92491cb40e86affb1ca57d1a388aa43e51b91c7806a32c2f65f96c3` |
| [Class::Accessor::Lite 0.08][lite-dist] | `75b3b8ec8efe687677b63f0a10eef966e01f60735c56656ce75cbb44caba335a` |
| [Config::Tiny 2.30][tiny-dist] | `b2f7345619b3b8e636dd39ea010731c9dc2bfb8f022bcbd86ae6ad17866e110d` |

## 2. 生成したROM、WebのJavaScript、開発記録に入るもの

| 対象・由来 | 現物で確認したこと | 必要な表記・判断 |
|---|---|---|
| Perlのソート処理。原典は[pp_sort.c][pp-sort]の `dynprep` と `S_sortsv_flags_impl` | [生成器](../../../tools/bank/generate-perl-sort.mjs)は移植と明記。[生成したZ80アセンブリ](../../../runtime/bank/sort-perl.inc)もGitで配布し、ROMに組み込む。比較順や連続区間の扱いを移し、CのスタックをZ80側で管理する形に変更している。 | 原ファイルの表示はLarry Wall and others（1991–2008）。同ファイルはソートの実装をPeter M. Mcilroy、Perlへの組込みをJohn P. Lindermanに帰属させ、Perlと同じ配布条件を明記している。生成しても消えない場所にこの帰属・版付きURL・変更内容と時期を記す。Artisticを選ぶ場合は変更と実行形式の条件も確認する。[Artisticの第3・4項][artistic] |
| [Unicode Character Database 17.0.0][ucd]をもとにしたROM表 | [生成処理](../../../tools/bank/unicode-tables.mjs)は固定Perlから文字特性・大小文字変換等を取得。実際のWeb用 `image.json` の `unicodeTables` は11表、データ124,008バイト、4 KiBのROMページ37枚。Unicodeの表をもとにPerl固有の判定も加えている。 | バージョン17.0.0のデータには © 2025 Unicode®, Inc. の表示がある。該当版の表示とUnicodeの許諾原文をROMと一緒に渡し、Perlを通して変換した経路も書く。許諾はコピーそのものか付属文書への表示を認めている。[17.0.0のReadMe][ucd]・[CaseFolding.txt][casefold]・[許諾原文][unicode-license] |
| z80emuwebの[CPU][emu-cpu]・[アセンブラ][emu-asm] | 親Gitはサブモジュールを参照する。標準WorkerにはCPUが組み込まれ、`worker.js.map` の `sourcesContent` には `flags.ts`、`types.ts`、`timing-definitions.ts`、`z80-cpu.ts` の原文4本が入る。アセンブラはビルド時に使う。Webのマップにそのソースはなかった。過去の[CPU修正パッチ](../../development/results/m1/core-z80.patch)にも外部ソースの一部が残る。[対応する上流コミット][emu-patch] | 調べたコミットには許諾文書が見当たらず、両パッケージのメタデータにもライセンス指定はない。権利者が許可する範囲を確認し、ソース、変換後のJS、マップ、パッチに対応する出典を示す。別途の許諾の有無はリポジトリからは分からない。[公開リポジトリのライセンスについてのGitHubの説明][github-license] |
| Carpから取った試験用コード | [M33の比較入力](../../../tools/m33/reference.mjs)と[M59の回帰試験](../../../tests/bank-m59/stash-warning.test.mjs)のシンボル表検索に、[Carpの `_fetch_sub`][carp]と対応する一連の式がある。[M36の入力](../../../tools/m36/reference.mjs)にもCarpの診断用正規表現がある。 | 複数行の関数をもとにした試験には、引用・変更した範囲、関数名、版付き原典、権利表示を付ける。CarpのPODにはLarry Wall（1994–2013）とAndrew Main (Zefram)（2011・2012・2013）、Perlと同じ条件が記載されている。[Carpの著作権欄][carp-license] |
| Test2の診断文と試験用コード | [原本実行の記録](../../development/results/m59/originals.json)、[受入試験の記録](../../development/results/m59/acceptance-dq.json)、[個別の記録](../../development/results/m59/directives-dq.json)は、[Test2::API::Contextの長い診断文][test2-context]を標準エラーとして保存している。[回帰試験](../../../tests/bank-m59/list-deref.test.mjs)の一部には[Test2::Event::Ok][test2-ok]に対応する式もある。 | 記録に含めた上流の文章に出典を付ける。いずれのモジュールもPODの著作権者はChad Granum、許諾はPerlと同じ条件。実測値や終了状態と、原本が出力した文面を区別する。 |
| Config::Tiny、Class::Accessor::Liteを題材にした試験・例 | [設定行の試験](../../../tests/bank-m49/config-patterns.test.mjs)の正規表現に[Config::Tinyのパーサー][tiny]と一致する部分がある。[M22のサンプル](../../../examples/m22/lists.pl)、[同試験](../../../tests/bank-compiler/m22-lists.test.mjs)、[M27のサンプル](../../../examples/m27/lib/Demo/Accessors.pm)のコンストラクタ式は[Lite.pmの `__m_new`][lite]と対応し、サンプルはWebでも配る。 | サンプル内の対応する関数・式に出典を付け、本プロジェクトで追加した部分と区別する。短い慣用句の一致だけで、ファイル全体が転載物だとは判定できない。 |
| Perlと一致させた定数・エラー文 | [警告カテゴリ](../../../runtime/bank/warning-category.inc)の既定ビット列21バイトは固定版の[WARN_DEFAULTstring][warnings-h]と一致する。診断にも上流と同じ短文がある。 | 互換性のため合わせた値は版と定義名を記録する。数値、一般的な短文、上のTest2のようにまとまった量の文章をそのまま残した場合を区別する。 |
| 文法、Bison、過去の解析表 | [最初の文法](../../../grammar/perly-mini.y)は固定Perlの[perly.y][perly]を参考にサブセット用の規則を作ったと明記。Gitの文法ファイルは42本。ビルドしたBison 2.3のC出力にはスケルトンのライセンスと例外条項があり、Z80では抽出した解析表を読む。Gitには過去の解析表・実行形式も残る。 | 現在配る解析表と、将来Cスケルトン自体を配る場合を区別する。Bison使用だけを理由にz80perl全体をGPLと表示する根拠はない。個々の文法規則で上流の記述を移した場合は、その箇所の由来を記す。[GNU Bisonの生成物に関する説明][bison] |
| M59・M60の原本試験用の媒体・保存状態 | [M59の収録対象](../../development/results/m59/dependencies.json)にはTest::More・Test2 1.302219、Scalar::Util・List::Util 1.70、Time::HiRes 1.9780などがある。[Configの生成](../../../tools/m59/generate-config.mjs)には上流の `configpm` を使う。[M60の実行記録](../../development/results/m60/distributions-final.json)と、原本を実際に格納した試験媒体は別の配布物である。標準Webサンプルにこれら一式は入らない。 | この媒体や保存状態を公開する際は、中のファイル一覧から配布元、版、ファイル固有の著作権・許諾、生成・変更の有無を確認して同梱する。「Perlに付属していた」だけで全モジュールを同じ権利者名にまとめない。[固定Perlの配布物][perl-dist] |
| Z80の命令仕様、マニュアル | [Z80命令の実装記録](../../z80-implementation-notes.md)は[Zilogの公式マニュアル](https://www.zilog.com/docs/z80/um0080.pdf)の版と照合箇所を記載している。親GitにマニュアルPDFは収録されていない。 | 仕様の照合に使った資料は文献として示す。マニュアルの図表や紙面を転載するときには、その図表について利用条件を確認する。 |
| 開発依存、画像、独自コード | esbuildとVitestは開発依存。標準Webの2本のソースマップに `node_modules` 由来のソース項目はなかった。Gitには旧試験のバイナリ49本と画面記録3枚もある。z80perl自身にはルートのLICENSEや `package.json` のライセンス指定がない。 | 開発ツール一式を再配布する場合は各配布物の許諾を保持する。過去のバイナリ・画面を単独利用するときは、その版で含む内容に対応した出典を添える。独自コードを第三者にどの条件で利用させるかは権利者の判断で、外部コードに別途適用される条件は引き続き表示する。 |

## 3. 利用者が受け取るものに、どう表示を届けるか

| 利用者の受け取り方 | 今の状態 | 修正後に確認すること |
|---|---|---|
| Gitからソースを取得する | 許諾文書はM40とM53に分散。ルートREADMEに第三者の著作物への案内がない。 | READMEから部品別の出典一覧と許諾原文へたどれる。変更した外部コードは、ソースを開いた場所でも由来が分かる。 |
| Web consoleを開く | [ビルド](../../../tools/web/build.mjs)で `runtime.json` に `strict.pm`、`warnings.pm`、`utf8.pm` のソースとサンプル媒体を埋め込む。[標準サーバー](../../../tools/web/serve.mjs)の配信許可は8ファイル。許諾文書はビルド・配信の対象外。 | 画面から「ライセンス・出典」を開くと、配信された版の原典・権利者・許諾本文を読める。GitHubやCPANへの外部リンクに加え、許諾本文も配信する。 |
| サンプルの仮想ディスクを取り出す | `runtime.json` から実際にディスクを復元して8ファイルを確認。外部原本はstrict、utf8、Class::Accessor::Lite、Config::Tinyの4本で、残りは自作モジュール2本とINIファイル2本。ライセンス文書は0本。[媒体の作成元](../../../tools/m53/example-files.mjs) | 出典と許諾をディスク内にも収録し、書き出したものだけで読める。実際にディスクを再度開き、4本の原文のハッシュと、添付文書の両方を確認する。 |
| ROM、スナップショット、試験媒体を単体で受け取る | ROMにはUnicodeデータと移植したソートが入る。保存状態・媒体には保存時点で読み込んだ原本が入る場合がある。親GitのNOTICEは自動では付かない。 | 配布する単位ごとに付属文書をまとめ、ROMには生成元・対応ソースを付ける。試験媒体は実際の収録ファイルに対応した一覧を作る。 |

次の変更は、**①コピー元・権利者・許諾本文の対応表を整備する、②同じ内容を標準Webと書き出す媒体に届ける、③生成物からそれを読めることを試験する**の順で進められる。対応表の1件に必要なのは、部品名・版、原本内のパス、版の固定されたソースURL、原本の著作権表示と許諾文書、コピーまたは移植した範囲、配布先である。無改変であることを保証するファイルにはSHA-256を記す。移植したものには、原本のハッシュと別に、変更の内容・時期を記す。

たとえばソートの出典欄なら、「Perl 5.44.0の `pp_sort.c` の `dynprep` と `S_sortsv_flags_impl` をZ80に移植。原典にはPeter M. McilroyによるソートとJohn P. LindermanによるPerlへの組込みが記載されている」と書いた上で、原本の著作権・許諾表示、変更の内容・時期、対応するソースを示せる。CPAN原本のほうは、上流ファイルを書き換えず、隣の文書に原本情報を置く方法なら、バイト単位の一致を今後も検証できる。

## 4. 調査方法と範囲

- 現在のGitツリーの通常ファイル2,721本を対象にし、空でないもののSHA-256を上記3配布物の全通常ファイルと照合した。完全一致はモジュール5本と許諾文書2本の計7本。サブモジュールは別のGitツリーとして、親が記録したコミットを調べた。
- 完全一致で見つからないものには、ソース、文法、生成器、テスト、Markdown、JSON内の文字列、パッチを調べた。連続する非空行、空白・引用符を正規化したトークン列、実装コメント、開発文書から候補を探し、上表の代表例を原典と照合した。これは翻案を網羅する証明ではない。
- 生成済みWebのROMメタデータ、JavaScriptのソースマップとその原文、サンプル媒体のディレクトリと中のファイルを確認した。公開中の外部サイトの実配信内容、過去の全コミット、Git外で交わした許諾、過去の49バイナリすべての来歴までは確認していない。短い式の著作物性や第三者との契約の有無について、ハッシュや文字列の一致だけでは判断できない。

[perl-readme]: https://raw.githubusercontent.com/Perl/perl5/v5.44.0/README
[artistic]: https://raw.githubusercontent.com/Perl/perl5/v5.44.0/Artistic
[perl-dist]: https://www.cpan.org/src/5.0/perl-5.44.0.tar.gz
[strict]: https://raw.githubusercontent.com/Perl/perl5/v5.44.0/lib/strict.pm
[warnings]: https://raw.githubusercontent.com/Perl/perl5/v5.44.0/lib/warnings.pm
[warnings-regen]: https://github.com/Perl/perl5/blob/v5.44.0/regen/warnings.pl
[utf8]: https://raw.githubusercontent.com/Perl/perl5/v5.44.0/lib/utf8.pm
[lite]: https://fastapi.metacpan.org/v1/source/KAZUHO/Class-Accessor-Lite-0.08/lib/Class/Accessor/Lite.pm
[lite-dist]: https://cpan.metacpan.org/authors/id/K/KA/KAZUHO/Class-Accessor-Lite-0.08.tar.gz
[tiny]: https://fastapi.metacpan.org/v1/source/RSAVAGE/Config-Tiny-2.30/lib/Config/Tiny.pm
[tiny-license]: https://fastapi.metacpan.org/v1/source/RSAVAGE/Config-Tiny-2.30/LICENSE
[tiny-dist]: https://cpan.metacpan.org/authors/id/R/RS/RSAVAGE/Config-Tiny-2.30.tgz
[pp-sort]: https://github.com/Perl/perl5/blob/v5.44.0/pp_sort.c
[ucd]: https://www.unicode.org/Public/17.0.0/ucd/ReadMe.txt
[casefold]: https://www.unicode.org/Public/17.0.0/ucd/CaseFolding.txt
[unicode-license]: https://www.unicode.org/license.txt
[emu]: https://github.com/yappo/z80emuweb/tree/5555ce695c44b7c66ee4031f27ace641b07b0567
[emu-cpu]: https://github.com/yappo/z80emuweb/tree/5555ce695c44b7c66ee4031f27ace641b07b0567/packages/core-z80
[emu-asm]: https://github.com/yappo/z80emuweb/tree/5555ce695c44b7c66ee4031f27ace641b07b0567/packages/assembler-z80
[emu-patch]: https://github.com/yappo/z80emuweb/commit/8b714b50b9dd7e7735b27181d0245db1debff0b6
[github-license]: https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/licensing-a-repository
[carp]: https://github.com/Perl/perl5/blob/v5.44.0/dist/Carp/lib/Carp.pm#L28-L39
[carp-license]: https://github.com/Perl/perl5/blob/v5.44.0/dist/Carp/lib/Carp.pm#L1063-L1074
[test2-context]: https://github.com/Perl/perl5/blob/v5.44.0/cpan/Test-Simple/lib/Test2/API/Context.pm#L82-L103
[test2-ok]: https://github.com/Perl/perl5/blob/v5.44.0/cpan/Test-Simple/lib/Test2/Event/Ok.pm
[warnings-h]: https://github.com/Perl/perl5/blob/v5.44.0/warnings.h#L169
[perly]: https://github.com/Perl/perl5/blob/v5.44.0/perly.y
[bison]: https://www.gnu.org/software/bison/manual/html_node/Conditions.html
