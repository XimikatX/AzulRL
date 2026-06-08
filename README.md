# 🟦 Azul: Real-Time Web Multiplayer

![Python](https://img.shields.io/badge/Python-3.10+-blue.svg)
![Django](https://img.shields.io/badge/Django-Channels-092E20.svg)
![C++](https://img.shields.io/badge/C++-17-00599C.svg)
![WebSockets](https://img.shields.io/badge/WebSockets-Real%20Time-orange.svg)

A high-performance, real-time web implementation of the modern classic board game **Azul**. 

This project bridges a lightning-fast C++ game engine with a modern web frontend. Players can create private lobbies, share invite links, and draft tiles in real-time across a perfectly synchronized, state-driven SVG game board.

## ✨ Features

* **Real-Time Multiplayer:** Built on Django Channels and WebSockets. Moves are broadcast instantly to all players without polling.
* **Smart Interactive Drafting:** A polished "Select & Confirm" UX. Click to grab tiles from the factory, hover over your board to see ghosted SVG hints, and click to place.
* **C++ Engine Integration:** Game logic, validation, and scoring are handled by a custom C++ engine, bound to Python via `pybind11` for maximum performance.
* **State-Driven Architecture:** The frontend UI is entirely decoupled from the DOM. A single JSON state acts as the source of truth, dynamically rendering the board with zero reliance on messy HTML parsing.
* **Premium Tabletop UI:** Razor-thin CSS borders, layered 3D inset shadows for resin-like tiles, and dynamic layout adjustments using CSS Grid and Flexbox.
* **Graceful Reconnects:** Players can refresh the page or drop connection; the server holds their seat and instantly resyncs their board upon reconnecting.

## 🛠️ Tech Stack

**Frontend:**
* Vanilla JavaScript (ES6+)
* HTML5 / CSS3 (CSS Grid, Flexbox)
* SVG Assets

**Backend:**
* Python / Django
* Django Channels (WebSockets)

**Game Engine:**
* C++
* Pybind11 (Python wrapper)

## 🏗️ Architecture

To maintain a clean separation of concerns, the application uses the **Adapter Pattern** on the backend and a **Single Source of Truth** on the frontend.

1. **The Wrapper (`azul_wrapper.py`):** Django WebSocket consumers remain completely ignorant of game logic. They pass JSON to the wrapper, which translates it into C++ commands, runs the engine step, and returns a formatted JSON state.
2. **Local State (`localGameState`):** When the frontend receives a WebSocket payload, it overwrites a local JavaScript object. The UI completely wipes and redraws itself based exclusively on this object, eliminating state-mismatch bugs.
