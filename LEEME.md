# ModeTrack Vocal Processor 0.2

## Compilar en GitHub
Sube el contenido de esta carpeta a tu repositorio (reemplazando lo anterior). Debe existir
`.github/workflows/build.yml`. Actions compila VST3 (Windows y macOS) y AU (macOS).

## Perillas
Arrastrar o rueda: un paso. Shift: ajuste fino. Doble clic o Alt+clic: valor inicial.
Clic en el número o clic derecho: escribir el valor. Todas son automatizables.

## Hecho
Afinación, 4 armonías, 9 módulos (Pitch, Throat, Breath, Tube, Reverb, Delay, Chorus, EQ, Compresor),
Input/Output, presets (guardar, renombrar, duplicar, eliminar, importar, exportar), ventana redimensionable.

## Pendiente
Edición en Graph Mode (solo visor), pestañas Graph/Harmony, CLAP, AAX, pruebas en DAWs y con voces reales.

## Límites
Latencia 37,5 ms a 48 kHz. No afina por debajo de 80 Hz. El delay no se sincroniza con el tempo.
