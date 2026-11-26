# EmberRuins

Unreal Engine 5.8（C++）で作った、三人称視点の遺跡の宝探しゲームです。

## 遊び方
- 目的: 遺跡の遺物を 3 つ集めて奥の宝箱を開け、崩壊（90 秒）の前に入口の出口から脱出する。
- 鍵で扉を開けながら進む。守護者（石像兵）に見つかると追われる。水場では足が遅くなる。
- 操作: WASD 移動 / マウス 視点 / Space ジャンプ / **Shift ダッシュ（スタミナ消費）**

## 起動方法
1. Unreal Engine 5.8 をインストールする。
2. `EmberRuins.uproject` を右クリック → 「Generate Visual Studio project files」（Visual Studio 2022 と C++ ゲーム開発ワークロードが必要）。
3. `EmberRuins.uproject` をダブルクリックして開く（初回は C++ のビルドが走る）。
4. メインマップは `Content/EmberRuins/Maps/Lvl_Ruins`。エディタ上の「Play」で開始する。

コマンドラインでビルドする場合:
`<UE_5.8>/Engine/Build/BatchFiles/Build.bat EmberRuinsEditor Win64 Development "<このフォルダ>/EmberRuins.uproject"`

## 備考
- 外部のプラグインには依存しない（エンジン標準のみ）。
- `.gitignore` で `Binaries/` `Intermediate/` `Saved/` `DerivedDataCache/` などを除外している。
