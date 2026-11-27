# PLAN DE IMPLEMENTACIÓN POR ETAPAS — PROGRAMA DE APRENDIZAJE DE ÁRBOLES AVL (PAA)

> [!IMPORTANT]
> **Alcance de este documento:** Este documento corresponde exclusivamente a la fase de análisis, arquitectura y planificación técnica del Taller 3 (Programa de Aprendizaje de Árboles AVL — PAA). **No se ha implementado código fuente ni modificado archivo alguno del proyecto.** La ejecución de la Etapa 1 comenzará únicamente tras la revisión y aprobación explícita de las decisiones arquitectónicas y del plan por parte del usuario.

---

## 4.1. Diagnóstico inicial del proyecto

La inspección directa del espacio de trabajo `c:/Users/ASUS/Desktop/Estructura de Datos/PAA` y del entorno local de ejecución arrojó los siguientes hallazgos:

### Información comprobada en el espacio de trabajo

| Elemento | Ruta | Estado observado | Detalle técnico relevante |
| :--- | :--- | :--- | :--- |
| Fuente C++ | [DLDD-MAFF-JDLA.cpp](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20C++/DLDD-MAFF-JDLA.cpp) | Plantilla inicial (22 líneas, 315 bytes) | Incluye `<conio.h>`, `<iostream>`, `<windows.h>`, `using namespace std;`, función `gotoxy(SHORT x, SHORT y)` y un `main()` de prueba (`system("cls")`, `system("color F0")`, `cout << "¡HOLA, MUNDO!";`, `getch()`). |
| Ejecutable C++ | [DLDD-MAFF-JDLA.exe](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20C++/DLDD-MAFF-JDLA.exe) | Compilado (59,024 bytes) | Binario previo correspondiente a la plantilla actual. |
| Fuente Python | [DLDD-MAFF-JDLA.py](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20Python/DLDD-MAFF-JDLA.py) | Vacío (0 bytes) | Archivo creado sin contenido previo. |
| Config. compilación | [tasks.json](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/.vscode/tasks.json) | Configurado | Tarea `"Compilar C++ actual"` usando `g++ -g -std=c++17 -Wall`. |
| Config. depuración | [launch.json](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/.vscode/launch.json) | Configurado | Perfil `"Compilar y ejecutar C++"` con `gdb.exe` y `"externalConsole": false`. |
| Config. IntelliSense | [c_cpp_properties.json](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/.vscode/c_cpp_properties.json) | Configurado | `windows-gcc-x64`, `C:/msys64/ucrt64/bin/gcc.exe`. |
| Config. warnings | [settings.json](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/.vscode/settings.json) | Configurado | `C_Cpp_Runner.warnings` habilitado con flags estrictos (`-Wall`, `-Wextra`, `-Wpedantic`, `-Wshadow`, `-Wconversion`, `-Wsign-conversion`, `-Wnull-dereference`). |
| Archivos de datos | N/A | Inexistentes | No existen archivos `.txt` ni `.json` de persistencia creados todavía. |

### Código previamente preparado y reutilizable en C++

En [DLDD-MAFF-JDLA.cpp](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20C++/DLDD-MAFF-JDLA.cpp#L8-L11) existe la función base que debe conservarse y aprovecharse:

```cpp
void gotoxy(SHORT x, SHORT y) {
  COORD pos = {x, y};
  SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), pos);
}
```

También se encuentran definidas las cabeceras `<conio.h>`, `<iostream>`, `<windows.h>` y la configuración de consola clara (`system("color F0")`, fondo blanco brillante y texto negro) en `main()`.

### Entorno y herramientas verificadas

- **Compilador C++:** `g++.exe (Rev6, Built by MSYS2 project) 16.2.0`, con soporte completo para C++17.
- **Intérprete Python:** `Python 3.15.0`.
- **Librerías GUI Python instaladas:** `tkinter 9.0` y `customtkinter 6.0.0` (ambas disponibles e importables en el entorno activo).

### Limitaciones detectadas y aspectos que requieren atención previa

1. **Dependencia de plataforma Windows en C++:** El uso de `<windows.h>`, `<conio.h>` (`getch()`), `system("cls")` y `gotoxy(SHORT, SHORT)` vincula el aplicativo C++ al subsistema de consola de Windows.
2. **Codificación de caracteres en consola Windows:** La plantilla contiene `"¡HOLA, MUNDO!"` en UTF-8. En Windows, si no se configura `SetConsoleOutputCP(CP_UTF8)` y `SetConsoleCP(CP_UTF8)` al inicio de `main()`, las tildes y caracteres box-drawing Unicode (`┌`, `─`, `┴`, `┐`, `│`) pueden imprimirse corruptos. Además, debe preverse un modo ASCII alternativo por si la fuente de consola del usuario/docente no soporta Unicode.
3. **Consola integrada vs. consola externa en VS Code:** `launch.json` tiene `"externalConsole": false`. Algunas llamadas como `system("color F0")` y lecturas de tamaño de búfer de consola (`GetConsoleScreenBufferInfo`) pueden comportarse distinto en la terminal integrada de VS Code frente a `cmd.exe` / Windows Terminal; esto debe probarse explícitamente en ambos entornos.
4. **Advertencias estrictas y estándar C++ en el IDE:** `settings.json` activa `-Wconversion` y `-Wsign-conversion`, y `tasks.json` tiene configurado `-std=c++17`. Dado que se definió escribir el aplicativo C++ bajo el estándar **C++98** para máxima compatibilidad, el código fuente deberá evitar características modernas (como `nullptr`, `enum class`, `auto`, `std::stod`, `std::to_string`, `std::isfinite`, `max_digits10`, lambdas o punteros inteligentes C++11) y validarse compilando con `-std=c++98 -Wall -Wextra -pedantic`, ajustando `tasks.json` cuando se inicie la fase de desarrollo si el usuario lo autoriza.
5. **Portabilidad de CustomTkinter (Aprobado con `requirements.txt` y `README.md`):** Aunque `customtkinter==6.0.0` (junto con sus dependencias `darkdetect==0.8.0` y `packaging==26.3`) ya está instalado en este equipo, no forma parte de la biblioteca estándar de Python. Para garantizar su instalación reproducible en cualquier computador, se planifica crear un archivo `requirements.txt` con las tres dependencias fijadas (`customtkinter==6.0.0`, `darkdetect==0.8.0`, `packaging==26.3`) y un `README.md` con la sección de **Instalación** especificando las versiones exactas y el comando `pip install -r requirements.txt`.

### Supuestos frente a información comprobada

- **Comprobado:** Estructura de carpetas, archivos existentes, contenido exacto de `DLDD-MAFF-JDLA.cpp`, archivo Python vacío, configuraciones `.vscode`, versiones de `g++`, `Python`, `tkinter` y `customtkinter`.
- **Supuestos a confirmar antes/durante el desarrollo:** Dimensiones mínimas de consola esperadas por los autores (se asumirá mínimo recomendado `120x35` con adaptación dinámica), entorno del evaluador (se asumirá Windows 10/11 con Python 3.x), y criterios finales sobre desactivación, duplicados y librería GUI.

---

## 4.2. Análisis y consolidación de requerimientos

### Clasificación de requerimientos

- **Funcionales (RF):**
  - **RF-01:** Crear estructura de árbol AVL vacío.
  - **RF-02:** Insertar elementos numéricos manteniendo propiedades BST y AVL.
  - **RF-03:** Eliminar elementos (hoja, un hijo, dos hijos, raíz) manteniendo equilibrio AVL.
  - **RF-04:** Buscar elementos indicando existencia, ruta recorrida y datos del nodo.
  - **RF-05:** Modificar información almacenada en un nodo existente conservando invariantes BST/AVL.
  - **RF-06:** Desactivar (y, según política elegida, reactivar) elementos o estructuras.
  - **RF-07:** Consultar información detallada de un nodo y del estado general del árbol.
  - **RF-08:** Mostrar los recorridos **Preorden**, **Inorden** y **Postorden** de manera **permanentemente visible**.
  - **RF-09:** Identificar claramente las **variables de entrada y salida** del modelo (requisito explícito de la guía del Taller 3).
  - **RF-10:** Cargar datos desde archivo o iniciar con árbol vacío según decisión del usuario al arranque.
  - **RF-11:** Guardar y recuperar el estado del árbol mediante persistencia en archivo.
  - **RF-12:** Limpiar completamente el árbol (reiniciar estructura).
- **No Funcionales (RNF):**
  - **RNF-01:** Cada aplicación debe residir en un único archivo fuente (`DLDD-MAFF-JDLA.cpp` y `DLDD-MAFF-JDLA.py`).
  - **RNF-02:** Aplicaciones totalmente independientes entre sí (no comparten binarios ni procesos).
  - **RNF-03:** Arquitectura interna modular mediante clases y funciones con separación clara entre dominio AVL, persistencia, layout e interfaz (facilitando los diagramas UML de Casos de Uso, Secuencia y Estados).
  - **RNF-04:** Gestión segura de memoria dinámica en C++ (cero fugas de memoria al eliminar nodos, limpiar o cerrar).
  - **RNF-05:** Interfaz Python responsiva y no bloqueante durante animaciones.
- **Algorítmicos (RA):**
  - **RA-01:** Invariante BST estricto ($\text{izq} < \text{nodo} < \text{der}$).
  - **RA-02:** Cálculo exacto de altura (hoja = 1 o altura nula = 0; convención uniforme en ambos programas) y Factor de Equilibrio ($FE = h(\text{izq}) - h(\text{der}) \in \{-1, 0, 1\}$).
  - **RA-03:** Implementación auténtica de rotaciones **LL** (simple derecha), **RR** (simple izquierda), **LR** (izquierda-derecha) y **RL** (derecha-izquierda), propagando rebalanceo hacia antecesores.
  - **RA-04:** Soporte para números enteros y decimales (`double` en C++ / `float` en Python) con comparación exacta IEEE-754, rechazo de `NaN` e infinito, normalización de `-0.0` a `0.0`, sin redondeos silenciosos ni límites arbitrarios de decimales, y rechazo estricto de duplicados (incluyendo nodos desactivados).
- **Visuales (RV):**
  - **RV-01 (C++):** Interfaz de consola posicionada con `gotoxy()`, aprovechamiento máximo del área visible, menú superior compacto, representación dinámica del árbol con conectores alineados al centro de los nodos, manejo de desbordamiento en consolas limitadas y soporte Unicode/ASCII.
  - **RV-02 (Python):** Interfaz moderna/minimalista implementada con `CustomTkinter` + `tk.Canvas`, controles en la parte superior, área central amplia en `Canvas`, escalado automático al redimensionar o maximizar, prevención de solapamientos, zoom con rueda, arrastre con clic sostenido, recentrado y ajuste automático a pantalla.
- **Educativos (RE):**
  - **RE-01:** Ejecución paso a paso desde las primeras etapas funcionales mediante generación de instantáneas inmutables en el núcleo algorítmico.
  - **RE-02:** Mostrar operación, valor involucrado, estado antes y después, alturas, factores de equilibrio, nodos desequilibrados, tipo de rotación aplicado, explicación textual y resultado final.
  - **RE-03:** Representar estados intermedios sobre instantáneas (*snapshots*) sin corromper la estructura AVL real y conservando la identidad (`id`) de cada nodo durante rotaciones y reemplazos.
- **Persistencia (RP):**
  - **RP-01:** Formato `.txt` en C++ y `.json` en Python mediante **serialización estructural** que preserve las relaciones padre/hijo, la identidad `id` de cada nodo, `next_id`, los valores con precisión completa de ida y vuelta (*round-trip*) y el estado `active` de cada nodo.
  - **RP-02:** Validación sintáctica, numérica, de unicidad de `id` / validez de `next_id` y de invariantes BST/AVL sobre un árbol temporal antes de aceptar la carga, rechazando archivos corruptos o estructuralmente inválidos con reporte claro de errores.
- **Compatibilidad y Restricciones (RC):**
  - **RC-01:** Conservar y utilizar la función `gotoxy(SHORT, SHORT)` existente en el archivo C++.
  - **RC-02:** Sin base de datos; código C++ estrictamente compatible con **C++98** (`-std=c++98`) definiendo `NOMINMAX` antes de `<windows.h>`; dependencias externas de Python fijadas en `requirements.txt` (`customtkinter==6.0.0`, `darkdetect==0.8.0`, `packaging==26.3`) y documentadas en `README.md`.
  - **RC-03:** Equivalencia funcional y algorítmica estricta entre C++98 y Python, desarrollando **primero** la aplicación completa en C++98 y **posteriormente** la aplicación en Python.
  - **RC-04 (Programación Estructurada Estricta):** En **ambos lenguajes** queda estrictamente prohibido utilizar `break`, `continue`, `switch`, operadores ternarios (`? :` en C++ y expresiones condicionales en línea `a if cond else b` en Python) y sentencias `return` dentro de funciones `void` (o funciones sin retorno en Python). Todo el control de flujo debe implementarse mediante estructuras `if`, `else if` / `elif`, `else` y banderas booleanas en ciclos.

### Matriz de trazabilidad de requerimientos

| ID Taller / Requerimiento | Aplicación C++ (`DLDD-MAFF-JDLA.cpp`) | Aplicación Python (`DLDD-MAFF-JDLA.py`) |
| :--- | :--- | :--- |
| 1. Crear árbol AVL vacío | Opción inicial "Iniciar vacío" y comando "Limpiar/Nuevo árbol" en menú superior. | Botón inicial "Iniciar vacío" y acción "Nuevo / Limpiar" en barra superior. |
| 2. Insertar elementos | Entrada validada de `double` IEEE-754 exacto (sin redondeos silenciosos), rechazo de duplicados activos o inactivos, inserción AVL con traza paso a paso. | Campo de entrada + botón "Insertar", validación `float` IEEE-754 exacto, rechazo de duplicados activos o inactivos, animación paso a paso en `tk.Canvas`. |
| 3. Eliminar elementos | Entrada de valor, verificación de bloqueo por desactivación, reemplazo preservando identidad `(id, value, active)` del sucesor inorden, rotaciones paso a paso. | Campo + botón "Eliminar", verificación de bloqueo por desactivación, animación de búsqueda, reemplazo con sucesor inorden y rebalanceo. |
| 4. Buscar elementos | Resaltado de ruta de búsqueda en el árbol consola + panel de resultado (incluye estado activo/inactivo). | Animación progresiva de nodos visitados en `tk.Canvas` + foco/resaltado final. |
| 5. Modificar información | Solicita valor actual y nuevo valor; valida estado activo y no duplicación (ni siquiera contra inactivos), reubica manteniendo AVL paso a paso. | Diálogo/controles de modificación con validación de estado activo y unicidad, animación de reubicación y rebalanceo. |
| 6. Desactivar elementos/estructuras | Dos modalidades (Alternativa B): desactivar/reactivar **nodo individual** o **subárbol en cascada** (`reactivateSubtree` deja todo el subárbol en `active = true`); conserva participación estructural AVL y restringe CRUD normal. | Dos modalidades (Alternativa B): desactivar/reactivar **nodo individual** o **subárbol en cascada** (`reactivate_subtree` deja todo el subárbol en `active = True`); estilo visual diferenciado en `tk.Canvas`, conserva balanceo AVL y restringe CRUD normal. |
| 7. Consultar información | Consulta de nodo (valor completo sin truncado, `id`, altura, FE, padre, hijos, nivel, estado) y estadísticas globales. | Clic sobre nodo o consulta por valor mostrando inspector detallado con valor completo, `id` + estadísticas. |
| 8. Recorridos siempre visibles | Franja inferior fija renderizada en cada refresco con Preorden, Inorden y Postorden. | Panel permanente inferior/lateral sincronizado con Preorden, Inorden y Postorden. |
| 9. Visualización de orden y balanceo | Conectores dinámicos `gotoxy`, formato visual legible independiente del valor real, resaltado de desequilibrio y rotación. | Interfaz `CustomTkinter` + `tk.Canvas` dinámico con nodos, etiquetas `h` y `FE`, colores por estado y animación de rotaciones. |
| 10. Variables de entrada y salida | Panel explícito de Variables del Modelo (E/S) accesible y visible en operación. | Panel/sección visible de Variables de Entrada y Salida del modelo AVL. |
| 11. Estructura AVL auténtica | Clases `AVLNode` y `AVLTree` con punteros, alturas, identidad estable `id` y rotaciones reales. | Clases `AVLNode` y `AVLTree` con referencias, alturas, identidad estable `id` y rotaciones reales. |
| 12. Persistencia de datos | Serialización estructural en `.txt` con `id`, `next_id`, precisión `double` completa, reconstrucción directa y validación de invariantes AVL antes de aceptar carga. | Serialización estructural en `.json` con `id`, `next_id`, precisión `float` completa, reconstrucción directa y validación de invariantes AVL antes de aceptar carga. |
| 13. Elegir cargar o iniciar vacío | Pantalla de bienvenida al ejecutar antes del menú principal. | Diálogo/pantalla inicial o selector al arrancar la ventana principal. |

### Requerimientos ambiguos resueltos por aprobación del usuario

Las ambigüedades identificadas en el análisis inicial quedaron **resueltas** mediante las siguientes directrices aprobadas:
1. **Desactivación (RF-06):** Aprobada **Alternativa B** con **dos modalidades** (nodo individual y subárbol en cascada), preservando participación estructural AVL y estados individuales durante rotaciones, y fijando que `reactivateSubtree` restablece a `active = true` todos los nodos del subárbol.
2. **Duplicados (RA-04):** Aprobado **rechazo estricto**, incluyendo valores que existan en nodos desactivados.
3. **Decimales (RA-04):** Aprobado `double` / `float` IEEE-754 exacto sin redondeos silenciosos ni límite de 4 decimales, separando formato visual de formato de almacenamiento.
4. **Librería GUI Python (RV-02):** Aprobado **`CustomTkinter` + `tk.Canvas`**, documentando su instalación reproducible mediante `requirements.txt` y `README.md`.
5. **Persistencia (RP-01 / RP-02):** Aprobada **serialización estructural** preservando topología exacta, identificadores `id`, `next_id`, precisión numérica completa y validación de propiedades AVL previa a la carga.

---

## 4.3. Decisiones de diseño y arquitectura

### 1. Estructura de datos AVL y atributos de nodo

Se adopta una **convención de altura basada en nodos** donde `height(nullptr) = 0` y una hoja tiene `height = 1`.
- **Factor de equilibrio:** $FE(N) = \text{height}(N.\text{left}) - \text{height}(N.\text{right})$.
  - Coincide exactamente con el pseudocódigo de referencia del proyecto (`nodeBf > 1` indica sobrecarga izquierda; `nodeBf < -1` indica sobrecarga derecha).
  - Un nodo está equilibrado si $FE \in \{-1, 0, 1\}$.

**Atributos de `AVLNode` (idénticos conceptualmente en C++ y Python):**
- `id` (`int`): Identificador único secuencial e inmutable asignado al crear el nodo. Es indispensable para que el motor de animación de Python y el visor paso a paso de C++ rastreen un mismo nodo antes y después de rotaciones o reemplazos sin confundirlo por su valor.
- `value` (`double` en C++, `float` en Python): Dato numérico almacenado en IEEE-754 `binary64` sin alteración ni redondeo silencioso.
- `left`, `right`, `parent`: Punteros (`AVLNode*`) en C++ y referencias (`Optional[AVLNode]`) en Python. Mantener `parent` permite implementar el rebalanceo ascendente equivalente al pseudocódigo de referencia, calcular profundidades y validar enlaces bidireccionales en pruebas.
- `height` (`int`): Altura del subárbol enraizado en el nodo (inicia en `1`).
- `balance_factor` (`int`): Almacenado y recalculado junto con `height` en `update_height()` para consulta inmediata y depuración directa.
- `active` (`bool`, por defecto `true`): Bandera de estado lógico individual de cada nodo para soportar desactivación/reactivación en sus dos modalidades (individual y en cascada).

**Conservación de identidad (`id`) y estado (`active`) en operaciones estructurales:**
- **Durante rotaciones (`LL`, `RR`, `LR`, `RL`):** Las rotaciones reasignan únicamente enlaces estructurales (`left`, `right`, `parent`, `root`) y recalculan `height` y `balance_factor`. Cada objeto/nodo conserva **intactos su `id`, `value` y `active`**. En consecuencia, en la animación cada nodo se desplaza visualmente de su posición anterior a su nueva posición manteniendo su identidad y estado lógico sin intercambios ficticios.
- **Durante eliminación de nodo `target` con dos hijos (sucesor inorden `succ`):** En lugar de copiar únicamente `target.value = succ.value` (lo cual haría que `target.id` cambiara de valor mágicamente mientras `succ.id` desaparece), se realiza un **reemplazo estructural o transferencia completa de identidad `(id, value, active)` del sucesor**:
  - `succ` (que es un nodo físico real ubicado en el mínimo del subárbol derecho) ocupa el lugar estructural de `target` mediante reasignación de punteros/referencias (`left`, `right`, `parent`, `root`) —o equivalentemente se transfiere la terna `(succ.id, succ.value, succ.active)` al emplazamiento superior marcando `target.id` como nodo eliminado y desconectando la celda inferior—.
  - **Ventaja algorítmica y visual:** En las instantáneas (`OperationStep`) y animaciones, `target.id` se resalta y desaparece como nodo eliminado, mientras `succ.id` **se traslada visualmente** desde abajo hasta la posición que ocupaba `target`, preservando exactamente su propio `value` y su propio `active`.
  - **Consistencia con desactivación:** Previo a la eliminación se verifica que ni `target`, ni ninguno de sus ancestros, ni su sucesor inorden `succ` estén bloqueados por desactivación (evitando mover un nodo inactivo para sustituir a otro o violar ramas protegidas).

**Identificación explícita de Variables de Entrada y Salida del Modelo (Requerimiento 2 de la guía):**

| Categoría | Variables de Entrada (Model Inputs) | Variables de Salida (Model Outputs) |
| :--- | :--- | :--- |
| **Datos del usuario** | `valor` (`double`/`float`), `nuevoValor` (modificación), `operacion` (Insertar, Eliminar, Buscar, Modificar, Desactivar Nodo, Desactivar Subárbol, Reactivar Nodo, Reactivar Subárbol, Consultar, Limpiar), `opcionInicio` (Vacío / Cargar archivo), `rutaArchivo`. | `exitoOperacion` (`bool`), `mensajeEstado`, `explicacionPaso`, `tipoRotacion` (`NONE`, `LL`, `RR`, `LR`, `RL`), `nodoDesequilibrado`. |
| **Estado estructural** | Estado previo del árbol (`root` antes de operar). | `root` actualizado, `totalNodos`, `nodosActivos`, `nodosInactivos`, `alturaArbol`, `estadoEquilibrioGlobal`, recorridos `preorden`, `inorden`, `postorden`, representación visual y archivo persistido (`.txt` / `.json`). |

### 2. Adaptación algorítmica del pseudocódigo de referencia de rebalanceo

El pseudocódigo de referencia suministrado presenta dos puntos críticos que no deben copiarse literalmente sin corrección:
1. En el pseudocódigo original solo se llama `updateHeight(node)` *antes* de rotar, pero **no** se actualizan las alturas de `node` ni del nuevo pivote *después* de la rotación, ni en las rotaciones dobles (`LR`, `RL`) sobre el hijo rotado intermedio.
2. En C++ y Python con enlaces `parent`, al rotar un subárbol cuya raíz era `node`, el padre original de `node` (o `this->root` si `node` era la raíz del árbol) debe pasar a apuntar al nuevo pivote `pivot`, y los punteros `parent` de `pivot`, `node` y el subárbol transferido (`T2`) deben reasignarse con precisión.

**Estrategia propuesta y equivalente en ambos lenguajes:**
- `rotateRight(y)` y `rotateLeft(x)` devuelven la nueva raíz del subárbol (`x` o `y`), actualizan `parent` de forma bidireccional, reconectan al abuelo (o actualizan `this->root`) y ejecutan `updateNodeMetrics(antiguaRaiz)` seguido de `updateNodeMetrics(nuevaRaiz)` (orden estrictamente ascendente), **sin tocar jamás `id`, `value` ni `active`**.
- `rebalanceFrom(node)` asciende iterativamente (o recursivamente) por `node->parent` hasta `NULL` (en C++98) / `None` (en Python): en cada ancestro actualiza altura y FE, detecta si $|FE| > 1$, registra una instantánea previa al giro identificando el nodo desequilibrado y el caso (`LL`, `RR`, `LR` o `RL`), ejecuta la(s) rotación(es), registra la instantánea posterior al giro y continúa ascendiendo.
- **Convención de eliminación de nodo con dos hijos:** Se estandariza el reemplazo estructural por el **sucesor inorden** (mínimo del subárbol derecho) en ambos lenguajes, conservando la identidad `(id, value, active)` del sucesor y garantizando árboles e identidades 100% equivalentes ante cualquier secuencia de eliminaciones.

### 3. Organización interna en archivo único y compatibilidad C++98

Aunque todo el código fuente de cada programa reside en un único archivo (`DLDD-MAFF-JDLA.cpp` y `DLDD-MAFF-JDLA.py`), se estructurará internamente en **5 capas bien delimitadas**:

1. **Capa de Tipos y Modelo de Trazas:** `RotationType`, `NodeHighlight`, `SnapshotNode`, `OperationStep`, `OperationReport`.
2. **Capa de Dominio AVL (`AVLNode`, `AVLTree`):** Toda la lógica pura del árbol, sin `cout`, `gotoxy`, `tkinter` ni acceso a archivos.
3. **Capa de Persistencia (`PersistenceManager` / `JsonPersistence`):** Serialización, parseo, validación y reconstrucción.
4. **Capa de Cálculo de Layout y Renderizado:** En C++, `ConsoleLayoutEngine` + `ConsoleRenderer` (usando `gotoxy`); en Python, `TreeLayoutEngine` + renderizador sobre `Canvas`.
5. **Capa de Control Paso a Paso e Interfaz (`ConsoleApp` / `AVLApp`):** Menús, validación de entradas, reproductor de pasos y manejo de eventos.

**Restricciones de estándar C++98 en `DLDD-MAFF-JDLA.cpp`:**
Para maximizar compatibilidad con compiladores antiguos y modernos (`g++ -std=c++98`), la implementación C++ evitará por completo características de C++11/14/17:
- Usar `NULL` en lugar de `nullptr`.
- Encapsular `enum` dentro de `struct`/`namespace` (ej. `struct RotationType { enum Value { NONE, LL, RR, LR, RL }; };`) en lugar de `enum class`.
- Usar iteradores explícitos y tipos concretos en lugar de `auto` o `for (x : v)`, y separar corchetes angulares de plantillas anidadas (`std::vector<std::vector<int> >`).
- Usar `std::strtod` (`<cstdlib>`), `std::ostringstream` (`<sstream>`) y comprobación de finitud estándar C++98 (`(val == val) && (val >= -DBL_MAX) && (val <= DBL_MAX)` mediante `<cfloat>`) en lugar de `std::stod`, `std::to_string` y `std::isfinite`.
- Usar `std::setprecision(17)` (`<iomanip>`) para preservación *round-trip* de `double` IEEE-754 en lugar de `std::numeric_limits<double>::max_digits10` (introducido en C++11).
- Evitar copia accidental de `AVLTree` declarando constructor de copia y `operator=` como `private` sin implementar (patrón clásico C++98 sin `= delete`).

**Reglas de Programación Estructurada Estricta (obligatorias en C++98 y Python):**
- **Prohibido en ambos lenguajes:** `break`, `continue`, `switch`, operadores ternarios (`? :` en C++ y expresiones `a if cond else b` en Python) y `return` dentro de funciones `void` (o funciones sin retorno en Python).
- **Control de flujo permitido:** exclusivamente `if`, `else if` / `elif`, `else` y banderas booleanas de terminación en ciclos (`while`, `for`).

Esta separación garantiza que los futuros **diagramas UML** tengan correspondencia directa:
- *Casos de Uso:* Operaciones de `ConsoleApp` / `AVLApp`.
- *Secuencia:* `UI -> AVLTree -> OperationStep/Snapshots -> Renderer`.
- *Estados:* Estados del nodo (`Activo` / `Inactivo`) y estados del reproductor (`Idle` -> `Playing` -> `Paused` -> `Step` -> `Completed`).

### 4. Estrategia de renderizado en C++ (Consola con `gotoxy`)

- **Preservación de `gotoxy(SHORT x, SHORT y)`:** Se mantiene intacta la firma e implementación original de [DLDD-MAFF-JDLA.cpp](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20C++/DLDD-MAFF-JDLA.cpp#L8-L11).
- **Detección dinámica de viewport:** Uso de `GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)` para obtener `ancho` y `alto` reales de la consola en cada redibujado (con mínimo operativo sugerido `100x30` y advertencia amigable si la ventana es más pequeña).
- **Distribución de pantalla por regiones:**
  - **Filas 0–1:** Encabezado compacto (Título PAA, archivo cargado, modo caracteres Unicode/ASCII).
  - **Filas 2–4:** Menú superior compacto en dos líneas horizontales con teclas rápidas (`[1] Insertar [2] Eliminar [3] Buscar [4] Modificar [5] Desact/React [6] Consultar [7] Archivo [8] Modo Pasos [9] Limpiar [0] Salir`).
  - **Filas 5–7:** Panel de operación actual, variables E/S del modelo, explicación paso a paso y mensajes del sistema.
  - **Filas 8 .. `(alto - 6)`:** Viewport central exclusivo para el árbol AVL.
  - **Últimas 5 filas:** Barra fija con estadísticas (`Nodos`, `Activos`, `Altura`, `Equilibrio`) + **Preorden**, **Inorden** y **Postorden** siempre visibles (con truncamiento inteligente + indicador `...` o desplazamiento si superan el ancho).
- **Algoritmo de posicionamiento dinámico del árbol en consola:**
  - Cada nodo genera una etiqueta compacta según ancho disponible: completa (`"12.5[0]"` o `"12.5*"` si inactivo) o compacta (`"12.5"`).
  - Se calcula el ancho mínimo de cada subárbol de abajo hacia arriba (`subtreeWidth = max(labelWidth, leftWidth + gap + rightWidth)`), garantizando cero colisiones entre hermanos y primos.
  - Los conectores horizontales (`─`) y verticales (`│`, `┌`, `┐`, `┴`) se dibujan alineados exactamente con la columna central de cada etiqueta padre e hijo.
  - **Manejo de consolas limitadas (árboles grandes):**
    1. *Nivel 1:* Compresión progresiva del `gap` entre subárboles (de `3` a `1` espacio) y cambio automático a etiqueta sin FE en el nodo (mostrando FE en panel).
    2. *Nivel 2:* Si aún excede el viewport horizontal/vertical, se activa **ventana deslizante (panning)** con cámara centrada en el nodo afectado (`offsetX`, `offsetY`) y navegación mediante flechas/WASD con indicadores de desbordamiento (`◄`, `►`, `▲`, `▼`).

### 5. Estrategia de renderizado, GUI en Python (`CustomTkinter` + `tk.Canvas`) y empaquetado de dependencias

| Criterio | Tkinter puro (`tkinter` + `ttk`) | CustomTkinter (`customtkinter` 6.0.0) *(APROBADO)* |
| :--- | :--- | :--- |
| Estética moderna y esquinas redondeadas | Limitada; `ttk` luce clásico/plano en Windows sin temas externos. | Nativa: botones redondeados, tarjetas, paletas oscuras/claras limpias. |
| Facilidad de implementación | Alta, pero requiere mucho estilo manual. | Muy alta; API idéntica en estructura a Tkinter. |
| `Canvas` y animaciones con `after()` | Nativo y muy veloz. | Usa `tk.Canvas` dentro de contenedores `CTkFrame`, conservando toda la potencia y rendimiento de `Canvas`. |
| Dependencias | Cero externas (incluido en Python). | Requiere paquete externo `customtkinter==6.0.0` (y sus dependencias `darkdetect==0.8.0`, `packaging==26.3`). |

- **Decisión aprobada:** Utilizar **`CustomTkinter` (`customtkinter==6.0.0`)** para el marco moderno de la interfaz (encabezado, barra superior de operaciones, tarjetas de estadísticas, controles de reproducción y panel de recorridos/explicación) combinado con un **`tk.Canvas`** central para el renderizado vectorial, zoom, arrastre y animaciones de alta fluidez.
- **Planificación de `requirements.txt` y `README.md`:** Aunque la lógica Python reside íntegramente en el archivo fuente único `DLDD-MAFF-JDLA.py`, el proyecto incluirá en la etapa correspondiente:
  1. **`requirements.txt`** fijando explícitamente las tres dependencias verificadas:
     ```text
     customtkinter==6.0.0
     darkdetect==0.8.0
     packaging==26.3
     ```
  2. **`README.md`** con un apartado dedicado de **Instalación** para Python indicando:
     - Versión de Python recomendada (`Python 3.x`, validado en `Python 3.15.0` con `Tkinter 9.0`).
     - Listado explícito de dependencias externas y sus versiones (`customtkinter==6.0.0`, `darkdetect==0.8.0`, `packaging==26.3`).
     - Instrucciones paso a paso para crear/activar entorno (opcional) e instalar desde el archivo de requerimientos:
       ```bash
       pip install -r requirements.txt
       python -c "import customtkinter; print(customtkinter.__version__)"
       ```
     - Instrucción de compilación C++98 (`g++ -std=c++98 -Wall -Wextra -pedantic DLDD-MAFF-JDLA.cpp -o DLDD-MAFF-JDLA.exe`).
- **Layout dinámico en `Canvas`:**
  - Se calculan coordenadas en "espacio mundo" mediante un algoritmo tipo **Reingold-Tilford simplificado / ancho de subárbol proporcional**, garantizando que ningún par de nodos ni aristas se superpongan sin importar altura o cantidad de dígitos/decimales.
  - Transformación mundo-pantalla: $x_p = x_m \cdot \text{zoom} + \text{pan}_x$, $y_p = y_m \cdot \text{zoom} + \text{pan}_y$.
  - Al insertar, eliminar o redimensionar/maximizar la ventana (`<Configure>`), el sistema puede auto-ajustar la vista (`fit_to_view()`) calculando la escala óptima para encajar todo el árbol dentro del `Canvas`, reduciendo proporcionalmente radio de nodo y tamaño de fuente cuando el árbol crece, o respetar el zoom manual del usuario hasta que pulse **"Centrar / Ajustar"**.

### 6. Estrategia de animaciones y ejecución paso a paso

Para cumplir el requisito crítico de generar trazas educativas desde el núcleo algorítmico sin alterar el árbol real durante la visualización intermedia:
- Desde las primeras etapas del dominio, cada operación mutadora (`insert`, `delete`, `modify`, `deactivate`, `reactivate`) o de consulta (`search`) ejecuta la lógica real sobre `AVLTree` y, simultáneamente, produce una lista ordenada `steps: List[OperationStep]`.
- Cada `OperationStep` contiene:
  - `step_index`, `action_title`, `explanation` (texto educativo claro), `rotation_type`, `highlighted_ids` con su rol (`VISIT`, `TARGET`, `UNBALANCED`, `PIVOT`, `MODIFIED`, `DELETED`, `INACTIVE`), y una **instantánea inmutable** (`SnapshotNode`) con `(id, value, height, bf, active, parent_id, left_id, right_id)` en ese instante exacto.
- **Consistencia de identidad en animaciones:** Como las rotaciones preservan intacto el `id` de cada nodo y la eliminación de 2 hijos traslada el `(id, value, active)` del sucesor inorden hacia el emplazamiento eliminado, la interpolación en `Canvas` por `node.id` mueve suavemente cada nodo real a su nueva posición sin parpadeos ni intercambios erróneos de valores o estados.
- **En C++ (C++98):** En modo "Paso a paso" (activo por defecto, alternable a modo "Directo"), el usuario avanza cada paso presionando `Enter`/`Espacio` (o pausa/salta al final), viendo la consola redibujarse con cada instantánea.
- **En Python:** Un controlador de reproducción basado en `root.after(delay_ms, ...)` (a implementar en Etapa 10 sobre el contrato de instantáneas ya validado en C++98 y portado en Etapa 8) recorre la lista de pasos con transiciones suaves, controles **Iniciar / Pausar / Reanudar / Siguiente paso / Control de velocidad**, y bloqueo estricto de botones CRUD (`is_animating = True`) hasta concluir o cancelar al estado final ya consolidado.

### 7. Persistencia — Serialización estructural con identidad (`id`, `next_id`) y validación AVL

Se descarta la estrategia de guardar un preorden plano y re-insertar mediante `insert()` AVL, dado que secuencias que incluyeron eliminaciones pueden tener una topología AVL auténtica distinta a la que produciría re-insertar esos mismos nodos en preorden. En su lugar, ambos programas implementan **serialización estructural explícita** preservando también la identidad `id` de cada nodo y `next_id`:

- **Formato C++ (`datos_avl.txt`) — Lista indexada de estructura con identidad:**
  ```text
  PAA_AVL_STRUCT_V1
  COUNT 5
  ROOT 0
  NEXT_ID 6
  0 1 50 1 1 2
  1 2 30 1 3 4
  2 3 70 1 -1 -1
  3 4 20 0 -1 -1
  4 5 40 1 -1 -1
  ```
  Donde cada registro representa: `indice id valor_exacto active left_idx right_idx` (`-1` indica hijo nulo), serializando `valor_exacto` con precisión IEEE-754 completa (`std::setprecision(17)` compatible con C++98) y conservando `NEXT_ID` para evitar colisiones de identificadores tras la carga.
- **Formato Python (`datos_avl.json`) — Estructura JSON equivalente:**
  ```json
  {
    "version": "1.0",
    "format": "structural_indexed",
    "root_index": 0,
    "next_id": 6,
    "nodes": [
      {"id": 1, "value": 50.0, "active": true, "left": 1, "right": 2},
      {"id": 2, "value": 30.0, "active": true, "left": 3, "right": 4},
      {"id": 3, "value": 70.0, "active": true, "left": null, "right": null},
      {"id": 4, "value": 20.0, "active": false, "left": null, "right": null},
      {"id": 5, "value": 40.0, "active": true, "left": null, "right": null}
    ]
  }
  ```
- **Algoritmo transaccional de carga y validación obligatoria:**
  1. Parsear cabecera/esquema y verificar que todos los índices (`root_index`, `left`, `right`) estén en rango `[0, COUNT-1]` o sean nulos (`-1` / `null`).
  2. Validar los identificadores: cada `id` debe ser entero positivo (`>= 1`) y único en todo el archivo, y `next_id` debe ser estrictamente mayor que el máximo `id` cargado (`next_id > max(id)`, o `>= 1` si el árbol está vacío), garantizando cero colisiones en futuras inserciones.
  3. Verificar que todos los valores sean numéricos finitos (`isFiniteDouble` en C++98 / `math.isfinite` en Python), normalizar `-0.0` a `0.0` y comprobar que no existan valores duplicados en todo el archivo.
  4. Verificar que la estructura sea un árbol conectado acíclico con un único padre por nodo (sin nodos huérfanos, compartidos ni ciclos) y reconstruir directamente los nodos `AVLNode` conservando su `id` original (sin reasignarlos), sus enlaces `left`, `right`, `parent`, su bandera `active` y restaurando `next_node_id = next_id` en el árbol temporal `tempTree`.
  5. Recalcular `height` y `balance_factor` en postorden sobre `tempTree`.
  6. Ejecutar **`verifyAVLInvariants()`** sobre `tempTree` para validar que cumple estrictamente el orden BST ($\text{izq} < \text{nodo} < \text{der}$) y el equilibrio AVL ($|FE| \le 1$ en cada nodo).
  7. **Aceptación o rechazo atómico:** Solo si todas las validaciones pasan, se intercambia `tempTree` con el árbol activo en memoria; si falla cualquier regla (sintaxis, ciclos, `id` repetido/inválido, `next_id` inválido, valores duplicados, orden BST o desequilibrio AVL), se rechaza la carga con mensaje explícito y el árbol actual permanece intacto.
- En el arranque de ambos programas se pregunta si se desea **cargar archivo existente** o **iniciar con árbol vacío**.

### 8. Tratamiento de duplicados y decimales

- **Duplicados — Política aprobada: Rechazo estricto (incluyendo inactivos).**
  - *Regla uniforme:* Todo valor repetido se rechaza tanto si el nodo existente está **activo** como si se encuentra **desactivado (`active == false`)**, ya sea en inserción, modificación (`modify`) o carga desde archivo. Si existiera en un nodo desactivado, el mensaje informa expresamente que el valor ya existe en estado inactivo (evitando ambigüedad en el orden BST y en futuras reactivaciones).
- **Decimales (`double` en C++ / `float` en Python) — Política aprobada de precisión sin redondeos:**
  - **Validación:** Rechazar valores no numéricos, `NaN`, `+inf` y `-inf` (`isFiniteDouble` usando `<cfloat>` en C++98 / `math.isfinite` en Python). Normalizar `-0.0` a `0.0`.
  - **Comparación exacta:** Las comparaciones `<`, `>`, `==` se ejecutan directamente sobre IEEE-754 de 64 bits (`double` en C++ y `float` en Python), sin tolerancias epsilon ni redondeos silenciosos ni límite arbitrario de 4 decimales.
  - **Separación estricta entre almacenamiento y visualización:**
    - *Almacenamiento y modelo (`value` / persistencia):* Se conserva el valor exacto sin truncar (`std::setprecision(17)` en `.txt` C++98 y representación `float` de ida y vuelta exacta en `.json` Python).
    - *Formato visual (`formatForDisplay`):* Presenta el número de forma limpia (eliminando ceros decimales sobrantes cuando aplique, ej. `15.0` -> `"15"`). En nodos gráficos o celdas de consola con espacio acotado, si la representación textual supera el ancho máximo de la etiqueta del nodo, se abrevia visualmente con elipsis (`…`) **únicamente en la etiqueta dibujada**, manteniendo el valor íntegro en el modelo, en la consulta detallada del nodo y en los archivos de persistencia.

---

### 9. Decisiones arquitectónicas aprobadas — Modelo de Desactivación

> [!NOTE]
> **Decisión Aprobada — Alternativa B (Desactivación lógica en dos modalidades con invariantes AVL preservados):**
> Se adopta la **Alternativa B** con soporte explícito para **dos modalidades**, manteniendo la participación estructural de todos los nodos en el AVL y garantizando la conservación individual de estados durante cualquier rotación.

| Aspecto | Especificación definitiva aprobada |
| :--- | :--- |
| **Modalidad 1: Nodo individual** | `deactivateNode(valor)` desactiva **exclusivamente** el nodo seleccionado (`active = false`).<br>`reactivateNode(valor)` reactiva **exclusivamente** el nodo seleccionado (`active = true`), **incluso si alguno de sus ancestros permanece inactivo** (su estado individual pasa a `active = true`, aunque su disponibilidad operativa siga bloqueada mientras algún ancestro esté inactivo), sin alterar el estado `active` de sus hijos ni ancestros. |
| **Modalidad 2: Subárbol en cascada** | `deactivateSubtree(valor)` desactiva el nodo seleccionado y todos sus descendientes.<br>`reactivateSubtree(valor)` **puede ejecutarse aunque el nodo seleccionado esté inactivo (o tenga ancestros inactivos)** y establece `active = true` en el nodo seleccionado y en todos sus descendientes, **independientemente de si alguno ya había sido desactivado de forma individual antes de la operación en cascada**. *(Si algún ancestro superior continúa inactivo, el subárbol tendrá `active = true` en todos sus nodos pero seguirá operativamente bloqueado hasta reactivar dicho ancestro.)* |
| **Participación estructural AVL** | Todo nodo inactivo conserva su posición en el orden BST y continúa participando en el cálculo de `height`, `balance_factor` y en cualquier rotación `LL`/`RR`/`LR`/`RL` provocada por operaciones sobre ramas activas. De este modo, las propiedades AVL del árbol completo nunca se degradan ni se rompen. |
| **Preservación de estados durante rotaciones** | `active` es un atributo propio e inmutable frente a rotaciones: `rotateLeft` y `rotateRight` solo reasignan enlaces (`left`, `right`, `parent`, `root`) y recalculan `height`/`bf`. Si un subárbol tiene nodos mixtos (ej. padre inactivo e hijo activo o viceversa) y rota por efecto de un ancestro, cada nodo conserva su propio `active` al cambiar de nivel o padre. |
| **Restricciones operativas (CRUD)** | - **Consulta (`queryNode`), recorridos y reactivación (`reactivateNode` / `reactivateSubtree`):** **Nunca** quedan impedidos por el bloqueo por ancestro ni por el estado inactivo del propio nodo; consultar muestra el estado (`Activo` / `Inactivo` y si existe bloqueo por ancestro), y reactivar permite recuperar el estado `active = true` en cualquier orden.<br>- **Disponibilidad operativa y bloqueo de rama:** Un nodo se considera *operativamente bloqueado* (no disponible para inserción bajo él, modificación ni eliminación) si `node.active == false` **o** si algún ancestro en su ruta desde la raíz tiene `active == false`.<br>- **Inserción:** Se rechaza si el punto de inserción desciende bajo un ancestro inactivo (protege la estructura de la rama desactivada).<br>- **Modificación:** Se rechaza si el nodo objetivo está operativamente bloqueado (inactivo o bajo ancestro inactivo).<br>- **Eliminación:** Se rechaza si el nodo objetivo está operativamente bloqueado **o** si al tener 2 hijos su sucesor inorden está operativamente bloqueado (evitando inconsistencias de identidad y estado). |
| **Representación visual** | C++: etiqueta diferenciada (`[X]` o color atenuado en consola). Python: estilo visual atenuado (borde punteado/color gris) tanto para nodos inactivos directos como con indicador de rama bloqueada. |

---

## 4.4. Plan de implementación por etapas

> [!NOTE]
> **Estrategia de secuenciación aprobada:** Se desarrollará **primero en su totalidad** el programa de consola en **C++98** (`DLDD-MAFF-JDLA.cpp`, Etapas 1 a 7), validando completamente el contrato algorítmico, las trazas paso a paso y la persistencia estructural. Posteriormente, se desarrollará el programa gráfico en **Python** (`DLDD-MAFF-JDLA.py`, junto con `requirements.txt` y `README.md`, Etapas 8 a 10), cerrando con la validación cruzada de equivalencia e integración (Etapa 11).

> [!IMPORTANT]
> **Paso final obligatorio de control entre etapas (Compuerta de Programación Estructurada — RC-04):**
> Al finalizar la implementación de **cada etapa** (en C++98 y en Python) y antes de avanzar a la siguiente, se ejecutará obligatoriamente una verificación sobre el código fuente para confirmar que **no se utilizó ninguna sentencia prohibida**: `break`, `continue`, `switch`, operadores ternarios (`? :` en C++ / `a if cond else b` en Python) ni `return` dentro de funciones `void` (o funciones sin retorno en Python). En caso de detectarse alguna, deberá corregirse la lógica usando exclusivamente `if`, `else if` / `elif`, `else` y banderas booleanas, y re-ejecutar compilación y pruebas antes de dar por cerrada la etapa.

### Bloque I — Desarrollo completo del aplicativo en C++ (Estándar C++98)

#### ETAPA 1 — Preparación del entorno C++98, contrato algorítmico y utilidades base

**Objetivo:** Establecer el contrato algorítmico de referencia, las enumeraciones/estructuras de instantáneas educativas, la validación numérica exacta y el esqueleto modular en [DLDD-MAFF-JDLA.cpp](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20C++/DLDD-MAFF-JDLA.cpp) bajo el estándar estricto **C++98**.

**Justificación:** Garantizar desde el inicio la compatibilidad C++98 (`-std=c++98`) y dejar fijado el contrato de datos, precisión IEEE-754 y trazas inmutables antes de codificar el árbol AVL en C++ y, más adelante, replicarlo en Python.

**Alcance:**
- Inclusión segura de Windows: definir `#define NOMINMAX` **antes** de `#include <windows.h>` para evitar conflictos entre las macros `min`/`max` de Windows y `std::min`/`std::max` de `<algorithm>`, conservando intactos la plantilla original, `gotoxy(SHORT, SHORT)`, `<conio.h>` y demás elementos necesarios de Windows.
- Configuración de consola UTF-8 en C++98.
- Definición de enumeraciones encapsuladas en `struct` (estilo C++98, sin `enum class`) y estructuras para trazas paso a paso (`RotationType`, `NodeStateHighlight`, `SnapshotNode`, `OperationStep`, `TreeStats`, `OperationReport`).
- Utilidades de validación numérica exacta (`double` IEEE-754 sin redondeos silenciosos) y separación explícita entre **formato visual** (`formatForDisplay`) y **formato de almacenamiento** (`formatForStorage`).
- Organización interna en 5 capas dentro del archivo único C++98.

**Desarrollo en C++:**
- Clases/Structs involucradas: `RotationType`, `NodeStateHighlight`, `SnapshotNode`, `OperationStep`, `TreeStats`, `OperationReport`.
- Funciones necesarias: `gotoxy(SHORT, SHORT)` (conservada), `initConsoleEnvironment()`, `isFiniteDouble(double)`, `parseNumericInput(const std::string&, double&)`, `formatForDisplay(double, std::size_t maxWidth)`, `formatForStorage(double)`.
- Responsabilidades: Proteger `<algorithm>` definiendo `NOMINMAX` antes de `<windows.h>`, inicialización limpia de consola Windows, validación estricta de entrada numérica usando `<cstdlib>` (`std::strtod`) y `<cfloat>` (`DBL_MAX` para finitud), normalización `-0.0` a `0.0`, formateo `std::setprecision(17)` para almacenamiento y definición del contrato de trazas.
- Algoritmos: Conversión y validación con `std::strtod` verificando consumo completo de cadena (ignorando espacios laterales) y finitud `(v == v && v >= -DBL_MAX && v <= DBL_MAX)`, sin limitar decimales ni redondear en silencio.
- Consideraciones particulares: Cumplir estrictamente **C++98** (`NULL` en vez de `nullptr`, sin `auto`, sin `std::to_string`, sin `std::stod`, sin lambdas, espacios en `> >`), mantener `NOMINMAX` antes de `<windows.h>` y compilar limpio con `g++ -std=c++98 -Wall -Wextra -pedantic`.

**Desarrollo en Python:**
- Clases involucradas: *No se implementa código Python en esta etapa; este bloque define el contrato de referencia que Python replicará en la Etapa 8.*
- Funciones necesarias: N/A (especificación de contrato documentada para portar en Etapa 8).
- Responsabilidades: Mantener alineación nominal de tipos (`RotationType`, `SnapshotNode`, `OperationStep`, `OperationReport`).
- Algoritmos: N/A.
- Consideraciones particulares: Verificar que las decisiones C++98 de validación/formato sean exactamente replicables en Python 3.

**Dependencias:** Ninguna (etapa inicial tras la aprobación del plan).

**Resultado esperado:** `DLDD-MAFF-JDLA.cpp` compilando limpio bajo `-std=c++98 -Wall -Wextra -pedantic` (usando `NOMINMAX` y conservando `gotoxy`) con tipos base, contrato de instantáneas y utilidades numéricas verificadas.

**Criterios de aceptación:**
- Compila con `g++ -std=c++98 -Wall -Wextra -pedantic` con 0 errores y 0 advertencias incluso usando `std::min`/`std::max` junto a `<windows.h>` gracias a `NOMINMAX`; conserva `gotoxy` y los elementos de la plantilla original.
- Acepta decimales de alta precisión (ej. `0.123456789012345`) sin redondeos silenciosos y separa `formatForDisplay` de `formatForStorage`.

**Pruebas de validación:** Casos unitarios rápidos de parseo y formato en C++98 (`"42"`, `"-3.500"`, `"0.123456789012345"`, `"-0"`, `"NaN"`, `"inf"`, `"12abc"`, `""`) y verificación de compilación usando `std::min`/`std::max` con `<windows.h>`.

**Riesgos y consideraciones:** Uso accidental de extensiones C++11 del compilador moderno `g++ 16.2.0` o colisión con macros `min`/`max` de Win32; prevenir definiendo `#define NOMINMAX` antes de `#include <windows.h>` y compilando siempre con `-std=c++98 -pedantic`.

**Estado:** Pendiente de implementación.

---

#### ETAPA 2 — Estructura de datos AVL base en C++98, invariantes, búsqueda y recorridos

**Objetivo:** Implementar en C++98 la estructura `AVLNode` y `AVLTree` con creación vacía, limpieza segura de memoria, cálculo de alturas y factores de equilibrio, búsqueda con traza y los tres recorridos obligatorios.

**Justificación:** Antes de introducir rotaciones, debe garantizarse que los punteros padre-hijo, la gestión manual de memoria en C++98 (`new`/`delete`), el cálculo de altura/FE, la búsqueda y los recorridos funcionen con absoluta exactitud.

**Alcance:**
- Creación y limpieza completa de `AVLTree` (`~AVLTree()`, `clear()`).
- Cálculo de `height`, `balanceFactor` y estadísticas globales (`TreeStats`).
- Búsqueda con registro de ruta visitada (`OperationStep`).
- Recorridos **Preorden**, **Inorden** y **Postorden** devolviendo secuencias estructuradas (valor, estado activo).
- Captura de instantáneas inmutables (`captureSnapshot`).

**Desarrollo en C++:**
- Clases involucradas: `AVLNode`, `AVLTree`.
- Funciones necesarias: Constructor, destructor `~AVLTree()`, `clear()`, `destroySubtree(AVLNode*)`, `getHeight(const AVLNode*) const`, `updateNodeMetrics(AVLNode*)`, `search(double) const`, `getPreorder() const`, `getInorder() const`, `getPostorder() const`, `getStats() const`, `captureSnapshot(...) const`.
- Responsabilidades: Gestión segura de memoria con punteros crudos (`NULL`, `new`/`delete` encapsulados en `AVLTree`), cálculo de invariantes y generación de recorridos e instantáneas.
- Algoritmos: Búsqueda binaria iterativa ($O(h)$) registrando nodos visitados; recorridos recursivos ($O(n)$).
- Consideraciones particulares: Deshabilitar copia declarando `AVLTree(const AVLTree&);` y `AVLTree& operator=(const AVLTree&);` en sección `private` (patrón idiomático C++98 sin `= delete`).

**Desarrollo en Python:**
- Clases involucradas: *Se implementará en Etapa 8 tomando este comportamiento como referencia.*
- Funciones necesarias: N/A.
- Responsabilidades: N/A.
- Algoritmos: N/A.
- Consideraciones particulares: N/A.

**Dependencias:** Etapa 1 completada.

**Resultado esperado:** Núcleo base `AVLTree` en C++98 capaz de gestionar memoria sin fugas, buscar y emitir recorridos, estadísticas e instantáneas.

**Criterios de aceptación:**
- Compilación limpia bajo `-std=c++98 -pedantic`.
- Cero fugas de memoria al destruir o limpiar árboles construidos en prueba.
- La búsqueda registra cada nodo visitado hasta encontrar el objetivo o llegar a `NULL`.

**Pruebas de validación:** Búsqueda en árbol vacío, árbol de 1 nodo, búsqueda exitosa en raíz/hoja, búsqueda fallida y verificación de los 3 recorridos.

**Riesgos y consideraciones:** Copias accidentales del objeto `AVLTree` causando *double-free*; mitigado con constructor de copia y asignación privados en C++98.

**Estado:** Pendiente de implementación.

---

#### ETAPA 3 — Rotaciones (LL, RR, LR, RL), inserción AVL con rebalanceo y trazas en C++98

**Objetivo:** Implementar en C++98 la inserción auténtica en el árbol AVL con detección de desequilibrios, ejecución de las 4 rotaciones simples y dobles, propagación de rebalanceo hacia la raíz, conservación estricta de identidad (`id`) y estado (`active`), y emisión de pasos educativos.

**Justificación:** Construir las instantáneas inmutables dentro de las operaciones reales de inserción y balanceo en C++98 valida de raíz la lógica AVL antes de pasar a eliminación, persistencia y UI.

**Alcance:**
- Inserción con rechazo estricto de duplicados (activos e inactivos) y validación de rama no bloqueada por ancestro desactivado.
- Adaptación rigurosa del algoritmo `rebalance()` (actualizando alturas post-rotación y enlaces `parent`/`root`).
- Implementación de `rotateLeft` y `rotateRight`, y combinaciones `LR` y `RL`, preservando intactos `id`, `value` y `active` de cada nodo.
- Generación de trazas paso a paso con instantáneas inmutables.

**Desarrollo en C++:**
- Clases involucradas: `AVLTree` (inserción, rotaciones y verificador), `OperationReport`.
- Funciones necesarias: `insert(double value)`, `rotateLeft(AVLNode* x)`, `rotateRight(AVLNode* y)`, `rebalanceUpward(AVLNode* start, OperationReport& report)`, `verifyAVLInvariants() const`.
- Responsabilidades: Mantener orden BST, recalcular métricas de ambos nodos implicados tras rotar, actualizar `root` si cambia la raíz del árbol, preservar `id` y `active` individuales tras girar y registrar instantáneas inmutables antes/después de cada giro.
- Algoritmos: Inserción BST iterativa + ascenso por `parent` aplicando casos $FE > 1$ (`LL` si $FE(\text{izq}) \ge 0$, `LR` si $FE(\text{izq}) < 0$) y $FE < -1$ (`RR` si $FE(\text{der}) \le 0$, `RL` si $FE(\text{der}) > 0$).
- Consideraciones particulares: En `LR`/`RL`, registrar pasos intermedios diferenciados (primera rotación sobre el hijo, segunda rotación sobre el abuelo) en C++98 puro.

**Desarrollo en Python:**
- Clases involucradas: *Se implementará en Etapa 8 replicando exactamente estas reglas.*
- Funciones necesarias: N/A.
- Responsabilidades: N/A.
- Algoritmos: N/A.
- Consideraciones particulares: N/A.

**Dependencias:** Etapa 2 completada.

**Resultado esperado:** Inserción AVL 100% funcional en C++98 con verificador automático `verifyAVLInvariants()` y trazas paso a paso.

**Criterios de aceptación:**
- Todas las inserciones LL, RR, LR y RL restauran $|FE| \le 1$ y conservan intacto el `id` y `active` de cada nodo rotado.
- `verifyAVLInvariants()` retorna `true` después de cada inserción (orden BST estricto, alturas correctas, punteros `parent` consistentes, $|FE| \le 1$).
- Valores duplicados (activos o inactivos) son rechazados sin modificar el árbol.

**Pruebas de validación:** Secuencias `[30, 20, 10]` (LL), `[10, 20, 30]` (RR), `[30, 10, 20]` (LR), `[10, 30, 20]` (RL), inserción `1..15`, negativos, decimales largos (`0.123456789`), duplicado activo/inactivo y rotación con nodos inactivos.

**Riesgos y consideraciones:** Olvidar actualizar `parent` del subárbol interno `T2` o invertir el orden de `updateNodeMetrics`; prevenir ejecutando `verifyAVLInvariants()` tras cada prueba.

**Estado:** Pendiente de implementación.

---

#### ETAPA 4 — Eliminación AVL con rebalanceo e identidad del sucesor en C++98

**Objetivo:** Implementar en C++98 la eliminación auténtica de nodos en el árbol AVL cubriendo todos los casos estructurales, propagando el rebalanceo hasta la raíz, conservando la identidad `(id, value, active)` del sucesor inorden y emitiendo trazas paso a paso.

**Justificación:** La eliminación puede disparar múltiples rotaciones en cadena y exige manejar cuidadosamente punteros `delete` y reemplazos de 2 hijos para no romper invariantes ni identidades.

**Alcance:**
- Eliminación de hoja, nodo con 1 hijo, nodo con 2 hijos (reemplazo estructural por sucesor inorden conservando `(id, value, active)` del sucesor) y raíz.
- Rebalanceo ascendente completo desde el padre del nodo físicamente removido.
- Validación previa de bloqueo por desactivación tanto en el nodo/ancestros como en el sucesor inorden.

**Desarrollo en C++:**
- Clases involucradas: `AVLTree`, `OperationReport`.
- Funciones necesarias: `remove(double value)`, `findMin(AVLNode* subtree) const`, `replaceNodeWithSuccessor(AVLNode* target, AVLNode* succ, AVLNode*& rebalanceStart)`.
- Responsabilidades: Localizar el nodo, verificar estado activo y no bloqueo del sucesor, ejecutar sustitución estructural segura sin fugas (`delete`) conservando la identidad `(id, value, active)` del sucesor, iniciar `rebalanceUpward` desde `rebalanceStart` y emitir instantáneas inmutables.
- Algoritmos: En caso de 2 hijos, reenlazar físicamente el nodo `succ` en la posición de `target`, determinando `rebalanceStart` tanto cuando `succ == target->right` como cuando `succ` está en niveles inferiores.
- Consideraciones particulares: Nunca mezclar `target->id` con `succ->value`; asegurar `delete target` después de actualizar todos los enlaces y capturar el paso de transición.

**Desarrollo en Python:**
- Clases involucradas: *Se implementará en Etapa 8 con semántica idéntica.*
- Funciones necesarias: N/A.
- Responsabilidades: N/A.
- Algoritmos: N/A.
- Consideraciones particulares: N/A.

**Dependencias:** Etapa 3 completada.

**Resultado esperado:** Eliminación AVL completa en C++98 con rebalanceo múltiple verificable y trazas paso a paso.

**Criterios de aceptación:**
- Al eliminar un nodo con 2 hijos, la posición sustituida conserva exactamente el `id`, `value` y `active` del sucesor inorden.
- `verifyAVLInvariants()` pasa tras cada eliminación, incluyendo casos con rotaciones múltiples en cadena.
- Intentar eliminar un valor inexistente o bloqueado retorna error sin alterar el árbol.

**Pruebas de validación:** Árbol Fibonacci de altura 4 con borrado en cadena, borrar único nodo, borrar raíz con 2 hijos verificando `id` resultante, e intentar eliminar nodo con sucesor inactivo.

**Riesgos y consideraciones:** Puntero colgante si se inicia `rebalanceUpward` sobre un nodo ya liberado; prevenir guardando `rebalanceStart` antes de `delete`.

**Estado:** Pendiente de implementación.

---

#### ETAPA 5 — Modificación, consulta detallada y desactivación/reactivación (2 modalidades) en C++98

**Objetivo:** Completar el conjunto CRUD del modelo AVL en C++98 añadiendo modificación de valores, consulta detallada y desactivación/reactivación lógica en sus **dos modalidades** (nodo individual y subárbol en cascada).

**Justificación:** Completa toda la lógica funcional del dominio en C++98 antes de construir su capa de persistencia y consola.

**Alcance:**
- **Consulta detallada (`queryNode`):** Valor completo sin truncar, estado (`Activo`/`Inactivo` y bloqueo por ancestro), `id`, altura, FE, profundidad, padre e hijos.
- **Modificación (`modify`):** Validación previa de existencia, no bloqueo y unicidad (contra activos e inactivos), seguida de transición atómica con traza unificada.
- **Desactivación / Reactivación en dos modalidades (Alternativa B):**
  - `deactivateNode(value)`: desactiva **exclusivamente** el nodo seleccionado.
  - `deactivateSubtree(value)`: desactiva el nodo seleccionado y todos sus descendientes.
  - `reactivateNode(value)`: reactiva **exclusivamente** el nodo seleccionado (`active = true`), **sin quedar impedida aunque alguno de sus ancestros esté inactivo** (si existe un ancestro inactivo, el nodo queda con `active = true` individual pero su disponibilidad operativa sigue bloqueada hasta reactivar el ancestro).
  - `reactivateSubtree(value)`: puede ejecutarse **aunque el nodo seleccionado (o algún ancestro) esté inactivo**, estableciendo `active = true` en el nodo seleccionado y todos sus descendientes, **independientemente de si alguno ya estaba desactivado individualmente antes de la operación en cascada**.
  - En todas las modalidades, los nodos conservan su participación estructural AVL, mantienen sus estados `active` individuales intactos durante rotaciones y la disponibilidad operativa (inserción bajo la rama, modificación y eliminación) sigue dependiendo del estado del nodo y de sus ancestros.

**Desarrollo en C++:**
- Clases involucradas: `AVLTree`, `NodeQueryResult`.
- Funciones necesarias: `queryNode(double value) const`, `modify(double oldVal, double newVal)`, `deactivateNode(double value)`, `deactivateSubtree(double value)`, `reactivateNode(double value)`, `reactivateSubtree(double value)`, `isNodeBlocked(const AVLNode* node) const`.
- Responsabilidades: Validar precondiciones de bloqueo mediante `isNodeBlocked` **únicamente** en inserción bajo ancestro, modificación y eliminación (nunca impedir `reactivateNode`, `reactivateSubtree` ni `queryNode`), propagar `active = false` / `active = true` en cascada en modalidad subárbol sin omitir nodos previamente desactivados de forma individual, y emitir instantáneas educativas.
- Algoritmos: Ascenso por `parent` en `isNodeBlocked` ($O(h)$); recorrido preorden del subárbol para cascada ($O(k)$).
- Consideraciones particulares: Rechazar modificación si el nuevo valor ya existe incluso en un nodo desactivado.

**Desarrollo en Python:**
- Clases involucradas: *Se implementará en Etapa 8 con semántica idéntica.*
- Funciones necesarias: N/A.
- Responsabilidades: N/A.
- Algoritmos: N/A.
- Consideraciones particulares: N/A.

**Dependencias:** Etapa 4 completada.

**Resultado esperado:** Modelo AVL 100% completo en C++98 con todas las operaciones CRUD, ambas modalidades de desactivación/reactivación, recorridos, estadísticas y trazas.

**Criterios de aceptación:**
- Modificar nunca produce duplicados (ni contra inactivos) ni rompe el AVL.
- `deactivateNode` solo marca el nodo objetivo; `deactivateSubtree` marca nodo y descendientes; `reactivateNode` solo reactiva al objetivo incluso bajo un ancestro inactivo (conservando `active = true` en el nodo pero manteniendo el bloqueo operativo mientras el ancestro siga inactivo); `reactivateSubtree` puede ejecutarse sobre un nodo inactivo y deja **todo** el subárbol en `active = true` aunque algún descendiente hubiera sido desactivado individualmente antes.
- La disponibilidad operativa (`modify`, `remove`, inserción bajo rama) sigue dependiendo de que tanto el nodo como todos sus ancestros estén con `active = true`.
- Las rotaciones mantienen intactos los `active` e `id` individuales.
- `queryNode` entrega el valor completo sin truncamiento visual.

**Pruebas de validación:** Modificar hoja a raíz; modificar hacia valor en nodo inactivo; desactivación individual vs. cascada; escenario explícito de desactivar individualmente un hijo (`deactivateNode`) -> desactivar el padre en cascada (`deactivateSubtree`) -> reactivar el padre en cascada (`reactivateSubtree`) verificando que todo el subárbol queda `active = true`; reactivar un hijo bajo padre inactivo (`reactivateNode`) verificando `active = true` en el hijo mientras sigue bloqueado operativamente hasta reactivar al padre; rotación sobre subárbol mixto activo/inactivo.

**Riesgos y consideraciones:** Estado inconsistente si falla inserción tras eliminar valor viejo en `modify`; prevenir validando existencia, bloqueo y unicidad antes de mutar.

**Estado:** Pendiente de implementación.

---

#### ETAPA 6 — Persistencia estructural en archivo `.txt` y flujo de inicio en C++98

**Objetivo:** Implementar en C++98 la carga, validación, guardado y recuperación del árbol AVL mediante **serialización estructural** en `.txt`, preservando topología exacta, identidad `id` de cada nodo, `next_id`, precisión IEEE-754 completa y estados `active`.

**Justificación:** Garantiza que cualquier topología AVL válida pueda guardarse y restaurarse exactamente con sus identificadores originales, sin alteraciones por re-inserción ni colisiones de `id` en inserciones posteriores.

**Alcance:**
- Flujo de inicio: elegir entre cargar archivo `.txt` o iniciar árbol vacío.
- Serialización estructural indexada (`PAA_AVL_STRUCT_V1`, `COUNT`, `ROOT`, `NEXT_ID`, registros `idx id valor_exacto active left_idx right_idx`) con `std::setprecision(17)`.
- Reconstrucción directa en `tempTree` conservando los `id` originales (sin reasignarlos) y restaurando `next_node_id = next_id`.
- Validación de grafo acíclico conexo, unicidad de valores e `id`, validez `next_id > max(id)` y verificación obligatoria con `verifyAVLInvariants()` antes de aceptar la carga.

**Desarrollo en C++:**
- Clases involucradas: `PersistenceManager`.
- Funciones necesarias: `saveToFile(const AVLTree& tree, const std::string& path, std::string& err)`, `loadFromFile(AVLTree& targetTree, const std::string& path, std::string& err)`.
- Responsabilidades: Leer/escribir mediante `<fstream>` y `<sstream>` en C++98, validar rangos de índices, unicidad de `id` (`>= 1`) y `next_id > max(id)`, detectar ciclos/nodos huérfanos/duplicados de valor, recalcular métricas y confirmar con `verifyAVLInvariants()` antes de transferir la propiedad a `targetTree` (`swap` de raíz, contador y `next_node_id`).
- Algoritmos: Asignación de índices en preorden al guardar; reconstrucción $O(n)$ + validación de invariantes $O(n)$ al cargar.
- Consideraciones particulares: Evitar `std::stod`/`max_digits10`; usar `std::strtod` y `std::setprecision(17)` compatibles con C++98.

**Desarrollo en Python:**
- Clases involucradas: *La versión equivalente `.json` se implementará en la Etapa 8.*
- Funciones necesarias: N/A.
- Responsabilidades: N/A.
- Algoritmos: N/A.
- Consideraciones particulares: N/A.

**Dependencias:** Etapa 5 completada.

**Resultado esperado:** Módulo `PersistenceManager` en C++98 transaccional, validado y capaz de guardar/recuperar topologías e identidades exactas sin riesgo de colisión de `id`.

**Criterios de aceptación:**
- Guardar y recargar un árbol post-eliminación con decimales largos y nodos inactivos reproduce exactamente la misma topología, los mismos `id` originales (sin reasignación), `next_id`, valores bit a bit, alturas, FE y estados `active`.
- Insertar nuevos nodos después de cargar asigna `id >= next_id` sin colisionar con ningún `id` existente.
- Archivos con ciclos, `id` repetidos/inválidos, `next_id <= max(id)`, valores duplicados, violación BST o $|FE| > 1$ son rechazados sin dañar el árbol en memoria.

**Pruebas de validación:** Guardar árbol mixto tras inserciones y eliminaciones (con huecos en la secuencia de `id`, decimales como `3.141592653589793`, negativos e inactivos) -> limpiar -> recargar -> verificar `id` originales + `next_id` -> insertar nuevo nodo y comprobar no colisión; probar archivo inexistente, ciclo, `id` duplicado, `next_id` inválido, $|FE|=2$, violación BST y valor duplicado.

**Riesgos y consideraciones:** Fugas de memoria si ocurre un error a mitad de la carga o colisiones de `id` tras recargar; prevenir liberando `tempTree` vía `~AVLTree()` y validando `id >= 1`, unicidad de `id` y `next_id > max(id)`.

**Estado:** Pendiente de implementación.

---

#### ETAPA 7 — Interfaz de consola en C++98 (`gotoxy`), layout dinámico y visualización paso a paso

**Objetivo:** Culminar la aplicación de consola completa en [DLDD-MAFF-JDLA.cpp](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20C++/DLDD-MAFF-JDLA.cpp) bajo C++98 aprovechando `gotoxy()`, con distribución en zonas, renderizado dinámico del árbol, manejo de desbordamiento, recorridos siempre visibles y modo paso a paso interactivo.

**Justificación:** Completa íntegramente el primer programa entregable (C++98) antes de iniciar el desarrollo en Python.

**Alcance:**
- Pantalla inicial (cargar `.txt` o iniciar vacío).
- Interfaz organizada por coordenadas con `gotoxy()`: encabezado, menú superior compacto (incluyendo ambas modalidades de desactivación), panel de operación/variables E/S, lienzo central de árbol, franja inferior fija con estadísticas y Preorden/Inorden/Postorden siempre visibles.
- Motor de layout en caracteres (`ConsoleLayoutEngine`) con ajuste dinámico de anchos, formato visual separado del valor real y conectores alineados al centro (`┌─┴─┐` o fallback ASCII `+---+`).
- Manejo de consolas limitadas: compresión de espacios + cámara con desplazamiento (`offsetX`, `offsetY`).
- Reproductor paso a paso en consola (avanzar paso a paso con tecla, saltar al final, alternar modo directo/paso a paso).

**Desarrollo en C++:**
- Clases involucradas: `ConsoleLayoutEngine`, `ConsoleRenderer`, `ConsoleApp`.
- Funciones necesarias: `gotoxy(SHORT, SHORT)` (preservada), `getConsoleSize(SHORT& cols, SHORT& rows)`, `setColor(WORD attr)`, `drawBox(...)`, `computeConsoleTreeLayout(...)`, `renderTreeViewport(...)`, `renderFooterTraversals(...)`, `playOperationSteps(const OperationReport&)`, `runMainLoop()`.
- Responsabilidades: Posicionar sin parpadeo excesivo limpiando regiones con API Win32/espacios, leer teclas con `_getch()`, validar entradas, mostrar valor completo en consulta y mostrar variables E/S.
- Algoritmos: Cálculo recursivo postorden de anchos de subárbol en columnas de consola, dibujo de ramas alineadas a centros padre/hijo y recorte al rectángulo del viewport.
- Consideraciones particulares: Compilar limpio bajo `g++ -std=c++98 -Wall -Wextra -pedantic -Wconversion` (usando `static_cast<SHORT>` explícitos para coordenadas).

**Desarrollo en Python:**
- Clases involucradas: *No aplica; con esta etapa queda terminado y verificado el aplicativo C++98 antes de iniciar el Bloque II.*
- Funciones necesarias: N/A.
- Responsabilidades: N/A.
- Algoritmos: N/A.
- Consideraciones particulares: N/A.

**Dependencias:** Etapa 6 completada.

**Resultado esperado:** Aplicativo C++98 (`DLDD-MAFF-JDLA.cpp` y `DLDD-MAFF-JDLA.exe`) 100% funcional, didáctico y validado en todas sus operaciones.

**Criterios de aceptación:**
- `gotoxy()` original conservado y utilizado como base del posicionamiento.
- Preorden, Inorden y Postorden permanecen siempre visibles en pantalla tras cualquier operación.
- Árboles con valores negativos, decimales largos y múltiples niveles se alinean sin cruzar líneas ni corromper conectores.
- Modo paso a paso permite observar cada estado intermedio sin alterar el árbol real.

**Pruebas de validación:** Ejecución en Windows Terminal / `cmd.exe` con árboles de 1, 7, 15 y 25+ nodos, alternancia Unicode/ASCII, navegación en árbol ancho y pruebas funcionales completas de consola.

**Riesgos y consideraciones:** Parpadeo o truncamiento en terminales pequeñas (< 80 cols); mitigar limpiando por regiones y mostrando aviso claro cuando el ancho sea inferior al recomendado.

**Estado:** Pendiente de implementación.

---

### Bloque II — Desarrollo del aplicativo en Python, dependencias y documentación

#### ETAPA 8 — Núcleo AVL en Python, trazas inmutables y persistencia estructural `.json`

**Objetivo:** Implementar en [DLDD-MAFF-JDLA.py](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20Python/DLDD-MAFF-JDLA.py) toda la capa de dominio AVL, validación numérica IEEE-754, operaciones CRUD, ambas modalidades de desactivación/reactivación, trazas paso a paso con instantáneas inmutables y persistencia estructural `.json` (incluyendo `id` y `next_id`), en equivalencia exacta con el programa C++98 ya finalizado.

**Justificación:** Replicar y validar primero toda la lógica algorítmica y de persistencia en Python sobre la especificación ya probada en C++98 asegura paridad matemática antes de construir la interfaz `CustomTkinter`.

**Alcance:**
- Contratos de trazas (`RotationType`, `NodeHighlight`, `SnapshotNode`, `OperationStep`, `TreeStats`, `OperationReport`).
- Validación `float` IEEE-754 exacto (sin redondeos ni límite de decimales) y separación `format_for_display` / `format_for_storage`.
- `AVLNode` y `AVLTree` completos: creación, inserción, búsqueda, eliminación con conservación de `(id, value, active)` del sucesor inorden, rotaciones LL/RR/LR/RL preservando `id`/`active`, modificación, consulta, `deactivate_node` / `deactivate_subtree` / `reactivate_node` / `reactivate_subtree` (sin quedar impedidas por bloqueo por ancestros ni estado inactivo del nodo objetivo, con `reactivate_subtree` restableciendo `active = True` en todo el subárbol incluso si algún nodo había sido desactivado individualmente antes, y manteniendo la disponibilidad operativa dependiente del nodo y sus ancestros), recorridos y `verify_avl_invariants()`.
- `JsonPersistence`: serialización estructural indexada `.json` (`root_index`, `next_id`, `nodes` con `id`, `value`, `active`, `left`, `right`), conservación de `id` originales sin reasignarlos, validación `next_id > max(id)` y verificación BST/AVL antes de aceptar carga.

**Desarrollo en C++:**
- Clases involucradas: *Referencia ya completada y validada en Etapas 1–6.*
- Funciones necesarias: N/A.
- Responsabilidades: Servir de línea base determinista para comprobar paridad de salidas.
- Algoritmos: N/A.
- Consideraciones particulares: N/A.

**Desarrollo en Python:**
- Clases involucradas: `RotationType`, `NodeHighlight`, `SnapshotNode`, `OperationStep`, `TreeStats`, `OperationReport`, `NodeQueryResult`, `AVLNode`, `AVLTree`, `JsonPersistence`.
- Funciones necesarias: `parse_numeric_input`, `format_for_display`, `insert`, `remove`, `search`, `modify`, `query_node`, `deactivate_node`, `deactivate_subtree`, `reactivate_node`, `reactivate_subtree`, `_rotate_left`, `_rotate_right`, `_rebalance_upward`, `verify_avl_invariants`, `save_to_file`, `load_from_file`.
- Responsabilidades: Replicar exactamente las reglas de C++98 (incluyendo rechazo de duplicados contra inactivos, normalización `-0.0`, semántica no bloqueante de `reactivate_node`/`reactivate_subtree` y reactivación en cascada, rechazo de `bool` en JSON, unicidad de `id`, `next_id > max(id)`, detección de ciclos y validación AVL).
- Algoritmos: Idénticos a C++98 en recorrido, rotaciones, sucesor inorden y serialización estructural con preservación de `id` y `next_id`.
- Consideraciones particulares: Mantener esta capa 100% desacoplada de `customtkinter`/`tkinter` para facilitar pruebas automáticas de paridad contra C++.

**Dependencias:** Etapa 7 completada (programa C++98 terminado y verificado).

**Resultado esperado:** Núcleo AVL y persistencia `.json` en `DLDD-MAFF-JDLA.py` 100% equivalentes a `DLDD-MAFF-JDLA.cpp`.

**Criterios de aceptación:**
- Mismas secuencias de operaciones producen idénticos recorridos, alturas, FE, `id`, `next_id` y estados `active` que C++98 (incluyendo reactivación individual bajo ancestro inactivo manteniendo el bloqueo operativo hasta reactivar al ancestro, y el escenario de desactivación individual previa a cascada).
- `JsonPersistence` conserva los `id` originales y `next_id` evitando colisiones al insertar después de cargar, y rechaza JSON malformados, ciclos, `id` repetidos/inválidos, `next_id` inválido, duplicados de valor y árboles que violen BST/AVL sin dañar el árbol activo.

**Pruebas de validación:** Batería algorítmica completa (PA-01 a PA-18) ejecutada directamente sobre `AVLTree` y `JsonPersistence` en Python, incluyendo carga `.json` con huecos de `id` e inserción posterior sin colisión, reactivación individual bajo ancestro inactivo y reactivación en cascada tras desactivación individual previa.

**Riesgos y consideraciones:** Aceptar `True`/`False` como `1.0`/`0.0` al leer JSON (`isinstance(True, (int, float))` es `True` en Python); prevenir rechazando explícitamente `isinstance(val, bool)` tanto en `value` como en `id`, `next_id` e índices.

**Estado:** Pendiente de implementación.

---

#### ETAPA 9 — Interfaz gráfica base en Python (`CustomTkinter` + `tk.Canvas`), `requirements.txt` y `README.md`

**Objetivo:** Construir la estructura visual de escritorio en [DLDD-MAFF-JDLA.py](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20Python/DLDD-MAFF-JDLA.py) usando `CustomTkinter` + `tk.Canvas`, junto con la preparación del archivo `requirements.txt` y la documentación de instalación en `README.md`.

**Justificación:** Separa la construcción de la interfaz estática/responsiva, el motor de layout geométrico y el empaquetado reproducible de dependencias (Etapa 9) de la lógica temporal de animaciones y zoom/arrastre (Etapa 10).

**Alcance:**
- Ventana de inicio / selector para cargar `.json` o iniciar árbol vacío.
- Barra superior con título, entrada numérica y botones de todas las operaciones (Insertar, Eliminar, Buscar, Modificar, Desactivar/Reactivar nodo individual o subárbol en cascada, Consultar, Archivo, Limpiar) **ubicados encima del área del árbol**.
- `tk.Canvas` central amplio con adaptación automática al tamaño de ventana y modo maximizado.
- Motor `TreeLayoutEngine` anti-solapamiento con formato visual limpio (sin alterar el `float` exacto almacenado).
- Barra inferior/lateral compacta con Preorden, Inorden y Postorden siempre visibles, estadísticas, variables E/S, explicación actual e inspector de nodo con valor completo.
- Creación de **`requirements.txt`** con las tres dependencias externas y sus versiones verificadas (`customtkinter==6.0.0`, `darkdetect==0.8.0`, `packaging==26.3`) y **`README.md`** con el apartado de **Instalación** para Python mediante `pip install -r requirements.txt` y versiones explícitas, más instrucciones de compilación C++98.

**Desarrollo en C++:**
- Clases involucradas: *No aplica (ya completado en Etapa 7).*
- Funciones necesarias: N/A.
- Responsabilidades: N/A.
- Algoritmos: N/A.
- Consideraciones particulares: N/A.

**Desarrollo en Python:**
- Clases involucradas: `TreeLayoutEngine`, `NodeVisualCoords`, `AVLApp`.
- Funciones necesarias: `_build_ui()`, `_build_top_toolbar()`, `_build_canvas_area()`, `_build_bottom_panels()`, `compute_layout(snapshot)`, `render_snapshot(snapshot)`, `update_traversals_and_stats()`, `on_canvas_resize(event)`.
- Responsabilidades: Construcción de widgets `CustomTkinter` (`CTk`, `CTkFrame`, `CTkButton`, `CTkEntry`, `CTkSegmentedButton`, `CTkLabel`) integrando `tk.Canvas`, cálculo de coordenadas 2D libres de colisiones, estilos diferenciados para nodos inactivos/bloqueados, y creación de `requirements.txt` + `README.md`.
- Algoritmos: Asignación horizontal por ancho de subárbol en orden inorden/postorden con factor de compresión adaptativo según altura y ancho del `Canvas`.
- Consideraciones particulares: Usar elipsis visual (`…`) solo en la etiqueta dibujada si un decimal de alta precisión excede el ancho del nodo, mostrando siempre el valor completo en el inspector.

**Dependencias:** Etapa 8 completada.

**Resultado esperado:** Aplicación gráfica Python operativa en modo directo, acompañada de `requirements.txt` (con `customtkinter==6.0.0`, `darkdetect==0.8.0`, `packaging==26.3`) y `README.md` listos para instalación reproducible en cualquier equipo.

**Criterios de aceptación:**
- Todos los controles están ubicados arriba del `tk.Canvas` del árbol, incluyendo las dos modalidades de desactivación/reactivación.
- Al redimensionar o maximizar la ventana, el árbol se redistribuye proporcionalmente sin solapar nodos.
- Preorden, Inorden, Postorden y estadísticas permanecen visibles en todo momento.
- `requirements.txt` contiene explícitamente `customtkinter==6.0.0`, `darkdetect==0.8.0` y `packaging==26.3`, y `README.md` detalla sus versiones exactas y la instalación mediante `pip install -r requirements.txt`.

**Pruebas de validación:** Probar en ventana estándar (1280x720), reducida (960x600) y maximizada con 3, 15 y 31 nodos, decimales largos y nodos inactivos; validar instalación limpia mediante `pip install -r requirements.txt`.

**Riesgos y consideraciones:** Eventos `<Configure>` en ráfaga al redimensionar; mitigar con *debouncing* mediante `after_cancel`/`after(50, ...)`.

**Estado:** Pendiente de implementación.

---

#### ETAPA 10 — Animaciones paso a paso, control de reproducción, zoom y desplazamiento en Python

**Objetivo:** Incorporar el sistema completo de animaciones no bloqueantes con `after()`, controles de reproducción paso a paso, bloqueo de operaciones concurrentes y navegación interactiva del `tk.Canvas` (zoom, arrastre, recentrado y autoajuste).

**Justificación:** Materializa la experiencia visual educativa interactiva sobre el contrato de instantáneas inmutables y la conservación de `id` ya validada en el núcleo.

**Alcance:**
- Motor de animación temporal basado en `after()` consumiendo la secuencia de `OperationStep`.
- Animaciones visuales para: recorrido de búsqueda, inserción, resaltado de desequilibrio, rotaciones LL/RR/LR/RL, eliminación (con traslado real del `id` del sucesor inorden en casos de 2 hijos) y reorganización final.
- Controles de reproducción: **Play/Iniciar**, **Pausar**, **Reanudar**, **Siguiente paso**, **Saltar al final** y **Deslizador de velocidad**.
- Bloqueo de interfaz (`is_animating`) para impedir mutaciones concurrentes durante animaciones.
- Interacciones de cámara en `tk.Canvas`: zoom con rueda del mouse centrado en el puntero, arrastre con clic sostenido, **Centrar** y **Ajustar a pantalla**.

**Desarrollo en C++:**
- Clases involucradas: *No aplica (consola paso a paso completada en Etapa 7).*
- Funciones necesarias: N/A.
- Responsabilidades: N/A.
- Algoritmos: N/A.
- Consideraciones particulares: N/A.

**Desarrollo en Python:**
- Clases involucradas: `AnimationController`, `CanvasCamera`, integración en `AVLApp`.
- Funciones necesarias: `start_playback(report)`, `pause_playback()`, `resume_playback()`, `step_forward()`, `skip_to_end()`, `_interpolate_step(from_snap, to_snap, progress)`, `on_mouse_wheel(event)`, `on_drag_start(event)`, `on_drag_move(event)`, `center_view()`, `fit_to_view()`, `set_controls_locked(locked: bool)`.
- Responsabilidades: Interpolación lineal suave $(1-t) \cdot P_0 + t \cdot P_1$ emparejando nodos por `node.id` entre instantáneas consecutivas, gestión cancelable de temporizadores `after`, y transformación afín uniforme de cámara.
- Algoritmos: Máquina de estados de reproducción (`IDLE`, `PLAYING`, `PAUSED`, `STEPPING`) + interpolación por `node.id` entre `SnapshotNode` consecutivos.
- Consideraciones particulares: Cancelar cualquier `after_id` pendiente al cerrar ventana o saltar al final; preservar proporciones de texto, grosor y radio al hacer zoom.

**Dependencias:** Etapa 9 completada.

**Resultado esperado:** Versión Python completa con animaciones suaves, conservación coherente de identidades y estados, control paso a paso y navegación interactiva fluida.

**Criterios de aceptación:**
- Rotaciones LL, RR, LR y RL muestran el desplazamiento de cada `node.id` conservando valor y estado `active`, sin congelar la ventana.
- Eliminación con 2 hijos muestra desaparecer al nodo eliminado y trasladarse suavemente al sucesor inorden conservando su `id`, valor y estado.
- Pausar, reanudar y avanzar paso a paso responden con exactitud; botones CRUD bloqueados mientras `is_animating=True`.
- Zoom con rueda y arrastre con mouse mantienen proporciones y permiten volver con "Centrar / Ajustar".

**Pruebas de validación:** Animaciones de LL, RR, LR, RL y eliminación con 2 hijos y doble rotación; pausa y paso a paso; intento de clic CRUD durante animación; zoom extremo y "Ajustar a pantalla".

**Riesgos y consideraciones:** Condiciones de carrera con `after()`; prevenir almacenando y cancelando `after_id` con `after_cancel()` antes de reprogramar.

**Estado:** Pendiente de implementación.

---

### Bloque III — Validación cruzada e integración final

#### ETAPA 11 — Pruebas integrales de equivalencia algorítmica C++98 / Python y revisión final

**Objetivo:** Verificar formalmente que ambos programas ([DLDD-MAFF-JDLA.cpp](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20C++/DLDD-MAFF-JDLA.cpp) en C++98 y [DLDD-MAFF-JDLA.py](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20Python/DLDD-MAFF-JDLA.py) en Python) son funcional y algorítmicamente equivalentes, cumplen todos los requerimientos visuales, de persistencia, dependencias (`requirements.txt`, `README.md`) y educativos del taller, y quedan listos para documentación UML y sustentación.

**Justificación:** Garantiza paridad absoluta tras completar ambos desarrollos en secuencia y deja evidencia verificada para el informe técnico y el video explicativo.

**Alcance:**
- Ejecución de la batería completa de pruebas algorítmicas (Sección 4.5) en ambas aplicaciones.
- Comparación cruzada de resultados entre C++98 y Python ante secuencias idénticas.
- Ejecución de la batería de pruebas visuales y de interacción (Sección 4.6).
- Verificación de compilación limpia C++98, instalación limpia desde `requirements.txt` y revisión de `README.md`.

**Desarrollo en C++:**
- Clases involucradas: Todas (`AVLTree`, `PersistenceManager`, `ConsoleRenderer`, `ConsoleApp`).
- Funciones necesarias: Validación final con `verifyAVLInvariants()` y flujo completo de menú/archivo.
- Consideraciones particulares: Verificar compilación estricta `g++ -std=c++98 -Wall -Wextra -pedantic` y ejecución tanto en consola externa Windows como en VS Code.

**Desarrollo en Python:**
- Clases involucradas: Todas (`AVLTree`, `JsonPersistence`, `TreeLayoutEngine`, `AnimationController`, `AVLApp`) + `requirements.txt` + `README.md`.
- Funciones necesarias: Pruebas integrales de extremo a extremo sobre UI, persistencia y modelo.
- Consideraciones particulares: Comprobar ejecución limpia en Python 3.15.0 + Tk 9.0 + `customtkinter 6.0.0` sin errores en `stderr`.

**Dependencias:** Etapas 7 y 10 completadas.

**Resultado esperado:** Ambos programas, `requirements.txt` y `README.md` aprobados en todas las pruebas algorítmicas, visuales, de portabilidad y equivalencia.

**Criterios de aceptación:**
- 100% de las pruebas de las Secciones 4.5 y 4.6 aprobadas sin errores ni divergencias entre C++98 y Python.
- Compilación C++98 sin errores; ejecución Python limpia sin excepciones; `requirements.txt` y `README.md` completos y verificados.
- Todos los requerimientos 1–13 del taller demostrables de principio a fin.

**Pruebas de validación:** Matriz completa de Secciones 4.5 y 4.6 ejecutada tras la última edición de código.

**Riesgos y consideraciones:** Divergencias tardías descubiertas en casos límite; corregir en ambos lenguajes simultáneamente y re-ejecutar las pruebas cruzadas.

**Estado:** Pendiente de implementación.

---

## 4.5. Diseño de pruebas algorítmicas

### Casos de prueba funcionales y estructurales obligatorios

| ID | Caso de prueba | Secuencia / Entrada sugerida | Resultado estructural y educativo esperado |
| :--- | :--- | :--- | :--- |
| **PA-01** | Árbol vacío | Árbol recién creado | `totalNodos=0`, `altura=0`, recorridos vacíos, búsqueda/eliminación reportan árbol vacío sin fallar. |
| **PA-02** | Árbol con un solo nodo | Insertar `50`, consultar, eliminar `50` | Raíz `50` (`h=1, FE=0`); al eliminar queda árbol vacío (`root=null`). |
| **PA-03** | Inserción rotación **LL** | Insertar `30`, `20`, `10` | Nodo `30` alcanza `FE=+2`, hijo izq `20` `FE=+1` -> Rotación simple derecha -> raíz `20(0)`, izq `10(0)`, der `30(0)`. |
| **PA-04** | Inserción rotación **RR** | Insertar `10`, `20`, `30` | Nodo `10` alcanza `FE=-2`, hijo der `20` `FE=-1` -> Rotación simple izquierda -> raíz `20(0)`, izq `10(0)`, der `30(0)`. |
| **PA-05** | Inserción rotación **LR** | Insertar `30`, `10`, `20` | `30` (`FE=+2`), `10` (`FE=-1`) -> Rotación izq en `10` + Rotación der en `30` -> raíz `20(0)`, izq `10(0)`, der `30(0)`. |
| **PA-06** | Inserción rotación **RL** | Insertar `10`, `30`, `20` | `10` (`FE=-2`), `30` (`FE=+1`) -> Rotación der en `30` + Rotación izq en `10` -> raíz `20(0)`, izq `10(0)`, der `30(0)`. |
| **PA-07** | Eliminación de hoja | En `[20, 10, 30]`, eliminar `10` | `20` queda con der `30`, `FE(20)=-1`, `h(20)=2`. |
| **PA-08** | Eliminación con 1 hijo | En `[20, 10, 30, 5]`, eliminar `10` | `5` sube a ser hijo izq de `20`, alturas y FE recalculados. |
| **PA-09** | Eliminación con 2 hijos | En `[20, 10, 30, 25, 40]`, eliminar `20` | Sucesor inorden `25` reemplaza a `20` conservando el `id`, `value` y `active` propios de `25`; `30` conserva `40`; invariantes intactos. |
| **PA-10** | Eliminación de la raíz | Repetir eliminación de raíz actual hasta vaciar | Nueva raíz válida en cada paso, nunca queda puntero huérfano. |
| **PA-11** | Rebalanceo tras eliminar | Insertar `[50, 30, 70, 20, 40, 60, 80, 10, 25, 35, 5]` -> eliminar `80`, `60`, `70` | Dispara rotaciones ascendentes múltiples; todos los nodos quedan con $|FE| \le 1$. |
| **PA-12** | Búsquedas exitosa y fallida | Buscar nodo existente y nodo inexistente | Ruta exacta registrada; éxito muestra datos del nodo (incluyendo valor completo y estado); fallo reporta ausencia. |
| **PA-13** | Modificación de valores | Modificar hoja a valor que requiere otra rama; intentar modificar hacia duplicado (activo o inactivo) | Cambio reubica valor conservando AVL; intento de duplicado (incluso contra nodo desactivado) es rechazado manteniendo el árbol intacto. |
| **PA-14** | Valores negativos | Insertar `-50, -100, -20, 0, -30` | Ordenamiento estricto `-100 < -50 < -30 < -20 < 0` y rotaciones correctas. |
| **PA-15** | Valores decimales de precisión completa | Insertar `10.5`, `10.123456789`, `10.123456788`, `-0.0`, `10.50` | Sin redondeo silencioso ni límite de 4 decimales (`10.123456789 != 10.123456788`); `10.50` detectado como duplicado de `10.5`; `-0.0` normalizado a `0`. |
| **PA-16** | Valores duplicados (activos e inactivos) | Insertar `25`, desactivar `25`, intentar reinsertar `25` | Segundo intento rechazado indicando que `25` ya existe (incluso en estado desactivado); estructura sin cambios. |
| **PA-17** | Desactivación / Reactivación (2 modalidades) y bloqueo por ancestro | Probar `deactivateNode` (individual) y `deactivateSubtree` (cascada), intentar CRUD en rama bloqueada, ejecutar `reactivateNode` sobre un hijo bajo ancestro inactivo, provocar rotación de ancestro sobre nodos mixtos, ejecutar `reactivateSubtree` sobre nodo inactivo | `deactivateNode` solo marca al objetivo; `deactivateSubtree` marca nodo y descendientes; `reactivateNode` reactiva al hijo (`active = true`) aunque su ancestro siga inactivo, manteniendo bloqueado su CRUD hasta reactivar al ancestro; `reactivateSubtree` se ejecuta aun sobre nodo inactivo dejando el subárbol con `active = true`; las rotaciones conservan intactos los `active` e `id` individuales y $|FE|\le 1$. |
| **PA-17B** | Reactivación en cascada tras desactivación individual previa | En subárbol `[30, 20, 40]`, ejecutar `deactivateNode(20)` (individual), luego `deactivateSubtree(30)` (cascada) y finalmente `reactivateSubtree(30)` | Tras `reactivateSubtree(30)`, **todos** los nodos del subárbol (`30`, `20` y `40`) quedan en `active = true`, sin conservar desactivado a `20` por su desactivación individual previa. |
| **PA-18** | Persistencia estructural con `id` / `next_id` y validación AVL | Insertar `[10, 20, 30, 40, 50, 3.141592653589793]`, eliminar `20` (dejando hueco en secuencia de `id`), desactivar individualmente `40` (`deactivateNode(40)`), guardar árbol -> limpiar -> recargar -> insertar `60`; probar archivo con ciclo, `id` repetido, `next_id <= max(id)`, valor duplicado o violación BST/AVL | Recarga válida reproduce exactamente la misma topología, **los mismos `id` originales** (sin reasignación), `next_id`, el valor bit a bit de `3.141592653589793` y el estado `active = false` en `40`; insertar `60` asigna un `id >= next_id` sin colisionar; archivos corruptos o inválidos son rechazados sin dañar el árbol en memoria. |

### Verificación de invariantes y equivalencia C++ / Python

Después de **cada operación** en la fase de pruebas, se verificará mediante rutina automática (`verifyAVLInvariants` / `verify_avl_invariants`):
1. **Propiedad BST:** Todo nodo izquierdo es estrictamente menor y todo nodo derecho es estrictamente mayor; el recorrido Inorden está estrictamente ordenado en forma ascendente.
2. **Alturas:** Para cada nodo, `node.height == 1 + max(height(left), height(right))`.
3. **Factores de equilibrio:** Para cada nodo, `node.bf == height(left) - height(right)` y $node.bf \in \{-1, 0, 1\}$.
4. **Integridad de padres:** `root.parent == null` y para todo hijo `child.parent == node`.
5. **Conservación de identidad y estado:** En rotaciones, ningún nodo cambia de `id`, `value` o `active`; en eliminación con 2 hijos, el nodo ubicado en la posición sustituida conserva exactamente el `id`, `value` y `active` del sucesor inorden; al cargar desde archivo se conservan los `id` originales y `next_id`.
6. **Equivalencia inter-lenguaje:** Se ejecutará una **secuencia guionizada idéntica** de ~25 operaciones (inserciones LL/RR/LR/RL, negativos, decimales largos, eliminaciones, modificaciones, ambas modalidades de desactivación/reactivación incluido el escenario `PA-17B` y persistencia estructural con `id`/`next_id`) en C++ y en Python, comparando la salida serializada de los tres recorridos junto con la tupla `(id, valor_exacto, altura, FE, activo)` y `next_id`. Ambos programas deben producir resultados 100% idénticos.

---

## 4.6. Plan de pruebas visuales y de interacción

### Pruebas de interfaz C++ (Consola con `gotoxy`)

- **Árboles pequeños y grandes:** Renderizado correcto desde 1 nodo hasta 31+ nodos.
- **Valores de longitud variable:** Mezcla de `1`, `-999`, `12.3456789` verificando que el formato visual no pise nodos vecinos y el valor completo permanezca en consulta.
- **Alineación de conectores:** Verificar que la línea vertical `│` de salida del padre y las bajadas hacia hijos caigan exactamente sobre el carácter central de cada valor.
- **Límites horizontales y verticales:** Reducir el ancho de consola y comprobar que se activa la compresión de espacios y/o el desplazamiento con flechas/WASD sin envolver líneas (*line-wrapping*) que rompan el diagrama.
- **Compatibilidad de caracteres:** Probar modo Unicode (`┌─┴─┐`) y alternancia a modo ASCII (`+--+-+`) verificando legibilidad en `cmd.exe` y terminal de VS Code.
- **Actualización tras operaciones y paso a paso:** Confirmar que no quedan "rastros fantasma" de nodos anteriores en coordenadas viejas tras rotar o eliminar.
- **Visibilidad permanente de recorridos:** Confirmar que Preorden, Inorden y Postorden siguen visibles en la franja inferior tras cada operación y cada paso.

### Pruebas de interfaz Python (GUI `CustomTkinter` + `tk.Canvas`)

- **Redimensionamiento y modo maximizado:** Cambiar el tamaño de la ventana manualmente y alternar Maximizar/Restaurar comprobando que el árbol se adapta al área disponible sin ocultarse detrás de los paneles.
- **Árboles de diferentes alturas:** Comprobar alturas 1 a 6 verificando escalado automático de nodos, fuentes y separaciones sin superposición de círculos ni aristas.
- **Zoom y arrastre:** Rueda del mouse hacia adelante/atrás manteniendo proporciones de texto, nodos y aristas; clic sostenido + arrastre suave en cualquier dirección.
- **Centrado y ajuste automático:** Desplazar y hacer zoom extremo, luego pulsar "Centrar / Ajustar" y comprobar que todo el árbol vuelve encuadrado al centro del `Canvas`.
- **Animaciones y control paso a paso:** Observar inserción, ruta de búsqueda, resaltado de desequilibrio, movimiento coherente de `id` en rotaciones LL/RR/LR/RL y eliminación con 2 hijos (traslado real del sucesor inorden); probar **Pausar**, **Reanudar** y **Siguiente paso** en medio de una rotación doble.
- **Prevención de interacciones conflictivas:** Intentar presionar Insertar, Eliminar, Modificar, Desactivar, Limpiar o Cargar mientras una animación se encuentra en curso (los controles deben estar bloqueados o ignorados hasta finalizar/completar la animación).
- **Actualización de recorridos y estadísticas:** Confirmar que nodos totales, activos/inactivos, altura, estado AVL y los tres recorridos siempre visibles se actualizan exactamente al consolidarse la operación.

---

## 4.7. Matriz de equivalencia C++98 / Python

| Característica / Funcionalidad | Versión C++98 (`DLDD-MAFF-JDLA.cpp`) | Versión Python (`DLDD-MAFF-JDLA.py`) | Equivalencia |
| :--- | :--- | :--- | :--- |
| Estructura AVL, identidad `id`, altura y FE | `AVLNode` + `AVLTree` con punteros C++98 (`NULL`) | `AVLNode` + `AVLTree` con referencias | 100% equivalente |
| Política de decimales y duplicados | `double` IEEE-754 exacto sin redondeo; rechazo duplicados activos e inactivos | `float` IEEE-754 exacto sin redondeo; rechazo duplicados activos e inactivos | 100% equivalente |
| Rotaciones LL, RR, LR, RL y sucesor inorden | Rebalanceo ascendente + reemplazo conservando `(id, value, active)` del sucesor | Rebalanceo ascendente + reemplazo conservando `(id, value, active)` del sucesor | 100% equivalente |
| CRUD (Crear, Insertar, Eliminar, Buscar, Modificar, Consultar, Limpiar) | Menú superior + entrada validada por consola | Barra superior de controles + campos/diálogos | 100% equivalente |
| Desactivación / Reactivación | Alternativa B: nodo individual y subárbol en cascada (`reactivateSubtree` deja todo en `active = true`) | Alternativa B: nodo individual y subárbol en cascada (`reactivate_subtree` deja todo en `active = True`) | 100% equivalente |
| Recorridos Preorden, Inorden, Postorden | Siempre visibles en franja inferior | Siempre visibles en panel inferior/lateral | 100% equivalente |
| Variables de entrada y salida | Panel explícito de variables E/S del modelo | Panel explícito de variables E/S del modelo | 100% equivalente |
| Ejecución paso a paso | Instantáneas desde núcleo + avance por teclado / modo directo | Instantáneas desde núcleo + animación `after()` + Play/Pausa/Paso/Velocidad | Equivalente funcional *(adaptado a consola vs GUI)* |
| Persistencia e inicio (vacío o cargar) | Serialización estructural `.txt` con `id`, `next_id` y `std::setprecision(17)` + validación AVL + menú inicial | Serialización estructural `.json` con `id`, `next_id` y `float` exacto + validación AVL + selector inicial | Equivalente funcional *(misma estructura e identidades, formato propio por lenguaje)* |
| Representación visual del árbol | Caracteres Unicode/ASCII con `gotoxy()` y viewport/pan por teclado | `CustomTkinter` + `tk.Canvas` con auto-escalado, zoom con rueda y arrastre con mouse | Equivalente educativo *(diferencia justificada por medio consola vs GUI)* |

---

## 4.8. Dependencias y herramientas

| Categoría | C++ (Estándar C++98) | Python |
| :--- | :--- | :--- |
| **Incluidas en el lenguaje (Estándar)** | `<iostream>`, `<string>`, `<vector>`, `<sstream>`, `<fstream>`, `<iomanip>`, `<cstdlib>`, `<cfloat>`, `<algorithm>` *(100% compatibles con C++98; `#define NOMINMAX` antes de `<windows.h>`)* | `json`, `math`, `enum`, `dataclasses`, `typing`, `tkinter` (`Canvas`, `filedialog`, `messagebox`) |
| **Propias del SO** | `<windows.h>` (con `#define NOMINMAX` previo), `<conio.h>` (ya presentes en plantilla) | Ninguna |
| **Dependencias externas aprobadas** | Ninguna | `customtkinter==6.0.0`, `darkdetect==0.8.0`, `packaging==26.3` (verificadas en el entorno local) |
| **Empaquetado e instalación en otro equipo** | No requiere librerías externas; compila con cualquier compilador C++98 en Windows | Archivo **`requirements.txt`** con `customtkinter==6.0.0`, `darkdetect==0.8.0` y `packaging==26.3`, y **`README.md`** con sección **Instalación** ejecutando `pip install -r requirements.txt` y especificando las versiones exactas |
| **Herramientas de compilación / ejecución** | `g++ 16.2.0` compilando con `-std=c++98 -Wall -Wextra -pedantic`, `gdb` | Intérprete `Python 3.15.0` (con `Tkinter 9.0`) |
| **Recursos de ejecución y documentación** | Archivo `.txt` de persistencia estructural (creado/leído en ejecución) | Archivo `.json` de persistencia estructural, `requirements.txt` y `README.md` |

---

## 4.9. Orden general de ejecución y hoja de ruta

### Secuencia cronológica e hitos (C++98 primero, luego Python)

1. **Hito 1 — Núcleo AVL y Persistencia C++98 (Etapas 1 a 6):** Desarrollo secuencial completo de tipos, invariantes, rotaciones, eliminación, CRUD, ambas modalidades de desactivación y persistencia estructural `.txt` en [DLDD-MAFF-JDLA.cpp](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20C++/DLDD-MAFF-JDLA.cpp) bajo `-std=c++98`.
2. **Hito 2 — Cierre del Aplicativo C++98 (Etapa 7):** Implementación de la interfaz de consola con `gotoxy()`, renderizado dinámico y reproducción paso a paso, dejando **completamente terminado y validado el programa C++98** antes de pasar a Python.
3. **Hito 3 — Núcleo y Persistencia Python (Etapa 8):** Portado exacto del modelo AVL, trazas inmutables y persistencia `.json` en [DLDD-MAFF-JDLA.py](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20Python/DLDD-MAFF-JDLA.py).
4. **Hito 4 — Interfaz Python, Empaquetado y Animaciones (Etapas 9 y 10):** Construcción de la GUI `CustomTkinter` + `tk.Canvas`, creación de `requirements.txt` y `README.md` (con sección de instalación y versiones), e implementación de animaciones `after()`, zoom y arrastre.
5. **Hito 5 — Validación Cruzada Final (Etapa 11):** Pruebas integrales de equivalencia algorítmica C++98 / Python, verificación de instalación limpia desde `requirements.txt` y cierre previo a UML/video.

```mermaid
flowchart TD
    E1["Etapa 1: Entorno C++98, contrato y utilidades"] --> E2["Etapa 2: AVL base C++98, busqueda y recorridos"]
    E2 --> E3["Etapa 3: Rotaciones y insercion AVL C++98"]
    E3 --> E4["Etapa 4: Eliminacion e identidad sucesor C++98"]
    E4 --> E5["Etapa 5: Modificacion, consulta y desactivacion C++98"]
    E5 --> E6["Etapa 6: Persistencia estructural TXT C++98"]
    E6 --> E7["Etapa 7: Consola C++98 con gotoxy y pasos"]
    E7 --> E8["Etapa 8: Nucleo AVL Python y persistencia JSON"]
    E8 --> E9["Etapa 9: GUI Python, requirements.txt y README.md"]
    E9 --> E10["Etapa 10: Animaciones, pasos, zoom y arrastre Python"]
    E10 --> E11["Etapa 11: Equivalencia C++98/Python e integracion"]
```

---

## 4.10. Riesgos técnicos y recomendaciones finales

| Riesgo identificado | Impacto | Estrategia de mitigación |
| :--- | :--- | :--- |
| **Uso inadvertido de sintaxis C++11/17 o colisión de macros Win32** | Fallo al compilar en C++98 o conflicto entre `min`/`max` de `<windows.h>` y `std::min`/`std::max`. | Definir `#define NOMINMAX` antes de `#include <windows.h>` y compilar desde la Etapa 1 con `-std=c++98 -Wall -Wextra -pedantic`. |
| **Complejidad de rotaciones (especialmente LR/RL) y enlaces `parent`** | Corrupción silenciosa de punteros o pérdida de raíz. | Encapsular `rotateLeft`/`rotateRight` retornando nueva raíz del subárbol, actualizar `parent` y `root` en un solo sitio sin alterar `id`/`active`, y validar con `verifyAVLInvariants()` tras cada prueba. |
| **Eliminación con 2 hijos e identidad/estado en animación** | Salto visual incoherente o mezcla de estado `active` entre eliminado y sucesor. | Realizar reemplazo estructural o transferencia completa `(id, value, active)` del sucesor inorden y bloquear la operación si el objetivo o el sucesor están inactivos/bloqueados. |
| **Eliminación con rebalanceo múltiple ascendente** | El pseudocódigo puede detenerse antes o usar puntero liberado. | Guardar el padre del nodo físicamente borrado antes de hacer `delete`, ascender siempre hasta `NULL`/`None` recalculando alturas/FE en cada ancestro. |
| **Precisión en números decimales** | Pérdida de dígitos al persistir o fallos al detectar duplicados. | Usar `double`/`float` IEEE-754 exacto sin epsilon ni redondeos silenciosos, normalizar `-0.0`, separar formato visual de almacenamiento (`std::setprecision(17)` en C++98 / JSON `float` exacto en Python). |
| **Colisiones o pérdida de `id` tras guardar/cargar** | Pérdida de trazabilidad o colisión de identificadores en nuevas inserciones. | Persistir `id` por nodo y `next_id` global en `.txt` y `.json`, conservar los `id` originales sin reasignarlos y validar unicidad y `next_id > max(id)` al cargar. |
| **Gestión de memoria en C++98** | Fugas de memoria o *double-free* al limpiar/cargar/salir. | Centralizar creación/destrucción en `AVLTree`, declarar copia/asignación privados en C++98, implementar `~AVLTree()` y carga transaccional en árbol temporal. |
| **Desbordamiento de árboles grandes en consola C++98** | Líneas envueltas y conectores rotos en terminal de 80–120 cols. | Layout por ancho real de subárbol + compresión gradual de espacios + viewport con desplazamiento por teclado (`offsetX`, `offsetY`). |
| **Solapamiento, redimensionamiento y portabilidad en Python** | Nodos encimados o fallo al ejecutar en otro equipo sin librerías instaladas. | Layout proporcional con auto-fit, *debouncing* `<Configure>`, `requirements.txt` (`customtkinter==6.0.0`, `darkdetect==0.8.0`, `packaging==26.3`) y guía con `pip install -r requirements.txt` en `README.md`. |
| **Desincronización de animaciones con el árbol real** | Usuario modifica el árbol a mitad de una rotación animada. | Operar sobre instantáneas inmutables (`SnapshotNode`) generadas desde el núcleo, bloquear controles CRUD mientras `is_animating=True` y cancelar `after()` limpiamente al saltar o cerrar. |
| **Archivos de persistencia estructural inválidos o manipulados** | Topología corrupta, ciclos o árbol que incumple orden BST / equilibrio AVL. | Reconstruir enlaces en `tempTree`, verificar grafo acíclico conexo sin duplicados y ejecutar `verifyAVLInvariants()` antes de aceptar la carga. |
| **Divergencia funcional entre C++98 y Python** | Resultados distintos ante las mismas entradas. | Portar Python en la Etapa 8 directamente sobre la línea base validada en C++98 y ejecutar la batería cruzada de la Etapa 11. |

---

## 4.11. Condiciones de aprobación y siguiente paso

### Resumen ejecutivo

1. **Arquitectura aprobada:** Dos aplicaciones independientes contenidas cada una en su archivo fuente único ([DLDD-MAFF-JDLA.cpp](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20C++/DLDD-MAFF-JDLA.cpp) bajo **estándar C++98** y [DLDD-MAFF-JDLA.py](file:///c:/Users/ASUS/Desktop/Estructura%20de%20Datos/PAA/Aplicativo%20en%20Python/DLDD-MAFF-JDLA.py) en Python 3), organizadas internamente en 5 capas (tipos/trazas, dominio AVL puro, persistencia estructural con identidad, layout/renderizado y control de interfaz), acompañadas de `requirements.txt` y `README.md` para la instalación reproducible de Python.
2. **Decisiones arquitectónicas incorporadas y cerradas:**
   - **Orden de desarrollo:** Primero todo el aplicativo en **C++98** (Etapas 1–7) y luego el aplicativo en **Python** junto con `requirements.txt` y `README.md` (Etapas 8–10), cerrando con validación cruzada (Etapa 11).
   - **Estándar y macros C++:** **C++98** estricto (`-std=c++98`) con `#define NOMINMAX` antes de `#include <windows.h>` y conservación intacta de `gotoxy(SHORT, SHORT)`.
   - **Programación Estructurada Estricta (ambos lenguajes):** Prohibido el uso de `break`, `continue`, `switch`, operadores ternarios (`? :` / `a if cond else b`) y `return` en funciones `void`. Todo el flujo usa `if`, `else if`/`elif`, `else` y banderas booleanas.
   - **Desactivación (Alternativa B):** Dos modalidades (nodo individual y subárbol en cascada) con participación estructural AVL preservada, conservación individual de `active` en rotaciones y `reactivateSubtree` dejando todos los nodos del subárbol en `active = true`.
   - **Duplicados:** Rechazo estricto incluyendo nodos desactivados.
   - **Decimales:** `double`/`float` IEEE-754 exacto sin redondeos ni límite de 4 decimales, separando formato visual y formato de almacenamiento.
   - **GUI Python y dependencias:** `CustomTkinter` (`customtkinter==6.0.0`) + `tk.Canvas`, con `requirements.txt` fijando `customtkinter==6.0.0`, `darkdetect==0.8.0` y `packaging==26.3`, y sección de **Instalación** en `README.md` mediante `pip install -r requirements.txt`.
   - **Persistencia:** Serialización estructural indexada (`.txt` / `.json`) preservando topología exacta, `id` de cada nodo, `next_id` y validando invariantes BST/AVL antes de aceptar la carga.
   - **Identidad de nodos:** Conservación de `id` en rotaciones y traslado de `(id, value, active)` del sucesor inorden al eliminar nodos con dos hijos.
3. **Criterios generales de terminación del proyecto:**
   - Los 13 requerimientos del Taller 3 y la identificación de variables E/S implementados y verificables en ambos programas.
   - Compilación limpia C++98 conservando `gotoxy()`, y diseño superior de controles en Python con instalación documentada mediante `requirements.txt` y `README.md`.
   - Aprobación del 100% de las pruebas algorítmicas, visuales y de equivalencia C++98/Python.
   - Cumplimiento verificado en el cierre de **cada etapa** de la compuerta de Programación Estructurada Estricta (cero `break`, `continue`, `switch`, operadores ternarios ni `return` en funciones `void` / sin retorno).
   - Persistencia estructural `.txt` / `.json` validada con opción inicial de cargar o iniciar vacío.

> [!NOTE]
> **Siguiente paso:** El plan técnico ha sido ajustado con los 4 requerimientos finales (persistencia de `id` y `next_id`, semántica de reactivación en cascada, `NOMINMAX` en C++98 y `requirements.txt` con las 3 dependencias fijadas). **No se ha modificado código fuente ni iniciado la Etapa 1.** Quedo a la espera de tu aprobación explícita para comenzar la implementación.
