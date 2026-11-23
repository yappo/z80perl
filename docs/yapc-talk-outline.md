# Yet Another Perl Computer は誰が作ってもよい
## Z80 CPU で動く Perl VM を作る話

### 本編の流れ

表紙のあとで、ポケコン用に作った Z80 で普段の Perl をどこまで動かせるか試した経緯を話す。Z80Perl と、その上で書くプログラムを区別できるようにしてから、ブラウザの中に作ったコンピュータの構成図を映す。メモリや仮想ディスクの説明はこの図で済ませる。

前半は、このマシンが Perl のソースを読めるようになるまでの話。最初に作った VM には命令を手で並べて渡した。その段階で CPU の不具合にも出会った。次に、その命令をソースから組み立てる部分を作った。`foreach` などを加えると、従来の形式では解析表が倍以上になる。同じ値の並びを一度だけ保存する方法を採った。ここまでは当時の設計と経験を話す。

中盤で、表紙から使ってきた発表ツールも Z80Perl で動いていることを明かす。矢印キーを押すたびに、Z80 上の `projection.pl` が入力を読み、次に映すスライドを選んでいた。ここで、その入力を処理したコードを映す。見出しと本文も、このプログラムが HTML としてブラウザに渡している。

ここからはスライド上でプログラムを実行する。まず、スライドの HTML を出力したのと同じ `print` で挨拶する。出力を見届けてから、いまの一行で `print` と引数がどう結びついていたか、VM がどちらから処理したかを同じ実行で見る。次は、自作の短いコードが使えるところから、CPAN の配布モジュールを呼ぶところまで進む。

`$talk->speaker` の実演では、呼び出した先にも Perl で書かれたサブルーチンがある。そこで挨拶の例に戻り、今度は `print greet("YAPC")` と書く。出力はもう知っている。その分、呼び出し、引数を受け取る `my`、元の `print` への復帰に注目できる。ここで Perl の OP と、それを実装した Z80 の命令を対応づける。

なぜ現代にあえて Z80 で作るのか。直前に見た戻り先や変数の置き場所も、処理系を書く人が決めたもの。前半で触れた最初の VM に戻り、CPU のどの命令が誤動作したか、関連するテストもなぜ根拠にしきれなかったかを話す。生成 AI と開発するとき、何を自分で確かめるかを当時の経験から振り返って結ぶ。

| ページ | 話すこと | 客席に映るもの |
|---|---|---|
| 1–4 | なぜ Z80 で Perl を動かそうとしたか。何を自分で作ったか。 | 表題、作り始めた経緯、Z80Perl と Perl Computer の構成図。 |
| 5–7 | VM が動いてから、ソースを読めるようにするまで。使いたい構文が増えたとき、設計をどう変えたか。 | 手で用意した命令とソースから組み立てる命令の関係。`foreach` などの追加で解析表の持ち方を変えた例。 |
| 8 | このページを表示させた Perl のプログラム | 実際に動いている `projection.pl` のうち、キー入力を読んでスライドを選ぶコード。 |
| 9–11 | 挨拶を出力した一行を、VM がどう実行したか。 | `hello.pl` と出力、同じ実行の OP ツリー、`CONST → PRINT`。 |
| 12–14 | CPAN にあるモジュールも使える。呼び出したメソッドはどこでできたか。 | 発表者名の読み書きと `Yappo` の出力。配布版の [Lite.pm](../examples/m53/lib/Class/Accessor/Lite.pm) の一行。 |
| 15–18 | サブルーチンを呼び、引数を受け取り、戻ってくるまで。 | 同じ挨拶を返す `greet`。呼び出しから復帰までに実行した OP と、それぞれを処理する Z80 のコード。 |
| 19–22 | 自分で処理系を作ると何を決められるか。生成 AI と一緒に作ったものの動作をどう判断するか。 | 変数と戻り先、最初の VM が止まった原因、Z80 の仕様と食い違っていたテストの期待値。 |
| 23 | このコンピュータで発表した | `projection.pl` がスライドの内容を出力する `print` の一行。 |

20分の持ち時間のうち、作った経緯と設計に7〜8分、種明かしと実演に7〜8分を見込む。最後の4〜5分で、あえて Z80 を選んで何が見えたか、生成 AI と開発するときに何を自分で確かめるかを話す。

種明かしのあと、実演のスライドを開くと、その場で Perl のコードが動く。`talk.pl` はモジュールの読み込みを済ませた状態から再開し、オブジェクトの生成、メソッド呼び出し、出力は上映中に Z80 が実行する。OP を振り返る画面は、その実行で採取した記録を使う。

[構成図のもとにした仕様](perl-computer-memory-controller.md)・[最初の VM](development/m1.md)・[ソースを読めるようにしたときの記録](development/m2.md)・[構文を増やしたときの解析表](development/m16.md)・[サブルーチン](../runtime/bank/call-ops.inc)・[変数](../runtime/bank/variable-ops.inc)・[CPU とテストの不具合](development/z80-cpu-bugs.md)

### 採択プロポーザルの本文

[fortee に掲載された原文](https://fortee.jp/yapc-tokyo-2026/proposal/71ae6e0f-377e-4a64-8675-f980ccedb326)

> 本セッションでは私がブラウザ上で実装した Z80 コンピュータ上で実行可能な Perl 処理系を作った時の話をします。\
> Z80 CPU と Perl の実行モデルの違いを踏まえ、限られた CPU・メモリ上でどう Perl の処理系を組み立て、効率よく動かしていくのか。理想的な実装計画と、CPU の限界によってどこで妥協するのかを生々しく紹介します。
>
> 一緒に「die 'hello'」が動くところを経験して感動を共有しませんか?
>
> Z80 全盛期と比べてできることも増えた現代で、あえての縛りを強くした開発をする目的とは？\
> 生成AIを活用したシステム開発が活発になってきた現代において大事なエンジニアとしての考え方や、忘れたくない技術力の成長ポイントなどを詰め込みます。
>
> CPU の話が多いですが Z80 はめちゃくちゃ簡単なので、コンピュータに興味がある方なら誰でも理解できる構成にする予定です。
>
> There’s More Than One Way To Design Instructions.\
> TMTOWTDI !

### 過去の発表の調査メモ

| 発表 | 公開原稿の運び |
|---|---|
| [Java For Perl Mongers（YAPC::Asia 2014）](https://github.com/yappo/yappo.github.com/blob/master/talks/20140829-yapcasia2014-javaforperlmongers/index.md) | コードを見せて Java と Perl のどちらかを聞き、両方で動くと明かす。そこで終わらず、さっきの `System.out.println` を B::Deparse で読み直す。Perl がドットを文字列連結と読むところまでが答え。 |
| [Ajax Application Testing（YAPC::Asia 2010）](https://github.com/yappo/yappo.github.com/blob/master/talks/20101016-yapcasia2010-jstapd/index.html) | テストを書く場面、入れ子のタイマーを順番に読めるコードへ直す例、make test が先。内部解説まで来て初めて、完了確認を10ミリ秒ごとの問い合わせから long polling に変えたと明かす。 |
| [Groonga 発表原稿（2011）](https://gist.github.com/yappo/888069) | grep で検索するところから始まる。索引にすれば速くなるが、日本語の文には英語のような空白がない。雨の短文を使って、次の仕組みが欲しくなる順に進む。 |
| [App::Ikachan（YAPC::Asia 2011）](https://github.com/yappo/yappo.github.com/blob/master/talks/20111014-yapcasia2011-ikachan/index.html) | IRC を使う人、仕事で使う人、用途ごとに Bot を立てている人と質問を絞る。そこで接続をまとめて HTTP から呼ぶ発想が出て、昼休みに CPAN に出した実物のデモにつながる。 |
| [ついに顕在化しはじめた Exception リスク（PerlCasual 2013）](https://github.com/yappo/yappo.github.com/blob/master/talks/20130329-perlcasual7-exception/index.md) | 文字列を die して $@ を調べる例から、オブジェクトを投げるところへ進む。途中で「受け取る側は？」と視点を返し、例外処理中の例外や DESTROY での eval に話が届く。 |
| [microservices な Web サービスのつくりかた（YAPC::Asia 2015）](https://github.com/yappo/yappo.github.com/blob/master/talks/20150821-yapcasia2015-microservices/index.md) | Perl 4 時代に mkdir、FTP、chmod で CGI を公開する場面まで話を戻す。身近な model から worker、別サービスへ進み、いつ分けるかを問う。 |
