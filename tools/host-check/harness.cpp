// Runs the clip's drawing code on a computer and saves the frames.
// Build from this folder, for example:
//   g++ -std=c++17 -Imock -x c++ -DSKETCH='"../../firmware/PixelCatClip/PixelCatClip.ino"' harness.cpp -o h1
//   g++ -std=c++17 -Imock -x c++ -DSURVIVED -DSKETCH='"../../firmware/PixelCatClip_WeSurvived/PixelCatClip_WeSurvived.ino"' harness.cpp -o h2
//   mkdir -p out && ./h1 out/cat.bin && ./h2 out/cat2.bin out/surv.bin
// The mock folder stands in for the Arduino and screen libraries, so nothing here touches a real board.
#include <cstdio>
#include SKETCH
int main(int argc, char** argv) {
  if (argc < 2) { fprintf(stderr, "usage: %s cats.bin [survived.bin]\n", argv[0]); return 1; }
  initColours();
  FILE* f = fopen(argv[1], "wb");
  // 3 moods x 150 frames, 0.04 s apart: the 64 x 34 grid in RGB565, as the board would send it
  for (int m = 0; m < 3; m++)
    for (int i = 0; i < 150; i++) {
      drawCat(m, i * 0.04f);
      for (int y = 0; y < GH; y++) fwrite(G[y], 2, GW, f);
    }
  fclose(f);
#ifdef SURVIVED
  if (argc < 3) return 0;
  FILE* g = fopen(argv[2], "wb");
  for (int i = 0; i < 20; i++) { drawSurvived(i * 0.16f, i == 0); fwrite(gfx->fb, 2, 320 * 170, g); }
  fclose(g);
#endif
  return 0;
}
