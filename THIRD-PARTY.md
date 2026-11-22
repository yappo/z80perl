# 第三者の著作物の出典と利用条件

z80perlの独自コードは、利用者がPerl版Artistic LicenseまたはGPL v1以降を選んで利用できます。各部品の著作権表示と使用条件は以下のとおりです。[z80perlのライセンス](LICENSE)・[Perl 5.44.0の条件](licenses/Perl-README.txt)・[Artistic全文](examples/m40/Artistic)・[GPL全文](licenses/Copying)

| 対象 | 権利者・適用条件とコピー元 |
|---|---|
| strict 1.14、warnings 1.78、utf8 1.29 | Perl 5.44.0に含まれる無改変の3本。配布物の著作権表示はLarry Wall and others、1993–2026。Perlの条件で再配布でき、ここではArtisticに基づき原文・免責を同梱します。[3本の版付きソースURLと使用箇所](licenses/module-sources.txt) |
| Class::Accessor::Lite 0.08 | © 2008–2010 Kazuho Oku。Perl 5.8.6または以降のPerl 5と同じ条件です。サンプル媒体に原本を収録しています。M22の引数・ハッシュ構築の例とM27のコンストラクタは原本に基づく短い例です。[Lite.pm原本とPOD](https://fastapi.metacpan.org/v1/source/KAZUHO/Class-Accessor-Lite-0.08/lib/Class/Accessor/Lite.pm) |
| Config::Tiny 2.30 | © 2002–2011 Adam Kennedy。保守担当はRon Savage。サンプル媒体に原本と配布元のLICENSEを収録し、M49の試験には設定行を解析する正規表現を利用しています。[Tiny.pm原本とPOD](https://fastapi.metacpan.org/v1/source/RSAVAGE/Config-Tiny-2.30/lib/Config/Tiny.pm)・[配布物の許諾原文](examples/m53/Config-Tiny-LICENSE) |
| Z80のソート | 原典の著作権はLarry Wall and others、1991–2008。ソートはPeter M. Mcilroy、Perlへの組込みはJohn P. Linderman。原典はPerlと同じ条件です。移植の内容と時期をソースに記し、配布するROMにその版の生成器とアセンブリを添付しています。[pp_sort.c原典](https://github.com/Perl/perl5/blob/v5.44.0/pp_sort.c)・[ROMの出典](licenses/rom-sources.txt) |
| Unicode Character Database 17.0.0 | © 2025 Unicode®, Inc.。固定Perlを介して変換したデータをROMに収録しています。Unicode License v3はこのデータの利用・変更・配布を認め、著作権表示と許諾文をコピーまたは付属文書に載せるよう定めています。ROMの利用者にもこの許諾文が届くため、独自コードのPerlライセンスと併用できます。[17.0.0の原典](https://www.unicode.org/Public/17.0.0/ucd/ReadMe.txt)・[Unicodeの許諾全文](licenses/Unicode-3.0.txt) |
| Carp、Test2の試験・診断文 | M33・M59のシンボル表の試験とM36の一部の正規表現はCarpに由来します。© 1994–2013 Larry Wall、© 2011–2013 Andrew Main (Zefram)。M59のイベントの試験と保存した診断文はTest2に由来し、著作権者はChad Granum。各原本はPerlと同じ条件です。[Carp原典](https://github.com/Perl/perl5/blob/v5.44.0/dist/Carp/lib/Carp.pm)・[Test2の記録と出典](docs/development/results/m59/NOTICE.md) |
| 仕様・開発ツール | 文法は固定版のperly.yを参考にし、Bison 2.3で生成した解析表を使います。BisonのCスケルトンには上流の例外条項があります。esbuildとVitestは開発用依存で、各パッケージの許諾文を保持します。Z80命令はZilogのマニュアルを参照しています。[原本文法](https://github.com/Perl/perl5/blob/v5.44.0/perly.y)・[Bisonによる生成物の条件](https://www.gnu.org/software/bison/manual/html_node/Conditions.html)・[Z80資料の出典](docs/z80-implementation-notes.md) |

CLI用のROM（`build/bank/runtime/image.json`）を配布する際は、同じディレクトリに生成される `licenses/` を一緒に渡してください。Web版のROMには `build/web/licenses.html` と `build/web/licenses/` が対応します。Web consoleではフッターの「ライセンス・出典」から、外部サイトへの接続がない状態でも許諾本文とソートのソースを読めます。設定ファイルのサンプルは、書き出した仮想ディスクの `licenses/` に原本の出典と許諾文を収録しています。機械の保存ファイルにはROMも含まれるため、その付属文書と対応ソースも格納します。

M59・M60の試験媒体には、サンプルより多くの著者によるモジュールが入ります。原本のPOD・ファイル内の表示を保持し、配布時には実際に載せたファイルに対応する出典一覧と許諾文を付けます。過去の実行記録を引用する際は、当時の版と各ファイルの出典を参照してください。[M59の記録と出典](docs/development/results/m59/NOTICE.md)
