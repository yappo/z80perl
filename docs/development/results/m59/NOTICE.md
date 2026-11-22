# M59・M60の原本試験と診断文の出典

[originals.json](originals.json)、[acceptance-dq.json](acceptance-dq.json)、[directives-dq.json](directives-dq.json)の標準エラーには、Test2::API::Contextがコンテキストの解放忘れを説明する文章が含まれます。これはTest-Simple 1.302219の原本が出力した診断で、著作権者はChad Granum、配布条件はPerlと同じです。出力本文は実行時の記録として保存しています。[該当する診断文](https://github.com/Perl/perl5/blob/v5.44.0/cpan/Test-Simple/lib/Test2/API/Context.pm#L82-L103)・[著作権と許諾](https://github.com/Perl/perl5/blob/v5.44.0/cpan/Test-Simple/lib/Test2/API/Context.pm#L1027)

M59の原本はPerl 5.44.0の配布物から取り出しています。Test::Builder、Test::More、Test2の各ファイルに記載された権利者はそれぞれ異なります。ファイル固有のPODと権利表示は原本のまま保持します。Config.pmとConfig_heavy.plは上流のconfigpmに仮想機械の設定を渡して生成したものです。[収録ファイルとハッシュ](dependencies.json)・[Perl 5.44.0配布物](https://www.cpan.org/src/5.0/perl-5.44.0.tar.gz)・[configpm](https://github.com/Perl/perl5/blob/v5.44.0/configpm)

新しく作る試験媒体には、収録したファイルごとのSHA-256と版付きソースURL（生成ファイルは生成元）を `licenses/test-media-sources.txt` に記録します。既存チェックポイントからの再開では元の試験媒体を照合し、旧形式の媒体はそのまま、再保存する準備済みスナップショットに出典一覧を格納します。

M60では[Class::Accessor::Lite 0.08](https://cpan.metacpan.org/authors/id/K/KA/KAZUHO/Class-Accessor-Lite-0.08.tar.gz)と[Config::Tiny 2.30](https://cpan.metacpan.org/authors/id/R/RS/RSAVAGE/Config-Tiny-2.30.tgz)の配布試験も使用します。コピー元と固定ハッシュは[追加ファイルの一覧](prepared-extra-files.json)にあります。[モジュールの著作権・許諾](../../../../licenses/module-sources.txt)・[Config::Tinyの許諾全文](../../../../examples/m53/Config-Tiny-LICENSE)
