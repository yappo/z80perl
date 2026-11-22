# warningsの公開例

`lib/warnings.pm`はPerl 5.44.0の原本（バージョン1.78）を変更せずに置いたものです。
SHA-256: `732b1dfd9140f79d5a98f48f67beb70db5457bd7ab2612b114181e98f7af3d25`。
著作権・免責表示は[PerlのREADME](../../licenses/Perl-README.txt)、再配布条件は[同梱のArtistic License](../m40/Artistic)にあります。[warnings.pmの原本](https://raw.githubusercontent.com/Perl/perl5/v5.44.0/lib/warnings.pm)

```sh
npm run build:bank
node tools/bank/cli.mjs examples/m41/warnings.pl --module lib/warnings.pm=examples/m41/lib/warnings.pm --max-tstates 2000000000
```

Webのサンプル「warningsと警告制御」も同じ2ファイルを登録します。サンプル選択時に実行上限を少なくとも20億T-stateへ設定します。モジュール本体の解析・実行もZ80が行うためです。

未初期化値の警告、カテゴリ単位の抑止、数値警告のFATAL化とevalによる捕捉、明示的なwarnがno warningsでも実行されることを確認できます。全警告カテゴリの発生処理が実装されたという意味ではありません。[対応範囲](../../docs/m41-warnings.md)を参照してください。
