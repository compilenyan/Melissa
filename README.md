# Melissa Lite v2（改造版・非公式フォーク）

> **これは [mosynthkey/Melissa](https://github.com/mosynthkey/Melissa) v3.2.0 Lite をベースにした非公式フォーク改造版です。** 本家とは関係ありません。耳コピ練習用に、以下の改造を加えています。
>
> - 再生速度の下限を 20% → **5%** に変更（プリセット 5/10/15/25/30% 追加）
> - 時間伸縮エンジンを SoundTouch から **Signalsmith Stretch**（位相ボコーダ方式）に差し替え（低速再生時の周期的な途切れ解消、エクスポート側も同様）
>   - Speed右端の「音質設定」ボタンから窓長（既定120ms）・間隔（既定30ms）を調整可能（リセットで既定に戻り、設定は記憶。エクスポートにも反映）
> - **12バンド・グラフィックEQ（±20dB）**＋ソフトクリッピング＋「リセット」ボタン＋プリセット（内蔵6種＋名前付け自前登録）
> - 波形ズーム（`g` 縮小 / `h` 拡大、トラックパッドのピンチ・2本指スクロール対応）
>   - 2026-12-18: 一時停止中に波形を拡大してスクロールすると、再生位置が表示端を越えた時点で表示が戻ってしまう不具合を修正
> - レイアウト変更（Song/Metronome/Mixer セクション削除、Pitch 移設、下段左2段・右EQ縦長）
> - 設定ファイルを本家と分離（`~/Library/Application Support/MelissaMod/Settings.json`）
> - macOS Catalina (10.15) 以降・Intel (x86_64) 対応
>
> ダウンロードは [Melissa Lite v2](https://github.com/compilenyan/Melissa/releases/tag/melissa-mod-v2) の `Melissa_Lite_v2.zip` から。未署名アプリのため、初回起動は右クリック→「開く」で起動してください。旧版 [v1](https://github.com/compilenyan/Melissa/releases/tag/melissa-mod-v1) も残しています。
>
> 以下は本家 Melissa の README です（出典: mosynthkey/Melissa）。

---

<h1 align="center">A music player for musical instrument practice<br>for macOS</h1>

![uiimage](docs/images/screenshot.png)


<div align="center"> Official site
<a href="https://mosynthkey.github.io/Melissa/index_en.html">English</a> / <a href="https://mosynthkey.github.io/Melissa/index.html">日本語</a></div>

## Manual
本家 Melissa のマニュアルです。改造版で追加・変更した機能（速度5%、12バンドEQ、波形ズーム等）は含まれていません。
- [English](https://github.com/mosynthkey/Melissa/wiki/Manual-(English))
- [日本語](https://github.com/mosynthkey/Melissa/wiki/Manual-(Japanese))

## How to build
1. Get [Projucer](https://juce.com/discover/projucer).
2. Download and extract libtensorflow 2.8.0 to [ThirdParty](ThirdParty)
- [macOS](https://drive.google.com/file/d/1RoUstBT632f8aIB4R3E0IlsGUU6H3IvA/view?usp=share_link)
3. Install submodules
```
git submodule update --init
```
4. Open [Melissa/Melissa.jucer](Melissa/Melissa.jucer) with Projucer
5. Create and open an Xcode project file on Projucer


## Libraries
改造版（Lite構成）で使用しているライブラリです。
- [JUCE](https://juce.com)
- [Signalsmith Stretch](https://github.com/Signalsmith-Audio/signalsmith-stretch)（時間伸縮・ピッチシフト）
- [SoundTouch](https://www.surina.net/soundtouch/)（BPM検出のみ）
- [nlohmann/json](https://github.com/nlohmann/json)

※ 本家で音源分離に使う spleeterpp / spleet / TensorFlow for C / Eigen は、Lite構成のため改造版では使用していません。

## License
[LGPL-2.1 (c) 2024 Masaki Ono](LICENSE)
