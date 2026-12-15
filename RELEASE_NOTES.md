## Freque-alphaJ v0.1.0

alpha Juno 2 風のシンセ（JUNE-21 がもと）の Mac 用プラグイン（VST3 / AU）。Apple Silicon と Intel の両方に対応。

- 6音ポリ、レゾナンスつき4段フィルター、4段エンベロープ、PWM、サブ、ノイズ、コーラス
- alpha Juno の `.syx`（64音／単品）と FM-1 の AJ6 形式を読み込み、単品・まとめて書き出し
- Roland 社のファクトリー音色は入っていません（お持ちの .syx を読み込んでください）

### 入れかた
zip の中の `Freque-alphaJ.vst3` を `/Library/Audio/Plug-Ins/VST3/` に、`Freque-alphaJ.component` を `/Library/Audio/Plug-Ins/Components/` に入れ、
ターミナルで `sudo xattr -cr /Library/Audio/Plug-Ins/VST3/Freque-alphaJ.vst3 /Library/Audio/Plug-Ins/Components/Freque-alphaJ.component` を実行します（署名・公証なし）。

ライセンス: GPL-3.0（`LICENSE`、`NOTICE.md`）。
