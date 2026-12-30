# ModeTrack Vocal Processor 0.1 (fase 1)

## Obtener el VST3 para Windows / AU para Mac
1. Crea un repositorio en GitHub y sube TODO el contenido de esta carpeta (incluida `.github`).
2. Pestaña Actions > "Compilar plugin" > espera a que termine > descarga el artefacto.
3. Windows: copia la carpeta `.vst3` a `C:\Program Files\Common Files\VST3` y reescanea en FL Studio.
   macOS: `.vst3` a `/Library/Audio/Plug-Ins/VST3`, `.component` a `/Library/Audio/Plug-Ins/Components`
   (sin firma de Apple, macOS puede bloquearlo).

Local: `cmake -S . -B build && cmake --build build --config Release` (descarga JUCE 8.0.4).
JUCE tiene licencia propia: revísala antes de distribuir.

## Hecho
Detección de tono, corrección por escala, Retune/Flex/Humanize/Formant/Transpose/Detune/Mix/Bypass,
Auto Key y Learn (solo mayor/menor), 4 armonías, 15 presets de fábrica y presets propios,
interfaz redimensionable.

## Pendiente
Edición en Graph Mode (ahora solo visor en vivo), los 9 efectos, pestañas Graph/Harmony,
AAX, pruebas en DAWs reales y ajuste fino con voces grabadas.

## Límites conocidos
- Latencia: 3 periodos de 80 Hz (37,5 ms a 48 kHz). Sirve para mezcla; para monitorear en directo hay que bajarla.
- Voces por debajo de 80 Hz no se afinan. Formant limitado a ±4 semitonos. Entrada estéreo: la voz se procesa en mono.
