# M53の題材：Config::TinyとC::A::Lを使う設定ファイル処理

ユーザーから題材の選定を委任されたため、Config::Tiny 2.30を新しい対象として選ぶ。既に実行したClass::Accessor::Lite 0.08（C::A::L）と組み合わせ、日本語を含む設定ファイルを読み、オブジェクトへ値を渡し、変更後の設定を書き出す例を作る。

Config::Tinyは.ini形式の読書きを提供するPure Perlの実装である。[配布元の説明](https://metacpan.org/release/RSAVAGE/Config-Tiny-2.30/view/lib/Config/Tiny.pm)と、CPANから取得したlib/Config/Tiny.pm・META.jsonを確認した。readは3引数open・local $/・readline・closeを使い、writeはハンドル指定のprintを使う。read_string/write_stringは正規表現、配列・ハッシュ、ソート、文字列操作を組み合わせる。対象として選ぶ理由は、単なる読込み成功だけでなく、M46〜M52で追加する機能を一連の操作として確認できるためである。

## 固定する原本

- 配布URL: https://cpan.metacpan.org/authors/id/R/RS/RSAVAGE/Config-Tiny-2.30.tgz
- 配布物SHA-256: b2f7345619b3b8e636dd39ea010731c9dc2bfb8f022bcbd86ae6ad17866e110d
- lib/Config/Tiny.pm SHA-256: d4d9293855a91b436198b1f6dacd26d73d5e6d6f2c342ca21bf4ab6488d37496
- ライセンス: 配布META.jsonのperl_5。取り込む際はLICENSEと出典を同時に保持する。
- 取得・調査用の原本はbuild/m53/reference。実装の不足に合わせてモジュールの原本を加工しない。

## 依存関係の区別

META.jsonのruntime.requiresにはFile::Spec 3.30、File::Temp 0.22、Perl 5.008001、strict、utf8が記載されている。lib/Config/Tiny.pmの実際のソースが直接useするのはstrictと版指定で、read/writeの実装にFile::SpecやFile::Tempの呼出しはない。配布物の試験はTest::Moreや一時ファイルを使う。原本の利用例の実行と、配布試験全体の成功を区別する。宣言された依存関係を削除した原本や、同名の代用モジュールを用意する方法は採らない。

M53では、仮想媒体へ置いた原本Config::Tiny・C::A::Lと実際に呼ぶ依存先をZ80がrequire/useする。テストのためにホストでPerlを解析した結果を渡さない。M49/M52までに、選んだAPIの通常操作と診断で不足する構文・挙動を短い入力で切り分ける。

## 確認する利用例

1. 日本語、空値、値0、配列形式の設定を含む.iniをUTF-8として読む。
2. Config::Tinyのread/read_stringの結果を、C::A::Lで生成したアクセサを持つオブジェクトへ渡す。
3. 値を変更してwrite_string/writeで別ファイルへ出力し、再読込みする。
4. 出力バイト列・読み取った値・標準出力を固定Perl 5.44.0と比較する。
5. ファイル不在、構文不正、読取り専用、文字コードの不正、保存復帰を、各層の契約に沿って確認する。

選定時には題材と原本を調査・固定し、その後M53でZ80上の利用例を実行した。通常操作・診断・保存復帰・媒体の比較は[M53記録](development/m53.md)を参照する。全CPANモジュールへの互換性や、上記の配布試験全体の成功を示すものではない。
