# B8の保存成果

ABI24、image SHA-256: `d51dd1d5d7f67641c1e32573059a99283d3504be51b0be87b02ad62f1d07038a`。全試験4129件、B7との1,706原本比較、旧容量17原本、性能7入力と再構築を保存した。入力ごとの倍率と10倍目標の達否はmanifest・performanceを参照する。

途中の失敗はattemptsへ保存し、最終版の成功へ足していない。詳しくは[B8開発記録](../../bank-b8.md)。

実時間は、同じホストで7入力をB7/B8の順に一組ずつ実行して測定した。全開発試験の終了後、追加の計測callbackなしで実行し、約1.61〜12.18倍の改善。全入力10倍は未達。統計的な確度や他のOS活動の制御を主張しない。結果は `wall-performance.json.gz`、実行原本は `attempts/measure-wall.mjs.gz`。

[B8の実ブラウザ画面](browser.jpg)と `attempts/browser.json.gz` に、RAM64ページの統合例の表示と出力を保存した。
