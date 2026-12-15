# Freque-alphaJ

alpha Juno 2 風のシンセ（JUNE-21 がもと）を、DAW で使えるプラグイン（Mac: VST3 / AU）にしたものです。 by Freque Audio Labs

![画面](screenshot.png)

- 6音ポリ。DCO（ノコギリ・パルス・PWM・サブ・ノイズ）→ 4段フィルター（レゾナンスつき）→ 4段エンベロープ → コーラス。
- 音色は alpha Juno の `.syx`（64音まとめて／単品）と、FM-1（skiff）の AJ6 形式を **Load .syx** で読み込めます。**Save tone**（単品）、**Save bank**（まとめて）で書き出せます。
- DAW のプロジェクトに、つまみの状態と音色名が保存されます。
- MIDI: ノート、サスティンペダル（CC64）、All Notes Off。ピッチベンド・モジュレーションホイールはまだありません。
- Roland 社のファクトリー音色は入っていません。お持ちの .syx を読み込んでください。

## 作り方（ビルド）
GitHub の「Actions」で Mac 用（Apple Silicon と Intel の両方）を自動で作ります（`.github/workflows/build.yml`）。Release を公開すると、zip が自動で載ります。
手元で作るなら: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --target FrequeAlphaJ_VST3`（JUCE 8.0.8 を自動で取ってきます）。

## 元の音との答え合わせ
`tests/` に、元の HTML 版（`reference/june-21-mini.html`）を本物の Web Audio で動かして、C++ の音と数字で比べる道具が入っています（`tests/README.md`）。
フィルター・エンベロープ・LFO・PWM・コーラス・ボイスの入れ替えまで、波形の相関 0.9999 以上で一致しています。

## インストール（Mac）
`Freque-alphaJ.vst3` を `/Library/Audio/Plug-Ins/VST3/` に、`Freque-alphaJ.component` を `/Library/Audio/Plug-Ins/Components/` に**直接**入れます。
ダウンロードしたものは署名・公証をしていないので、ターミナルで `sudo xattr -cr /Library/Audio/Plug-Ins/VST3/Freque-alphaJ.vst3 /Library/Audio/Plug-Ins/Components/Freque-alphaJ.component` を実行してください（`~` は引用符で囲まないこと）。

ライセンスは GPL-3.0。使っているものは `NOTICE.md` を見てください。
