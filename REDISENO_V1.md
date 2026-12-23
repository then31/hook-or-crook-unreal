# Hook or Crook: rediseño visual v1, "El último saloon"

Referencia visual aprobada por el usuario el 11/12/2026: https://claude.ai/artifact/1TW7rhxB1VAe2EvSNc3kQv (7 pantallas). Este documento lleva esas pantallas a Unreal. Las coordenadas están en las unidades de diseño de `SHookFigmaTable` (3840 × 2160) y salen de multiplicar por 2,4 las del concepto (1600 × 900).

## Reglas del trabajo

- **No tocar las reglas.** `LocalDuelState.h`, `DuelActions.inl` y `SimulationBotPolicy.inl` quedan como están (reglamento v0.8). El rediseño es solo presentación.
- Al final de cada etapa deben seguir pasando todas las pruebas `HookOrCrook.*` (33 de 33). Si una prueba de interfaz verificaba posiciones antiguas, se ajusta a las nuevas y se anota.
- Antes de empezar, copia de seguridad en `Saved/Backups/BeforeRedesignV1_<fecha>`.
- Una etapa por vez: compilar, probar, capturar pantalla (en `Saved/Screenshots/RedesignV1_<etapa>.png`), agregar una sección a `TABLE_UI.md` y recién entonces pasar a la siguiente.
- Se puede jugar con 2 a 6 jugadores. Toda la distribución tiene que funcionar de 1 a 5 rivales.

## Identidad

**Escena.** Un saloon al borde de la galaxia, de noche. Detrás de la mesa hay una ventana en arco con una luna roja enorme y montañas recortadas. A los lados, dos lámparas de luz cálida. La cámara está sentada en tu silla: los rivales aparecen de pie detrás del paño, de cuerpo entero, y el borde de la mesa los corta a la altura de la cintura.

**Cuatro principios**
1. La mesa es el mundo. Mazos, dado, fichas de estado y heridas son objetos sobre el paño. La interfaz plana se reduce a la mano, la barra de turno y el botón de acción.
2. Rivales enormes. Las figuras pintadas son el centro visual. En los momentos clave (defensa, impacto, victoria) la cámara los muestra a pantalla completa.
3. El revólver manda. El mazo de balas es un tambor de latón de 6 recámaras en el centro de la mesa, que gira con cada revelación.
4. Leer en un segundo. Rojo = ataque, turquesa = defensa, oro = rápida. Solo brillan las cartas que se pueden jugar en ese momento; las demás se apagan.

**Paleta**

| Nombre | Color | Uso |
|---|---|---|
| Noche | #160907 | fondo |
| Madera | #5B3420 → #2E170D | borde de la mesa (degradado vertical) |
| Paño | #6B1C1A → #2A0909 | superficie (radial, más claro al centro) |
| Pergamino | #F3E6CF | texto principal |
| Pergamino apagado | #E8D6B8 / #C9B391 | texto secundario |
| Latón | #E8B84A | cartas rápidas, foco, fase activa, borde de tu retrato |
| Pólvora | #E0563F (botón #D8402A → #8E1D14) | ataque, objetivo, botón principal |
| Turquesa | #4FB8C9 | defensa |
| Veneno | #4FBF6A | estados |
| Hielo | #7FD3FF | congelado |

**Tipografía** (las dos son Google Fonts con licencia OFL; descargar los .ttf a `Content/HookOrCrook/Fonts/`)
- Pirata One: títulos, nombres de carta y de personaje, botón principal.
- Barlow Condensed 500/600/700: interfaz, textos de reglas y etiquetas. Mínimo 36 unidades (15 px a 1600 de ancho).
- InterstateBlackCompressed deja de usarse en la mesa.

## Arte entregado

En `SourceArt/Redesign/Characters/`:
- `T_Char_<nombre>_Full.png`: figura de cuerpo entero sin fondo (gatlia, lecler, outlaw, tmat8, veyra). Están recortadas de las láminas de concept art, así que miden unos 1000 px de alto. Sirven para la etapa 2; para verse nítidas a 4K hay que generarlas de nuevo a 2048 px o más (pendiente de arte).
- `T_Char_<nombre>_Bust.png`: busto para retratos y miniaturas.

Arte que ya existe y se reutiliza: las ilustraciones nuevas de cartas (`Board Games/Hook or Crook/by my assets - new/new_images/`), el dado, las fichas de estado y el logo.

Elenco: los 5 personajes pintados reemplazan a los retratos circulares de los bots en la mesa. El pistolero de Outlawed se llama **Jesse Hook** (elegido por el usuario el 15/12/2026; hasta entonces se mostraba "[Nombre pendiente]"). Los personajes son solo imagen y no cambian las reglas.

## Etapa 1: mesa y ambiente

- Fondo: degradado radial #3A1D14 (arriba al centro) → #1C0E0A → #0D0706.
- Ventana en arco: x 1272, y −96, 1296 × 960, esquinas superiores con radio 648, marco de madera #2A1710 de 34 unidades, interior degradado #2B0F12 → #7A2A18.
- Luna: círculo de 528 en x 1656, y 96, radial #FF7A4A → #D23A22 → #8E1D14, con brillo exterior #C0331F al 40 %.
- Montañas: silueta #1A0B0A en la base de la ventana (y 528 a 864).
- Lámparas: dos brillos radiales #FFB35A al 33 %, de 720 de diámetro, en x 360 y x 2760, y −24.
- Mesa: elipse de madera x −336, y 936, 4512 × 1968; paño adentro con 58 de margen; una línea dorada discontinua #C9973A al 33 % a 72 del borde del paño.
- Puede ser 3D (malla + materiales) o dibujo en Slate. Lo que importa es que los rivales queden detrás del borde y las cartas por delante.

**Lista para aprobar:** la mesa ocupa los dos tercios inferiores, la luna queda centrada detrás del rival del medio y no queda gris plano a la vista.

## Etapa 2: rivales

- Cada rival es su figura `_Full` de pie detrás de la mesa, con la base oculta por el borde. Altura entre 1250 y 1390 y un poco de variación para que no parezcan clonados. Sombra paralela negra (desplazada 48 hacia abajo, desenfoque de 72).
- Asientos según la cantidad de rivales, repartidos en arco entre x 480 y x 3360:
  - 1 rival: centro.
  - 3 rivales: izquierda, centro, derecha (como en el concepto).
  - 5 rivales: el arco se abre de x 300 a x 3540 y las figuras se achican hacia los lados (centro 90 %, intermedios 86 %, extremos 80 %) para que no se tapen (ajustado el 15/12/2026; antes solo los extremos al 85 %).
- Placa de cada rival sobre el borde de la mesa (y 970), centrada bajo la figura: fondo #1B0D09 al 90 %, borde #7A5A2E, radio 14, relleno 24 × 43. Lleva:
  - el nombre en Pirata One de 67;
  - 4 casillas de herida (círculos de 38, vacíos con borde #8A6A3E o llenos en #C2321F con un aro interior oscuro, como un agujero de bala);
  - "N cartas" en Barlow 600 de 41;
  - debajo, la ficha del estado si la tiene (píldora con icono: ENVENENADO verde, CONGELADO hielo, NO TARGET latón).
- Objetivo elegido: la placa pasa a fondo #2A0B08, borde #FF4A32 de 5 y brillo rojo, con "OBJETIVO" encima (Barlow 700 de 34, espaciado amplio, #FF8A70). La figura recibe un contorno rojo suave.
- ~~Flecha de objetivo~~: reemplazada el 16/12/2026 por las mirillas de la sección "Mirillas de objetivo".
- Rival eliminado: la figura en gris al 50 % de brillo y la placa con "ELIMINADO".
- Turno de un rival: su placa con borde latón y la figura un poco más iluminada.

## Etapa 3: centro de la mesa

- **Tambor de revólver** (el mazo de balas): disco de 360 en x 1440, y 1200, latón radial #E9C272 → #A77A2C → #5E3F14, con 6 recámaras oscuras de 86 alrededor y el número de balas restantes en el centro (Pirata One de 91, #2A1608). Debajo, "MAZO DE BALAS" (Barlow 700 de 36, #E8C98A). Al revelar una bala, el tambor gira 60° en 0,35 s. Clic en el tambor = revelar, igual que el mazo actual. La recarga del mazo hace que el tambor gire una vuelta completa.
- **Descarte de balas:** la última bala boca arriba en x 1896, y 1210, 250 × 350, girada −4°, con "Última: <nombre>" debajo.
- **Dado:** en x 2232, y 1296, ancho 187.
- **Descarte de acciones:** pila pequeña al lado derecho del dado. Al hacer clic, abre el explorador de descartes de siempre.

## Etapa 4: tu lugar, la mano y la acción

- **Tu retrato:** círculo de 480 en x 86, y 1536, con tu busto, borde latón de 14 y aro exterior oscuro. Debajo, el nombre (Pirata One de 62) y "· TÚ" en latón. A la derecha (x 600, y 1896), tus 4 casillas de herida y "N de 4 heridas".
- **Carta en mano:** 360 × 509 con el arte a sangre completa, borde de 10 con el color del tipo (ataque #A8321F, defensa #2F6D78, rápida #8A6A2A) y radio 24. Arriba, una franja oscura (degradado #0D0604 al 95 % → transparente) con el nombre (Pirata One de 48) y el tipo (Barlow 700 de 31, espaciado amplio, en el color del tipo). El nombre va arriba porque la parte de abajo de la mano queda fuera de la pantalla.
- **Abanico:** las cartas asoman desde abajo (y 1730 a 1780). Las jugables suben unas 220 con hasta 6 cartas en la mano; desde 7 la subida baja de forma gradual (22 menos por carta) hasta un mínimo de 90 con 11 o más. Ninguna carta levantada tapa el rótulo del tambor ("MAZO DE BALAS" / "RECARGAR EL TAMBOR") ni el hueco de "Última: …": cada carta sube como mucho hasta el borde inferior de esa franja (y 1632, x 1460 a 2200), con un mínimo de 90 para que se note que es jugable. Llevan borde latón #FFCF6A y brillo. Las no jugables, en defensa o en respuesta, se apagan (gris al 85 % y brillo al 45 %). Se mantiene la lógica actual del abanico (paso y rotación), cambia solo el aspecto.
- **Panel de acción:** x 2976, y 1536, ancho 768. Arriba, la fase (Barlow 700 de 36, latón, por ejemplo "PREPARAR EL DISPARO"); después una instrucción de una línea (Barlow de 48); el botón principal de 173 de alto ("¡Disparar!", Pirata One de 91, degradado pólvora con sombra inferior #4A0D08); y uno secundario de 106 ("Cambiar objetivo", "Pasar", según la fase).
- **Barra de turno:** arriba a la izquierda (x 77, y 58), "Turno N" en Pirata One de 106 y "Tu ataque" o "Turno de <nombre>" en latón. Debajo, las fases como pastillas (INICIO, OBJETIVO, PREPARAR, DISPARO, DEFENSA), con la activa en latón y el resto apagadas.
- **Arriba a la derecha:** botones de historial y menú de 115 × 115 con icono de trazo.
- **Paneles de lectura (añadido en la verificación):** nunca tapan a los rivales ni a la mesa. El historial completo se abre en la columna izquierda (x 40 a 760, y 300 a 1500; desde el 15/12/2026 desde "Ver todo" del registro o el botón de arriba a la derecha, y tapa al rival del extremo izquierdo solo mientras se lee). El detalle de carta (al pasar el cursor o con la carta seleccionada) y la pila de acciones pendientes usan la franja derecha (x 2976 a 3776), desde debajo de la placa de rival más baja que caiga en esa franja hasta y 1888 (el panel de acción quedó pegado al borde inferior el 12/12/2026). Con la carta seleccionada, el estado ("Lista para jugar." o el motivo) va al pie del detalle. El menú de pausa usa la paleta del saloon, Pirata One y Barlow Condensed.
- Se eliminan los textos sueltos actuales ("Historial +", los contadores sobre los mazos, las indicaciones pequeñas de la derecha).
- **Registro a la izquierda (15/12/2026):** las últimas jugadas, sin fondo, entre las placas y tu retrato (x 60 a 1180, y 1306 a 1516), con la cara del objetivo de cada acción. Encima, la pestaña "REGISTRO" con flecha (mostrar u ocultar; tecla L) y "Ver todo" (historial completo en la misma columna; se cierra con "Cerrar", Esc o L). Visible por defecto; el estado se guarda entre partidas. Se oculta solo en defensa, duelo de espectador, impacto, victoria y explorador de descartes.
- **Panel de acción limpio (15/12/2026):** sin el rótulo de fase (ya está en la barra de turno). Si esperas a otro, solo el botón "Esperando a <nombre>…"; si decides tú, la instrucción concreta encima del botón. La elección en la mano (Shocker!, Guns Down, Second Wind) conserva el nombre de la carta como rótulo.

## Etapa 5: momentos de cámara

**Ventana de defensa** (cuando la bala te apunta a ti):
- Fondo: radial #4A1210 → #0A0404, cruzado por dos franjas diagonales rojas a −8°.
- Tu figura, grande a la izquierda (x 144, altura 2064). El atacante, espejado a la derecha (x 2592, altura 2160) con brillo rojo.
- Arriba, "¡<atacante> te dispara!" (Pirata One de 173, con sombra roja) y "TURNO N · VENTANA DE DEFENSA".
- La bala revelada grande al centro (768 × 1056, girada −3°) con su nombre y su efecto (desde el 15/12/2026 con el estilo nuevo de las cartas de bala; ver abajo). Debajo, chips con el tipo de daño y qué la detiene: BLOQUEAR, ESQUIVAR, REDIRIGIR.
- La mano en fila: solo suben y brillan en turquesa las cartas que sirven contra esa bala.
- Panel a la derecha con un temporizador circular y el botón "Recibir 1 herida".
- Entra en 0,3 s y sale volviendo a la mesa cuando la bala se resuelve.

**Cambios del 22/12/2026 (pedidos por el usuario):**
- **@#$%! es una bala más.** Se presenta con la misma escena, admite cartas rápidas antes de estallar (incluida Sleight of Hand) y, cuando todos pasan, hiere a la vez a todos los que no estén congelados (`Explode` en `DuelActions.inl`). No corta los efectos pendientes, no sale del juego y vuelve a barajarse con las demás. Los supervivientes pueden responder con Purrfect Payback y el objetivo principal recibe NO TARGET como con cualquier otra bala. La explosión se ve sobre la mesa.
- **La escena de la bala desemboca en el duelo:** la carta vuela a su sitio mientras el fondo se disuelve sobre la mesa ya acercada. Miss! y @#$%! bajan a la pila de descarte.
- **Tu mano se ve siempre** en la escena de la bala y en cualquier duelo: brilla lo que puedes jugar ya, a todo color lo que podrás jugar en este disparo y apagado lo que no sirve.
- **Las cartas anuladas por Outlawed** se quedan en la cadena, en gris y con el sello "ANULADA".

- **La cadena se queda en juego hasta el final** (`ChainUi.inl`): el motor descarta cada carta al resolverse, pero la mesa la retiene. Al acabar la cadena, todas se juntan en abanico y saltan una tras otra a la pila; en el duelo la bala hace lo mismo hacia la suya. Si el descarte se baraja antes, lo retenido vuelve al mazo con las demás. Los rivales no disparan hasta que las cartas han llegado.
- **La cadena sustituye al recuadro "Acciones pendientes"** (`TableRowUi.inl`): sobre el botón, en un fondo negro, se ven solo las cartas jugadas, pequeñas, y encima de cada una la cara de quien la jugó. Al pasar el ratón por una se lee su efecto y se marca a quién apunta. Si miras una carta de tu mano, la cadena se encoge y se aparta sin desaparecer.
- **Elegir objetivo:** el aviso pequeño que tapaba la placa del rival del centro es ahora un título grande en Pirata One, entre los rivales y los mazos (`DrawAimTitle`). Sirve también para las cartas que piden objetivo.
- **Aura del que se defiende:** en el duelo el atacante lleva contorno rojo y el defensor azul, igual que el borde de sus placas. Si el defensor cae, se apaga.
- **La misma mano en la mesa y en la defensa** (`MomentsUi.inl`, 23/12/2026): al revelar la bala y en el duelo la mano es el mismo abanico, en el mismo sitio y con las mismas caras; la ficha y los botones también son los de la mesa. Los descartes que pide una carta en pleno disparo (Guns Down, Second Wind) se eligen ahí mismo. Prueba: `moment_discard`.
- **Cuándo se ve tu mano** (`MomentsUi.inl`, 23/12/2026, pedido del usuario): encima de toda pantalla en la que juegas o decides (mesa, defensa, duelo ajeno, ventana de descartes y de elegir carta). La cubren la escena que revela la bala y lo que ya no es jugar: pausa, ayuda, victoria y menús. `DrawHandRow` pinta la copia al final de `OnPaint`. En las ventanas de descartes y de elegir carta la mano baja a su reposo (borde en y 1733) y la ventana se encoge con `ModalGeometry` para terminar antes de y 1710.
- **Ayuda de cada carta** (`HelpUi.inl`): al mirar una carta de tu mano, el pie de su ficha dice "Si la juegas ahora" con lo que pasaría en esa situación, o "Ahora no puedes" con el motivo y cuándo sí. En el duelo sale en la misma ficha. No revela nada oculto. La prueba `help_all` compara las 17 cartas en 7 momentos con el reglamento.
- **Turno anterior** (`RecapUi.inl`): al empezar un turno, un cuadro sobre el botón resume el anterior (quién, qué balas, contra quién y qué pasó). Se quita cuando alguien juega o dispara; no detiene la partida.
- **Velo del duelo:** un plano 3D oscurece la mesa, el tambor, el dado, los mazos y los testigos. Las dos figuras del duelo se compensan para conservar su luz.
- **Ritmo:** una sola espera por carta en vez de una por jugador, turnos ajenos más ágiles, "Velocidad de la partida" en Opciones y en la pausa, y atajos al quedar eliminado (`PaceUi.inl`).
- **Pruebas nuevas:** `chain_hold`, `chain_recycle`, `pace_card`, `pace_answer`, `out`, `out_end`.

**Impacto de @#$%! (retirado el 22/12/2026, ver arriba):**
- El arte de la carta a pantalla completa, oscurecido en los bordes.
- "@#$%!" en Pirata One de 528 con brillo naranja; debajo, "Todos los que no estén congelados reciben 1 daño inevitable".
- Fila con el retrato de cada jugador y su resultado (−1 en rojo, 0 en hielo si está congelado, gris si queda eliminado).
- Al pie, "La cadena termina y esta bala sale del juego".
- Reemplaza o envuelve al prototipo actual de explosión animada (se puede mantener la animación de partículas por encima).

## Etapa 6: pantallas fuera de la mesa

**Menú principal:**
- Cielo #2A0C0E → #5A1A17, luna grande a la derecha y los 5 personajes de pie sobre una loma.
- A la izquierda, panel oscuro con degradado lateral, el logo (ancho 456), el lema "Un saloon al borde de la galaxia. Una bala para cada uno." y los botones:
  - "Jugar contra bots" (principal, pólvora)
  - "Partida con amigos" con la etiqueta PRÓXIMAMENTE
  - "Pistoleros"
  - "Cómo se juega"
  - "Opciones" (activo desde la etapa 7: "Cámara de duelo")
- "BETA · REGLAMENTO V0.8" al pie.

**Elige tu pistolero** (antes de cada partida):
- El personaje elegido de cuerpo entero a la izquierda, con su nombre grande y una línea de descripción.
- Aviso: "El pistolero es tu imagen en la mesa: no cambia las reglas ni las cartas."
- Fila de 5 bustos para elegir.
- Panel "Preparar la mesa" con:
  - RIVALES 1–5;
  - DIFICULTAD DE LOS BOTS (Fácil, Normal, Difícil);
  - un resumen ("N jugadores · mano inicial de 5 o 4 cartas");
  - el botón "Sentarse a la mesa".
- Reemplaza al menú de configuración actual. Los bots toman al azar los personajes que no elegiste.

**Fin de la partida:**
- La figura del ganador grande al centro, con la luna detrás.
- Arriba, "EL ÚLTIMO EN PIE" o "LA ÚLTIMA EN PIE" y el nombre en Pirata One de 230. Si nadie sobrevive: "EMPATE".
- Panel "Orden de caída" con un busto en gris de cada eliminado y qué lo eliminó, tomado del registro de la partida.
- Botones "Otra ronda", "Volver al menú" y "Ver el registro de la partida".

## Etapa 7: duelo como espectador (añadida el 13/12/2026)

El usuario aprobó que el duelo a pantalla completa se vea en todos los disparos, no solo cuando la bala le apunta a él. Referencia: el artboard "Duelo como espectador" del lienzo, junto a "Ventana de defensa".

**Cuándo aparece:** en la fase Defensa de cualquier bala cuyo objetivo no seas tú: un bot defendiendo, el daño secundario de Bite the Dust!, una redirección o una bala extra de High Noon. Si el objetivo eres tú, se usa la ventana de defensa de la etapa 5, que no cambia.

**Composición:** la misma de la ventana de defensa, más liviana.
- **Figuras:** el defensor a la izquierda (x 96, altura 1824, brillo al 90 %) y el atacante espejado a la derecha (x 2712, altura 1920, contorno rojo más suave). El atacante es el `EffectSender`, igual que en la etapa 5.
- **Franjas de cine:** negras, de 134 de alto, arriba y abajo. Marcan que es un momento de cámara.
- **Fondo:** radial más apagado que el de defensa (#3A1512 → #1A0A08 → #0A0404) con una sola franja roja a −8° al 40 %.
- **Títulos:** "TURNO N · ESTÁS MIRANDO" (Barlow 700 de 41, #D9B48A) y, debajo, "<atacante> dispara a <defensor>" en Pirata One de 144. En las variantes se adapta el texto: "<defensor> recibe la mordida", "<X> desvía el disparo a <Y>".
- **Bala revelada:** al centro, más chica que en defensa (624 × 864, girada −3°), con su nombre y su efecto.
- **Estado del defensor:** debajo de la bala, una píldora con puntos animados, "<defensor> elige su defensa". Cuando el defensor juega una carta, la píldora pasa a "<defensor> juega <carta>" con la miniatura de la carta.

**Fila de objetivos:** solo cuando la bala tiene más de un objetivo (Bullseyes, Trick Shot, redirecciones o daño secundario). Va en un panel arriba a la derecha (x 2832, y 202, ancho 720) con el retrato y el orden de cada uno: el que se defiende ahora con aro rojo y "defendiendo ahora", los que esperan atenuados con el motivo ("por Bullseyes · espera"), y los ya resueltos con una marca y el resultado (−1, bloqueó, esquivó, desvió). El duelo no se cierra entre objetivos: cambian las figuras y la fila avanza.

**Tu panel de respuesta:** abajo al centro (x 960, y 1570, ancho 1920).
- Lleva tu retrato en círculo con aro latón y el rótulo "PUEDES RESPONDER CON".
- Muestra en grande solo las cartas que puedes jugar en ese momento según el motor (Outlawed, Doc's Remedy, Guns Down; Sleight of Hand solo en la ventana de revelación), con borde latón y brillo. El resto de tu mano va en miniatura y apagada.
- Botón dorado "Responder" (degradado #E8B84A → #A77A2C, texto #1B0D09 en Pirata One). Al pulsarlo se abre la mesa normal con tu mano para jugar la carta, como en una respuesta de hoy. El duelo vuelve al resolverse tu carta.
- Si no tienes ninguna carta jugable, el panel muestra solo "Sin respuestas posibles" y la barra.

**Avance automático:** debajo del panel, una barra latón con "Sigue solo en N s" y un botón "Saltar". Esta barra reemplaza al aviso de avance asistido mientras el duelo está abierto, y usa el mismo temporizador y la misma lógica de prioridad de hoy (`UiAdvancePolicy`). El clic en "Saltar" o cualquier tecla equivale a pasar.

**Opción "Cámara de duelo"** en el menú de Opciones y en la pausa, con tres valores:
- "Siempre": todos los disparos, el valor por defecto.
- "Solo cuando me afecta": solo la ventana de defensa de la etapa 5, como estaba antes de esta etapa.
- "Rápida": el duelo de espectador dura la mitad y sin entrada animada.

Se guarda entre partidas.

**Ritmo:** entrada y salida de 0,3 s, igual que la defensa. Entre dos objetivos de la misma bala solo cambian las figuras (fundido de 0,2 s), sin cerrar el duelo. Con @#$%!, el duelo no se abre: va directo a la pantalla de impacto.

**Pruebas:** escenarios QA nuevos, todos con passed=1, más HookOrCrook.* 33/33 sin tocar el motor de reglas:
- `spectator_basic`: un bot dispara a otro y se pasa sin responder.
- `spectator_respond`: respondes con Outlawed.
- `spectator_multi`: Bullseyes con dos objetivos.
- `spectator_setting`: con "Solo cuando me afecta" el duelo no aparece.

**Nombre del protagonista:** el pistolero de Outlawed es "Zhakid" (16/12/2026; antes "Jesse Hook").

## Cartas de bala (15/12/2026)

Mismo lenguaje que las cartas de acción: el arte llena la carta, con un borde de 10 del color de su categoría y radio 24. Abajo, una franja oscura con el nombre (Pirata One) y la categoría (Barlow Condensed 700 espaciada, en su color). Arriba a la derecha, una ficha negra con dos balas blancas. Encima del nombre, a la izquierda, el icono de efecto de la carta original, en blanco sobre una ficha negra (y su burbuja en Bite the Dust!, Rattlesnake! y Freeze!). El usuario pidió conservar los iconos en blanco y negro por contraste. El rótulo va abajo porque las balas siempre se ven enteras.

- **Categorías** (borde / rótulo y brillo):
  - daño normal #A8321F / #E0563F: Eat Lead!, Bite the Dust!, Rattlesnake!;
  - daño perforante #6E1A2E / #E05A7A: To the Bone!;
  - daño inevitable #B4471A / #FF8A3A: @#$%!;
  - estado #2F6E8E / #7FD3FF: Freeze!;
  - curación #2E7A44 / #4FBF6A: Lucky Break!;
  - sin efecto #5A4A38 / #C9B391: Miss!;
  - robar carta #8A6A2A / #E8B84A: Reload!;
  - descartar carta #5E4072 / #B98AE0: Shocker!.
- **Carta de mesa** (`T_Bullet_XX`, 560 × 800): sin el texto del efecto. La usan la carta 3D (revelación y descarte de balas) y la elección de bala.
- **Cara grande** (`T_BulletFace_XX`, 928 × 1216 con margen de 80): con el efecto y un brillo del color de su categoría. La usan la ventana de defensa, el duelo de espectador, el explorador de descartes y las acciones pendientes.
- **Sin cambios:** el reverso, el tambor y la explosión ilustrada de @#$%!.
- **Origen:** `Scripts/generate_redesign_bullets.py` y `Scripts/apply_redesign_bullets.py`, con el arte de `new_images`; no hizo falta arte nuevo.

## Mirillas de objetivo (16/12/2026)

El usuario pidió reemplazar la flecha de objetivo por mirillas sobre los personajes, manteniendo la estética del saloon. Referencia: el artboard "Mesa de juego · tu turno" del lienzo.

**Se quita:** la curva roja discontinua que va de tu retrato a la placa del objetivo, en la mesa y en cualquier otra pantalla donde aparezca. Si algún rival (bot) apunta, tampoco se dibuja flecha.

**Mirilla del objetivo** (dibujada encima de la figura, por delante de todo menos de la mano y los paneles):
- **Posición:** centrada en el pecho de la figura, a un 30 % de su altura visible desde la cabeza. Diámetro 480 (unidades de 3840 × 2160); en los asientos lejanos con 5 rivales, el 85 %, igual que la figura.
- **Capas, de afuera hacia adentro:**
  - un aro latón #E8B84A discontinuo (grosor 5, trazos de 17 y huecos de 22) al 85 %;
  - un aro pólvora #FF4A32 de grosor 12 a un 78 % del radio;
  - cuatro trazos en cruz pólvora (grosor 10, puntas redondas) que entran desde el borde y se cortan antes del centro;
  - un aro interior pólvora de grosor 6 a un tercio del radio;
  - una cruz fina pergamino #FFF1D6 junto al centro y un punto central del mismo color;
  - cuatro muescas triangulares latón en las diagonales.
- **Brillo:** rojo suave alrededor (como el halo del botón principal) y una sombra oscura fina para que se lea sobre fondos claros.
- **Movimiento:**
  - Al fijar el objetivo, la mirilla entra desde 1,4 veces su tamaño con el aro latón girando 90° en 0,25 s y se asienta.
  - Mientras esté fija, el aro latón gira despacio (una vuelta cada 12 s) y el aro rojo late suavemente (escala 1,00 a 1,03, 1,6 s).
- La figura del objetivo pierde el contorno rojo fuerte de la etapa 2 y queda con un halo rojo leve. La placa sigue con borde rojo y "OBJETIVO".

**Mirillas de los otros objetivos posibles** (solo mientras eliges objetivo, o con el cursor sobre "Cambiar objetivo"):
- Sobre cada rival que se puede elegir hay una mirilla pergamino #F3E6CF al 45 %, de diámetro 288: un aro discontinuo y cuatro trazos en cruz, sin rojo ni amarillo, para que no se confunda con las mirillas de objetivo.
- Al pasar el cursor por encima de un rival, su mirilla pasa a la versión roja completa, sin el giro de entrada. Al hacer clic, queda fija.
- Los rivales que no se pueden elegir (No Target, congelados, eliminados) no llevan mirilla.

**Objetivos secundarios en amarillo** (pedido del usuario, 16/12/2026):
- El objetivo principal lleva siempre la mirilla roja grande. Los objetivos secundarios (los que agregan Bullseyes o Trick Shot, y quien recibe el daño dirigido de Bite the Dust!) llevan la mirilla amarilla.
- **Mirilla amarilla:** amarillo #FFD23F, al 75 % del tamaño de la principal (360). Lleva un aro exterior pergamino discontinuo al 60 %, un aro amarillo de grosor 14, el aro interior y cuatro trazos en cruz amarillos, un punto central pergamino, sin muescas y con brillo amarillo #FFC21A.
- **Movimiento:** entra igual que la roja (desde 1,4 veces, 0,25 s) en el momento en que la carta agrega a ese objetivo, sin giro continuo y con un latido más lento (2 s).
- **Placa:** la del objetivo secundario pasa a borde amarillo #FFD23F de grosor 5, fondo #241A06 y brillo amarillo, con el rótulo "OBJETIVO 2 · <carta que lo agregó>" (o 3, 4…) en Barlow 700 de 34, #FFE07A.
- Cuando le toca defenderse a un secundario, su mirilla no cambia de color: el orden ya se ve en la fila de objetivos del duelo.
- Si el objetivo pasa a ser otro (Return to Sender o una redirección), la mirilla salta a la nueva figura en 0,2 s.

**Cuando el objetivo eres tú:** no se dibuja mirilla sobre ti en la mesa. La ventana de defensa ya lo deja claro.

**Duelo de espectador y ventana de defensa:** no llevan mirilla. Ahí la composición frente a frente ya dice quién dispara a quién.

**Pruebas:** escenarios QA:
- `reticle_target`: fijar un objetivo, comprobar que hay mirilla y que no hay flecha;
- `reticle_choose`: en la fase Objetivo hay mirillas latón solo sobre los rivales elegibles;
- `reticle_multi`: Bullseyes con dos objetivos; el principal con mirilla roja y el segundo con amarilla y placa "OBJETIVO 2 · BULLSEYES".

Todas con passed=1, más HookOrCrook.* 33/33, sin tocar el motor de reglas.

## Pendientes visuales (repaso del 15/12/2026)

- **Cerrados:** nombre del forajido (Jesse Hook); reparto provisional de personajes (en el juego los bots siempre salen del sorteo de "Elige tu pistolero"; el orden fijo solo queda para los escenarios QA); figuras solapadas con 5 rivales; este documento puesto al día.
- **Abierto, a la espera de arte:** las figuras `_Full` miden unos 1000 px de alto y en el duelo a pantalla completa se dibujan a 1824–2160 de alto, así que se ven blandas. Hacen falta versiones de 2048 px o más; reescalarlas no añade detalle.
- **Decidido no hacerlo** (cambiarían reglas): temporizador en la ventana de defensa y botón "Cambiar objetivo". Con 5 rivales uno repite tu personaje, por decisión del 12/12/2026.

## Fuera de alcance de v1

- Partidas de 7 a 10 jugadores (el motor llega a 6).
- Multijugador online.
- Arte nuevo de reversos de carta (el reverso amarillo actual sigue mientras tanto).
- Música y sonido nuevos.

**Nombres de los personajes (16/12/2026, elegidos por el usuario):** Gatlia → **Carina** (la gata), Veyra Calder → **Feliciti** (vaquera), TMat8 → **FILO** (robot), Jesse Hook → **Zhakid** (vaquero rubio). Lecler se queda. Solo cambia el nombre que se muestra (`CastInfo` en `RivalsUi.inl`); las claves internas (`gatlia`, `veyra`, `tmat8`, `outlaw`) siguen igual porque apuntan a las imágenes de las figuras. Las menciones antiguas en este documento y en TABLE_UI.md quedan como registro histórico.
