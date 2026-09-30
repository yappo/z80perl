# B4の更新可能なsubstr：実装を継続するための設計メモ

2026-09-30。実装前に残した具体化。続報: `runtime/bank/substr-alias.inc`へ反復read/writeを実装し、部品19件と準備済みOP28件で検証した。現在の結果と残作業は[B4記録](bank-b4.md)・D105を参照し、以下は設計時点の順序と根拠として保持する。[B4記録](bank-b4.md)・D104から続く。2/3引数の更新先、引数・foreach・参照・入れ子を、現行ABI21の契約どおり新しい管理SVへ接続する。B4〜B7の自律実施の範囲内である。

## 保持する値

- tag 9の共通32 B SVを使う。payload +8に所有するtarget SV ID、+12にoffsetの絶対値u32、+16にlengthの絶対値u32、+20に所有する読取りcache SV ID。
- flagsのbit 0は負のoffset、bit 1は負のlength、bit 2はlengthの指定あり、bit 7は既存readonly。length省略と指定した0を区別する。
- 書込み後の正の指定lengthはreplacementのbyte長へ更新する。負のoffsetの絶対値は `元の絶対値 - 実際に除いた長さ + replacementの長さ`。符号flagは結果が0でも保持する。これらは16ビットIVへ切り詰めない。
- ただし、絶対値が0になった時のget/set範囲は先頭の位置0を使う。固定Perlの `translate_substr_offsets` は負の履歴flagがあっても数値 `-0` を負数としない。`my $s="abc"; my $r=\substr($s,-1,1); $$r=""; print "[$s][$$r]"; $$r="X"; print "[$s][$$r]";` は `[ab][][Xab][b]`。履歴flag自体は次のmetadata更新に残す。この例を別名実装の回帰へ含める。
- cacheは毎回の読取りで更新する。普通の値コピーは解決したrvalueをコピーし、別の更新先を作らない。参照生成はtag 9自体を所有する。RVの型名はLVALUE。

## CPUの再帰を使わない読取り

1. 元のaliasが呼出し元から所有されている間、targetのalias chainを辿って、そのID列を管理vectorへ保存する。vector内のIDは借用。元のaliasがtargetを強く所有し、処理中にユーザーコードを呼ばないことを根拠にする。
2. AV/HVの要素別名は既存の解決を使うが、substrに到達した時はrvalueへ変換せずraw IDで止める入口を設ける。
3. 最も内側の普通の値を文字列化し、その所有PVから始めてID列を逆順に処理する。各aliasの範囲は `substr32_range`、切出しは `pv32_slice`を使う。範囲外はundef ID 0とする。
4. 新しいcacheの所有者を確保してから公開し、古いcacheと一つ内側の一時PVを解放する。最外側cacheのIDを借用で返し、読取り処理自身の一時所有者とvectorを解放する。
5. 途中の確保・範囲検査の失敗でも、一時PVとvectorを必ず回収する。更新済みの内側cacheはaliasが所有する有効な状態である。

## 入れ子への書込み

1. replacementを先に文字列snapshotへ変換して保持する。変換そのものが別のsubstr aliasを読む場合に備え、読取りと書込みの作業欄を分ける。
2. 書込み対象chainを一度読み、内側のalias cacheを現在値で揃える。
3. 外側から内側へ、現在のreplacementを当該aliasのtargetの旧文字列にspliceして次のreplacementを作る。元のtargetはまだ変更しない。
4. 各aliasの変更後offset/length/flagsを、IDとともに16 B等の管理vectorへ保存する。途中で失敗した場合は新PV・一時変換・vectorを解放する。
5. 最後の普通のtargetへ既存のreadonly検査とscalar代入で反映する。AV/HVの未存在要素は、元のtarget alias IDを使ってこの時点で書込み先を作る。読取り時に得たID 0をそのまま書込み先にしない。
6. 成功後に保存したalias metadataを反映し、古いcacheを外す。次の読取りが新しい範囲と元SVからcacheを作る。

実装の都合で、先に原変数を壊す方式や入れ子を無条件に拒否する方式へ変えない。失敗時の順序とPerlとの比較は実装後に検証する。

## 既存入口への接続点

- `alias32_resolve`はread/writeに加え、要素だけ解決してsubstrでは止めるraw readを扱う。modeを拡張したら、全ての「書込みか」の分岐がbit 0だけを見るように直す。単に非zeroをwriteとみなす箇所を残さない。
- `sv32_assign`はtag 9への代入を専用処理へ渡す。source/destination IDは内部のscalar変換が使う汎用scratchに残さず、専用欄へ保存してから呼ぶ。
- `sv32_release_payload`はtargetとcacheの二つの所有者を既存の反復解放へ渡す。読取り・書込みの深さをCPUのCALL列に置かないことと、解放待ちリストの深さを区別する。
- `run32_deref_scalar`はLVALUEをscalar referentとして扱い、代入先のtag 9を失わない。汎用scalar cloneがtag 9をそのまま複製する変更にはしない。
- `run32_substr`のbit 0を実装へ接続し、普通の値読取りと4引数置換の回帰を維持する。tag 9の作成自体は範囲外を拒否せず、実際のget/setで判断するPerlの順序を確認する。

相互依存が増えて独立ROMの部品fixtureが16 KiBを超える場合、実装を省くstubを試験用に作らない。本番imageと常駐gateを使う既存fixtureへの統一を検討し、必要な変更の理由・試験範囲を記録する。B3の狭いメモリ部品の独立検証まで一律に取り除く必要はない。

## 実装中に確認した符号の追加条件

固定Perlで `my $s="abc";my $r=\substr($s,-1);$$r="";print "[$s][$$r]";$$r="";print "[$s][$$r]";$s="abcdef";print "[$s][$$r]";` は `[ab][ab][][][abcdef][cdef]` になる。負のoffsetの履歴を持ったまま、内部のunsigned magnitudeが減算で折り返し、実際の位置は正になる。最初の設計の「絶対値のunderflowをエラーにする」だけでは、この通常の短い文字列の挙動を満たさない。

実装ではbit 0を負のoffsetで作られた履歴として残し、bit 3を絶対値の内部符号が反転した状態として加える。range計算へ渡す時だけ現在の符号へ変換する。metadata更新は履歴に従って続け、正側から負側へ戻る場合も扱う。PerlのホストIV幅に依存するunsigned wrapをそのままコピーせず、32ビットの絶対値と明示した符号で同じ有効位置を保存する。
