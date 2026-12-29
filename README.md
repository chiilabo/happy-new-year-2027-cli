# happy-new-year-2027-cli

A New Year's card for your terminal. 2027 is the Year of the Sheep.

![A sheep family, shooting stars, 2027, a gift box and fireworks, all made of characters](docs/demo.gif)

One C file, no libraries, no images. Everything you see is a character.

[Watch it with sound](https://app.chiilabo.jp/happy-new-year-2027-cli/) on the project page.

## Build and run

Linux and macOS:

```sh
make
./happy-new-year
```

Windows, from the *x64 Native Tools Command Prompt for VS*:

```bat
build.cmd
happy-new-year.exe
```

It plays for 27 seconds. Press Ctrl+C to leave early.

Use a UTF-8 terminal with 24-bit colour. A window of 128 x 36 characters or
larger looks best; below 96 columns the closing words are cut off.

## How it works

1. **Flat.** Sheep drawn with ordinary text, in the style of Japanese
   text art. Shooting stars multiply until they fill the screen.
2. **Solid.** The stars become one swarm of 60,000 points. Each shape is a
   function that answers "where is point `i` at time `t`?"

   ```c
   static Point sheep(int i, float t);
   static Point gift(int i, float t);
   static Point fireworks(int i, float t);
   ```

   Points glide from one shape to the next. Two rotation matrices turn them, a
   depth buffer hides the far side, and brightness picks a character from
   `.,-~:;=!*#$@`.
3. **Quiet.** A few words, one at a time.

The order and timing of the solid scenes are in the `show[]` table. Add a
function and a line there to make your own card.

`happy-new-year --film out.bin` writes every frame at 24 fps for making a video:
128 x 36 characters as 16-bit little-endian code units, then 128 x 36 bytes of
brightness, frame after frame. The demo above was drawn from that data, with a
typed command and a soft glow added.

## 日本語

ターミナルで動く、2027年（ひつじ年）の年賀状です。C言語のファイル1つだけで、画面に出るものはすべて文字でできています。

- Linux・macOS：`make` のあと `./happy-new-year`
- Windows：「x64 Native Tools Command Prompt for VS」で `build.cmd` のあと `happy-new-year.exe`

約27秒で終わります。途中で止めるときは Ctrl+C を押してください。画面は横128文字×縦36文字以上がおすすめです。

動画と場面の紹介は、[日本語の紹介ページ](https://app.chiilabo.jp/happy-new-year-2027-cli/jp/)で見られます。LINEで送れる動画版は、[ちいラボの記事](https://chiilabo.com/2026-12/line-free-movie-new-year-2027-text-sheep/)からダウンロードできます。

## Acknowledgements

- [donut.c](https://www.a1k0n.net/2011/07/20/donut-math.html) by Andy Sloane:
  the idea of a solid thing turning in a terminal, and the twelve shading
  characters.
- [sl](https://github.com/mtoyoda/sl) by Toyoda Masashi: the joy of a command
  that simply plays an animation.
- The text artists of Japanese message boards such as 2channel, whose way of
  drawing with `⌒`, `ヽ`, `ﾐ` and `彡` inspired the flat sheep. The sheep
  themselves were drawn for this card.

No code from these projects is included.

Written with [Claude Code](https://claude.com/claude-code).

## License

[MIT](LICENSE) © 2026 chiilabo
