# Pixel Cat Clip: a hair clip that shows how you slept

by Solder & Sugar ([@iot.ai.me](https://www.instagram.com/iot.ai.me/)) · November 2026

![The Pixel Cat Clip 3D model turning, the cat changes mood](images/turntable.gif)

My 3D model of the clip, with the real cat from the firmware on the screen. You can turn it and press the buttons yourself: **[open the interactive 3D model](https://cybercakecat.github.io/pixel-cat-clip/3d/)**. Or **[try only the screen in your browser](https://cybercakecat.github.io/pixel-cat-clip/sim/)**.

## What it is

A hair clip with a small 1.9″ screen. A ginger pixel cat on it shows how I slept: happy with little hearts, sleepy with a cup of coffee, or crying under a rain cloud. I pick the mood with the two buttons on the board in the morning, and my family reads the cat before they say good morning.

The whole clip is one board, one battery, some foam tape and a hair clip. There's no Wi-Fi and no app. If the battery plug fits your board, you don't need a soldering iron.

This guide is for beginners. The code is ready to upload, and every step is written out, with the mistakes I made on the way.

![The three moods: slept well, so-so, rough night](images/moods.gif)

## What's in this repo

| Folder | What's inside |
| --- | --- |
| [`firmware/PixelCatClip`](firmware/) | The Arduino sketch: three cats, two buttons, sleep |
| [`firmware/PixelCatClip_WeSurvived`](firmware/) | Bonus sketch: a fourth screen with words, and a button that flips the picture |
| [`sim`](sim/) | The cat in your browser, drawn by the same code ported to JavaScript |
| [`3d`](3d/) | The interactive 3D model |
| [`hardware`](hardware/) | Parts list (CSV) |
| [`tools`](tools/) | Scripts that run the firmware's drawing code on a computer and check the browser copy against it |
| [`images`](images/) | Every picture and diagram in this guide |

## Before you start

Here's where my own clip is today, so you know what you're getting.

| Part | Status (30 Nov 2026) |
| --- | --- |
| Three moods, buttons, sleep and wake | Works on my board |
| Running on a battery | Works on my clip, as a test. My battery had a 2 mm plug that doesn't fit the board, so I twisted the wires together and covered them with a rubber sleeve. Please don't copy that part (see [Safety](#safety-and-privacy)) |
| Battery life | About 12 hours. That's my estimate, not a measurement |
| Weight of the finished clip | Not weighed yet |
| Bonus sketch with the fourth screen | Its drawing is checked on my computer. Not run on the board yet |
| The cat showing my real sleep score | Next episode. Not in this version |

You will need:

- a Mac or Windows computer with Arduino IDE 2
- a USB-C cable that carries data (a charge-only cable won't work)
- a multimeter, to check the battery before it goes in

Plan one evening. Most of the first hour is waiting for downloads.

## What you need

About £43 for one clip. Clips and tape come in packs, so a second clip costs about £32. Prices are UK, with VAT, checked in November 2026. A ≈ sign means my estimate, not a real basket. The same list as a spreadsheet: [`hardware/BOM.csv`](hardware/BOM.csv).

| Part | Why | Price | Where |
| --- | --- | --- | --- |
| LILYGO T-Display-S3, the version without soldered pins | The whole brain: ESP32-S3, a bright 1.9″ screen (320 × 170), two buttons, a battery socket and a charger. Without pins it lies flatter | ≈ £24 | UK sellers on Amazon UK or eBay. [LilyGO's own shop](https://lilygo.cc/products/t-display-s3) ships from China and takes longer |
| LiPo battery 3.7 V, 1000–1200 mAh, with a protection board and a 1.25 mm two-pin plug | Power for a day | £8 | For example the [1200 mAh PicoBlade battery](https://thepihut.com/products/1200mah-3-7v-lipo-battery-1-25mm-picoblade-connector) at The Pi Hut (62 × 35 × 5 mm). Read the note under this table |
| Snap hair clips 5 cm with a flat pad, 50 pcs | The flat pad takes glue | £4.99 | [Amazon UK](https://www.amazon.co.uk/s?k=5cm+hair+clip+blank+pad) |
| [Double-sided foam tape](https://thepihut.com/products/double-sided-foam-tape-10m) | Holds the board and the battery | £2.50 | The Pi Hut |
| E6000 glue | Holds the clip on the card | ≈ £4 | craft shop |
| Thick card or thin plastic | A flat base for the clip, a bit smaller than the battery | £0 | at home |

**About the battery plug.** The board's battery socket is 1.25 mm. LilyGO calls it JST-GH 1.25, and shops sell batteries for it as Micro JST 1.25, MX1.25 or PicoBlade. These look alike but aren't always the same plug, and I haven't tried every one. Look for a battery sold for the T-Display-S3, or be ready to make an adapter: solder the wires and cover each joint with heat-shrink. The common 2 mm plug (JST PH) doesn't fit. That's what happened to me.

Don't go below about 600 mAh. The board charges the battery at roughly 500–580 mA (that's what people worked out from LilyGO's schematic), and that's too fast for a small cell.

## How it works

![Two buttons pick a mood, the board draws the cat](images/diagrams/how-it-works.png)

The ESP32-S3 draws the cat on a grid of 64 × 34 big pixels, about 25 times a second. It repaints only the cells that changed since the last frame, so the little animations stay smooth. Holding a button puts the board into deep sleep, and a tap wakes it on the same mood.

![Pins the code uses: all on the board, nothing to wire](images/diagrams/pins.png)

## Build it, step by step

Do the code first, while the board is bare. Add the battery only when the cat works on USB.

### 1. Set up Arduino IDE

1. Install [Arduino IDE 2](https://www.arduino.cc/en/software).
2. In **File → Preferences**, paste this into *Additional boards manager URLs*: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. **Tools → Board → Boards Manager**, search *esp32*, install **esp32 by Espressif Systems**. Mine is 3.3.12.
4. **Tools → Manage Libraries**, search *GFX Library for Arduino* and install the one by **Moon On Our Nation**. Not Adafruit GFX and not GigaDisplay GFX: they have similar names. Mine is 1.6.9.

### 2. Upload the code

1. Download this repo: the green **Code** button, then **Download ZIP**. Unzip it.
2. Open [`firmware/PixelCatClip/PixelCatClip.ino`](firmware/PixelCatClip/PixelCatClip.ino) in Arduino IDE.
3. Plug the board in with the USB-C cable. In the Tools menu set:
    - Board: **esp32 → LilyGo T-Display-S3**
    - Pin Numbering: **By GPIO number (legacy)**. Without this you get the error `digitalPinToGPIONumber is not a type`. That was my first upload
    - Port: the one that appeared when you plugged the board in
4. Press **Upload** (the arrow). When it says *Done uploading*, the cat shows up. If it doesn't, unplug the board and plug it back in.
5. Try all three moods and the sleep (see [How to use it](#how-to-use-it)) while the board is still on USB.

If the port doesn't show up, or the upload stops with an error: unplug the board, hold **BOOT**, plug it back in, let go of BOOT and press Upload again.

The sketch uses 11% of the board's flash, so there's a lot of room for your own pictures.

### 3. Check the battery

![Check the battery before it touches the board](images/diagrams/battery.png)

1. **Measure the plug.** Set the multimeter to DC volts. Red probe on the red wire's pin, black probe on the black wire's pin. You should see 3.7–4.2 V. A minus sign in front means red and black are swapped: don't plug it in.
2. **Find + on the board.** LilyGO's pin diagram for the T-Display-S3 shows which side of the battery socket is +. The red wire goes there. Some batteries come wired the other way round, and that can kill the board.
3. Plug the battery in. The cat should wake up without USB.

### 4. Put it on a clip

No soldering here either. Foam tape holds everything, and the only glue goes between the card and the clip.

![The stack, side view](images/diagrams/stack.png)

1. Put a strip of foam tape on the back of the board. Press the battery onto it and tuck the wire in so it doesn't stick out.
2. Glue the flat pad of a hair clip to a piece of thick card or plastic, a bit smaller than the battery. Let the E6000 dry for 24 hours.
3. Stick the card onto the battery with a second strip of foam tape. Keep the USB-C port free, that's how you charge it.

Don't put glue straight on the battery. If the clip ever needs to come off, foam tape lets go. Glue on a LiPo doesn't.

![Animation from the 3D model: the clip comes apart into its layers and back](images/explode.gif)

## How to use it

![What the two buttons do](images/diagrams/buttons.png)

| You do | What happens |
| --- | --- |
| Tap KEY | Next mood |
| Tap BOOT | Previous mood |
| Hold KEY for 2 seconds | The screen fades out and the board goes to deep sleep |
| Tap KEY while it sleeps | It wakes up on the same mood |

It also falls asleep by itself after 3 hours without a press. Hold the board with the USB-C port down: BOOT is on the left, KEY on the right.

To charge, plug USB-C in with the battery attached. The board has its own charger, so nothing else is needed. Asleep it still uses a little power, so unplug the battery if you won't wear it for a few days.

**Settings you can change**, at the top of the sketch:

| Setting | Default | What it does |
| --- | --- | --- |
| `BRIGHTNESS` | 150 | Screen brightness, 0 to 255. Lower lasts longer |
| `AUTO_SLEEP_MIN` | 180 | Minutes until it sleeps by itself. 0 = never |
| `HOLD_TO_SLEEP_MS` | 2000 | How long to hold KEY for sleep, in milliseconds |

**Battery life.** My estimate is 80–90 mA with the screen on, so a 1100–1200 mAh battery should last about 12 hours. I haven't measured it yet.

### Bonus: a fourth screen

![WE SURVIVED ANOTHER APOCALYPSE in dot letters](images/survived.png)

[`firmware/PixelCatClip_WeSurvived`](firmware/PixelCatClip_WeSurvived/PixelCatClip_WeSurvived.ino) adds a fourth screen after the three cats, for the mornings after a really bad night. The letters are 5 × 7 dots, in the style of the Doto font. It also adds one more trick: hold BOOT for 2 seconds and the picture turns upside down, for when you wear the clip the other way round. The buttons swap too, so the one on your right is always "next". I've checked the drawing on my computer, but I haven't run this sketch on the board yet.

## Make your own pixel pet

You don't need to draw for this. I don't. The cat is made from a few simple shapes in code, so you change it by changing numbers. Here's how it's built, so you can make a dog or a frog instead.

### 1. Start with a story, not a drawing

Write down every state first, then give each one a face and one small thing that moves. Mine:

| Mood | Face | What moves | Background |
| --- | --- | --- | --- |
| Slept well | Happy eyes, blush, a smile | Two hearts float up | Mint |
| So-so | Flat sleepy eyes, a flat mouth | Steam from a coffee cup | Butter yellow |
| Rough night | Cross eyes, tears, a wobbly mouth | Rain from a small cloud | Pink |

### 2. Pick a small palette

Twelve colours and one background per mood are enough. The screen uses 16-bit colour, so very close shades come out the same: pick colours that are clearly different. They all sit at the top of the sketch, in `initColours()`.

![The palette: 12 colours and 3 backgrounds](images/palette.png)

### 3. Plan on the grid

![The screen is a grid of 64 × 34 big pixels](images/grid.png)

The code never draws single screen pixels. It works on 64 × 34 cells, each 5 × 5 pixels, which fills the 320 × 170 screen exactly. Big pixels look cute and keep the drawing fast. Keep the face in the middle and the moving things in the side strips, so they never cover the eyes.

### 4. Build it from shapes

![How the cat is drawn, one step at a time](images/build-the-cat.png)

All of it is in `drawCat()`. These are the shapes it uses:

| Function | Draws | Example |
| --- | --- | --- |
| `setc(x, y, colour)` | one cell | the nose tip |
| `rectc(x, y, w, h, colour)` | a rectangle of cells | stripes, the cup, tears |
| `linec(x0, y0, x1, y1, colour)` | a line | whiskers, eyes, mouths |
| `blob(cx, cy, rx, ry, fill, outline)` | an oval with an outline | the head, the muzzle |
| `tri(...)` | a triangle | the ears |
| `heart(x, y, colour)` | a small heart | slept well |

### 5. Make it move

The code gets the time in seconds, `t`, and draws the whole picture again for that moment. Movement is just a number that changes with `t`:

- The head bobs one cell down and up about twice a second.
- The happy eyes blink for a moment every 3.2 seconds.
- Hearts, steam and rain use `k = fmodf(t * speed + offset, 1.0f)`. It counts from 0 to 1 again and again, and `k` sets how high the heart is.

Because only changed cells are repainted, small movements cost almost nothing.

### 6. Try it in your browser first

[`sim/index.html`](sim/) shows the cat drawn by the same code ported to JavaScript (`sim/cat.js`). Change `drawCat()` there, reload the page and look. When you like it, make the same change in the `.ino`. The functions have the same names, so it's a copy and paste job. An AI helper can do it for you too.

I checked the browser copy against the firmware: [`tools/host-check`](tools/host-check/) compiles the real sketch on a computer and compares 450 frames. Zero cells differ.

### 7. Ask an AI helper for the heavy part

This is the prompt I'd start with. Change the pet and the moods.

```
I have a LILYGO T-Display-S3 and the Pixel Cat Clip sketch (Arduino_GFX, 64 x 34 grid of 5 x 5 px cells).
Replace the cat with a [your pet] in the same style, with the same helper functions: setc, rectc, linec, blob, tri.
Moods: [slept well / so-so / rough night, or your own].
For each mood: a face and one small animation in the side strips, driven by the time t.
Use at most 12 colours plus one background per mood, clearly different in RGB565.
Keep everything else the same: the buttons, sleep, and repainting only the cells that changed.
Give me the drawing in JavaScript first, in the same shape as sim/cat.js, so I can try it in my browser.
```

## If something goes wrong

Most of these happened to me.

| What you see | Why | What to do |
| --- | --- | --- |
| `digitalPinToGPIONumber is not a type` | Pin Numbering is on the default | Tools → Pin Numbering → **By GPIO number (legacy)**, then Upload again. Nothing was written to the board, so it's safe |
| `Arduino_GFX_Library.h: No such file or directory` | The library isn't installed, or it's a different GFX library | Install **GFX Library for Arduino** by Moon On Our Nation |
| The computer doesn't see the board | A charge-only cable, or the board is asleep | Try another cable. Hold BOOT while you plug it in |
| Upload stops with an error | The board didn't enter upload mode | Hold BOOT, plug in, let go, Upload. After it finishes, unplug and plug in again |
| The screen is white or shows noise | The wrong board is selected | Tools → Board → LilyGo T-Display-S3 |
| Works on USB, black on battery | The battery is flat, or the plug is loose or the wrong way round | Charge it for an hour on USB. Check the plug and the polarity with the multimeter |
| Goes to sleep and wakes up straight away | You let go of KEY too early | Keep holding KEY until the screen is fully dark |
| The battery or the twist in the wires gets warm | Something is wrong with the battery connection | Unplug the battery right away and don't use it until it's fixed |

## Safety and privacy

**The battery sits in your hair, so be careful with it.**

- Use a LiPo with its own protection board. The T-Display-S3 has no battery protection of its own.
- Check the polarity with a multimeter every time you make or buy a cable.
- Don't twist wires together like I did for my test. A twist can work loose, and the bare wires can touch and short the battery. Solder them and cover each joint with heat-shrink, or buy a battery with the right plug.
- Use 600 mAh or more, because of the board's charging current.
- Never glue the battery. Glue goes only between the card and the clip.
- Don't charge it while you wear it, and take it off before you go to sleep.
- Keep it away from hair straighteners, hair dryers and a hot car.
- If the battery puffs up, gets hot or smells, unplug it and take it to a battery recycling point.

**Privacy.** The clip has no Wi-Fi and no app. The sketch doesn't use the radio at all, so nothing leaves the clip. The mood is whatever you choose with the buttons.

## Cost and thanks

| One clip | Cost |
| --- | --- |
| Board ≈ £24, battery £8, clips £4.99, tape £2.50, glue ≈ £4 | ≈ £43 |
| Each next clip (board and battery only) | ≈ £32 |

**Thanks to:**

- [LILYGO](https://github.com/Xinyuan-LilyGO/T-Display-S3) for the board, its pin diagram and examples
- Espressif for the ESP32-S3 chip and the Arduino core
- [GFX Library for Arduino](https://github.com/moononournation/Arduino_GFX) by Moon On Our Nation, which drives the screen
- the [Doto](https://fonts.google.com/specimen/Doto) font by Óliver Lalan (SIL Open Font License), which the dot letters follow

If you build one, show me on Instagram: [@iot.ai.me](https://www.instagram.com/iot.ai.me/).

## License

- Code (firmware, `sim/cat.js`, the 3D page's code, the scripts in `tools`): [GNU GPL-3.0](LICENSE).
- Pictures, the 3D model and the cat design (`images/`, the cat's shapes and colours): [CC BY-NC-SA 4.0](LICENSE-ART.md). Use them for your own builds, credit Solder & Sugar, don't sell them.
- GFX Library for Arduino and the esp32 core are not included here. You install them in Arduino IDE, under their own licenses.
