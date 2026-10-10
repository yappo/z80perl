# B6：標準CLI・Webと保存可能な機械

2026-09-30。実装・検証済み。B5のABI24を標準入口へ接続する。Z80機械語はB5の全33ページと同一で、ホスト側の入力・表示・保存形式を追加する。結果とブラウザの確認範囲は[実施記録](development/bank-b6.md)を参照。

## M26での入力形式の更新

以下のB6のABI24・8 Bヘッダ等は実装当時の記録である。現行ABI34では、用途1 B（0=実行、1=登録）、名前長u32、ソース長u32、名前、原本の順に送る。登録用を先に送った後、実行用を入力順に実行する。共有sessionの入力には省略時runとなる`kind: 'run' | 'module'`を加えた。CLIの`--module NAME=FILE`、Webの用途選択と保存復帰が対応する。登録はZ80のprivate HVで行う。require/useから@INC検索・追加解析・実行・復帰を接続した。同じ登録ソースの再解析は別unitとして観測し、入力との対応は一対多になる。詳細は[M26契約](m26-modules.md)、実施結果は[M26記録](development/m26.md)を参照。

## 起動と入力

```sh
npm start
# 別のターミナルでCLIを使う場合
npm run build:bank
node tools/bank/cli.mjs -e 'my $n=2; print $n+3;'
node tools/bank/cli.mjs first.pl second.pl --ram-pages 512 --report build/result.json
```

CLIとWeb Workerは`tools/shared/bank-session.mjs`の`ExecutionSession`を使う。`PerlComputer`、メモリ装置、byte FIFO、imageは共通であり、ホストにlexer/parser/runopsは置かない。`tools/bank/run.mjs`は開発測定用の入口として残る。

入力は順序付きの`{name: string, bytes: Uint8Array}`。各原本のSHA-256を保持する。名前はFIFOのフレームにUTF-8で符号化するが、Perl言語のUTF-8対応を追加した意味ではない。ソースのbyte列は変換せずに渡す。フレームのu32長さ・順序・EOFは[B5](memory-bank-b5.md)を継承する。ファイル名が同じでも、入力の順番と原本hashは独立している。

Z80が出すphase 1と、消費済みFIFO位置、現在のunit IDから、原本とコンパイル単位を観測上で対応させる。内側から外側へ戻るphase 1で対応を上書きしない。これは表示用の索引で、unitを生存させる所有者ではない。FIFO以外で作られた内部unitは、原本との対応が未観測の場合がある。

Webのファイル追加は選んだファイルをページ内で読み、Workerへbyte列を渡す。HTTPサーバーは静的ファイルのGET/HEADだけを受け付け、入力ソースを受信するAPIはない。将来のストレージも同じbyte入力契約へ供給できる。Perlのfile/PerlIO、require/use、ファイルシステムを実装した成果ではない。

## 構成の検査

起動前に、機械形式1、ABI24、imageのSHA-256、ROM配置、boot descriptor、RAM量を検査する。既定RAMは256ページ（1 MiB）、既定時間上限は10億T-state。RAMは17〜32768ページの構成を受け付ける。17ページは初期構造に必要な下限で、Perlプログラムが動く容量を保証しない。実行中の確保失敗はZ80が診断する。

時間上限は利用者が変更できる。重いsortや長い反復に十分な上限を設定する必要がある。T-stateを省略して高速化する機能は入れない。Webは25,000 T-stateごとに制御をWorkerのイベントループへ戻し、約200 ms間隔で表示を更新する。UIの待ち時間とCPUの実行時間は別である。

CLIのstdout/stderrは装置のbyte列をそのまま出す。正常/異常終了、手動停止、時間上限を区別し、HALTへ到達する前の時間上限を終了コード0だけで成功扱いしない。

## 読取り専用の観測

- CPUの16ビット番地、選択中の16ビット物理ページとページ内offset、32ビット管理IDを別の欄で表示する。
- PCのラベルは実際に選択されたROMページから求める。同じ補助ルーチンを各ROMへ複製するため、リンク時に各組で実際に定義したラベルを保存する。別の組からのimport EQUは含めない。
- コンパイル単位を選び、OPのchild/sibling/nextとoperand、物理配置を表示する。root/next表示とrunopsの開始通知を区別する。
- 解析文脈、値/呼出し/反復の管理vector、CV捕捉、SVの種類と所有数、RAM・ROMの用途別量を表示する。
- CPU番地または物理ページを指定し、最大256 Bを直接読める。メモリを表示するためのOUTやFIFO消費は行わない。

任意のT-stateでは、IDやポインタの複数byteを書いている途中もある。`bank-observation.mjs`は1種類256レコード、読取り256 KiB、8,192回の物理読取りを既定上限とし、不完全な値は部分結果として説明する。表示のために未検証の長さ分を確保したり、無制限に表をたどらない。所有者の厳密な検証は`bank-inspect.mjs`のOP境界検査を使い続ける。

容量の表示は、レコード/バッファ/vectorの論理量と、ページallocatorが確保した物理量を区別する。共有や内部管理領域があり、各欄を単純加算してRAM量にしない。現在の字句番号や解析位置は表示するが、このABIで通知していないtoken履歴をホストの再解析で作らない。

`die`や解析失敗後はB5の失敗処理により内側の文脈が破棄される。既に回収されたOP/変数を生存しているようには表示しない。原本hash、診断、出力、保存済みの実行通知は別に保持する。

## 一時停止、保存、復帰、reset

任意T-stateで一時停止・観測できる。一方、永続保存はB1のCPU復帰契約に従い、命令queueが空、IFF1/IFF2がfalse、割り込み保留なし、HALT/終了前、内蔵装置のみの境界に限る。UIに可否と理由を表示し、「保存可能な命令境界へ」で実際のCPUを進める。2個の選択byteの間の状態も保存し、装置内で一括更新へ変えない。

保存形式は`z80perl-machine-snapshot` version 1。CPUスナップショットversion 3を包み、物理ページと入力byte列を明示的な16進文字列、書込み回数のMapを組の配列にする。外側のSHA-256は破損検出用で、第三者の署名ではない。読み込む前にCPUの数値・境界、入力/原本hash、対応するimage/ABI、構成、ROMの全byteを検査する。ROMのRAM量記述は、同じ搭載量でロードしたimageと照合する。

Webの「機械を保存」はJSONを表示し、ファイル保存リンクとコピー操作を提供する。「機械を復帰」は保存ファイルをページ内で読み込む。「実行記録」は任意停止状態の観測記録であり、再開用形式とは異なる。

```sh
node tools/bank/cli.mjs -e 'print "saved";' --compile --save build/machine.json
node tools/bank/cli.mjs --restore build/machine.json --report build/resumed.json
```

CLIで停止モードと`--save`を併用した場合、直後の保存可能な命令境界まで進める。復帰時は元のソース・RAM・時間上限を引き継ぎ、コマンド引数で差し替えない。既に出力したbyte列は保存状態へ残すが、CLIの端末へは復帰後に追加された出力だけを出す。

「電源リセット」はCPU・選択値・入力位置・観測索引を初期化する。物理RAMを消去せず、次のZ80 bootが管理領域を初期化する。保存時点へ戻す操作とは異なる。

## 現在の制限

任意命令途中、割り込み有効、HALT/終了後の永続復帰は未対応。大規模な状態ではJSONが大きくなり、ホスト側でその記録を保持するメモリも必要になる。bounded表示は全オブジェクトの完全ダンプでも所有権証明でもない。ブラウザごとのファイル保存・選択操作の確認範囲は実施記録で明記する。

技術選定は[D122](design-decisions.md#d122標準入口と観測保存の境界を共通化する)。旧Web sessionはABI21の比較用fixtureとして`tools/m20/session.mjs`へ移した。標準Web/CLIの旧ABI選択や後方互換性を維持する入口にはしない。
