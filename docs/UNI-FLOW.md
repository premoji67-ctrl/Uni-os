# UNI FLOW

UNI FLOW is the planned native graphical shell for UNI OS.

## Interaction model

The home screen is an interactive landscape of connected modular surfaces rather than a conventional fixed grid. Modules may be circles, capsules, rounded squares, or rounded rectangles.

## Motion

Transitions should feel fluid and continuous. Motion must remain interruptible, respect reduced-motion preferences where applicable, and avoid blocking input.

## Rendering plan

1. Establish a framebuffer abstraction in the kernel.
2. Add a small 2D drawing layer with clipping and alpha blending.
3. Define a scene graph for rounded modular surfaces.
4. Add pointer/touch event abstractions.
5. Implement focus, selection, drag, and navigation.
6. Add a theme palette and SVG asset pipeline.

## SVG iconography

Original vector assets live in `assets/icons/`. The initial `uni-mark.svg` is a brand mark, not a complete system icon pack.

## Current status

This document describes the intended design. The present kernel milestone only initializes early AArch64 execution and serial diagnostics; it does not render UNI FLOW yet.
