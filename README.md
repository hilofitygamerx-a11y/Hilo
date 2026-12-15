# Hilo

A Geometry Dash mod for Geode.

## v0.1.0 — floating menu prototype

- A black circular bubble with a white outline appears on the main menu.
- Drag the bubble anywhere on the screen.
- Tap it to animate toward the center and open a small Hilo window.
- Tap the **X** to close the window; the bubble returns to the position where it was left.

This first version is only the menu shell. No gameplay modifications are included.

## Build

Build with the Geode SDK and CMake for the target platform. The source has been committed, but it has **not yet been compiled or tested in Geometry Dash**.


Android builds run automatically through GitHub Actions on pushes to `main`. Download the `Hilo-Android64` artifact from the Actions run when the build succeeds.
