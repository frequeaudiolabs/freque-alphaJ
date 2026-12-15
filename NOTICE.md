# Freque-alphaJ — 使っているもの（著作権とライセンス）

Freque-alphaJ は Freque Audio Labs が作った、alpha Juno 2 風のシンセ・プラグインです。
下のソフトウェアをもとにしているため、**ソースコードを公開**し、GPL-3.0（`LICENSE`）と AGPL-3.0（JUCE）の条件に従って配ります。

- **JUNE-21**（mikerodd / https://github.com/mikerodd/june-21）— alpha Juno 2 のエミュレーター（Csound + Cabbage）。**GPL-3.0**。
  音の式（フィルター）、エンベロープ・LFO・キーフォローなどの表、音色データの並び方は、ここから写しました。
  この間に「単一HTML版」（`reference/june-21-mini.html`）を作り、それをさらに C++ に移したものが `Source/AlphaJEngine.h` と `Source/Tables.h` です。
- **Csound** — フィルターの式は、Csound の `moogvcf`（4段ラダー）と `reson` に沿っています（Csound は LGPL-2.1 以降）。
- **WebKit / Chromium の DynamicsCompressor** — `Source/AlphaJEngine.h` の `Compressor` は、ブラウザ（Web Audio）の
  DynamicsCompressorNode（WebKit の `DynamicsCompressorKernel.cpp`）を C++ に写したものです。HTML版の最後の段がこれを使っていたため、同じ音になるよう合わせました。
  元のソースの著作権表示とライセンス（BSD 3条項）:

  > Copyright (C) 2011 Google Inc. All rights reserved.
  > Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:
  > 1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
  > 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.
  > 3. Neither the name of Apple Inc. ("Apple") nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.
  >
  > THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
- **Web Audio API の仕様** — 発振器（PeriodicWave）、BiquadFilter、DelayNode の動きは、W3C の仕様どおりに作りました。
- **JUCE 8** — プラグインの枠組み。AGPL-3.0 と商用ライセンスの二本立て。ここでは AGPL-3.0 で使っています。https://juce.com
- Roland 社のファクトリー音色は **入っていません**。お持ちの .syx を「Load .syx」で読み込んで使います。
- 「Juno」「alpha Juno」は Roland 社の名称・商標です。このプラグインは Roland 社とは関係がありません（互換の syx 形式を読み書きするだけです）。

（法律の専門家による確認はしていません。商用で配るときは、ご自身で確認してください。）
