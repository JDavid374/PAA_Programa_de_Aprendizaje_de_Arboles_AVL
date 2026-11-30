<div align="center">

<img src="docs/images/paa_icon.png" alt="Logo PAA" width="96" />

# PAA — Programa de Aprendizaje de Árboles AVL

**Sistema educativo e interactivo de doble implementación (C++98 y Python) para comprender, visualizar y validar el funcionamiento interno de los Árboles AVL.**

[![C++98](https://img.shields.io/badge/C%2B%2B-98%20Estricto-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![Python](https://img.shields.io/badge/Python-3.10%2B%20(3.15%20validado)-3776AB?style=for-the-badge&logo=python&logoColor=white)](https://www.python.org/)
[![CustomTkinter](https://img.shields.io/badge/CustomTkinter-6.0.0-1F6AA5?style=for-the-badge)](https://customtkinter.tomschimansky.com/)
[![Plataforma](https://img.shields.io/badge/Plataforma-Windows%2010%2F11-0078D6?style=for-the-badge&logo=windows&logoColor=white)](https://www.microsoft.com/windows)
[![RC-04](https://img.shields.io/badge/Estructurada-RC--04%20Verificado-2EA043?style=for-the-badge)](#k-reglas-y-convenciones-de-desarrollo)
[![License: MIT](https://img.shields.io/badge/Licencia-MIT-yellow?style=for-the-badge)](LICENSE)

*Universidad Popular del Cesar — Ingeniería de Sistemas (3.er Semestre · Estructura de Datos)*

</div>

---

## 📑 Tabla de Contenidos

- [A. Presentación del proyecto](#a-presentación-del-proyecto)
- [B. Características principales](#b-características-principales)
- [C. Aplicativos y versiones](#c-aplicativos-y-versiones)
- [D. Tecnologías utilizadas](#d-tecnologías-utilizadas)
- [E. Fundamentos de funcionamiento](#e-fundamentos-de-funcionamiento)
- [F. Instalación y requisitos](#f-instalación-y-requisitos)
- [G. Modo de uso](#g-modo-de-uso)
- [H. Persistencia de datos](#h-persistencia-de-datos)
- [I. Pruebas y validación](#i-pruebas-y-validación)
- [J. Estructura del repositorio](#j-estructura-del-repositorio)
- [K. Reglas y convenciones de desarrollo](#k-reglas-y-convenciones-de-desarrollo)
- [L. Licencia](#l-licencia)
- [M. Autoría y créditos](#m-autoría-y-créditos)
- [N. Estado del proyecto](#n-estado-del-proyecto)

---

## A. Presentación del proyecto

**PAA (Programa de Aprendizaje de Árboles AVL)** es una herramienta didáctica diseñada para facilitar el estudio práctico de los árboles binarios de búsqueda autobalanceados (**AVL**). En lugar de limitarse a mostrar el resultado final de una operación, PAA expone cada paso intermedio, las alturas, los factores de equilibrio y las rotaciones aplicadas sobre instantáneas inmutables.

- **¿Qué necesidad resuelve?** Permite observar qué ocurre exactamente durante un desequilibrio, por qué se dispara una rotación simple o doble y cómo se mantiene el orden BST sin perder la identidad de los nodos.
- **¿A quién está dirigido?** Estudiantes, docentes y desarrolladores que estudian estructuras de datos y algoritmos de balanceo.
- **¿Qué lo diferencia de una implementación convencional?**
  - Mantiene **equivalencia algorítmica verificada** entre dos lenguajes completamente independientes (**C++98** y **Python**).
  - Conserva la identidad única (`id`) y el estado lógico (`active`) de cada nodo durante rotaciones y reemplazos por sucesor inorden.
  - Incluye desactivación/reactivación lógica en dos modalidades (nodo individual y subárbol en cascada) con bloqueo operativo por ancestros.

---

## B. Características principales

| Categoría | Capacidades implementadas |
| :--- | :--- |
| **Operaciones AVL (CRUD)** | Inserción, búsqueda con ruta visitada, modificación (reubicación segura), eliminación (hoja, 1 hijo, 2 hijos por sucesor inorden conservando `(id, value, active)` y raíz) y limpieza total con confirmación. |
| **Balanceo y rotaciones** | Cálculo exacto de altura (hoja = `1`, nulo = `0`), Factor de Equilibrio ($FE = h(\text{izq}) - h(\text{der})$) y rotaciones reales **LL**, **RR**, **LR** y **RL** con propagación ascendente. |
| **Precisión y unicidad** | Soporte para enteros y decimales `double` / `float` IEEE-754 sin redondeos silenciosos, normalización de `-0.0` a `0.0`, rechazo de `NaN`/infinitos y rechazo estricto de duplicados (incluso contra nodos desactivados). |
| **Gestión de estados** | Desactivación/reactivación **individual** (`deactivate_node` / `reactivate_node`) y **en cascada** (`deactivate_subtree` / `reactivate_subtree`), preservando participación estructural AVL y restringiendo operaciones CRUD sobre ramas bloqueadas. |
| **Aprendizaje interactivo** | Reproducción **paso a paso** sobre instantáneas inmutables (`OperationStep`, `SnapshotNode`), modo directo alternativo, consulta detallada de nodo y panel de **Variables de Entrada y Salida (E/S)** del modelo. |
| **Recorridos y estadísticas** | Visualización permanente de **Preorden**, **Inorden** y **Postorden**, junto con total de nodos, activos, inactivos, altura y estado global de equilibrio. |
| **Persistencia estructural** | Guardado y carga atómica en `.txt` (C++98) y `.json` (Python) mediante diálogos nativos del Explorador de Windows, validando sintaxis, `id`, `next_id`, ausencia de ciclos y propiedades BST/AVL antes de aceptar la carga. |

---

## C. Aplicativos y versiones

### Versión C++98 (Consola Windows)
- **Archivo fuente:** [`Aplicativo_de_C++/DLDD-MAFF-JDLA.cpp`](Aplicativo_de_C++/DLDD-MAFF-JDLA.cpp)
- **Estándar:** C++98 estricto (`-std=c++98`).
- **Interfaz:** Consola de Windows posicionada con `gotoxy(SHORT, SHORT)` y paleta clara de alto contraste (`system("color F0")`).
- **Características particulares:**
  - Cálculo dinámico del viewport (`GetConsoleScreenBufferInfo`), centrado automático en X/Y y desplazamiento libre de cámara (`WASD` / flechas + `R` para recentrar).
  - Conectores adaptativos **Unicode** (`┌─┴─┐`) y **ASCII** (`+--+-+`).
  - Reproductor automático (1.0 s por paso) con pausa manual (`Esc`), retroceso (`Esc` en pausa), avance (`Enter`), reanudación (`Espacio`) y salto al final (`F`).
  - Diálogos nativos de Windows (`<commdlg.h>`) para abrir y guardar `.txt`.

![Interfaz de consola C++98](docs/images/interfaz_de_consola.png)

### Versión Python (Escritorio GUI)
- **Archivo fuente:** [`Aplicativo_de_python/DLDD-MAFF-JDLA.py`](Aplicativo_de_python/DLDD-MAFF-JDLA.py)
- **Versión:** Python 3.10 o superior (validado en **Python 3.15.0**).
- **Interfaz:** `CustomTkinter` (`6.0.0`) + `tk.Canvas` central responsivo.
- **Características particulares:**
  - Mini pop-ups contextuales bajo cada botón (`Eliminar`, `Buscar`, `Modificar`, `Consultar`, `Desact./React.`) y campo principal exclusivo para inserción rápida con `Enter`.
  - Animaciones no bloqueantes basadas en `after()` con interpolación lineal suave por `node.id` entre instantáneas consecutivas.
  - Cámara interactiva en `tk.Canvas`: zoom con rueda del mouse centrado en el puntero, arrastre con clic sostenido, **Centrar** y **Ajustar a pantalla**.
  - Tema **Sistema / Claro / Oscuro** persistente junto con **Modo Pasos** y **Velocidad** en `paa_config.json`.

**Modo Claro:**

![Interfaz de escritorio Python - Modo Claro](docs/images/interfaz_de_escritorio_modo_claro.png)

**Modo Oscuro:**

![Interfaz de escritorio Python - Modo Oscuro](docs/images/interfaz_de_escritorio_modo_oscuro.png)

### Tabla comparativa

| Aspecto | Versión C++98 | Versión Python |
| :--- | :--- | :--- |
| **Archivo único** | `Aplicativo_de_C++/DLDD-MAFF-JDLA.cpp` | `Aplicativo_de_python/DLDD-MAFF-JDLA.py` |
| **Interfaz** | Consola Win32 (`gotoxy`) | GUI Escritorio (`CustomTkinter` + `tk.Canvas`) |
| **Reproducción paso a paso** | Automática (1.0 s) / Manual (`Esc`, `Enter`, `Espacio`, `F`) | Animada con `after()`, deslizador `0.5x–2.5x`, `Esc`/`Espacio`/`Enter`/`F` |
| **Navegación visual** | Cámara en consola (`WASD` / flechas / `R`) | Zoom con rueda, arrastre con mouse, Centrar / Ajustar |
| **Formato de persistencia** | `.txt` estructural indexado (`PAA_AVL_STRUCT_V1`) | `.json` estructural indexado (`structural_indexed`) |
| **Equivalencia algorítmica** | 100% equivalente (verificada con `compare_parity.py`) | 100% equivalente (verificada con `compare_parity.py`) |

---

## D. Tecnologías utilizadas

| Categoría | Tecnología / Biblioteca | Versión | Función en el proyecto |
| :--- | :--- | :--- | :--- |
| **Lenguaje** | C++ (estándar C++98) | `g++` 16.2.0 (MSYS2) | Implementación del aplicativo de consola y núcleo AVL en C++98. |
| **Lenguaje** | Python | `3.10+` (`3.15.0` validado) | Implementación del aplicativo gráfico de escritorio y comparador de paridad. |
| **GUI Python** | `customtkinter` | `6.0.0` | Componentes modernos de interfaz (ventanas, tarjetas, botones, modales). |
| **GUI Python** | `tkinter` / `tk.Canvas` | `9.0` (estándar Python) | Lienzo vectorial para dibujo, interpolación, zoom y arrastre. |
| **Soporte Python** | `darkdetect` | `0.8.0` | Detección automática del tema claro/oscuro del sistema operativo. |
| **Soporte Python** | `packaging` | `26.3` | Dependencia requerida por `customtkinter`. |
| **API Windows (C++)** | `windows.h`, `conio.h`, `commdlg.h` (`-lcomdlg32`) | Win32 API | Posicionamiento `gotoxy`, lectura de teclado y diálogos nativos de archivo. |

---

## E. Fundamentos de funcionamiento

1. **Invariante BST y equilibrio AVL:** Todo nodo cumple $\text{izq} < \text{nodo} < \text{der}$. La altura de un nodo nulo es `0`, la de una hoja es `1` y su Factor de Equilibrio es $FE = h(\text{izq}) - h(\text{der}) \in \{-1, 0, 1\}$.
2. **Rotaciones de rebalanceo:** Cuando $|FE| > 1$, se ejecuta la rotación correspondiente ascendiendo hacia la raíz:
   - **LL (Simple Derecha):** sobrecarga izquierda con hijo izquierdo en $FE \ge 0$.
   - **RR (Simple Izquierda):** sobrecarga derecha con hijo derecho en $FE \le 0$.
   - **LR (Izquierda-Derecha):** sobrecarga izquierda con hijo izquierdo en $FE < 0$.
   - **RL (Derecha-Izquierda):** sobrecarga derecha con hijo derecho en $FE > 0$.
3. **Estados `active` y bloqueo por ancestro:**
   - Un nodo desactivado (`active = false`) conserva su posición en el árbol y sigue participando en alturas, $FE$ y rotaciones para no degradar el AVL.
   - Si un nodo está inactivo o tiene algún ancestro inactivo, queda **operativamente bloqueado** para inserciones debajo de él, modificaciones o eliminaciones; sin embargo, puede ser **consultado** y **reactivado** en cualquier momento.

---

## F. Instalación y requisitos

### Versión C++98
- **Sistema operativo:** Windows 10 / 11.
- **Compilador:** `g++` compatible con C++98 (probado con MSYS2 `g++ 16.2.0`).
- **Enlazador requerido:** `-lcomdlg32` (para los diálogos nativos de Windows de `<commdlg.h>`).

```bash
g++ -std=c++98 -Wall -Wextra -pedantic -Wshadow -Wconversion -Wsign-conversion -static -static-libgcc -static-libstdc++ "Aplicativo_de_C++/DLDD-MAFF-JDLA.cpp" -o "Aplicativo_de_C++/DLDD-MAFF-JDLA.exe" -lcomdlg32
```

Ejecución:
```bash
"Aplicativo_de_C++/DLDD-MAFF-JDLA.exe"
```

### Versión Python
- **Requisito:** Python **3.10 o superior** (validado en `Python 3.15.0` con `Tkinter 9.0`).
- *(Opcional)* Crear y activar un entorno virtual:
  ```powershell
  python -m venv .venv
  .\.venv\Scripts\Activate.ps1
  ```
- Instalar dependencias fijadas desde [`Aplicativo_de_python/requirements.txt`](Aplicativo_de_python/requirements.txt):
  ```bash
  pip install -r "Aplicativo_de_python/requirements.txt"
  ```
- Verificar instalación:
  ```bash
  python -c "import customtkinter; print(customtkinter.__version__)"
  ```
- Ejecutar el aplicativo:
  ```bash
  python "Aplicativo_de_python/DLDD-MAFF-JDLA.py"
  ```

---

## G. Modo de uso

### Aplicativo C++98 (Consola)
- **Inicio:** Elige `[1] Iniciar con arbol AVL vacio`, `[2] Cargar un arbol AVL existente (.txt)` mediante el Explorador de Windows, o `[3] Salir del programa`.
- **Menú principal:** `[1]` Insertar, `[2]` Eliminar, `[3]` Buscar, `[4]` Modificar, `[5]` Desactivar/Reactivar (nodo o subárbol), `[6]` Consultar, `[7]` Archivo (Guardar/Cargar `.txt`), `[8]` Alternar Modo Pasos/Directo, `[9]` Alternar Unicode/ASCII, `[C]` Limpiar (con confirmación), `[V]` Variables E/S, `[0]` Salir.
- **Cámara en consola:** `W/A/S/D` o flechas para desplazar, `R` para recentrar.
- **Controles durante pasos:** `Esc` pausa (y en pausa retrocede al paso anterior), `Enter` avanza un paso, `Espacio` reanuda el modo automático y `F` salta al estado final.

### Aplicativo Python (GUI)
- **Inicio:** Selecciona iniciar con árbol vacío, cargar un archivo `.json` o salir.
- **Barra superior:**
  - Campo **Ingresar valor** dedicado exclusivamente a insertar (presiona `Enter` o clic en **Insertar**).
  - **Eliminar**, **Buscar**, **Modificar**, **Consultar**, **Desact. Nodo**, **Desact. Subarbol**, **React. Nodo** y **React. Subarbol** abren un mini pop-up debajo del botón (prellenado si seleccionaste un nodo en el lienzo).
  - **Cargar .json**, **Guardar .json**, **Limpiar** (con confirmación), **Configuracion** (tema `Sistema` / `Claro` / `Oscuro`), **Variables E/S** y **Cerrar App** (con pantalla de salida).
- **Controles de animación y cámara:**
  - Switch **Modo Pasos**, botones **Pausar/Reanudar**, **Siguiente paso**, **Saltar al final** y deslizador de **Velocidad** (`0.5x` a `2.5x`).
  - Atajos globales: `Esc` (pausar / retroceder paso si está pausado / limpiar selección y resaltado), `Espacio` (reanudar), `Enter` (avanzar paso) y `F` (saltar al final).
  - Lienzo `tk.Canvas`: clic en nodo para inspeccionar, rueda del mouse para zoom y clic sostenido para arrastrar.

---

## H. Persistencia de datos

Ambos aplicativos implementan **serialización estructural indexada** (no reconstruyen el árbol reinsertando en preorden), lo que garantiza preservar exactamente:
- La topología padre/hijo (`left`, `right`, `root`).
- El identificador único `id` de cada nodo y `next_id` para evitar colisiones futuras.
- El valor numérico IEEE-754 completo y el estado `active` individual.

| Implementación | Formato | Cabecera / Estructura | Validaciones al cargar |
| :--- | :--- | :--- | :--- |
| **C++98** | `.txt` | `PAA_AVL_STRUCT_V1`, `COUNT`, `ROOT`, `NEXT_ID`, filas `idx id val active left right` | Índices en rango, `id >= 1` únicos, `next_id > max(id)`, sin ciclos ni huérfanos, sin duplicados, orden BST y equilibrio AVL ($\|FE\| \le 1$). |
| **Python** | `.json` | `version: "1.0"`, `format: "structural_indexed"`, `root_index`, `next_id`, lista `nodes` | Mismas invariantes + rechazo explícito de booleanos en campos numéricos/enteros y enteros fuera de rango IEEE-754. |

---

## I. Pruebas y validación

> [!NOTE]
> Todas las pruebas automatizadas de las Etapas 1 a 11 pueden ejecutarse directamente desde la línea de comandos.

- **Pruebas C++98 (Etapas 1 a 7):**
  ```powershell
  1..7 | ForEach-Object { & "Aplicativo_de_C++\DLDD-MAFF-JDLA.exe" "--test-stage$_" }
  ```
- **Pruebas Python (Etapas 8 a 10):**
  ```bash
  python "Aplicativo_de_python/DLDD-MAFF-JDLA.py" --test-stage8
  python "Aplicativo_de_python/DLDD-MAFF-JDLA.py" --test-stage9
  python "Aplicativo_de_python/DLDD-MAFF-JDLA.py" --test-stage10
  ```
- **Equivalencia cruzada C++98 / Python (Etapa 11):**
  ```bash
  python compare_parity.py
  ```
  `compare_parity.py` ejecuta ambos programas con `--parity-dump` sobre una secuencia determinista de 25 operaciones (rotaciones LL/RR/LR/RL, negativos, decimales IEEE-754, reemplazo por sucesor inorden, `modify`, desactivación/reactivación en cascada e individual, y persistencia con nodo inactivo) y compara operación por operación los resultados, `final_rotation`, cantidad y orden de pasos, `unbalanced_node_id`, instantáneas estructurales y estado final.

---

## J. Estructura del repositorio

```text
PAA/
├── Aplicativo_de_C++/
│   ├── datos_avl.txt              # Árbol AVL de ejemplo para pruebas (.txt)
│   ├── DLDD-MAFF-JDLA.cpp         # Código fuente completo en C++98
│   └── DLDD-MAFF-JDLA.exe         # Ejecutable compilado para Windows
├── Aplicativo_de_python/
│   ├── arbol_avl.json             # Árbol AVL de ejemplo para pruebas (.json)
│   ├── DLDD-MAFF-JDLA.py          # Código fuente completo en Python (GUI + AVL)
│   └── requirements.txt           # Dependencias fijadas de Python
├── docs/
│   └── images/                    # Íconos y capturas de pantalla de las interfaces
├── compare_parity.py              # Comparador automático de equivalencia C++98/Python
├── implementation_plan.md         # Plan de implementación por etapas (1 a 11)
├── LICENSE                        # Licencia MIT del proyecto
└── README.md                      # Documentación principal del proyecto
```

---

## K. Reglas y convenciones de desarrollo

El código fuente de ambos aplicativos cumple estrictamente la convención de **Programación Estructurada Estricta (RC-04)** definida en [`implementation_plan.md`](implementation_plan.md):
- **Prohibido en ambos lenguajes:** `break`, `continue`, `switch` / `match`, operadores ternarios (`? :` en C++ / `a if cond else b` en Python), `goto` y `return` vacío dentro de funciones sin retorno.
- **Control de flujo:** implementado exclusivamente mediante `if`, `else if` / `elif`, `else` y banderas booleanas en ciclos.

---

## L. Licencia

Este proyecto se distribuye bajo la **Licencia MIT** ([`LICENSE`](LICENSE)).

- Permite usar, copiar, modificar, fusionar, publicar y distribuir el software libremente.
- Requiere conservar el aviso de copyright (`Copyright (c) 2026 DLDD-MAFF-JDLA`) y el texto de la licencia en las copias o partes sustanciales del software.
- El software se entrega *"tal cual"*, sin garantías de ningún tipo.

---

## M. Autoría y créditos

- **Identificador del proyecto / autores en el repositorio:** `DLDD-MAFF-JDLA`.

---

## N. Estado del proyecto

✅ **Proyecto completado (Etapas 1 a 11 verificadas):** ambos aplicativos (C++98 y Python) se encuentran implementados, auditados bajo RC-04 y validados con equivalencia cruzada al 100%. Te invitamos a compilar, ejecutar las pruebas y explorar cada operación paso a paso sobre los árboles AVL.
