# EmberRuins

Unreal Engine 5.8（C++）で作った、三人称視点の遺跡の宝探しゲームです。

## 遊び方
- 目的: 遺跡の遺物を 3 つ集めて奥の宝箱を開け、崩壊（90 秒）の前に入口の出口から脱出する。
- 鍵で扉を開けながら進む。扉の紋章の色が、必要な鍵を表す（青: 石、赤: 青銅、金: 黄金、緑: 鍵ではなくレバーで開く）。守護者（石像兵）に見つかると追われる。水場では足が遅くなる。
- 守護者は足音も聞く。走ると遠くまで聞こえ、忍び足なら聞こえない。「？」が出たら警戒中、「！」が出たら追跡中。歩きでは追いつかれるので、ダッシュで逃げる。剣は振りかぶってから斬るので、その間に離れれば避けられる。
- 仕掛け: 飛び出す槍、乗ると崩れる足場、動く足場。崩壊が始まると、赤い円の場所に岩が落ちてくる。
- 寄り道の「古代の金貨」が 9 枚ある。クリアすると、時間・金貨・倒れた回数で S〜C のランクが付く。
- 操作: WASD 移動 / マウス 視点 / Space ジャンプ / **Shift ダッシュ（スタミナ消費）** / **C 忍び足（切り替え）** / **Q 小石を投げる（音で守護者をおびき寄せる）** / **P ポーズと設定（視点の速さ、音量、画面の揺れ）**

## 起動方法
1. Unreal Engine 5.8 をインストールする。
2. `EmberRuins.uproject` を右クリック → 「Generate Visual Studio project files」（Visual Studio 2022 と C++ ゲーム開発ワークロードが必要）。
3. `EmberRuins.uproject` をダブルクリックして開く。
4. 初回は「Missing EmberRuins Modules」という画面が出るので、**「Yes」を押す**。C++ のビルドが走り、終わるとエディタが開く（しばらく画面に何も出ないことがあるが、そのまま待つ）。
5. メインマップは `Content/EmberRuins/Maps/Lvl_Ruins`。エディタ上の「Play」で開始する。

### 「Missing EmberRuins Modules」について
エラーではなく、C++ プロジェクトをクローンした直後に必ず出る確認画面です。ビルド済みファイル（`Binaries/`）を Git に含めていないために表示されます。

「Yes」を押したあとに「could not be compiled」と出て開けない場合は、次を確認してください。
- Visual Studio 2022 に「C++ によるゲーム開発」ワークロードが入っているか
- Unreal Engine 5.8 で開いているか

コマンドラインでビルドする場合:
`<UE_5.8>/Engine/Build/BatchFiles/Build.bat EmberRuinsEditor Win64 Development "<このフォルダ>/EmberRuins.uproject"`

## 備考
- 外部のプラグインには依存しない（エンジン標準のみ）。
- `.gitignore` で `Binaries/` `Intermediate/` `Saved/` `DerivedDataCache/` などを除外している。
