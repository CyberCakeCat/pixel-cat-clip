# Tools

## host-check: run the firmware's drawing on a computer

The cat is drawn by code, so you can check a new design before you flash it. [`host-check`](host-check/) compiles the real sketch on a Mac or Linux computer with small stand-ins (`mock/`) for the Arduino and screen libraries. It saves every frame, so you can look at them or compare them with the browser copy in `sim/cat.js`.

You need a C++ compiler (g++ or clang), Node.js, and Python 3 with numpy and Pillow.

```
cd tools/host-check
g++ -std=c++17 -Imock -x c++ -DSKETCH='"../../firmware/PixelCatClip/PixelCatClip.ino"' harness.cpp -o h1
g++ -std=c++17 -Imock -x c++ -DSURVIVED -DSKETCH='"../../firmware/PixelCatClip_WeSurvived/PixelCatClip_WeSurvived.ino"' harness.cpp -o h2
mkdir -p out && ./h1 out/cat.bin && ./h2 out/cat2.bin out/surv.bin
node compare.js out/cat.bin
python3 render_frames.py out
```

On 30 Nov 2026 `compare.js` printed: `450 frames compared: 0 frames differ, 0 cells differ`.

This only checks the drawing. It doesn't check the buttons, the sleep or anything that needs the real board.
