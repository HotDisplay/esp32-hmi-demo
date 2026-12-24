# Minimal LVGL application

`minimal_lvgl.c` is a replacement for `main/main.c` in a customer copy of this project. Use the normal HMI build configuration and replace the existing `app_main` rather than linking both entry points. The SDK example compiler check uses the same target and include paths as the official application.

Call `bsp_init()`, `display_init()`, optional `touch_init()`, and `lvgl_init(panel, touch)` once during startup. A failed touch attempt leaves the example display-only. Retain the display and successful touch handles for the life of the application. The LVGL port borrows those handles. Create and update UI under `lvgl_port_lock()` and `lvgl_port_unlock()`.

The example enables the backlight after UI creation. Frame submission and frame transmission are asynchronous. The fixed startup path keeps the existing backlight policy. The GUI component still builds its bundled Demo and services in this SDK project.
