# 14 · User Guide

A friendly, no-jargon guide to driving **Helios**, the real-time solar-system simulator. If you have
never used a 3D program before, you only need the **Easy Controls** panel — every camera move, every
planet, and the flow of time can be driven with on-screen buttons. No keyboard or mouse skills needed.

> New here? Read sections 1–4 and you are ready. Sections 6–8 are for power users.

---

## 1. What you are looking at

Helios shows the **Sun** at the centre with the **eight planets** (plus Earth's **Moon** and a little
satellite **Probe**) orbiting around it, against a starry sky. The planets really move — they revolve
around the Sun and spin on their own axis, just like the real thing, only sped up so you can watch.

![The full solar system with the control panel open](images/overview.png)

*The whole system at a glance. The control panel sits on the left; the simulation fills the rest of the
screen.*

---

## 2. Starting Helios

From the project folder, build once and then run:

```bash
# Build (first time, or after a code change)
export PATH="$HOME/anaconda3/bin:$PATH"
cmake --build build -j$(nproc)

# Run
./build/helios
```

A window opens showing the solar system and the **Helios Control Panel**. To quit, close the window or
press **Esc**.

> Tip: if the planets look low-detail or your computer is older, start with `./build/helios --low` for a
> lighter, faster mode.

---

## 3. The Easy Controls panel (the simple way)

At the top of the control panel is a tick-box called **Easy Controls (point-and-click)**. Leave it
ticked. Everything below it is designed so you never have to touch the keyboard.

![The Easy Controls panel, labelled](images/easy-controls-panel.png)

Here is what each part does:

### 3.1 Fly to — visit any body
The grid of buttons (**Sun, Mercury, Venus, Earth, Moon, Probe, Mars, Jupiter, Saturn, Uranus,
Neptune**) flies the camera straight to that body and keeps it nicely framed. The button you are
currently viewing is **highlighted in blue**. Click **Saturn** and the camera glides over to Saturn and
follows it as it orbits.

### 3.2 The arrow pad — look around
Once you are viewing a body, the arrow pad orbits the camera *around* it so you can see every side:

| Button | What it does |
|---|---|
| **Up** / **Down** | Tilt over the top / under the bottom of the body |
| **Left** / **Right** | Swing around the sides |
| **Home** | Snap back to the original, nicely-framed view |

Hold a button down for smooth, continuous motion — you do not have to click repeatedly.

### 3.3 Zoom — get closer or back away
- **`+`** moves you closer to the body you are viewing.
- **`-`** backs you away for a wider shot.

Hold to zoom smoothly.

### 3.4 Free fly / Re-lock — explore on your own
- **Free fly** lets go of the body so you can drift the camera freely with the arrow pad (Up/Down move
  the camera up/down, Left/Right slide it sideways, `+`/`-` move forward/back).
- The button then reads **Re-lock** — press it to grab the last body again and resume following.

### 3.5 Time — control the clock
| Button | What it does |
|---|---|
| **Pause / Play** | Freeze the planets where they are, or set them moving again |
| **Slower** | Halve the speed (good for watching the Moon circle the Earth) |
| **Faster** | Double the speed (good for watching the outer planets go all the way around) |
| **Reset** | Send every planet back to its starting position |

The line **`Speed: 1.0x`** shows the current pace, and `(paused)` appears when frozen.

---

## 4. A 60-second guided tour (buttons only)

1. Click **Earth**. The camera flies in and frames Earth — notice the grey **Moon** nearby and the tiny
   **Probe** that circles Earth.
2. Press and hold **Left** for a moment to swing around and see Earth's night side and the crisp
   day/night line.
3. Click **Faster** twice, then watch the Moon swing around the Earth.
4. Click **Saturn**. Use **`+`** to zoom in on its rings.
5. Click **Sun** and zoom out with **`-`** to take in the whole system again.
6. Press **Pause** any time to freeze the scene for a closer look, then **Play** to resume.

That is the entire program — six clicks and you have seen everything.

---

## 5. Things worth looking at

| Click this | And you will see |
|---|---|
| **Earth** | Day/night terminator, the orbiting **Moon**, and the **Probe** satellite. |
| **Saturn** | The famous tilted ring with its faint Cassini gap. |
| **Sun** | The glowing, self-lit star at the centre that lights every planet. |

![Viewing Earth — the Moon and Probe are visible nearby](images/focus-earth.png)
*Viewing **Earth**. The “Earth” button is highlighted, the Moon sits to the lower-right, and the Probe
satellite is to the left.*

![Viewing Saturn and its ring](images/focus-saturn.png)
*Viewing **Saturn**, zoomed in on the ring.*

![Viewing the Sun](images/focus-sun.png)
*Viewing the **Sun** — emissive and glowing, never in shadow.*

---

## 6. Full controls — keyboard, mouse & touchpad (for power users)

Every action also works from the keyboard, a mouse, or a laptop touchpad. These are active whenever the
window is focused and you are not hovering the panel. The same list is built into the app under
**All controls** at the bottom of the panel, and there is a one-page
[Controls Reference](15-Controls-Reference.md) you can print.

### 6.1 Keyboard (simple)

The everyday keys are just the **arrows** and **zoom**:

| Key | Action |
|---|---|
| **↑ ↓ ← →** (arrow keys) | Move up / down / left / right |
| **`+`** (or **Page Up**) | Zoom in (closer) |
| **`-`** (or **Page Down**) | Zoom out (farther) |
| **Home** | Reset the view |
| **1 … 9** | Fly to the Sun and the eight planets |
| **0** | Fly to the Moon |
| **Space** | Pause / play time |
| **R** | Reset time and planet positions |
| **`]` / `[`** | Time faster / slower |
| **F** | Toggle follow (lock onto / release the last body) |
| **H** | Hide / show the control panel |
| **Esc** | Quit |

> The arrow keys and zoom keys do exactly what the on-screen **arrow pad** and **`+` / `-`** buttons do:
> when you’re viewing a body they orbit and zoom around it; when free-flying they glide the camera.

**Advanced free-fly** (optional, for fast travel): **W A S D** move forward/left/back/right, **Q / E**
move down/up, **hold Shift** to move 4× faster.

### 6.2 Mouse

| Input | Action |
|---|---|
| **Left-drag** *or* **Right-drag** | Look around |
| **Middle-drag** | Pan — slide the camera sideways and up/down |
| **Scroll wheel** | Zoom (closer / farther) |

### 6.3 Touchpad

Everything works without a mouse:

| Gesture | Action |
|---|---|
| **Click-and-drag** (or tap-drag) | Look around |
| **Two-finger scroll up / down** | Zoom in / out |
| **Two-finger scroll left / right** | Strafe sideways |

> Looking and panning **start over the 3D view**, not over the panel — so clicking buttons never swings
> the camera. Starting any manual move or look automatically releases an active *follow* so you take
> over; press a number key or a **Fly to** button to lock back on.

The **Camera** section lower in the panel still has the **speed** slider and the original
**Top-down / Ecliptic / Earth** preset buttons plus a **Follow** tick-box with a target dropdown.

---

## 7. Command-line options

Run `./build/helios --help` to see them all. The handy ones:

| Option | What it does |
|---|---|
| `--low` | Lighter graphics for older computers |
| `--focus NAME` | Start already viewing a body, e.g. `--focus Saturn` |
| `--scene FILE.json` | Load a different scene file |
| `--no-msaa` | Turn off anti-aliasing (sharper edges off) |
| `--width N --height N` | Set the window size |
| `--vsync 0` | Unlock the frame rate |

Example — open straight to Saturn:

```bash
./build/helios --focus Saturn
```

---

## 8. Frequently asked questions

**The planets aren’t moving.** You probably pressed **Pause**. Press **Play**. (If the speed shows
`(paused)`, that confirms it.)

**I clicked an arrow and nothing happened.** The arrow pad orbits the body you are *viewing*. Click a
**Fly to** button first (e.g. **Earth**), then use the arrows.

**I zoomed too far and got lost.** Click **Home** to reset the framing, or click any **Fly to** button to
jump back to a body.

**The textures look plain / cartoonish.** Helios ships with built-in *procedural* planet surfaces so it
runs anywhere. Drop real 2K texture images into `assets/textures/` to replace them (see `CREDITS.md`).

**It runs slowly.** Restart with `./build/helios --low`, and/or turn off **Skybox** and **Orbit rings**
in the *Scene toggles* section of the panel.

---

## 9. Quick reference card

```
EASY PANEL
  FLY TO ...... Sun  Mercury  Venus  Earth  Moon  Probe
               Mars Jupiter  Saturn Uranus Neptune
  LOOK ........ Up / Down / Left / Right   (Home = reset view)
  ZOOM ........ +  (closer)     -  (farther)
  EXPLORE ..... Free fly / Re-lock
  TIME ........ Pause/Play   Slower   Faster   Reset

KEYBOARD
  MOVE ........ Arrow keys (up/down/left/right)
  ZOOM ........ + / -   (or PageUp / PageDown)
  FLY TO ...... 1-9 Sun+planets · 0 Moon · Home reset view
  TIME ........ Space pause · R reset · ] / [ faster/slower
  OTHER ....... F follow · H hide panel · Esc quit
  ADVANCED .... W A S D move · Q E up/down · Shift boost

MOUSE / TOUCHPAD
  LOOK ........ left- or right-drag (touchpad: click-drag)
  PAN ......... middle-drag
  ZOOM ........ wheel / two-finger scroll up-down
  STRAFE ...... two-finger scroll left-right
```

---

*Back to the [Documentation Index](00-Documentation-Index.md).*
