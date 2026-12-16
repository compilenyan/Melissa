# Melissa Lite 改造版（非公式フォーク）

> **これは [mosynthkey/Melissa](https://github.com/mosynthkey/Melissa) v3.2.0 Lite をベースにした非公式フォーク改造版です。** 本家とは関係ありません。耳コピ練習用に、以下の改造を加えています。
>
> - 再生速度の下限を 20% → **5%** に変更（プリセット 5/10/15/25/30% 追加）
> - 時間伸縮エンジンを SoundTouch から **Signalsmith Stretch**（位相ボコーダ方式）に差し替え（低速再生時の周期的な途切れ解消、エクスポート側も同様）
> - **12バンド・グラフィックEQ（±20dB）**＋ソフトクリッピング＋「リセット」ボタン＋プリセット（内蔵6種＋名前付け自前登録）
> - 波形ズーム（`g` 縮小 / `h` 拡大、トラックパッドのピンチ・2本指スクロール対応）
> - レイアウト変更（Song/Metronome/Mixer セクション削除、Pitch 移設、下段左2段・右EQ縦長）
> - 設定ファイルを本家と分離（`~/Library/Application Support/MelissaMod/Settings.json`）
> - macOS Catalina (10.15) 以降・Intel (x86_64) 対応
>
> ダウンロードは [Releases](https://github.com/luvlikepop/Melissa/releases/tag/melissa-mod-v1) から。未署名アプリのため、初回起動は右クリック→「開く」で起動してください。
>
> 以下は本家 Melissa の README です（出典: mosynthkey/Melissa）。

---

<h1 align="center">A music player for musical instrument practice<br>for macOS and Windows</h1>

![uiimage](docs/images/screenshot.png)


<div align="center"> Official site
<a href="https://mosynthkey.github.io/Melissa/index_en.html">English</a> / <a href="https://mosynthkey.github.io/Melissa/index.html">日本語</a></div>

## Downloads
### macOS
- [Version 3.2.0](https://github.com/mosynthkey/Melissa/releases/download/v3.2.0/Melissa_3_2_0.dmg)

### Windows
- [Version 3.2.0 (64bit)](https://github.com/mosynthkey/Melissa/releases/download/v3.2.0/Melissa_3.2.0_64.zip)

## Manual
- [English](https://github.com/mosynthkey/Melissa/wiki/Manual-(English))
- [日本語](https://github.com/mosynthkey/Melissa/wiki/Manual-(Japanese))

## How to build
1. Get [Projucer](https://juce.com/discover/projucer).
2. Download and extract libtensorflow 2.8.0 to [ThirdParty](ThirdParty)
- [macOS](https://drive.google.com/file/d/1RoUstBT632f8aIB4R3E0IlsGUU6H3IvA/view?usp=share_link)
- [Windows](https://storage.googleapis.com/tensorflow/libtensorflow/libtensorflow%2Dcpu%2Dwindows%2Dx86_64%2D2.8.0.zip)
3. Install submodules
```
git submodule update --init
```
4. Open [Melissa/Melissa.jucer](Melissa/Melissa.jucer) with Projucer
5. Create and open a Xcode project file or Visual Studio solution on Projucer

To build on Windows, please get ASIO driver or disable ASIO from Projucer.
See [this](ThirdParty/asio/how%20to%20get%20asio%20sdk.md) for the detail.

## Contact
[Twitter](https://twitter.com/Melissa__Player)

## Libraries
- [JUCE](https://juce.com) 
- [SoundTouch](https://www.surina.net/soundtouch/)
- [spleeterpp](https://github.com/gvne/spleeterpp)
- [speet](https://github.com/gvne/spleet)
- [nlohmann/json](https://github.com/nlohmann/json)
- [TensorFlow for C](https://www.tensorflow.org/install/)　
- [Eigen](https://eigen.tuxfamily.org/index.php?title=Main_Page)

## License
[LGPL-2.1 (c) 2024 Masaki Ono](LICENSE)
