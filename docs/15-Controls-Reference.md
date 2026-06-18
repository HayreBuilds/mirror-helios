# 15 · Controls Reference — Keyboard, Mouse & Touchpad

A one-page cheat-sheet for **every** way to drive Helios. Three input styles, all interchangeable —
use whichever you like, or mix them. For a gentle walkthrough instead, see the
[User Guide](14-User-Guide.md).

> **Golden rule:** the **arrow keys** and the **`+` / `-`** zoom keys do exactly what the on-screen
> **arrow pad** and **`+` / `-`** buttons do. Click a body (or press a number key) first, then steer.

![The on-screen Easy Controls map 1-to-1 onto the keyboard](images/easy-controls-panel.png)

---

## ⌨️ Keyboard

### The simple set (all you really need)

| Key | Action |
|---|---|
| **↑ ↓ ← →** | Move **up / down / left / right** |
| **`+`** &nbsp;or&nbsp; **Page Up** | **Zoom in** (closer) |
| **`-`** &nbsp;or&nbsp; **Page Down** | **Zoom out** (farther) |
| **Home** | Reset the view to a nice angle |

### Fly to a body

| Key | Goes to |
|---|---|
| **1** | Sun |
| **2** | Mercury |
| **3** | Venus |
| **4** | Earth |
| **5** | Mars |
| **6** | Jupiter |
| **7** | Saturn |
| **8** | Uranus |
| **9** | Neptune |
| **0** | Moon |

### Time

| Key | Action |
|---|---|
| **Space** | Pause / play |
| **R** | Reset time and planet positions |
| **`]`** | Time faster (2×) |
| **`[`** | Time slower (½×) |

### Other

| Key | Action |
|---|---|
| **F** | Follow on / off (lock onto / release the last body) |
| **H** | Hide / show the control panel |
| **Esc** | Quit |

### Advanced free-fly (optional)

For covering large distances quickly, like a flight-sim:

| Key | Action |
|---|---|
| **W / S** | Move forward / back |
| **A / D** | Slide left / right |
| **Q / E** | Move down / up |
| **Hold Shift** | Move 4× faster (boost) |

---

## 🖱️ Mouse

| Input | Action |
|---|---|
| **Left-drag** *or* **Right-drag** | Look around (turn the view) |
| **Middle-drag** | Pan — slide the camera sideways / up-down |
| **Scroll wheel** | Zoom in / out |

---

## 🖐️ Touchpad

Everything works with no mouse attached:

| Gesture | Action |
|---|---|
| **Click and drag** (or tap-and-drag) | Look around |
| **Two-finger scroll up / down** | Zoom in / out |
| **Two-finger scroll left / right** | Strafe sideways |

---

## 🟦 On-screen Easy Controls (mouse/touchpad clicks)

The panel on the left mirrors everything above — ideal if you’d rather not memorise keys:

| Button(s) | Action |
|---|---|
| **Fly to** grid (Sun … Neptune, Moon, Probe) | Jump to a body and follow it (active one is highlighted) |
| **Up / Down / Left / Right** | Look around the body / glide the camera |
| **Home** | Reset the view |
| **`+` / `-`** | Zoom in / out |
| **Free fly / Re-lock** | Release the body / grab it again |
| **Pause · Slower · Faster · Reset** | Control the flow of time |

---

## Good to know

- **The panel never fights the camera.** Mouse-look and pan only *start* when you press over the 3D
  view, not over the panel — so clicking buttons is always safe.
- **Manual flying takes over from follow.** Moving with WASD, dragging to look, or panning releases an
  active *follow* so you’re in control. Press a number key or a **Fly to** button to lock back on.
- **Everything is frame-rate independent** — holding a key or button moves the same amount per second on
  a fast or slow machine.
- **`--focus NAME`** on the command line starts already locked onto a body, e.g. `./build/helios --focus Saturn`.

---

*Back to the [Documentation Index](00-Documentation-Index.md) · [User Guide](14-User-Guide.md).*
