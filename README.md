# Bocinas AML

Mod independiente para GTA San Andreas Android 2.10 ARM64 + AML 1.4.0.

## Objetivo

Cinco controles táctiles numerados del 1 al 5 para reproducir `bocina/1.mp3` hasta `bocina/5.mp3`. Tocar el botón activo detiene su pista; tocar otro cambia de pista. Los controles se podrán arrastrar y sus posiciones se guardarán entre sesiones.

## Estado

Proyecto inicial. La implementación y la compilación ARM64 aún están en desarrollo; no instalar hasta que se publique un artefacto y se pruebe dentro del juego.

## Base técnica

Se utiliza como referencia `kudanilll/gtasa-android-plugins-base`, que documenta Dear ImGui con entrada táctil y `MusicPlayer` mediante Android MediaPlayer.
