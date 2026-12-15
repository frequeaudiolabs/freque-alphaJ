# 試験のやり方

## 1. プラグイン本体の試験（ProcTest）
画面なしで AJProcessor を動かします。`cmake -S . -B build && cmake --build build --target ProcTest` のあと、
`build/ProcTest_artefacts/ProcTest FACTORYB.SYX AJ6_SOUND.syx`（syx は無くても動きます）。

## 2. 元のHTML版との答え合わせ（音の数字比べ）
元の `reference/june-21-mini.html` の音作りを、本物の Web Audio（Node の `node-web-audio-api`）で動かして、C++ のエンジンの出力と比べます。
```
python3 tests/ref/extract_js.py                      # june.js を取り出す（リポジトリの直下に作られます）
g++ -O2 -std=c++17 -o EngineRender tests/EngineRender.cpp
(cd tests/ref && npm install node-web-audio-api)     # 比べる相手（本物の Web Audio）
NOCOMP=1 python3 tests/ref/batch.py                  # いろいろな音色・演奏で比べる（コンプレッサーは外す）
```
- コンプレッサーだけは比べられません。Rust 版の Web Audio のコンプレッサーは、ブラウザ（WebKit/Chromium）のものとは別の作りのためです。
  C++ 側は WebKit の `DynamicsCompressorKernel.cpp` を直接読んで移したので、ブラウザと同じ式です。
- 「早めに解放した音」は、答え合わせ側（イベントを先に全部予約する方式）の癖で曲線が変わるため、`envt2` を小さくして比べています。
