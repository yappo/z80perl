# M7 コアの受け入れと再現手順

M7 は M6 の ABI 6 と同じ Z80 処理系を通して検証する段階。新しい言語機能や M7 専用の機械語は追加しない。状態と実測結果は [実施記録](development/m7.md)に集約する。

## 新しいチェックアウトから実行する

リポジトリを clone した後、そのルートで実行する。

```sh
git submodule update --init --recursive
npm ci
python3 tools/m0/build_reference.py
npm run record:m7
npm run demo:m7
npm run start:m6
```

- Node.js 22以上（実測25.5.0）、Python 3.9以上（実測3.9.6）、GNU Bison **2.3**、C コンパイラ、make、Git が必要。npm と実行環境の実測版は [summary.json](development/results/m7/summary.json)。他の OS や別のツール版での動作保証ではない。
- CPU/assembler は Git の submodule commit、npm は package-lock.json、Perl は reference-perl.json の版と原本 SHA-256 を使用する。Bison は生成スクリプトが版を検査する。比較用 Perl にシステムの Perl を代用しない。
- submodule の登録 URL は SSH。GitHub の SSH 認証がない環境では、必要に応じてローカル設定だけを HTTPS に変更できる: `git config submodule.z80emuweb.url https://github.com/yappo/z80emuweb.git`。その後 submodule update を実行する。
- Perl アーカイブ取得にはネットワークが必要。保存済みの原本がある場合は `python3 tools/m0/build_reference.py --archive <archive.tar.gz>` でもよい。どちらも同じ SHA-256 を検査してから展開・コンパイルする。
- `record:m7` は build/ 以下へ再構築・試験し、成功した成果物を docs/development/results/m7/ へ保存する。M0〜M6 の保存記録を上書きしない。読み取りだけで既存の証拠を確認したい場合は保存済み JSON/TAP を参照する。
- `test:m7` は M6 のビルドと M7 の111件だけ、`npm test` は依存と全段階を含む。Web 起動と Z80 デモだけなら参照 Perl のビルドは不要。
- Web の利用 URL は `http://127.0.0.1:8080/`。M7 でも M6 の UI/バイナリを使用する。既存 `npm start` は当時の M2 の再現用として維持する。

## 独立したビルドディレクトリでの再現検査

```sh
npm run record:m7
npm run reproduce:m7
```

[reproduce.mjs](../tools/m7/reproduce.mjs)は一時ディレクトリに新しいローカル Git clone を作り、固定した submodule を別に checkout する。元の node_modules、構築済み Perl、解析表、Z80 バイナリはコピーしない。

npm の取得済みキャッシュから `npm ci --offline` を実行し、SHA-256 が一致する元の Perl アーカイブから参照 Perl を再コンパイルする。その後、全段階のビルド・試験と統合デモ、Web bundle のビルドを実施する。ダウンロードキャッシュのない環境は、先に通常の `npm ci` を実行する。

未コミットの M7 も検証できるよう、ソース・ツール・試験・例・lockfile の内容を clone 上に反映する。**baseCommit だけを最終ソース版とは扱わない。** summary.json と reproduction.json の `source.files` は上記ファイルの SHA-256、`source.fingerprint` はそれと submodule commit をまとめた識別値である。今回の追加分を含む内容をこの識別値で対応づける。試験で読み取る過去の保存バイナリ・観測 JSON は baseCommit の Git tree に固定され、今回の差分で変更していない。したがって再現する版は baseCommit と fingerprint の組で示す。その他の説明文書と今回の実行ログは処理系の入力ではないため、成果物 manifest と Git で別に管理する。

今回の再現検査は成功し、[reproduction.json](development/results/m7/reproduction.json)に保存した。再現検査は10成果物をバイト単位で照合する。機械語、命令一覧、シンボル表、解析表・生成報告・Bison の状態一覧に加え、出力・OP tree・トークン・実行履歴・T-state・メモリ測定も一致を要求する。TAP の実時間や記録日時は一致条件に含めない。一時 checkout は終了時に削除し、手順の成否と比較結果を保存する。

これは**同じホストで以前の build/ の生成物に依存せず再現したこと**を確認する手順。別 OS、未取得パッケージのネットワーク配布、物理 Z80 での実行は確認範囲に含めない。

## 仕様から証拠をたどる

| 要件・主張 | 実装 | 最終コアの証拠 |
| --- | --- | --- |
| ソースを Z80 が字句・構文解析して木を作る | runtime/m6.asm、m6-lexer.inc、m3-compiler.inc、m4/m5/m6-actions.inc | acceptance.json の core-demo: token・還元・木・実行順。解析完了前の出力なしは rejected の dead_branch_syntax |
| OP が次の OP を返し runops が継続する | runtime/shared/scalar-runtime.inc | core-demo と finale の tree/trace、M6 の session 試験 |
| my・undef・コピー・mutable SV・global fallback | runtime/m3-values.inc、m3-compiler.inc | M0 の初期化・コピー・shadowing・global ケースを M6 で再実行 |
| 符号付き16ビット、演算ごとの折り返し | runtime/m3-values.inc | integer-vectors 全15件。通常 Perl 互換とは分類しない |
| 整数除算・ゼロ方向丸め | 同上 | mode=integer の参照比較、負数4通り、途中折り返し、ゼロ除算 |
| if/elsif/else・while・毎回の my 初期化 | runtime/m4-values.inc、m4-actions.inc、m5-actions.inc | M0 分岐・反復の全例、統合デモ、M4/M5/M6 の回帰試験 |
| warn は継続、die は停止 | runtime/m6-values.inc | M0 warn/die 全例、M6 診断69試験、最後の2 OP |
| 未対応を勝手に解釈しない | lexer/parser と型・部分集合検査 | rejected-cases 全22件。実行時の型エラーと解析時拒否を区別 |
| 容量超過を検出する | ABI 定数と Z80 側の境界検査 | M7 source/pad/global/SV/OP/parser の成功側と超過側各6例、および過去段階の helper 境界試験 |
| 領域を上書きしない | ABI 配置とホストの書き込み監視 | memory-map.json、各ケースの touches と used。コード・表・ソースへの書き込み0 |
| ブラウザと CLI が同じコアを使う | tools/shared/、web/session.mjs | 全段階の session 回帰、M6 の実ブラウザ確認記録。M7 で UI を追加変更していない |

一次資料の Perl 5.44.0 の perly.y/run.c/op.h と Z80 側の関係は [設計判断](design-decisions.md)と [実装計画](implementation-plan.md#9-一次資料)を参照する。ホストで実行する Bison は解析表の生成器であり、実行時の Perl parser ではない。

## メモリ測定の読み方

[memory-map.json](development/results/m7/memory-map.json)はシンボルから得た半開区間 `[start,end)` を並べ、全領域の重なりと容量定数を検査した結果。コード・解析表は実際の末尾まで、データ領域は予約した容量を記載する。image21,800バイトには ORG 間の隙間が含まれるため、使用コード量の合計とは違う。

`used` は生成数または最大使用量。OP は16バイト、SV・名前・束縛は8バイト、値スタックの参照は2バイトで換算する。変数値の領域は固定予約で、global の materialized 数は値が作られた状態を表し、メモリを動的確保したサイズとは呼ばない。`touches` は初期化のゼロ書き込みも含むので、生存する値の量とは別。

parser/value/scope/temp は既存の高水位記録、CPU は解析・実行中の最小 SP、compile-scope は実際に書かれた最上位アドレスから測定する。解析時スコープ領域は一括初期化されず push で書かれることを m3-compiler.inc で確認した。正常・異常・ホスト停止のどの場合も許可領域外の書き込みは失敗とする。

計測値は保存した有限個の入力に対する値であり、任意のプログラムの最大値や安全性の形式証明ではない。M7 の最大値と、M6 の1,000反復等の別入力の測定を混ぜない。traceLimit=0 はホストが履歴を保存しない設定で、Z80 の OUT 命令は消えていない。T-state は追跡命令を含む。解析→boot、runops→終了の差分には通知処理の一部を含む。

## 残る制限

- ASCII、十進整数、1式1種類の変数、条件式の最小構文、括弧なし出力等は [言語仕様](language-spec.md)の部分集合。UTF-8、浮動小数点、文字列から数値への変換は未対応。
- 固定領域は source4,096バイト、OP512個、定数SV256個、pad128個、global128個など。ネスト上限は文脈で parser 使用量が変わる。例で17重を通したことを一般的な17重保証とはしない。
- 名前/定数文字列/temp/scope 等の独立容量限界は、より先に source/OP/parser の限界に到達する場合がある。M7 でソースから全領域を満杯にできたとは主張しない。過去の手組み OP/helper 試験は別の証拠として残す。
- die の終了通知35と Perl OS 終了コード255は別。case.pl 固定。例外の巻き戻し・eval・参照カウント・クロージャは未対応。
- 単一64 KiBマップを使用中。バンク切り替えは未実装で、Z80 の総メモリ容量の限界という意味ではない。
- [M7 後の拡張](post-m7-backlog.md)、本番向け UI、スライド・録画・リハーサルは別途検討する。
