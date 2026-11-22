# Unicodeの基本演算

`unicode.pl`は文字数・符号位置・部分文字列・検索・ハッシュのキーをZ80で処理する例です。外部へのUTF-8変換をまだ接続していないM51では、表示用の文字列を明示的に`utf8::encode`しています。

`lib/utf8.pm`は参照用Perl 5.44.0に同梱された原本です。内容を変更していません。著作権・免責表示は[PerlのREADME](../../licenses/Perl-README.txt)、再配布条件は[同梱のArtistic License](../m40/Artistic)にあります。[utf8.pmの原本](https://raw.githubusercontent.com/Perl/perl5/v5.44.0/lib/utf8.pm)

実行と固定Perlとの比較は `node tools/m51/check-example.mjs` で行います。Web consoleの「Unicodeの文字操作」からも選択できます。
