# Z80 Perl

最小の Perl 構文を Z80 アセンブリで解析し、OP tree を作って実行するプロジェクト。

現在は **M0・M1 ともに承認済み**。M1 は手組み OP の `CONST`・`PRINT`・runops。Perl ソースの解析は次の M2 で実装する。

## M1 を動かす

Node.js 22以降を想定。検証した版は25.5.0。リポジトリのルートで実行する。

```sh
npm ci
npm run demo:m1
npm test
```

デモは `Hello from Z80 Perl!` と改行を出力し、終了状態・T-state 数・OP の実行順を表示する。生成物は `build/m1/`。`npm run record:m1` で試験とデモを再実行し、レビュー用成果物を `docs/development/results/m1/` に保存する。

既存の CPU とアセンブラは `z80emuweb` サブモジュールを使う。M1 で見つかった CPU 修正は `8b714b5` として上流へ統合済み。pull 後の HEAD は文書更新も含む `3c3fd8e`。現在の checkout にパッチを適用する必要はない。[発見から修正・文書更新までの記録](docs/development/z80-cpu-bugs.md)と [M1 の再現手順](docs/development/m1.md#再現手順)を参照。

- [実装計画](docs/implementation-plan.md)
- [言語仕様](docs/language-spec.md)
- [M1 の成果・検証・制限](docs/development/m1.md)
- [実行形式とメモリ・I/O](docs/runtime-abi.md)
- [技術と設計を選んだ理由](docs/design-decisions.md)
- [プレゼン計画](docs/presentation-plan.md)
- [Git の管理対象と公開前の確認結果](docs/git-tracking-plan.md)

各 M の完了後にユーザーが確認し、OK を受けてから次の M に進む。Perl の参照版は **5.44.0** に固定する。
