# 日本語の設定ファイルを原本モジュールで扱う

Config::Tiny 2.30でUTF-8の.iniを読み、Class::Accessor::Lite 0.08（C::A::L）が生成するアクセサを持つApp::Settingsへ渡す。App::Reportが表示を作り、変更後の値をresult.iniへ書き、再び読む。原本と利用側の4モジュール、strict.pmとutf8.pmは仮想媒体からZ80が読み込む。

通常の読書きの後、ファイル不在、設定構文の誤り、不正な外部UTF-8の既定のエスケープ変換を確認する。モジュールの出典・ライセンスは[NOTICE](NOTICE.md)を参照する。

Web consoleでは「原本モジュールで日本語の設定ファイルを処理」を選ぶ。例に必要な仮想媒体・RAM・実行上限も同時に設定する。

## 実行

```sh
npm run build:bank
node tools/m53/make-media.mjs
node tools/bank/cli.mjs --ram-pages 512 --max-tstates 5000000000 \
  --storage build/m53/input.media --storage-out build/m53/result.media \
  --report build/m53/cli.json examples/m53/settings.pl
```

固定Perlとの全出力・ファイル内容の比較、途中保存からの復帰、読取り専用媒体での失敗を確認する再現用入口は`npm run check:m53`。短いprototype回帰は`npm run test:m53`で実行する。保存復帰はソース解析後の最初の出力で保存する。解析全体を二度実行したという意味ではない。媒体を読取り専用にした経路は、仮想装置の契約に対する検証として通常のPerl比較とは分ける。

結果と試験済みの版は[開発記録](../../docs/development/m53.md)を参照する。配布物のTest::More試験全体や、全CPANモジュールの互換性を示す例ではない。
