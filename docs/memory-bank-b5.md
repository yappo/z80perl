# B5：ソース・追加単位・解析状態の寿命

2026-09-30、ABI24で実装・検証を完了した。B4は`5033929`へ通常コミットしPR #2へ反映済み。[実施記録](development/bank-b5.md)、[保存成果](development/results/bank-b5/README.md)、[基盤計画](memory-bank-plan.md#b5ソースとコンパイル単位の寿命を分ける)を参照する。

## 初回起動と追加を分ける

`machine32_initialize`だけがallocatorと各名前空間を初期化する。以後の入力は同じRAM上で受け取り、機械が所有するglobal HVを各実行contextへ渡す。定数解析の専用contextは私有のglobal HVを使い、利用者のglobalを共有しない。装置は引き続きE0のbyte読取り、E1の残量有無だけを持つ。

初期入口は複数の名前付きframeを順番に読み、Z80で解析・実行する。frameはu32の名前長・ソース長とそのbyte列。ホストはソースを文へ分割したりOPへ変換したりしない。最初の入力が空、またはframeが途中で切れた場合は入力エラー。正常に一つ以上終えた後のEOFで終了する。

## 内部入口

| 入口 | 役割 |
|---|---|
| `machine32_enter` | 外側のunit/compiler/execution・窓C・phaseを管理vectorへ保存し、内側の根を空にする |
| `input32_unit` | 入力frameからZ80自身がsource/name bufferとunitを作る |
| `machine32_compile` | 現在のunitを解析し、成功後のcompilerとunitのsource保持を解放する |
| `machine32_compile_finish` | 内部試験等でstep実行を受理まで進めたcompilerを片付ける |
| `machine32_execute` | 共有globalを保持したexecutionを作り、現在のunitを実行する |
| `machine32_source` | 入力・解析・実行の順に上記を呼ぶ |
| `machine32_restore` | 内側の所有物を解放し、外側の根・窓C・phaseへ復帰する |
| `machine32_commit` | 前の完了済み実行を解放して現在の単位を残す。外側に未完了compilerがあれば拒否する |
| `machine32_close` | 現在と退避したcontext、共有global、frame vectorを解放する |
| `unit32_drop_source` | unitのsourceへの所有参照だけを外す。解析中のcompilerが持つ独立した参照は残る |

`enter`と`restore`はcompiler/実行helperのbusyが0の境界で呼ぶ。命令途中へ再入するAPIではない。外側の解析を未完了のまま残す試験では、compilerのZ80 step境界で内側を実行し、`commit`ではなく`restore`で戻る。

## 所有者と保存形式

常駐の`M32_GLOBAL`がglobal HVを1参照所有する。各executionも独立にretainする。`M32_FRAMES`は幅16 Bのvectorで、各frameはunit/compiler/executionのu32 ID、窓Cのu16選択値、phaseの1 byte、予約1 byte。unitの所有者はcurrent rootからframeへ移り、単に退避するだけでは参照数を増やさない。compiler/executionは対応contextの破棄責任を保存する。

直前の単位を全部歴史として残す構造にはしない。正常な逐次入力では`commit`で古い実行とunit rootを外す。globalが保持するCVや戻り値が必要とする古いunitは、その所有者が残る間だけ生きる。unitの管理索引はCVを所有せず、CVからunitへの参照と不要な相互所有を作らない。実際に作った循環参照の自動回収は追加しない。

名前とソース位置はunit側の独立した管理データであり、ソースbufferを解放しても残る。ソースbyte位置・行番号・内部長さはu32、言語のIVは従来の符号付き16ビット。ASCIIの対応範囲も変えない。

## 失敗の境界

入力不足・解析失敗・実行失敗では、内側の位置でZ80が診断を出してから、その内側を破棄して外側へ戻す。入力cursorや、すでに実行したPerlコードのglobal更新は巻き戻さない。これはメモリ所有者と解析状態を復帰する内部APIであり、モジュール読込の取引を実装したという意味ではない。

`require/use/BEGIN`、package、module間のprototype公開等の言語上の意味は今回追加しない。原本C::A::Lは変更せず入力へ渡し、次の未対応構文で止まることを記録する。

## 受け入れ

基盤計画の4097/6801/8193/65,537 B入力、引用/token/名前/改行のページ境界、合計64 KiBを超える3単位以上、古いclosure/OP/値の保持、ソース解放後の名前、最後の非循環所有者の回収、未完了の外側解析への成功/失敗からの復帰を実Z80で確認した。追加51件と関連210件の試験、原本C::A::L、性能、再構築の結果は保存成果を参照。B4の保存結果は上書きしない。
