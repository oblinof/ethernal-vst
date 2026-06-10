# ETHERNAL VST3 — Instrucciones para FL Studio (Windows)

## Requisitos previos

1. **Visual Studio 2019 o 2022**  
   - Descargar gratis: https://visualstudio.microsoft.com/vs/community/  
   - Durante la instalación, marcar: **"Desktop development with C++"**

2. **CMake 3.15+**  
   - Descargar: https://cmake.org/download/  
   - Marcar "Add CMake to system PATH" al instalar

3. **Git**  
   - Descargar: https://git-scm.com/downloads

---

## Pasos para compilar

### Opción A — Doble clic (más fácil)
1. Abrir la carpeta `ethernal-vst`
2. Doble clic en **`build_windows.bat`**
3. Esperar (~5-10 min la primera vez, descarga JUCE automáticamente)
4. El `.vst3` aparece en `build\Ethernal_artefacts\Release\VST3\`

### Opción B — Línea de comandos
```bat
cd ethernal-vst
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

---

## Instalar en FL Studio

1. Copiar `Ethernal.vst3` a:
   ```
   C:\Program Files\Common Files\VST3\
   ```

2. Abrir FL Studio

3. **Options → Manage plugins → Start scan**

4. Buscar "Ethernal" en el Plugin Browser

5. Arrastrar a una pista de instrumento

---

## Usar el plugin

1. En la ventana del plugin, **arrastrar un archivo de audio** (WAV / AIFF / FLAC / OGG) directo sobre ella
2. Ajustar los parámetros:
   - **GRAIN**: duración de cada grano (100–3000 ms)
   - **DENSITY**: granos por segundo (1–30)
   - **SPREAD**: dispersión aleatoria
   - **TONE**: filtro (oscuro → brillante)
   - **REVERB / DELAY**: efectos de espacio
   - **STEREO MODE**: CLOUD / TIDES / FLUX
   - **Handles verdes** en la forma de onda: definir región de loop

---

## Solución de problemas

| Error | Solución |
|-------|----------|
| "cmake no reconocido" | Reinstalar CMake marcando "Add to PATH" |
| "MSBuild not found" | Abrir desde "Developer Command Prompt for VS" |
| Plugin no aparece en FL | Verificar que está en `C:\Program Files\Common Files\VST3\` y escanear de nuevo |
| Audio silencioso | Cargar un archivo de audio primero (drag & drop) |
