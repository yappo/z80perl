# 原本と利用例の出典

- `lib/Config/Tiny.pm`: Config::Tiny 2.30の原本。SHA-256は`d4d9293855a91b436198b1f6dacd26d73d5e6d6f2c342ca21bf4ab6488d37496`。配布物のLICENSEを`Config-Tiny-LICENSE`に保持する。配布元はhttps://cpan.metacpan.org/authors/id/R/RS/RSAVAGE/Config-Tiny-2.30.tgz。
- `lib/Class/Accessor/Lite.pm`: Class::Accessor::Lite 0.08の原本。ファイル末尾の著作権・ライセンスを保持している。著作権者はKazuho Oku（2008–2010）。[原本](https://fastapi.metacpan.org/v1/source/KAZUHO/Class-Accessor-Lite-0.08/lib/Class/Accessor/Lite.pm)・[配布アーカイブ](https://cpan.metacpan.org/authors/id/K/KA/KAZUHO/Class-Accessor-Lite-0.08.tar.gz)
- strict.pmは`examples/m40/lib/strict.pm`、utf8.pmは`examples/m51/lib/utf8.pm`の固定Perl 5.44.0原本を、媒体の構築時にコピーする。仮想ディスクの `licenses/` にも[モジュールの出典](../../licenses/module-sources.txt)、Perlの著作権・免責表示、Artistic原文、Config::TinyのLICENSEを収録する。
- `lib/App/*.pm`、`settings.pl`、`settings.ini`はこのプロジェクトの利用例である。CPANモジュールの代用ではなく、原本の公開APIを使う。

[Config::Tinyの原本](https://fastapi.metacpan.org/v1/source/RSAVAGE/Config-Tiny-2.30/lib/Config/Tiny.pm)の著作権表示はAdam Kennedy（2002–2011）、保守担当はRon Savage。

配布物の試験全体を取り込んだものではない。媒体のバイナリや保存状態はbuild以下へ生成し、Gitへ含めない。
