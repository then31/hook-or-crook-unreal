# table_ui — referencia visual

Fuente: https://www.figma.com/design/8TJuQe648vKyoAKABOfGkH/Hook-or-Crook?node-id=1163-449
Sincronización manual: 26 de septiembre de 2026. Lienzo de diseño: 3840 × 2160.

La escena MainTable abre con el fondo, dado, mazos, contadores 14/63, espacios vacíos y cinco cartas del diseño. El contador de acciones sigue representando el estado visual de Figma; el de balas refleja las cartas restantes del mazo interactivo.

Las cinco cartas son actores independientes con selección y elevación al pasar el cursor. No existe límite de mano. Las manos extensas se recorren con la rueda o las flechas. Para probar 40 cartas, añadir -HookPreviewCards=40 al lanzamiento. La vista anterior de controles está disponible con -HookDebugUI.

En la vista limpia: clic selecciona, clic fuera o Escape cancela. La prueba de jugar una carta mantiene las teclas 1–5 para rival y Enter para confirmar. No implementa efectos ni multijugador.

Los recursos originales descargados de Figma están en SourceArt/TableUI/assets. Los componentes preparados para Unreal están en SourceArt/TableUI/rendered. No se usa una captura de la pantalla como interfaz. Las posiciones están en Source/HookOrCrook/TableUi.h y Scripts/import_table_ui.py. La tipografía original está incluida en Content/HookOrCrook/Fonts.

Se guardó una copia anterior en Saved/Backups/BeforeTableUI_20260926_113445. Compilación correcta; pruebas SelectionAndConservation y LargeHand correctas, informe en Saved/TableUITests. Revisión visual realizada a 1440 × 810.

## Dado funcional — 26/09/2026

Clic izquierdo en el dado para lanzar. Después de enfocar la mesa, Espacio también lanza. La animación dura 1,15 segundos y bloquea nuevos lanzamientos durante ese intervalo. La cara superior visible indica el resultado y la etiqueta muestra ÉXITO o FALLO.

El dado tiene seis caras equiprobables: dos marcadas opuestas y cuatro vacías (éxito 1/3). Se sortea una sola vez; la animación no vuelve a sortear. Es un objeto 3D con animación controlada, no una simulación física de azar. Conserva la posición del elemento original de table_ui, que se oculta al iniciar el juego.

Las caras originales están en SourceArt/Dice. HookDiceActor ofrece Roll y el evento OnRolled(Face, bSuccess) para enlazar posteriormente cartas y reglas. Actualmente es un lanzamiento local de prueba: todavía no resuelve efectos de cartas ni está sincronizado por red.

Pruebas automatizadas: las seis orientaciones muestran la cara correcta; solo hay dos caras marcadas; se rechazan caras inválidas y lanzamientos durante animación; cada tirada finaliza una sola vez incluso con un salto de tiempo. La interacción de cartas anterior también pasa sus pruebas.


## Revelar balas con clic — 26/09/2026

Clic en el mazo de balas (izquierda del espacio central) revela la siguiente carta con una animación de 1,05 segundos. El contador se descuenta una sola vez y los clics adicionales durante la transición se ignoran. La versión mini ocupa el área central de descarte de balas (410,4 × 590,625 unidades de diseño).

El mazo contiene 14 cartas físicas: cinco Eat Lead y una de cada otra bala, barajadas al iniciar. Cada bala entra al descarte al terminar su revelación; la nueva queda encima de las anteriores. Al llegar a cero, el siguiente clic baraja las 14 reveladas y roba una, dejando 13. Este es un visor local de revelaciones: no aplica daño, estados ni la retirada especial de @#$%!; esa retirada se conectará al resolver sus efectos.

Archivos: BulletDeckState.h, BulletDeckTests.cpp, HookTableController y TableUi.h. Arte original copiado sin modificar a SourceArt/Bullets y registrado por el número [face,N] del nombre original (Bullet_00 corresponde a face,1). Importación reproducible: Scripts/import_bullets.py.

Verificado en pantalla con revelaciones sucesivas. Las cuatro pruebas HookOrCrook pasan; RevealAndRecycle comprueba 70 revelaciones, cantidades por tipo, contador cero, reciclaje, bloqueo de doble clic y conservación de las 14 cartas. Informe: Saved/BulletTests.


## Balas mini y descarte central

Se usan los diez PNG originales de by my assets/mini, copiados sin modificar a SourceArt/BulletMini. El importador de balas usa esta carpeta; SourceArt/Bullets conserva el arte completo anterior.

La carta revelada permanece como la carta superior de Discard al finalizar la animación. Los actores anteriores se conservan apilados y alineados debajo; se limpian únicamente al reciclar el descarte en el mazo. Posición de diseño: x=1714,8, y=784,69; tamaño=410,4 × 590,625. La prueba de 70 revelaciones comprueba también la permanencia en el descarte y que finalizar dos veces no duplica cartas. Informe: Saved/MiniBulletTests.


## Revelación 3D suave

La bala inicia con el reverso visible, asciende en arco y gira 180 grados hasta mostrar la cara mini. La posición, el giro y el tamaño se calculan con curvas suaves de tiempo normalizado. Un contorno dorado breve acompaña la llegada. La carta conserva su tamaño y pila de descarte originales. La finalización la emite el actor animado, sin temporizadores separados para intercambiar imágenes.

Referencias consultadas: Epic Keys and Curves (https://dev.epicgames.com/documentation/unreal-engine/keys-and-curves-in-unreal-engine) y ficha pública Card Material. Customizable de Fab (https://www.fab.com/listings/4c602d89-02b0-4fe0-accc-7f0368406910). Implementación propia en RevealMotion.h y HookCardActor; no se compraron ni importaron paquetes externos.

Cinco pruebas automatizadas correctas: trayectoria y caras inicial/final, muestreo a 30/60/144 FPS, descarte y reciclaje, dado y mano. Informe: Saved/SmoothRevealTests. La prueba de frecuencia verifica el cálculo de las poses, no mide el rendimiento del equipo.

## Recarga manual del mazo de balas
Al sacar la última bala se ocultan el mazo y su contador. Al completar la revelación aparece en ese espacio un botón circular con dos flechas doradas que giran. La última bala permanece en el descarte hasta pulsarlo.
La recarga devuelve las cartas boca abajo en cascada (65 ms entre cartas, unos 2 segundos en total). Al terminar se barajan las 14 cartas, se limpia el descarte y reaparece el mazo completo; no se revela automáticamente otra bala. Los clics durante revelación o recarga quedan bloqueados.
Verificación: compilación de HookOrCrookEditor correcta y cinco pruebas HookOrCrook aprobadas. RevealAndRecycle comprueba recarga manual, conservación, bloqueo de doble clic, descarte y ausencia de revelación automática.

## Rewind y shuffle
La recarga ahora tiene dos fases consecutivas. Primero rebobina las revelaciones en orden inverso, una carta cada 0,30 segundos (trayectoria y giro inversos a velocidad 3,5x). Después las cartas boca abajo se separan en dos grupos y se entrelazan en dos pasadas de barajado durante 1,65 segundos. El mazo solo se habilita y se baraja lógicamente al terminar ambas fases. Las etiquetas son Rebobinando... y Barajando...; no hay revelación automática.
Ajuste de velocidad: rewind 4x más rápido que la versión anterior; 0,075 s por carta, aproximadamente 1,05 s para las 14. Shuffle conserva 1,65 s.

## Shuffle compacto (referencia solicitada: Tabletop Simulator)
Sustituye las dos mitades abiertas por movimientos cortos independientes dentro de la pila: desplazamientos de hasta 38 unidades, giros de hasta 17 grados, leve elevación y cierre suave. Duración 0,85 s. El rewind sigue a 14x, aproximadamente 1,05 s. Es una interpretación del estilo solicitado, no una reproducción verificada cuadro a cuadro de TTS.
Referencias de efectos de cartas consultadas: https://www.youtube.com/watch?v=Alwy-TH0WzE y https://www.youtube.com/watch?v=I1dAZuWurw4 (extractos). No se copiaron assets ni código de los vídeos.
Rewind en cascada: cada carta viaja durante 0,30 s y la siguiente sale a los 0,05 s. Hasta seis cartas se solapan en movimiento; las 14 regresan en aproximadamente 0,95 s. El shuffle espera al final de la cascada.

## Dos cartas protagonistas — table_ui 1163:449 actualizado
Figma: https://www.figma.com/design/8TJuQe648vKyoAKABOfGkH/Hook-or-Crook?node-id=1163-449
Dos descartes centrales iguales de 410 x 592,635: balas en (1470,784), acciones en (1960,784). La última acción jugada ocupa el descarte derecho y persiste hasta la siguiente; la bala más reciente ocupa el izquierdo. Los mazos quedan a ambos lados, el dado encima del mazo de balas. Recursos originales descargados y compuestos por elemento en SourceArt/TableUI. Se actualizan trayectorias de revelar/rewind, botón de recarga, counters y zonas interactivas. Etiquetas de descarte visibles solo cuando están vacíos.
Verificación: importación sin errores, compilación correcta, seis pruebas aprobadas y comprobación visual de bala revelada y acción jugada simultáneas. El dado conserva su representación 3D funcional.

## Reparto inicial de acciones
La mano local comienza vacía. Un clic en el mazo de acciones reparte una sola mano inicial: 5 cartas para 2–5 jugadores y 4 para 6–10. El modo de prueba usa 2 jugadores; -HookPlayers=N configura la cantidad para esta preparación (todavía no reparte manos a rivales). Se usan las 17 miniaturas originales de SourceArt/ActionMini, cuatro copias físicas por tipo y reducción de Purrfect Payback según rulebook v0.5. El mazo se mezcla por sesión. Los IDs físicos se traducen a tipo mediante Id/4.
Las cartas salen cada 0,13 s y vuelan 0,55 s con arco y giro de dorso a frente. Las posiciones de la mano quedan reservadas durante el reparto para evitar saltos. Se bloquea jugar durante el reparto y repetir el reparto inicial. Contador real 68 → 63 en la prueba de mano local de 5 cartas. El robo de turnos y el reparto a otros jugadores siguen pendientes de la lógica de partida.
Validación: importación de 17 materiales sin errores, compilación correcta, 7 pruebas aprobadas; vista verificada antes/durante/después y clic repetido sin cartas adicionales.

## Abanico acotado y controles temporales
La mano usa active_player_hand_layout.png como referencia: cartas de 300 x 428, abanico de -30 a +30 grados, centro elevado y solapamiento progresivo. Todas las cartas permanecen en la misma zona inferior; aumentar la cantidad aumenta el solapamiento, sin un limite artificial de mano. La carta enfocada se levanta y se puede recorrer la mano con rueda o flechas izquierda/derecha.
Sombras suaves mediante M_HandShadow, ocultas durante el vuelo y fuera de la mano. Controles temporales: Repartir 5 y Repartir 10 anaden cartas con la animacion existente; Descartar mano vacia la mano y deja la ultima en el descarte. El descarte se mezcla y recicla cuando se agota el mazo para permitir pruebas repetidas. Los controles se bloquean durante el reparto.
Validacion: compilacion correcta, ocho pruebas automatizadas aprobadas (limites geometricos hasta 500 cartas y conservacion tras doce ciclos de reciclado). Verificacion visual de cinco y quince cartas dentro del mismo espacio, sombras, botones legibles, seleccion por flechas y descarte.

## Acciones: descarte persistente y recarga manual
Sustituye el reciclado automatico anterior. Repartir 5/10 usa solo el mazo disponible; si quedan menos, reparte esas cartas y se detiene. El descarte permanece intacto. Al agotarse el mazo desaparecen su imagen y contador, y aparece el boton de flechas si hay descarte recuperable. Al pulsarlo: rewind en cascada (0,30 s por carta, 0,05 s de separacion), luego shuffle compacto (0,85 s). Solo al terminar se mezclan las cartas descartadas y se habilita el mazo; no se roba automaticamente ni se modifican las cartas en mano.
Descartar mano anima todas las cartas desde su posicion actual: vuelo de 0,52 s, salida cada 0,055 s, arco y giro suave, crecimiento hasta el tamano del descarte. Conserva todos los actores apilados para el rewind posterior. Jugar una carta utiliza el mismo vuelo. Interacciones de acciones bloqueadas durante reparto, descarte y recarga.
Validacion: compilacion y ocho pruebas correctas. La prueba de mazo verifica descarte intacto, reparto parcial, recarga exclusivamente con mazo vacio, bloqueo durante animacion y conservacion de 68 cartas. Prueba visual: 10 descartadas + 58 en mano; vaciar mazo y recargar devuelve solo las 10 descartadas, mantiene las 58 en mano y deja vacia el area del descarte. Log ActionRestockPreview confirma rewind, shuffle y finalizacion.

## Abanico actualizado desde Figma 1187:17
Referencia consultada: table_ui 1163:449, active_player_hand 1187:17. Cartas dinamicas reutilizan materiales de acciones existentes. Cada carta mide 412,367 x 589,096 unidades en el diseno 3840 x 2160; cinco centros y angulos tomados de Figma (-30, -15, 0, 15, 30 grados). La zona total del abanico es x=1182..2658,403, y=1573..2342,356. El borde de pantalla a y=2160 recorta intencionalmente la parte inferior, como la mascara del diseno. Para otras cantidades se interpolan esos centros con mayor solapamiento, sin ampliar el area ni imponer limite de mano. La elevacion al seleccionar respeta el borde superior de la zona.
Verificacion: compilacion correcta y ocho pruebas aprobadas; limites geometricos hasta 500 cartas, dimensiones/centro de Figma y recorte inferior. Vista comprobada con cinco y quince cartas. Se conservan sombras, reparto, descarte y recarga.

## Rotacion coherente del abanico
Se sustituye la interpolacion entre cinco centros por un arco circular continuo de radio 940 y pivote comun (1920,2015; 2826,548). Inclinacion simetrica de -26 a +26 grados, repartida uniformemente; cada carta apunta al mismo pivote. Conserva dimensiones de cartas, centro, recorte inferior y limites del area. Compilacion correcta, prueba de limites/pivote/radialidad aprobada y verificacion visual con diez cartas.

## Contadores y consulta de descartes
Los numeros se centran por sus medidas reales dentro del circulo de 72 x 72,321, con fuente de 34 puntos. Se retiraron las dos guias centrales del fondo compuesto y se dibujan en Slate solo cuando la pila esta vacia, eliminando las lineas visibles detras de cartas transparentes o redondeadas. Importacion limitada a T_TableBackground; no modifica la escena.
Clic en cualquiera de las zonas de descarte abre un visor con carta ampliada, posicion/total, anterior/siguiente y orden mas reciente primero. Rueda y flechas recorren; Esc, Cerrar, clic exterior o clic derecho cierran. Las pilas vacias muestran un mensaje. La consulta usa una copia de los IDs, conserva duplicados y no modifica ni reordena las pilas. Se bloquea la apertura durante animaciones; el modal consume las entradas para impedir acciones en la mesa.
Verificacion: compilacion e importacion correctas; numeros centrados visualmente, ambas guias ocultas con cartas presentes, visor de balas (1 carta) y acciones (5), avance por boton y rueda, cierre por Esc y boton, contadores y pilas conservados. Materiales del mundo reutilizados mediante sus texturas originales en el visor.

## Descartes como explorador de archivos
La consulta individual se sustituye por una cuadricula de seis columnas y dos filas visibles. Cada carta fisica conserva su miniatura y posicion; acciones muestran su nombre. Las copias repetidas permanecen separadas, en orden de descarte mas reciente primero. Rueda, flechas, Subir/Bajar o clic en la barra desplazan por filas; Inicio/Fin y RePag/AvPag permiten saltos. Cerrar/Esc mantienen su comportamiento. No se abre una vista individual al pulsar una miniatura.
Compilacion correcta. Verificacion visual con 20 acciones: rangos 1-12, 7-18 y 13-20, sin perder las ultimas cartas ni alterar la pila.

## Mesa sin mensajes bajo mazos
Eliminados los textos de revelar, recargar, repartir, descartar, rewind, shuffle y Ver descarte debajo de los mazos/pilas. Los clics y botones de recarga siguen funcionando. Cada descarte muestra un circulo dorado con su cantidad real, incluso 0 vacio; balas en esquina superior izquierda y acciones en superior derecha. Los cuatro contadores comparten centrado por medida real del texto. Verificado visualmente 0/0, bala 1 y acciones 5, con compilacion correcta.

## Rivales y posiciones actualizadas desde table_ui (2026-09-28)
Se incorporan cinco puestos de rivales en arco con avatar, nombre, dorsos y contador dorado, usando los recursos originales de Figma. Los nombres y cantidades (5) son datos visuales de prueba; todavia no representan manos de IA o usuarios conectados. Con una carta seleccionada, clicar un avatar selecciona el objetivo y lo marca con un aro dorado; Enter conserva la accion de jugar.
La zona de mazos, descartes y dado baja 150 unidades del diseno; la mano baja 50. Se actualizan zonas de clic, trayectorias y posiciones de actores. Se conserva el abanico radial coherente, sus sombras y controles temporales. El fondo solo conserva guias vacias; los descartes llenos cubren su zona sin lineas visibles.
Validacion: compilacion e importacion correctas, ocho pruebas automatizadas aprobadas. Verificacion visual de reparto de cinco cartas, seleccion de rival, accion jugada (mano 4/descarte 1), bala revelada (mazo 13/descarte 1) y apertura de la cuadricula de descarte en las nuevas posiciones.

## Panel lateral de carta seleccionada (2026-09-28)
Panel a la derecha en (2860,860), 830 x 1230 unidades: miniatura, nombre, tipo, efecto y objetivo seleccionado. Se muestra solo para una carta seleccionada en mano y cambia al seleccionar otra. Textos espanoles de las 17 acciones desde godot-game/cards.json, referencia v0.5, en ActionCardInfo.h; son metadatos de presentacion.
Jugar carta reutiliza la misma funcion que Enter; conserva el requisito de objetivo del ensayo local, bloquea sin objetivo/durante animacion y envia una sola carta al descarte. Cancelar, Esc, clic derecho o cierre conservan la mano. El panel consume sus clics sin seleccionar objetos de la mesa; la consulta de descartes conserva prioridad modal.
Limite actual: no implementa fases, condiciones particulares ni resolucion de efectos. La seleccion de rival sigue siendo parte del ensayo para todas las cartas; debe sustituirse por validacion por carta al conectar las reglas.
Validacion: compilacion correcta, ocho pruebas existentes aprobadas. Comprobados en Unreal cambio de carta e informacion, boton deshabilitado sin objetivo, seleccion de rival y activacion, jugar por clic (mano 5 a 4, descarte 0 a 1), cierre tras jugar y cancelar sin modificar cantidades.

## Detalles dentro de las ventanas de descarte (2026-09-28)
El listado ocupa cuatro columnas y dos filas visibles, con desplazamiento por filas y acceso al final. A su derecha, dentro del mismo modal, un panel muestra la ilustracion, nombre, tipo/tiempo, efecto y posicion de la carta seleccionada por clic. La miniatura seleccionada se resalta en dorado; la seleccion se mantiene al desplazar y se reinicia al abrir una pila. Sin seleccion o sin cartas se muestra una indicacion contextual.
Acciones reutilizan ActionCardInfo.h. BulletCardInfo.h incorpora las diez balas desde godot-game/cards.json; el orden de las texturas Bullet_00..09 se verifico por hashes contra los PNG originales de mini. Las balas ahora muestran su nombre en el listado. Consulta de solo lectura, sin botones para jugar ni cambios en el orden/cantidad de descartes.
Validacion: compilacion correcta y prueba visual en Unreal de acciones (10 cartas), seleccion inicial, desplazamiento al final, seleccion de la carta 10, conservacion de cantidades al cerrar, reinicio de seleccion al abrir balas y detalles de Bite the Dust!. Se mantienen controles de cierre y bloqueo de las interacciones de la mesa bajo el modal.

## Primer duelo funcional local (2026-09-28)
Entrada: boton Iniciar duelo local, abajo a la derecha de la mesa de pruebas. Partida local para dos personas en el mismo PC, sin IA ni red. El panel identifica claramente el alcance de DUELO BASICO: cinco balas Eat Lead!, Steel Shield Marshal y Doc's Remedy. Se mantiene el mazo real de 68 acciones; los otros 15 efectos se pueden consultar, pero jugar esas cartas esta deshabilitado con explicacion. No representa todavia el reglamento completo.
LocalDuelState.h separa las reglas de la interfaz: reparte cinco cartas a cada jugador, roba una al comenzar cada turno, exige un objetivo rival, abre ataque, revela bala, oculta manos al transferir control, abre defensa y resuelve exactamente una vez. Steel Shield Marshal bloquea el dano normal; Doc's Remedy cura una herida propia en ataque/defensa, sin pedir un rival. A la cuarta herida descarta la mano del eliminado, declara ganador y permite nueva partida. No Target no cambia los objetivos legales en este duelo de dos jugadores. Estados y otras ventanas/efectos quedan pendientes.
LocalDuelUi.inl adapta el modelo a la mesa: un rival visible con contador real, heridas de ambos jugadores, turno/control actual, botones segun fase, confirmacion antes de mostrar la otra mano y animaciones existentes. Los controles temporales de reparto/descarte quedan deshabilitados durante el duelo. La consulta de descartes se conserva. Al agotarse las cinco balas, el siguiente disparo ejecuta rewind y shuffle antes de revelar. El reciclado de acciones conserva los IDs y tambien utiliza las animaciones; la mesa de pruebas conserva su recarga manual anterior. Volver a la mesa de pruebas limpia la partida y restablece los mazos originales.
Pruebas: diez pruebas automatizadas aprobadas, incluidas Duel.TurnDefenseAndVictory y Duel.HealingAndRecycling. Cubren reparto, robo unico, propiedad de cartas, jugador/fase legal, disparo/resolucion duplicados, defensa, curacion, eliminacion/victoria, reciclado y conservacion de las 68 cartas. Compilacion final correcta. Comprobacion visual con HookDuelSeed=15: turno 1 causa una herida al jugador 2; turno 2 Doc's Remedy la cura; Steel Shield Marshal del jugador 1 bloquea el siguiente disparo, con descartes animados y manos ocultas al cambiar control. Victoria y reciclado verificados en las pruebas de estado; no se ha recorrido visualmente una partida completa hasta victoria.

## Continuidad de manos y zonas de descarte (2026-09-28)
Se corrige la proyeccion visual de las manos: revelar la bala y mostrar el resultado ya no vacian State.Hand. En los pasos explicitos de cambio de control, la mano se mantiene en abanico con sus dorsos y cantidad real; clic/rueda/flechas no permiten inspeccionar su identidad hasta confirmar. Los frentes se conservan durante revelacion y resultado; la validacion de acciones sigue limitada a ataque/defensa.
Los descartes tienen referencias permanentes de esquina fuera del rectangulo de la carta; las lineas punteadas interiores siguen apareciendo solo vacios. La ocupacion se basa en las pilas logicas, no en una bandera global que podia invalidarse al retirar un solo actor. Retirar un actor recalcula si quedan cartas jugadas. En recarga de acciones, el descarte visual conserva su snapshot hasta terminar el rewind/shuffle, y las cartas existentes en mano permanecen; solo el nuevo robo reciclado espera al final.
Validacion: compilacion correcta y diez pruebas aprobadas. Ampliadas las pruebas de duelo con conservacion de mano al revelar/resultados, dorsos durante traspasos y carta defensiva persistente en descarte. Verificacion visual: mano de cinco dorsos antes de comenzar, bloqueo de seleccion con teclado, seis frentes durante revelacion, cinco dorsos del defensor, mano visible tras recibir dano, cambio de turno sin zona vacia, Doc's Remedy descartada y ambos descartes persistentes al siguiente disparo/traspaso. La recarga de acciones se reviso en codigo; no se agoto visualmente el mazo de 68 en esta comprobacion.

## Perspectiva fija del jugador conectado (2026-09-28)
Esta revision sustituye el intercambio de manos y las confirmaciones de cambio de persona descritos anteriormente. La interfaz conserva LocalPlayer=0 durante toda la partida: muestra siempre su propia mano, incluidos los turnos del rival, revelaciones y resultados. ViewFor entrega las cartas propias y solamente la cantidad de cartas del contrario; los controles validan la identidad local y la fase antes de modificar el juego. El puesto rival permanece fijo.
El duelo incorpora un rival automatico basico para continuar las pruebas locales. Sus cartas privadas no crean actores visibles; al jugar o descartar una carta publica se crea su representacion y se anima desde su puesto hasta el descarte. Las cartas propias seleccionadas no se pierden al actualizar el turno rival, salvo que hayan salido de la mano.
Alcance: sigue siendo una simulacion local; no implementa conexion entre computadoras, replicacion ni privacidad garantizada por un servidor. La identidad local debera asignarse desde la conexion cuando se integre multijugador.
Validacion: compilacion correcta y once pruebas automatizadas aprobadas, incluida FixedPlayerPrivacy. Verifican las vistas de ambos jugadores durante las fases de dos turnos, cantidades rivales, rechazo de acciones ajenas y conservacion de las 68 cartas. Comprobacion visual: las mismas seis cartas propias permanecen visibles durante el turno rival, su curacion llega al descarte como accion publica y el siguiente disparo abre la respuesta del jugador local sin sustituir su mano.

## Entrada de beta y partidas contra bots (2026-09-28)
El arranque muestra el menu principal, con el logo original y la ilustracion High Noon, composicion oscura/dorada y particulas sutiles. Iniciar partida contra bots abre la configuracion: 1 a 5 oponentes (2 a 6 jugadores en total), dificultad Facil/Normal/Dificil y Comenzar partida. Vs amigos y Opciones permanecen visibles y deshabilitados tanto para raton como teclado. Salir del juego cierra la aplicacion mediante QuitGame. Volver al menu limpia cartas, pilas y animaciones, incluso durante una accion automatica. Tab/flechas y Enter permiten navegar por los controles habilitados.
Retirados el widget de ensayo anterior, los botones Repartir 5/Repartir 10/Descartar mano y los argumentos de arranque HookDebugUI, HookPreviewCards y HookDuelSeed. Las pruebas automatizadas de regresion permanecen como herramientas de desarrollo, sin acceso desde la partida.
El modelo admite hasta seis jugadores con manos privadas, cantidades publicas por puesto, objetivos vivos, eliminacion a cuatro heridas, descarte de mano del eliminado, turnos que omiten eliminados y victoria del ultimo superviviente. Reparto segun cantidad: cinco cartas hasta cinco jugadores, cuatro para seis; Purrfect Payback baja a tres copias con cinco/seis jugadores. Los bots toman decisiones usando sus propias cartas y las heridas publicas. Facil omite algunas oportunidades; Normal usa defensas y curacion disponibles; Dificil prioriza objetivos heridos, bloquea antes de curar y reserva curaciones para dos o mas heridas.
Validacion: compilacion correcta, importacion sin errores y trece pruebas aprobadas. Beta.PlayerCountsAndElimination recorre partidas completas de las quince combinaciones de cantidad/dificultad hasta un ganador, con conservacion y privacidad. Beta.DifficultyPolicy comprueba diferencias de comportamiento. Comprobacion visual en 1440x810: menu/submenu, botones deshabilitados, cinco bots en Dificil, cuatro cartas iniciales propias y por rival, robo de inicio, seleccion del bot 5, disparo, respuesta y avance al bot siguiente conservando la mano local; retorno al menu y cierre real de la ventana con Salir.
Alcance pendiente: el menu y la configuracion son funcionales, pero el reglamento sigue limitado a Eat Lead!, Steel Shield Marshal y Doc's Remedy; aun faltan los otros efectos, balas especiales y conexion online. Esta entrega no es una beta del reglamento completo ni un ejecutable empaquetado.

Estado de reapertura final: tras compilar el ajuste de retorno al menu durante acciones automaticas y el texto del turno, Windows Smart App Control bloqueo UnrealEditor-HookOrCrook.dll con GetLastError=4551 (Application Control policy), evento CodeIntegrity 3077/3118 a las 18:43:34. BetaMenuReady.log registra el bloqueo. La compilacion final fue correcta; las trece pruebas y la comprobacion visual anteriores corresponden a la version previa a esos dos ajustes de UI. No se alteraron politicas de seguridad ni se dejo el juego abierto.

## Retratos de bots (2026-09-29)
Cinco retratos originales generados con image_gen, uno por puesto: cuervo forajido, pistolera, zorro tahur, marshal esqueleto y medico. PNG con transparencia exterior y marco dorado; originales y prompts en by my assets/bot_avatars, copias del proyecto en SourceArt/Bots, texturas T_Bot_00..04 en Content/HookOrCrook/Textures/Bots. BotPortraitTextures conserva referencias y TableUi selecciona por identidad del bot, independiente de la posicion del asiento. Se mantienen contadores, dorsos y zonas de seleccion.
Validacion: compilacion correcta, importacion de cinco texturas sin errores y comprobacion visual en una partida de cinco bots a 1440x810. Unreal abrio correctamente esta compilacion; no fue necesario cambiar politicas de seguridad.

## Avatares multiverso sin borde (2026-09-29)
Reemplazadas T_Bot_00..04 por revisiones sin aro dorado, manteniendo identidad y transparencia exterior: cuervo cyberpunk, pistolera espacial, zorro arcano, marshal cosmico y medico viajero del tiempo. Imagenes y prompts de edicion image_gen en by my assets/bot_avatars; versiones previas conservadas en previous_20260929_110008. Reimportacion correcta sin errores. El aro interactivo de objetivo sigue siendo un indicador de seleccion y no forma parte de los retratos.

## 2026-09-29 — Mazo completo de balas
Se elimina la restricción del prototipo a cinco Eat Lead!: se inicia con 14 cartas (5 normales y 9 especiales). Fuente de reglas: web-demo/dist/engine.js y cards.js del proyecto anterior, contrastada con Godot.
Efectos: daño normal/perforante/global, Bite the Dust con segunda elección incluso después de eliminación, veneno, congelación, curación, fallo, robar una acción y descarte elegido. El daño global se aplica simultáneamente sin respuestas y retira su carta definitivamente. No Target, robo al comienzo, ventana para Remedy y eliminación conservan las cartas. Los bots resuelven las decisiones nuevas; la vista local solo expone la mano propia.
Se mantienen reveal, descarte, rewind y shuffle. Los descartes por eliminación y Shocker se envían a la presentación física. Los estados se indican junto a los jugadores.
Validación: compilación Editor Win64 Development correcta; 15 pruebas aprobadas, incluidas 180 partidas con 2–6 jugadores y las tres dificultades. Esta entrega NO implementa los 15 tipos restantes de acciones: las acciones funcionales siguen siendo Remedy y Steel Shield Marshal. No equivale al reglamento completo.

## 2026-09-29 — Registro público de partida
Panel izquierdo con cabecera del turno actual, heridas y estados locales. Historial de los últimos 200 eventos, recientes arriba, categorías textuales y número de turno: preparación, turno, objetivo, acción, bala, robo, daño, efecto, descarte, eliminación y final. Las cartas robadas nunca se identifican. El registro se produce en las transiciones del modelo, no en Tick ni por cambios de texto de UI.
Rueda sobre el panel: historial por eventos. Mientras se consulta el pasado, la llegada de eventos conserva la posición. Clic en el panel: volver a los recientes. Cada partida reinicia el historial. La inspección de descartes conserva prioridad sobre estos controles.
Criterio visual: texto contrastado sobre fondo sólido, etiquetas además del color, líneas ajustadas al ancho; referencias: Microsoft Xbox Accessibility Guideline 101 y Game Accessibility Guidelines. Implementado en Slate para mantener la presentación existente.
Validación: compilación correcta, 15 pruebas de regresión aprobadas y revisión visual a 1440x810 de turno, robo, objetivo, revelación, daño e historial.

## 2026-09-29 — Señales visuales de turno y decisión
VisualSignals.inl: revólver dorado = dueño del turno; aro azul = jugador que debe decidir; mira coral = destinatario. Trayectoria breve al cambiar objetivo (Bite usa al elector secundario como origen). Cuatro marcas de heridas por jugador y números flotantes al cambiar; insignias de hielo, veneno y No Target con etiquetas, escudo para bloqueo, cruz para eliminación. Posiciones extremas elevadas para no invadir paneles.
Panel derecho: seis fases en dos filas, medallón propio y decisión contextual breve. Se eliminan párrafos genéricos; inspección de carta conserva efectos completos. Cartas legales usan borde dorado físico; selección y elevación mantienen su comportamiento. Feed permanece como historial público.
Verificación: compilación correcta, 15 pruebas aprobadas antes del último ajuste de espaciado/iconos, revisión visual de mesa de seis jugadores, robo, cambio de fase y trayectoria de objetivo. No se han añadido nuevas reglas de cartas. Historial sigue textual; no se implementó aún la propuesta opcional de miniaturas por entrada ni animaciones específicas para cada acción.

## Integracion visual 3D — 2026-09-29
- MainTable usa M_TableSurface3D: arte original con normal textil de Automotive Materials, rugosidad alta y emision parcial para conservar legibilidad.
- Bordes fisicos HOC_3D_Rail_* con cuero negro y metal oscuro; sombras direccionales activadas.
- RevealBullet emite NS_Spark_Burst al finalizar la revelacion, reducido a 0.22 y desplazado bajo la carta. Referencia en el constructor para incluir sus dependencias al cocinar.
- ActiveRevealFX se destruye al reiniciar, al salir y antes de otro efecto.
- Respaldo: Saved/Backups/BeforeFabIntegration_20260929_175753.
- Compilacion C++ correcta y 15 pruebas HookOrCrook aprobadas. Logs: Table3DTests.log y Table3DCook.log.

### Correccion de visibilidad de la revelacion
La rafaga Niagara importada no resulto visible en la captura desde la camara de mesa, incluso al ampliar la escala. Se sustituyo la integracion de revelacion por AHookRevealBurst: 18 destellos geometricos 3D dorados, animacion radial de 0.75 s, sin colisiones ni sombras. El actor se destruye al finalizar y al reiniciar/salir. Niagara permanece instalado para futuros efectos, pero ya no se carga como efecto de revelacion.

## Flechas y ficha de turno 3D — 2026-09-29
- AHookTableSignals presenta un tubo curvo segmentado, punta conica elevada y pulso movil. Crece durante 0.3 s y se desvanece hasta los 2.2 s.
- El ataque primario y el objetivo secundario usan su atacante real. Un cambio de atacante reinicia la indicacion aunque el objetivo no cambie.
- La ficha de turno es una pieza con borde metalico, base oscura y arte token_turn_front. Se desplaza suavemente entre asientos y se inclina al moverse.
- Las posiciones se proyectan desde las coordenadas reales del widget para adaptarse al tamano de ventana. Las piezas no capturan clics.
- Se ocultan en menus, inspeccion de descartes y fin de partida. Se destruyen al reiniciar y al salir.
- Sustituyen la flecha y el icono de turno planos. Los indicadores de heridas y estados mantienen su presentacion anterior.
- Captura de verificacion: Saved/Screenshots/Signals3D_QA.png. Pruebas: Signals3DTests.log, 15 aprobadas.

## Acciones completas y respuestas — 2026-09-30
Esta sección sustituye las limitaciones históricas del duelo básico: los 17 tipos de acciones ya tienen efecto, validación de fase y decisiones para jugador local y bots.
- DuelActions.inl: pila de acciones pendientes, prioridad y pases, Outlawed contra cualquier entrada (incluido otro Outlawed); una acción en resolución queda fuera del descarte reciclable hasta terminar sus elecciones.
- Bullseyes, High Noon, Snakebite y Trick Shot amplían las resoluciones de bala. Las adicionales de High Noon solo alcanzan al objetivo principal y no vuelven a activar los modificadores iniciales.
- Selecciones privadas para Peacemaker Peek y Quick Draw; transferencia de la misma carta física en Ruthless Negotiation. Sleight of Hand modifica la bala física del fondo y actualiza su representación pública.
- Second Wind exige dos descartes; Guns Down ofrece hasta dos a cada jugador y añade el robo extra del actor. La interfaz pagina manos extensas sin limitar su tamaño.
- Overcharge, Shield, Return to Sender y Switcheroo respetan tipo de daño y cambio de defensor. Las defensas pendientes del destinatario anterior pierden efecto al redirigir.
- Purrfect Payback abre respuestas antes del daño simultáneo y solo resuelve una vez por turno, incluso con varias copias pendientes. Bite the Dust no exige una selección imposible cuando ya no queda nadie vivo.
- Congelación dura hasta el siguiente turno del afectado, independientemente de cuántos otros jugadores actúen antes. No Target solo se concede por el impacto directo correspondiente al objetivo principal.
- DuelChoiceUi.inl: selección de objetivos o cartas con detalles a la derecha, confirmación, paginación y cancelación solo antes de comprometer la acción. El resto de las manos permanece privado.
- El dado 3D representa el resultado generado por las reglas (dos caras marcadas de seis); las decisiones esperan a que termine la animación. La tirada libre queda deshabilitada dentro de una partida.
- Se reconstruye el descarte físico después del reciclado cuando una resolución también ha producido descartes nuevos.
Validación: compilación Editor Win64 Development correcta; las 17 pruebas HookOrCrook pasan en Saved/Logs/FullActionsFinalTests.log, incluidas 180 partidas con mazo completo, 2–6 jugadores y las tres dificultades. Las comprobaciones visuales en Unreal verificaron ataque, selección de objetivos, descarte de Second Wind y respuesta pendiente; capturas ActionUI_attack/target/hand/response.png en Saved/Screenshots. La partida completa hasta victoria se verificó mediante el modelo automatizado, no mediante una sesión manual de interfaz.
Los escenarios de interfaz se ejecutan únicamente en compilaciones con WITH_DEV_AUTOMATION_TESTS mediante HookActionUiQA; no agregan controles de prueba al juego.
Respaldo anterior al cambio: Saved/Backups/BeforeFullActions_20260930/HookOrCrook.

## Integración del laboratorio de simulación — 2026-10-05
Referencia: simulation/hook_or_crook/{engine,policies,cards}.py, sus 34 pruebas y el reglamento v0.5 extraído en godot-game/rulebook-v0.5-extracted.txt. Los informes históricos y modos experimentales no se importan como reglas vigentes.

Cambios de reglas confirmados: el veneno ofrece omitir el robo sin daño o robar una carta con una herida inevitable; los estados se resuelven antes del robo normal. Doc’s Remedy puede usarse en la pausa previa. La congelación también expira tras dos turnos ajenos, contando el turno de aplicación (esta regla sustituye la descripción del 30 de septiembre). No Target no impide redirigir con Switcheroo.

SimulationBotPolicy.inl adapta cinco perfiles: equilibrado, agresivo, defensivo, oportunista y caótico. Los bots valoran sus cartas, conservan curación útil, eligen descartes de bajo valor y objetivos por heridas o cantidades públicas. Solo usan la identidad de cartas ajenas cuando Peacemaker Peek las revela, y la próxima bala cuando Quick Draw les da ese conocimiento. Return to Sender no se usa a ciegas para atacarse a sí mismos. Se mantiene un límite interno de jugadas de bots para evitar ciclos de robo; no limita las acciones humanas ni el tamaño de mano.

Random y BotRandom separan tiradas/mezclas de la deliberación. Las partidas de interfaz registran su semilla en HOC_MATCH y permiten HookMatchSeed para diagnóstico. El mazo de balas se deriva de esa semilla. Esto permite reproducir configuración y aleatoriedad; para repetir una partida humana también harían falta las mismas decisiones.

Tests/Simulation/contract.csv contiene 225 expectativas exportadas de Python; contract_manifest.json registra fuentes y limitaciones. SimulationMatchRunner.h usa FHookLocalDuel, no un segundo motor. Recorre decisiones de bots, rota primer jugador y comprueba identidades únicas de todas las acciones y las 14 balas después de cada paso. Exporta partidas, usos/cancelaciones/resoluciones por carta, daño, robos, reciclados y eliminaciones tempranas. Las trazas de diagnóstico solo se guardan localmente en Saved/Simulation; no se publican manos en el feed del juego.

Auditoría repetible: Scripts/RunSimulationAudit.ps1 -GamesPerCohort 100 (opcional -Build). Salidas: Saved/Logs/SimulationAudit.log; Saved/Simulation/unreal_matches.csv, unreal_balance.json y sample_trace.csv. La muestra usa 30 cohortes (2–6 jugadores, tres dificultades, baseline/mixtas). Las métricas son de bots y los turnos no equivalen a minutos. Los resueltos contabilizan entradas que alcanzaron la resolución, incluidos efectos sin objetivo válido.

Validación: Editor Win64 Development compilado; 34 pruebas Python, 20 pruebas Unreal y 225 comparaciones aprobadas. 3.000 partidas de auditoría completadas sin bloqueos, con conservación de cartas en cada decisión; además de las 180 partidas de regresión existentes. Captura ActionUI_poison.png y SimulationPoisonUi.log verifican en Unreal la selección e información del nuevo panel de veneno. No se recorrieron manualmente las 3.000 partidas por la interfaz.
Respaldo: Saved/Backups/BeforeSimulationPort_20261005/HookOrCrook.


## Contextual table interface — 2026-10-05

- Replaced the permanent right turn panel with a compact phase header and context-sensitive primary button. Local wounds/status remain visible independently, below the activity feed. The local turn token and damage numbers now follow that status area.
- Selected cards have a larger preview, timing, effect and legal-play reason on the right. Pending responses show their card, actor and stack count without covering the table.
- Player choices now use table portraits, not the full-screen choice grid. Eligible targets come from the authoritative ChoiceOptions/LegalPrimary rules. Hover previews a curved animated gold arrow; click selects, Confirm/Enter commits, right-click/Escape cancels where allowed. Number keys 1–5 select targets. Bullseyes retains its optional second-target and cancellation rules.
- The activity feed starts compact; click its heading to expand/collapse and scroll to browse older events. Discard inspectors, poison decisions and private card choices keep their existing detailed modals.
- Bot portraits use subdued name plates and dim when ineligible. Own hand layout, card identities, opponents’ privacy, simulation and game rules remain unchanged.
- New presentation helpers: Source/HookOrCrook/ContextualTableUi.inl. Recovery copy: Saved/Backups/BeforeContextualUI_20261005.
- Verification: successful Editor build; 20 existing HookOrCrook automation tests passed (Saved/Logs/ContextRegression.log). Engine-driven scenarios attack, aim, aim_flow and hand passed; aim_flow exercises protection rejection, normal target confirmation, cancellation without spending, and two-target Bullseyes submission. Additional scenarios target, clean, history and poison available through the existing development-only HookActionUiQA hook. Captures are in Saved/Screenshots/ActionUI_*.png.
- This pass changes presentation and target input only. It does not automatically skip reaction opportunities or change turn timing.


## Investigación y adaptación de MTG Arena — 2026-10-05

Alcance: interacción durante la partida, mano, lectura contextual, zonas públicas/privadas, objetivos, respuestas, orden de resolución, automatización, controles y adaptación entre PC y móvil. Las páginas oficiales describen patrones y casos particulares; no constituyen una especificación completa de la UI actual. Se consultaron publicaciones históricas para patrones estables y notas recientes de 2025/2026 para sus límites. Las decisiones siguientes son adaptaciones a Hook or Crook, no una reproducción del código de Arena.

### Hallazgos aplicables y decisiones

| Área | Evidencia de Arena | Adaptación en Hook or Crook |
|---|---|---|
| Lectura de la mano | Hover en PC y pulsación prolongada en móvil muestran detalles [1, 2]. | NUEVO: vista previa después de 250 ms sobre una carta propia, sin seleccionarla ni jugarla. Clic conserva el panel de acción; cartas no legales explican el motivo. |
| Objetivos | El diseño adapta las indicaciones a la semántica de cada carta [2, 6]. | Se conservan los retratos elegibles y confirmación de la pasada anterior. NUEVO: las acciones pendientes con objetivos explícitos muestran flechas al inspeccionarlas. |
| Respuestas y orden | Arena conserva pasos de reglas aunque simplifique su presentación [3, 4]. | NUEVO: tira de acciones pendientes en orden inverso de entrada, selección por clic, recorrido con rueda, autor, efecto y objetivos. Outlawed identifica la acción cancelada, sin confundir su identificador con un jugador. |
| Automatización | Las oportunidades de prioridad reciben ajustes específicos [3]; decisiones estratégicas deben revisarse [5]. | NUEVO: pasar únicamente Response, RevealResponse, Retaliation y GlobalResponse sin cartas legales; avanzar la preparación AwaitDefense. Se mantiene la defensa efectiva, ataque, revelación, objetivos, descartes, veneno e inicio/fin como decisiones explícitas. |
| Control del jugador | Arena ofrece full control [1, 4]. | NUEVO: interruptor visible y tecla F; manual detiene toda automatización local. Preferencia para esta sesión, sin persistencia entre ejecuciones. No se copian los atajos exactos de Arena. |
| Pausas para consultar | Interpretación propia para nuestra beta contra bots. | La ayuda pausa la lógica del duelo; el historial expandido y la inspección de respuestas detienen decisiones de bots. Lectura de mano/selección detiene el avance asistido local. Las animaciones ya iniciadas pueden terminar. |
| Zonas y privacidad | Los navegadores de zonas exponen cartas conocidas y cantidades; lo privado se presenta oculto [1]. | Se conservan los descartes con cuadrícula y detalles. No se revela el contenido de manos rivales ni las balas futuras; Quick Draw/Peek mantienen sus ventanas autorizadas. |
| Estados y contadores | Arena usa señales y cantidades sobre elementos relevantes [6]. | Se conservan heridas/veneno/hielo junto al jugador, cantidades de mano/mazo y la fase compacta. Evitar duplicarlos como párrafos permanentes. |
| Consistencia | Reusar interacciones conocidas reduce interfaces distintas para elecciones parecidas [7]. | Misma lectura a la derecha para cartas propias y pendientes; selección + confirmación para objetivos. F1 muestra controles dentro del juego. |
| Adaptación móvil | La composición cambia para pantalla táctil y tamaño disponible [1]. | PC sigue siendo la plataforma de esta entrega. Pulsación prolongada, arrastre táctil y diseño móvil requieren validación propia; no se marcan implementados. |

No se trasladan maná, tierras, combate por criaturas, construcción de mazos ni economía de colección: no forman parte de nuestras reglas actuales. Tampoco se añade un temporizador competitivo o un pase ciego de todo el turno. El arrastre para jugar queda fuera de esta entrega; la selección y confirmación son la interacción vigente. El abanico ilimitado y sus dimensiones conservan el diseño aprobado.

### Fuentes oficiales consultadas

1. [State of the Game — January 2021](https://magic.wizards.com/en/news/mtg-arena/mtg-arena-state-game-january-2021-01-21): controles, lectura, zonas y móvil.
2. [We Put Battles on MTG Arena](https://magic.wizards.com/en/news/mtg-arena/we-put-battles-on-mtg-arena-what-was-that-like): presentación contextual y señales de objetivos.
3. [Patch Notes 2025.52.00](https://mtgarena-support.wizards.com/hc/en-us/articles/41292678660244-Patch-Notes-2025-52-00): correcciones de las oportunidades de prioridad.
4. [Dev Diary: Sylvan Library — abril 2026](https://magic.wizards.com/en/news/mtg-arena/dev-diary-sylvan-library): reducción de pasos, full control y excepciones de reglas.
5. [State of the Game — The Brothers’ War](https://magic.wizards.com/en/news/mtg-arena/mtg-arena-state-game-the-brothers-war): automatización con revisión de elecciones y consistencia en ordenar biblioteca.
6. [Strixhaven Digital Release Notes](https://magic.wizards.com/en/news/mtg-arena/strixhaven-mtg-arena-digital-release-notes-2021-04-07): contadores, resaltados y paradas condicionadas.
7. [The Ring Tempts You on MTG Arena](https://magic.wizards.com/en/news/mtg-arena/the-ring-tempts-you-on-mtg-arena): coherencia de interacciones y concesiones de claridad.

### Implementación y verificación

La política de presentación está en UiAdvancePolicy.h y solo consulta legalidad; no ejecuta BotChoice para el jugador. ArenaFlowUi.inl gestiona lectura, ayuda, control manual e inspección de respuestas. La ayuda y los controles permanecen fuera de ventanas obligatorias; F/F1 también están disponibles por teclado. La asistencia espera 0.8 s tras las animaciones, revalida legalidad y se cancela si estás consultando información. No altera aleatoriedad, inventarios ni reglas de resolución.

Build Editor correcto. Las 21 pruebas HookOrCrook pasaron en Saved/Logs/ArenaFlowTests.log, incluida UI.SafeAssistedAdvance: respuesta legal, modo manual, jugador ajeno, ventanas obligatorias y las 17 familias de acciones. Los escenarios reales hover, stack, help y assist pasaron; capturas Saved/Screenshots/ActionUI_*.png. Respaldo Saved/Backups/BeforeArenaFlow_20261005. La comprobación cubre pruebas automatizadas y capturas del motor, no una sesión humana prolongada ni multijugador por red.

## Acabado visual general — 2026-10-06

- Menú: degradado continuo de Slate en lugar de franjas superpuestas, marcos y sombras discretos, decoración circular detrás de la ilustración y retratos de los bots elegidos en la configuración. Amigos y opciones conservan su estado deshabilitado.
- Mesa: paneles oscuros uniformes, indicadores de heridas más finos, guías de descarte suaves y etiquetas fuera del área de las cartas. La vista previa recibe un acento animado y el botón principal responde al cursor. Se mantienen las zonas de mano/mazos aprobadas.
- Efectos: anillos y partículas cortas para daño y curación; burbujas de veneno, fragmentos de hielo, arco de escudo y aura de protección. Los cambios de estado tienen un pulso de entrada. Los efectos usan estado público y no alteran decisiones ni aleatoriedad.
- Revelación: 30 partículas geométricas con salida escalonada, elevación y caída visual, durante 0.9 segundos; las esquinas de la bala reciben un acento de color según su familia. La ilustración permanece visible.
- Cartas: descarte con arco más bajo y ligera inclinación; una miniatura pública viaja del jugador al área de respuestas al jugar una acción. Se conserva la cascada rápida de rewind y el shuffle aprobado.
- Dado: rebote amortiguado, arco durante la tirada y pulso al asentarse. El resultado deja de ocupar texto permanente; vuelve a mostrarse al pasar el cursor. No cambia la probabilidad.
- Turnos y cierre: aviso breve del nuevo turno; tarjeta central de victoria/empate/fin de partida. Se limpia la selección al terminar para permitir acceder a Nueva partida.
- Verificación: compilación Editor correcta; 21 pruebas automatizadas aprobadas en Saved/Logs/PolishTests.log. Se revisaron capturas reales de menu, setup, effects, victory, fx_motion y hand. El escenario effects mantiene instantes de animación solo para la captura de desarrollo; no existe como modo del juego. Los últimos ajustes del degradado y vuelo de acciones compilan; no se afirma una medición de rendimiento ni validación móvil.
- Respaldo: Saved/Backups/BeforeVisualPolish_20261006. Nuevo código de presentación: Source/HookOrCrook/PolishUi.inl.


## Limpieza de interfaz — 2026-10-08

Esta revisión sustituye las posiciones y controles persistentes descritos en las revisiones anteriores. Copia previa: `Saved/Backups/BeforeCleanUI_20261008`.

- Zona personal junto al abanico: centro `(1060,1885)` en el lienzo de 3840×2160, heridas debajo, estados arriba y cantidad de cartas al pie. Flechas, daño, selección de objetivos y ficha 3D comparten ese anclaje. El abanico conserva su geometría, máscara y capacidad sin límite.
- Contadores de mazos, descartes y rivales en círculos oscuros con números claros; mantienen sus cantidades, incluido cero. Guías y esquinas de descarte más tenues. El nombre del descarte aparece al pasar el cursor.
- Una acción principal contextual en la esquina inferior derecha. La selección de carta conserva su información y botón de juego; cancelar sigue disponible sin abandonar la partida.
- Historial compacto: dos eventos recientes, visibles ocho segundos y con desvanecimiento de dos segundos. El botón Historial permanece. Desplegarlo permite consultar los últimos 200 eventos conservados por las reglas; rueda para recorrer y Esc para cerrar. La consulta detiene el avance de bots como antes.
- Menú de pausa con continuar, asistido/manual, ayuda, volver al menú y salir. Accesible desde el botón superior derecho o P; Esc lo abre cuando no hay una selección o ventana que cerrar primero. El icono permanece disponible sobre decisiones obligatorias. La pausa bloquea decisiones de bots y avance asistido; las animaciones ya iniciadas pueden terminar.
- Second Wind, Guns Down y Shocker usan la mano visible para elegir descartes. Clic o Espacio marca/desmarca; flechas o rueda recorren cartas; Enter confirma. Clic derecho limpia la selección. Las cartas marcadas se elevan y muestran números. Second Wind exige la cantidad requerida, Guns Down permite cero, una o dos, Shocker exige una.
- `HandSelectionPolicy.h` valida toda la selección antes de invocar las decisiones originales de reglas. Rechaza cartas ajenas, duplicados, cantidades incorrectas y doble confirmación. Finaliza solo el descarte opcional del jugador que confirma. `SyncDuel` entrega todos los descartes públicos a la animación existente tras completar el lote.
- Los detalles de cartas al pasar el cursor también funcionan durante esos descartes. Las ventanas de consulta de descartes, robo de carta ajena, orden de balas y elección de veneno conservan sus opciones específicas y privacidad.
- Tipografía regular en controles y números principales. Efectos de estado persistentes más discretos; partículas de veneno limitadas al cambio de estado. El anuncio de turno evita coincidir con un vuelo de carta o una selección reciente de objetivo.

Implementación principal: `CleanTableUi.inl`, `HandSelectionPolicy.h` y adaptaciones en `TableUi.h`, `LocalDuelUi.inl`, `ContextualTableUi.inl`, `ArenaFlowUi.inl`, `VisualSignals.inl` y `PolishUi.inl`.

Validación: compilación Win64 Development correcta; 22 pruebas de HookOrCrook aprobadas (`Saved/Logs/CleanUiTests.log`), incluidas selección por lote y conservación de cartas, privacidad, 17 efectos de acciones y 600 partidas simuladas de regresión. Quince escenarios de interfaz aprobados, con capturas en `Saved/Screenshots/ActionUI_*.png` y registros `Saved/Logs/CleanUi_*.log`. La prueba de pausa ejerce P, F, F1 y Esc, comprueba que un bot queda detenido, que continúa al volver y que la asistencia espera durante la pausa. Los indicadores para fijar estados de capturas están bajo `WITH_DEV_AUTOMATION_TESTS` y solo se activan mediante los escenarios de QA existentes.

## Esquinas de las cartas 3D — 2026-10-08

- `RoundedCardMesh.h` genera una malla cerrada compartida para el grosor de las cartas, con radios equivalentes a 20 px en las imágenes de 280×400. El cuerpo queda ligeramente dentro del borde impreso y conserva datos de colisión para seleccionar cartas.
- `HookCardActor::SetAppearance` instala siempre ese cuerpo, también en cartas remotas y pilas reconstruidas. Se eliminaron las excepciones que ocultaban el cuerpo en el reparto o al revelar una bala.
- Reversos individuales importados desde `mini/cards_back_actions.png` y `mini/cards_bullets_back.png`, con máscara alfa y una sola cara. Materiales nuevos: `/Game/HookOrCrook/Materials/Cards/M_ActionBack` y `M_BulletBack`. Los elementos visuales de los mazos conservan su arte original. Script reproducible: `Scripts/import_card_backs.py`.
- Las guías del espacio de descarte solo se dibujan cuando está vacío; no quedan marcas angulares rodeando una carta ocupada.
- Validación: compilación correcta, importación sin errores, escenarios `rounded_discards`, `hand_confirm` y `fx_motion` aprobados. Comprobación de selección por rayo sobre cartas de la mano aprobada (`HOC_ROUNDED_CARD_PICKABLE passed=1`); captura final en `Saved/Screenshots/ActionUI_rounded_discards.png`. Registro final sin advertencias de colisión de la malla nueva: `Saved/Logs/RoundedCards_rounded_discards_final.log`.
- Copia previa: `Saved/Backups/BeforeRoundedCards_20261008`.


## Prototipo de ilustración animada — explosión — 2026-10-08

La bala `@#$%!` (tipo 2, instancia física 6) presenta su ilustración original durante 1,45 segundos tras completar el giro. `AHookIllustratedBulletFX` dibuja el arte con deformación regional del fuego y las siluetas, pulso de luz, onda expansiva y 24 fragmentos 3D. Al acabar se destruye y queda la carta mini original. La silueta visual respeta las esquinas redondeadas. Este prototipo trabaja con la imagen plana: las siluetas se desplazan mediante deformación por zonas, todavía no son personajes recortados ni articulados por separado. No incluye sonido nuevo.

Arte fuente intacto: `by my assets/images/@#$%!.jpg`; textura importada `T_ExplosionOriginal`. Materiales nuevos `M_ExplosionArt` y `M_ExplosionWave`, creados por `Scripts/create_illustrated_explosion.py`. Las demás balas conservan su efecto anterior. Se omiten las líneas genéricas sobre la explosión para evitar superponer dos impactos.

El controlador mantiene `IsBulletRevealing` mientras existe el efecto, bloquea otra revelación o restock durante ese intervalo y permite resolver las reglas al terminar. La bala continúa retirándose del juego según sus reglas originales. `ResetMatchPresentation` y `EndPlay` destruyen el efecto, y reconstruir un descarte no lo reproduce.

Verificación: compilación correcta; 22 pruebas de regresión aprobadas (`IllustratedExplosion_Tests.log`). Escenario de motor `explosion`: bloqueo de revelación adicional durante el efecto y vuelta al estado normal aprobados (`IllustratedExplosion_Capture.log`). Capturas reales del motor convertidas a `Saved/Screenshots/ExplosionPreview.gif`; no es una simulación externa del efecto. La captura se activa solo con los argumentos de QA bajo `WITH_DEV_AUTOMATION_TESTS`, sin botones temporales en la interfaz.

Copia previa de fuentes: `Saved/Backups/BeforeIllustratedExplosion_20261008`.

### Explosion audio (2026-10-08)
Added original procedurally synthesized ExplosionReveal.wav (48 kHz, mono, 1.18 s) and SoundWave /Game/HookOrCrook/Audio/S_ExplosionReveal. The illustrated explosion starts audio once at age 0.18 s, volume 0.65, non-spatial, no loop; its component stops when the effect is destroyed. Bass impact, filtered noise and debris tail align with the flash. This supersedes the earlier no-audio limitation. Reproduce with Scripts/generate_explosion_audio.py and import with Scripts/import_explosion_audio.py.


### Sleight of Hand durante defensa (2026-10-08)
Sleight puede jugarse en RevealResponse o en la defensa de una bala pendiente, incluso tras otras acciones. Se excluyen daño secundario, Snakebite, explosiones y eventos ya resueltos. Intercambia con el fondo del mazo; actualiza solo destinatarios pendientes, conserva el escudo del turno y descarta la prevención específica de la bala anterior. Outlawed puede cancelar el intercambio. Si aparece una explosión, termina la cadena y cancela acciones pendientes. Validación: 23 pruebas aprobadas en Saved/Logs/SleightDefense_Tests_Final.log, incluida Actions.SleightDuringDefense y UI.SafeAssistedAdvance.


### Ventanas y decisiones (2026-10-12)
- Guns Down admite las pausas legales de defensa, revelación y respuesta al daño; conserva la restricción de inicio de estados (Doc's Remedy).
- En la prioridad de respuesta de otro jugador se permiten las rápidas legales, además de Outlawed; las de ataque/defensa quedan restringidas a su dueño de ventana.
- La revelación concede una pausa rápida a cada jugador vivo, empezando por el objetivo principal en sentido horario. Participar no añade objetivos. La explosión sigue sin admitir respuestas.
- Las cartas de ataque/defensa ya no se ofrecen en la pausa global de daño inevitable. Los destinatarios pendientes de la bala se ordenan desde el principal en sentido horario.
- La interfaz identifica la bala y su destinatario, muestra cuántas cartas se pueden jugar y explica bloqueos concretos. El botón de defensa dice Resolver efecto de la bala. El panel de vista previa no superpone el motivo de bloqueo con otra instrucción.
- Validación: 24 pruebas aprobadas en Saved/Logs/WindowAudit_Tests.log. Capturas y escenarios window_defense, window_blocked y window_quick. Copia previa en Saved/Backups/BeforeWindowAudit_20261012.

## Reglamento v0.8 — 08/12/2026

El motor de reglas (LocalDuelState.h, DuelActions.inl, SimulationBotPolicy.inl) sigue ahora el reglamento v0.8:

- No Target solo impide elegirte como objetivo principal y solo con 3 o más jugadores vivos. Ya no protege de Bullseyes, Trick Shot, Switcheroo ni de cartas que apuntan a una mano.
- Hay una sola ficha de cada estado (Congelado, Envenenado, No Target). Si otro jugador la recibe, deja de tenerla el anterior.
- Bullseyes añade 1 objetivo. Con 2 jugadores vivos no pide objetivo: la bala inicial se resuelve una vez más contra el objetivo.
- Switcheroo puede redirigir a cualquier otro jugador vivo.
- Return to Sender (defensa) devuelve el efecto a quien te lo envió: el jugador activo en un disparo directo, quien redirigió en una cadena, o quien eligió el objetivo de Bite the Dust!.
- Textos de Bullseyes, Return to Sender y Switcheroo actualizados en ActionCardInfo.h.
- Nueva prueba HookOrCrook.Actions.RulebookV08. Ajustadas AllSeventeenEffects, PoliciesPrivacyAndReplay y el escenario QA aim_flow.

Ya estaban como en v0.8: @#$%! se retira tras resolverse, Guns Down para toda la mesa con 1 robo extra, Doc's Remedy al inicio del turno y Purrfect Payback 1 por turno.

Pendiente: el contrato Tests/Simulation/contract.csv viene del simulador v0.5. Sus casos actuales no cubren las reglas que cambiaron, pero conviene regenerarlo con el preset V08. La copia anterior está en Saved/Backups/BeforeV08_20261208.

## Auditoría del reglamento v0.8 — 08/12/2026

Siete diferencias más corregidas en LocalDuelState.h, DuelActions.inl y ActionCardInfo.h:

1. **High Noon comprueba el ganador.** Tras la bala inicial y sus efectos obligatorios (incluido Snakebite), `NextEffect()` llama a `CheckVictory()` antes de pasar a `ExtraShot`. Si solo queda un jugador vivo, la partida termina y no se dispara la bala extra.
2. **Regla de oro.** En la fase Response solo es legal Outlawed: el dueño de la ventana ya no puede apilar otra carta ni nadie puede jugar cartas rápidas encima. La ronda de Outlawed empieza en el jugador vivo siguiente al que jugó la última carta y termina en él (`NextLiving`). Si queda una acción tras resolverse un Outlawed, la nueva ronda empieza después de quien jugó la carta de arriba.
3. **Sleight of Hand.** Solo en la revelación, antes de que algún objetivo resuelva la bala (`bBulletResolved`). Se quitó "incluso durante tu defensa" del texto.
4. **Trick Shot defensivo.** Las tiradas y los objetivos nuevos van en sentido horario desde el objetivo principal, detrás de los que esperan. No añade a quien está resolviendo ni a quien ya recibió algún efecto de esa bala (`BulletRecipients`), incluido el daño redirigido (Switcheroo / Return to Sender) o el secundario (Bite the Dust!).
5. **Guns Down.** Empieza quien la jugó y sigue en sentido horario (`GunsSeat()`).
6. **No Target.** Solo se gana con 3 o más vivos. La ficha vuelve al suministro en cuanto quedan 2 (`Eliminate`).
7. **Texto de Return to Sender:** "Antes de la revelación, conviértete en el objetivo principal; conserva los demás objetivos. En tu defensa, devuelve tu efecto pendiente a quien te lo envió."

8. **Return to Sender antes de revelar** (decisión del usuario, 08/12/2026): el jugador activo pasa a ser el objetivo principal y el principal anterior sigue siendo objetivo. Se eliminó `Targets.Remove(Primary)`. Ambos reciben la bala en sentido horario desde el nuevo principal. El anterior ya no es el principal, así que no recibe No Target.

Pruebas: ocho nuevas, `HookOrCrook.Actions.V08Audit.*`, una por punto, en FullActionTests.cpp. Se ajustaron las pruebas que daban por buena la regla anterior: CountersAndRedirectContexts (apilar dos cartas, dos Payback seguidos), SleightDuringDefense (escudo y Sleight apilados), WindowEligibilityAudit (cartas rápidas de otro jugador durante la respuesta) y UI.SafeAssistedAdvance (cartas de ataque en tu propia respuesta).

Validación: compilación con Live Coding (`LiveCoding.Compile` desde la consola del editor, parches patch_0 y patch_1). LiveCodingToolset no está habilitado en el proyecto y unreal-mcp no lo ofrece. Primera pasada: 31 de 32 pruebas `HookOrCrook.*` aprobadas; falló UI.SafeAssistedAdvance ("Own response can contain legal attack actions"), que esperaba la regla anterior. Tras ajustarla: 32 de 32 aprobadas. Con el punto 8 (patch_2): 33 de 33 aprobadas, incluidas las 14 de `HookOrCrook.Actions.*`. Antes de compilar se detuvo una sesión PIE abierta. Al cambiar el tamaño de `FHookLocalDuel`, conviene reiniciar el editor o hacer una compilación completa antes de jugar en PIE.

Sin tocar: Tests/Simulation/contract.csv y el preset del simulador siguen pendientes, y el límite de 6 jugadores no cambia. Copia previa en Saved/Backups/BeforeRulesAudit_20261208.

## Rediseño v1, etapa 1: mesa y ambiente — 11/12/2026

Primera etapa de `REDISENO_V1.md` ("El último saloon"). Copia previa de todo el rediseño en `Saved/Backups/BeforeRedesignV1_20261211` (fuentes `HookOrCrook/`, `Content_HookOrCrook/` con el mapa, `Config/`, `TABLE_UI.md` y `REDISENO_V1.md`).

- **Decisión: texturas en planos 3D, no dibujo en Slate.** La capa Slate se dibuja encima de la escena, así que un fondo en Slate taparía las cartas 3D. La cámara de MainTable es ortográfica cenital (ancho 3840), por lo que 1 uu = 1 unidad de diseño y las texturas de 3840×2160 calzan exactas.
- **Capas:** `TableBackground` (z 0) usa `M_SaloonBackdrop` (opaco, sin iluminación): fondo radial, ventana en arco con marco, luna con brillo, montañas y las dos lámparas. Nuevo actor `SaloonTable` (z 4, carpeta Table3D) con `M_SaloonTable` (translúcido, sin iluminación): sombra superior, elipse de madera, paño con sombra interior y línea dorada discontinua. La franja z 1–3 queda libre para los rivales de la etapa 2 (detrás del borde); mazos, dado y cartas siguen en z 12 o más (por delante). Con el tonemapper desactivado por el controlador, los colores salen tal como están en la textura.
- Los rieles de cuero `HOC_3D_Rail_*` quedan ocultos (no borrados).
- Coordenadas y colores tomados del CSS del concepto multiplicado por 2,4 (los del documento). Se agregó una veta muy suave a la madera y ruido de ±0,5/255 contra el bandeado.
- **Reproducible:** `Scripts/generate_saloon_scene.py` genera `SourceArt/Redesign/Scene/SaloonBackdrop.png` y `SaloonTable.png` (requiere Pillow y numpy); `Scripts/apply_saloon_scene.py` (con `py` en la consola del editor) las importa a `/Game/HookOrCrook/Textures/Redesign` (sin compresión ni mips, grupo UI), crea los materiales en `/Game/HookOrCrook/Materials/Redesign` y guarda el nivel.
- **Captura en PIE:** nuevo comando de desarrollo `HookOrCrook.QA <escenario> [captura] [segundos]` en `HookTableController.cpp`, solo con `WITH_DEV_AUTOMATION_TESTS`. Ejecuta los escenarios existentes de `RunActionUiSmoke` sobre la mesa de PIE y guarda `Saved/Screenshots/<captura>.png`. No agrega controles al juego. Para que el encuadre sea 16:9 hay que usar PIE en ventana flotante; la captura incluye la barra de título y se recorta al visor (1282×721).
- Lo que sigue en pantalla de la interfaz anterior (retratos circulares, contadores, guías de descarte, Historial) se reemplaza en las etapas 2 a 4.

Validación: Live Coding correcto ("Live coding succeeded"). 33 de 33 pruebas `HookOrCrook.*` aprobadas. Captura `Saved/Screenshots/RedesignV1_1.png` (escenario `clean`, 3 rivales): la mesa ocupa la parte inferior desde y 936 (57 % de la altura, como el concepto), la luna queda centrada detrás del rival del medio y no queda gris a la vista. Los dos avisos de PIE "Mobility … has to be 'Movable'" vienen de los mazos que mueve `BeginPlay` y no son nuevos.


## Rediseño v1, etapa 2: rivales — 11/12/2026

Segunda etapa de `REDISENO_V1.md`. Los retratos circulares de "Bot N" se reemplazan por figuras de cuerpo entero detrás de la mesa, con una placa en el borde y la flecha de objetivo roja.

- **Figuras en 3D, no en Slate.** Igual que la mesa: cada rival es un plano translúcido en z 2 (entre el fondo y `SaloonTable`, z 4). El borde de madera tapa la parte baja de la figura y las cartas 3D siguen por delante. Los planos son `AStaticMeshActor` creados desde el widget en tiempo de ejecución (móviles, sin colisión ni sombra), así que no cambia ningún UCLASS ni el mapa. Se ocultan en el menú.
- **Arte:** `Scripts/generate_rival_figures.py` toma los cinco personajes de `SourceArt/Redesign/Characters/` (versión `_Full`), les agrega un margen con la sombra paralela ya horneada (desplazamiento 48, desenfoque 72) y una máscara de halo. Escribe `SourceArt/Redesign/Scene/Rivals/`. `Scripts/apply_rival_figures.py` los importa a `/Game/HookOrCrook/Textures/Redesign/Rivals` y crea `M_RivalFigure` (sin iluminación, translúcido, parámetros `Brightness`, `Desaturation`, `GlowStrength`, `GlowColor`). También pone `SaloonTable` en prioridad de orden translúcido 10, por encima de las figuras (1–5, mayor hacia el centro).
- **Asientos (`RivalsUi.inl`):** arco entre x 480 y 3360; 1 rival al centro, 3 a izquierda, centro y derecha, y con 5 los dos extremos al 85 %. Alturas de 1250 a 1390 según el personaje. El pie de cada figura queda bajo el borde de la elipse de madera.
- **Reparto provisional** (hasta la elección de personaje de la etapa 6): tú eres Gatlia; los bots son, en orden, Lecler, TMat8, Veyra Calder, [Nombre pendiente] (el forajido sin nombre) y, con 5 rivales, Gatlia repetida. `Who(P)` reemplaza a `Duel.Name` en la interfaz y `CastNames` cambia "Bot N" por el personaje en el historial y en los mensajes. `LocalDuelState.h` no se tocó.
- **Placa:** en y 970, centrada bajo la figura. Fondo #1B0D09 al 90 %, borde #7A5A2E, radio 14. Lleva el nombre, 4 heridas (círculos de 38), "N cartas" y las pastillas de estado (ENVENENADO/A, CONGELADO/A, NO TARGET; el género sale del personaje, como en el concepto).
- **Estados:**
  - Objetivo: placa #2A0B08 con borde #FF4A32 de 5, brillo rojo y "OBJETIVO" arriba; halo rojo suave alrededor de la figura.
  - Turno de un rival: borde de latón y figura algo más iluminada.
  - Eliminado: figura en gris al 50 % y "ELIMINADO" en lugar de las heridas.
  - Al apuntar: los rivales no elegibles se oscurecen y el elegido lleva halo y borde dorados.
- **Flecha de objetivo:** curva discontinua roja (#FF4A32, grosor 10, trazo 29 y hueco 24) en Slate, desde tu retrato o la placa de quien ataca hasta la placa del objetivo. Los trazos avanzan hacia el objetivo, la flecha crece en 0,3 s al cambiar de objetivo y termina en una punta en V. Reemplaza la flecha 3D, que ya no se envía; la ficha 3D de turno queda junto a la placa del rival activo.
- **Clic y apuntado:** `OpponentAt` usa ahora la figura (sobre la mesa) y la placa. `SeatCenter` apunta al pecho de la figura. Los círculos de apuntado alrededor de los rivales se quitaron; la curva dorada de apuntado termina bajo la placa.
- **Fuentes:** Pirata One y Barlow Condensed no están en el equipo. El código las carga de `Content/HookOrCrook/Fonts/` (`PirataOne-Regular.ttf`, `BarlowCondensed-Medium/SemiBold/Bold.ttf`) si existen. Si no, usa Interstate (nombres) y la fuente por defecto. El usuario copió la familia completa a esa carpeta; el log de PIE confirma que se cargan PirataOne-Regular, BarlowCondensed-SemiBold y BarlowCondensed-Bold (Medium aún no se usa: ningún texto pide peso 500). En Pirata One el "[" parece una "l", así que el nombre provisional "[Nombre pendiente]" se lee raro; se arregla cuando el forajido tenga nombre.
- **Escenas de QA nuevas** en `RunActionUiSmoke`: `rivals3` (objetivo TMat8, heridas, Veyra envenenada), `rivals1` y `rivals5` (turno de Veyra apuntando a Lecler, TMat8 eliminado, un rival congelado y otro con No Target). Las tres comprueban las zonas de clic de cada asiento.
- **Pendiente de etapas siguientes:** con 3 o 5 rivales, la placa del extremo izquierdo queda en parte bajo el panel "Historial", que se elimina en la etapa 4. La placa central se apoya sobre la parte alta de los descartes, que se reubican en la etapa 3. Con 5 rivales las figuras se solapan bastante.

Validación: Live Coding correcto en tres compilaciones (implementación, relleno de las placas, ajuste de heridas). Tras la última: 33 de 33 pruebas `HookOrCrook.*` aprobadas. Escenas `rivals3`, `rivals5` y `rivals1` con passed=1. Capturas en `Saved/Screenshots/`: `RedesignV1_2.png` (3 rivales), `RedesignV1_2_five.png` y `RedesignV1_2_one.png`. Corrección durante la revisión: la primera captura mostraba las placas blancas, porque `FSlateDrawElement::MakeBox` no usa el color de relleno del pincel; ahora ese color se pasa como tinte. También se bajó la intensidad del halo del objetivo.

Capturas rehechas con las fuentes reales (sin recompilar: las fuentes se cargan al crear el widget). Escenas `rivals3`, `rivals5` y `rivals1` de nuevo con passed=1; se reemplazaron `RedesignV1_2.png`, `RedesignV1_2_five.png` y `RedesignV1_2_one.png`.

## Rediseño v1, etapa 3: centro de la mesa — 11/12/2026

Tercera etapa de `REDISENO_V1.md`. El usuario aprobó la etapa 2 ("adelante con la etapa 3"; mensaje reenviado por la sesión "Motor Hook or Crook v0.8").

- **Posiciones en un solo lugar:** nuevo `Source/HookOrCrook/TableLayout.h` (`FHookTableLayout`) con los centros y tamaños en unidades de diseño y la conversión a mundo (diseño (x, y) = mundo (1080 − y, x − 1920)). Lo usan el controlador (objetos 3D) y la interfaz (clics y rótulos), así que no quedan coordenadas sueltas repetidas.
  - Tambor de revólver: disco de 360 con centro en (1620, 1380).
  - Última bala: 250 × 350 con centro en (2021, 1385), girada −4°.
  - Dado: ancho 187, centro (2325,5; 1389,5).
  - Descarte de acciones: pila de 200 × 283 a la derecha del dado, centro (2580, 1390).
  - Mazo de acciones: no está en el concepto; queda a la derecha del descarte, centro (2850, 1390), con su tamaño de siempre.
- **Tambor (mazo de balas):** tres planos 3D sobre el paño con `M_RivalFigure`: sombra fija, tambor que gira y brillo fijo (así la luz no gira con el tambor). Prioridades translúcidas 11–13, por encima de `SaloonTable`; las cartas 3D siguen por delante.
  - Al revelar una bala gira 60° en 0,35 s; al recargar, una vuelta completa en 0,9 s.
  - Clic en el tambor = revelar, o recargar si está vacío.
  - En el centro, el número de balas (Pirata One de 91, #2A1608). Debajo, "MAZO DE BALAS" (Barlow 700 de 36, #E8C98A), que cambia a "RECARGAR EL TAMBOR" con pulso cuando está vacío.
  - El mazo de balas del mapa queda oculto bajo el tambor. Las balas salen del tambor y vuelven a él al recargar.
  - Arte reproducible: `Scripts/generate_drum.py` escribe `SourceArt/Redesign/Scene/Drum/` y `Scripts/apply_drum.py` lo importa a `/Game/HookOrCrook/Textures/Redesign/Table`.
- **Descarte de balas:** la última bala boca arriba, inclinada −4° (se acomoda al terminar la revelación), con "Última: <nombre>" debajo (Barlow 600 de 36). Sin contador.
- **Dado:** más chico (187) y junto a la última bala. "Lanzar dado"/resultado aparece encima de él; los efectos de giro siguen al dado.
- **Descarte de acciones:** pila pequeña con contador en la esquina. El clic sigue abriendo el explorador de descartes. Las guías de esquina de los descartes vacíos usan el tamaño nuevo.
- **Mazo de acciones:** conserva su contador y el círculo de recarga, ahora en su sitio nuevo.
- **Corrección de fondo:** los mazos del mapa (`StaticMeshActor_1` y `_6`) eran estáticos, y por eso `SetActorLocation` no los movía (los avisos de PIE "Mobility … has to be Movable" de las etapas anteriores). Ahora se pasan a móviles antes de moverlos y el aviso desaparece.
- Archivos tocados: `HookTableController.cpp` y `HookCardActor.cpp` (solo posiciones y tamaños; sin cambios en encabezados de UCLASS), `TableUi.h`, `PolishUi.inl`, nuevo `CenterTableUi.inl`.
- **Escena de QA nueva** `center`: 3 rivales con TMat8 como objetivo, 4 balas y 3 acciones en los descartes. Comprueba las zonas de clic del tambor, el dado, los dos descartes y el mazo de acciones, y que se conserven las cartas.

Validación: Live Coding correcto en dos compilaciones (implementación y móvil de los mazos). Tras la última: 33 de 33 pruebas `HookOrCrook.*` aprobadas. Escena `center` con passed=1. Captura `Saved/Screenshots/RedesignV1_3.png`. La primera captura mostraba el mazo de acciones sin mover, encima de su descarte; por eso salió la corrección de móvil. **No verificado en pantalla:** el giro del tambor y el vuelo de la bala a la nueva posición (la captura es una escena fija). Las pruebas de balas y de revelación pasan.

## Rediseño v1, etapa 4: tu lugar, la mano y la acción — 11/12/2026

Cuarta etapa de `REDISENO_V1.md`. El usuario aprobó la etapa 3 ("adelante con la etapa 4"; mensaje reenviado por la sesión "Motor Hook or Crook v0.8").

- **Tu retrato:** círculo de 480 con centro en (326, 1776). Lleva tu busto, borde latón y aro exterior oscuro.
  - Debajo, el nombre (Pirata One de 62) y "· TÚ" en latón.
  - A la derecha, en (600, 1896), las 4 casillas de herida (43) y "N de 4 heridas". Encima de ellas, las píldoras de estado (veneno, congelado, NO TARGET, escudo).
  - Aro latón con brillo cuando te toca decidir; aro rojo cuando eres el objetivo.
  - Tu retrato es el ancla de la flecha de objetivo, de la curva de apuntado, de los efectos de herida y de estado, y de la ficha de turno 3D.
  - Por ahora el pistolero es fijo (Gatlia, `LocalCast`); la elección llega en la etapa 6.
- **Cartas en mano:** caras nuevas a partir de las ilustraciones de `by my assets - new/new_images`.
  - Arte a sangre, borde de 10 con el color del tipo (ataque #A8321F, defensa #2F6D78, rápida #8A6A2A; las de ataque y defensa van de rojo a turquesa) y radio 24.
  - Arriba, una franja oscura con el nombre (Pirata One de 48) y el tipo (Barlow 700 de 31).
  - Tres variantes por carta: normal, jugable (borde latón #FFCF6A con brillo hacia adentro) y apagada (gris al 85 %, brillo al 45 %).
  - `M_Action_XX` pasa a usar la cara nueva, así que los descartes y las cartas que vuelan a la mesa también la muestran.
  - El explorador de descartes, la pila de acciones pendientes y el vuelo de las cartas rivales siguen con las miniaturas viejas (`T_Action_XX`).
  - Arte reproducible: `Scripts/generate_redesign_hand.py` (Pillow, fuera de Unreal) escribe `SourceArt/Redesign/Hand` y `SourceArt/Redesign/UI`. `Scripts/apply_redesign_hand.py` importa a `/Game/HookOrCrook/Textures/Redesign/{Hand,UI}` y crea `/Game/HookOrCrook/Materials/Redesign/Hand/M_ActionPlay_XX` y `M_ActionDim_XX`.
- **Abanico** (`HandFanLayout.h`):
  - Cartas de 360 × 509; el borde superior asoma en y 1733 a 1780. Se conservan el pivote común, el paso y la rotación.
  - Las jugables suben 200 y la carta bajo el cursor o seleccionada, 40 más; tope superior en y 1470.
  - En defensa, respuesta, represalia y daño inevitable, cuando decides tú, las no jugables se apagan. En las elecciones de la mano (Shocker!, Guns Down, Second Wind) suben las marcadas.
  - El brillo de jugable ya no se apaga durante las animaciones.
  - Cambio en la prueba `HookOrCrook.Hand.BoundedFanAndTestDeck`: verificaba las medidas de Figma (412 × 589, centro y 1936,5). Ahora verifica 360 × 509, centro (1920,2; 1987,5), el tope en y 1470 y que las jugables suban.
- **Panel de acción** (`PlayerAreaUi.inl`), en x 2976, ancho 768:
  - Fase en latón (por ejemplo "PREPARAR EL DISPARO") e instrucción de hasta dos líneas (Barlow de 48), alineada para terminar en y 1661.
  - Botón principal de 173 en (2976, 1690): textura con degradado pólvora y sombra #4A0D08, con variantes de cursor encima y deshabilitado. El texto va en Pirata One de hasta 91 y se achica si no cabe.
  - El botón principal dice "¡Disparar!" en tu ataque; en las demás fases conserva sus textos de siempre.
  - Botón secundario de 106 en (2976, 1892): "Cancelar", "Limpiar selección" o "Continuar sin añadir otro", según el caso.
  - Lo usan la decisión normal, el apuntado, la elección en la mano y la carta seleccionada. Todas las zonas de clic salen de `PrimaryRect()` y `SecondaryRect()`.
  - "Cambiar objetivo" del concepto no se agregó: en el reglamento el objetivo se elige antes del ataque y cambiarlo sería una regla nueva.
- **Detalle de carta:** al pasar el cursor o seleccionar una carta aparece un recuadro entre y 860 y 1420, por encima del panel. Muestra la cara nueva, el nombre, el tipo en su color y el efecto.
- **Barra de turno**, en (77, 58): "Turno N" (Pirata One de 106) y "Tu ataque" o "Turno de <nombre>" en latón. Debajo, las pastillas INICIO, OBJETIVO, PREPARAR, DISPARO y DEFENSA, con la activa en latón.
- **Arriba a la derecha:** botones de historial y menú de 115 × 115 con icono de trazo y su rótulo al pasar el cursor.
  - El historial se abre como panel bajo los botones; la rueda lo recorre y Esc lo cierra.
  - El menú abre la pausa de siempre.
- **Se eliminaron:**
  - "Historial +" y el resumen que se desvanecía a la izquierda;
  - los contadores sobre el mazo y el descarte de acciones;
  - "TURNO N · nombre" del centro;
  - las indicaciones pequeñas de la derecha ("N cartas disponibles…", "Elige y confirma · Enter", "Cancelar · Esc").
- **Ajustes de paso:**
  - La pila de acciones pendientes se compactó para terminar antes de y 1500.
  - "Sin respuestas · continuando" pasó debajo de los botones.
  - El resultado de "contra Tú" se escribe "contra ti".
- **Archivos tocados:**
  - nuevo `PlayerAreaUi.inl`;
  - `TableUi.h`, `CleanTableUi.inl`, `LocalDuelUi.inl`, `ContextualTableUi.inl`, `ArenaFlowUi.inl`, `PolishUi.inl`, `VisualSignals.inl`, `RivalsUi.inl`, `HandFanLayout.h` y `HandFanTests.cpp`;
  - `HookTableController.h/.cpp`: `DisplayPhysicalCard` recibe `Dimmed` y elige la cara jugable o apagada. Solo cambia la firma de la función, no la disposición de la clase.
- **Escenas de QA nuevas:**
  - `player`: tu ataque contra TMat8. Comprueba la carta jugable que sube, la no jugable que no se apaga en ataque, "¡Disparar!", las zonas de los botones y el ancla del retrato.
  - `player_defense`: defensa contra To the Bone!. Comprueba que Steel Shield se apaga y que las jugables suben.

Validación: Live Coding correcto en tres compilaciones (implementación, aros del retrato, texto "contra ti"). Tras la última: 33 de 33 pruebas `HookOrCrook.*` aprobadas. Escenas `player` y `player_defense` con passed=1.

Capturas: `Saved/Screenshots/RedesignV1_4.png` (ataque) y `RedesignV1_4_defense.png` (defensa). La primera captura mostraba un rombo blanco sobre el retrato: `MakeBox` rellena con el tinte, así que los aros pasaron a trazarse como círculos de línea.

**Pendiente o no verificado:**
- Las cartas jugables levantadas tapan los rótulos "MAZO DE BALAS" y "Última: …" (también pasa en el concepto).
- El detalle al pasar el cursor, el panel con una carta seleccionada, el historial abierto y la pausa no se capturaron.
- Con muchas cartas jugables, la mano levantada forma una pared; habrá que verlo jugando.

## Rediseño v1, etapa 5: momentos de cámara — 11/12/2026

Quinta etapa de `REDISENO_V1.md`. El usuario aprobó la etapa 4 ("siguiente"; mensaje reenviado por su sesión principal, "Motor Hook or Crook v0.8").

- **Ventana de defensa** (`MomentsUi.inl`):
  - **Cuándo aparece:** en la fase Defensa cuando la bala te apunta y decides tú. No aparece mientras apuntas, eliges en la mano o hay una elección abierta.
  - **Entrada y salida:** entra en 0,3 s (fundido y las figuras deslizándose) y sale igual cuando la bala se resuelve o cuando una carta te lleva a apuntar (por ejemplo, Switcheroo).
  - **Fondo:** radial #4A1210 → #1F0907 → #0A0404 con dos franjas rojas a −8°, horneado en `T_Defense_Bg`.
  - **Figuras:** tu figura grande a la izquierda (x 144, altura 2064). El atacante, espejado a la derecha (x 2592, altura 2160), con contorno rojo `T_FigureGlow_<personaje>`. El atacante es quien envía el efecto (`EffectSender`), así que el daño dirigido de Bite the Dust muestra a quien lo eligió.
  - **Títulos:** "TURNO N · VENTANA DE DEFENSA" y "¡<atacante> te dispara!" en Pirata One de 173, con sombra #4A0D08 y halo rojo. Con daño de veneno dice "¡Te muerde la serpiente!".
  - **Bala revelada:** grande al centro (768 × 1056, girada −3°), con su nombre y su efecto (`T_BulletFace_XX`).
  - **Chips:** el tipo de daño y qué la detiene, según las reglas del motor:

    | Daño | Lo detiene |
    |---|---|
    | Normal | BLOQUEAR · ESQUIVAR · REDIRIGIR |
    | Perforante | ESQUIVAR · REDIRIGIR |
    | Dirigido | REDIRIGIR |
    | Veneno | ESQUIVAR |
    | Balas sin daño | REDIRIGIR |

  - **La mano en fila:** las cartas que sirven ahora suben y llevan marco turquesa con brillo. Las demás bajan y se apagan con su cara `_Dim`. Al hacer clic se elige una carta (marco latón); con clic derecho se cancela.
  - **Placa propia:** tu nombre y tus heridas abajo a la izquierda.
  - **Panel de la derecha:**
    - Lleva un indicador circular con escudo y la indicación "Elige una defensa o recibe el daño". Con una carta elegida muestra su efecto, o el motivo si no se puede jugar.
    - Sin carta elegida hay un solo botón, "Recibir 1 herida"; cuando no hay daño pendiente lleva el texto de siempre.
    - Con una carta elegida hay dos botones: "Jugar <carta>" (turquesa) y "Recibir 1 herida".
  - **Botones:** usan `PlaySelected` y `DuelPrimary` de siempre.
  - **Sin temporizador:** el concepto muestra una cuenta atrás, pero el juego no tiene límite de tiempo para decidir. Inventarla sería una regla nueva, así que el círculo queda como indicador fijo.
- **Impacto de @#$%!:**
  - **Cuándo aparece:** cuando el motor retira @#$%!. `SyncDuel` llama a `ArmImpact()` justo antes de retirar la bala. La foto de heridas, vivos y congelados es del cuadro anterior a la explosión, así que se ve quién recibió −1, quién estaba congelado y quién quedó eliminado.
  - **Entrada:** se mantiene la explosión animada 3D de antes. Al terminar entra el cuadro de pantalla completa: arte `T_Impact_Art` oscurecido hacia los bordes, con un leve pulso de escala y un destello inicial.
  - **Textos:** "BALA GLOBAL · SIN RESPUESTA POSIBLE"; "@#$%!" en Pirata One de 528 con sombra #6A1408 y halo naranja; y "Todos los que no estén congelados reciben 1 daño inevitable".
  - **Fila de jugadores:** retrato de cada jugador que seguía vivo, con su etiqueta (−1 en rojo, 0 en azul hielo) y aro rojo, hielo o gris. Los eliminados se oscurecen. Debajo, "N DE 4 HERIDAS", "CONGELADO · INMUNE" o "4 DE 4 · ELIMINADO".
  - **Pie:** "La cadena termina y esta bala sale del juego".
  - **Cierre:** si te toca cerrar el turno, el botón principal ("Terminar turno") queda encima. Durante 3,2 s ni los bots ni el avance asistido pasan el resultado (`ImpactHolding`). Si la explosión termina la partida, el cuadro dura 4 s.
- **Arte reproducible:**
  - `Scripts/generate_redesign_moments.py` (Pillow, fuera de Unreal) escribe `SourceArt/Redesign/Moments`.
  - `Scripts/apply_redesign_moments.py` importa a `/Game/HookOrCrook/Textures/Redesign/Moments` (sRGB, BC7, grupo UI). No hay materiales nuevos.
- **Archivos tocados:**
  - nuevo `MomentsUi.inl`;
  - `TableUi.h`: carga, `TickMoments`, dibujo en la capa +20 (debajo de la pausa), ratón y escenas de QA;
  - `PlayerAreaUi.inl`: `DrawTopButtons` puede omitir el historial;
  - `ArenaFlowUi.inl`: la pila no se inspecciona bajo un momento, y `ReadingTable` incluye `ImpactHolding`;
  - `LocalDuelUi.inl`: `ArmImpact` y la pausa de los bots.
  - No se tocaron `LocalDuelState.h`, `DuelActions.inl` ni `SimulationBotPolicy.inl`.
- **Escenas de QA nuevas:**
  - `moment_defense`: Eat Lead! contra ti con Steel Shield, Switcheroo, Guns Down, Overcharge y High Noon. Comprueba que Steel Shield sirve, que High Noon no, el clic en la fila y que hay daño pendiente.
  - `moment_defense_pick`: lo mismo con Steel Shield elegida.
  - `moment_impact`: estado armado a mano.
  - `moment_impact_live`: camino real. Pone @#$%! arriba del tambor, dispara desde tu ataque y deja que el motor la resuelva.

Validación: Live Coding correcto tras cada cambio. Hubo una compilación fallida, `C4458`, por una variable `Tag` que tapaba un miembro de la clase; se corrigió.
- Pruebas: tras la última compilación, 33 de 33 `HookOrCrook.*` aprobadas.
- Escenas: `moment_defense`, `moment_defense_pick`, `moment_impact` y `moment_impact_live` con passed=1.
- Dos fallos encontrados en las capturas:
  - La primera versión del impacto dependía de `bRetireBullet`, pero `SyncDuel` la borra en el mismo cuadro y el impacto nunca aparecía. Ahora se arma desde `SyncDuel`; lo confirma la escena del camino real.
  - Los aros de los retratos dibujados con `MakeBox` no se veían. Pasaron a círculos de línea.

Capturas: `Saved/Screenshots/RedesignV1_5_defense.png`, `RedesignV1_5_defense_pick.png`, `RedesignV1_5_impact.png` y `RedesignV1_5_impact_live.png`. A mitad de la etapa la ventana de PIE pasó a 2566 × 1398, así que las últimas capturas tienen bandas negras a los lados por la proporción de la ventana; el diseño es el mismo.

**Pendiente o no verificado:**
- La ventana de defensa no se jugó a mano de punta a punta: elegir una carta, jugarla y volver a la mesa.
- En los eliminados el retrato se oscurece pero no pierde el color, porque Slate no desatura.
- Con manos muy grandes las cartas de la fila se superponen y los marcos turquesa se tocan.

## Rediseño v1, etapa 6: pantallas fuera de la mesa — 11/12/2026

Tres pantallas nuevas según los conceptos `Menu`, `Personajes` y `Victoria`. Son solo presentación: no tocan reglas, decisiones del bot ni aleatoriedad del duelo.

- **Arte:** `Scripts/generate_redesign_screens.py` (Pillow) escribe en `SourceArt/Redesign/Screens` `T_Menu_Bg` (cielo #2A0C0E → #5A1A17, luna, lomas, panel oscuro a la izquierda), `T_Setup_Bg` (radial cálido, halo y sombra) y `T_Victory_Bg` (luna detrás del ganador y suelo curvo). `Scripts/apply_redesign_screens.py` los importa a `/Game/HookOrCrook/Textures/Redesign/Screens` (sRGB, BC7, grupo UI).
- **Menú principal** (`BetaMenu.inl`, `MenuScreen=1`):
  - Los cinco pistoleros de pie sobre la loma; logo de 456 de ancho y el lema "Un saloon al borde de la galaxia. Una bala para cada uno."
  - Botones: "Jugar contra bots" (pólvora, en nueve partes), "Partida con amigos" y "Opciones" con PRÓXIMAMENTE (sin acción), "Pistoleros" (abre la elección) y "Cómo se juega" (abre la ayuda sobre el menú).
  - Pie "BETA · REGLAMENTO V0.8" y "SALIR DEL JUEGO".
  - Tab, flechas y Enter recorren solo los botones activos.
- **Elige tu pistolero** (`MenuScreen=2`, sustituye la configuración anterior):
  - Figura elegida, nombre, línea del personaje y el aviso "El pistolero es tu imagen en la mesa: no cambia las reglas ni las cartas."
  - Fila de cinco bustos.
  - Panel "Preparar la mesa": RIVALES 1–5, DIFICULTAD (Fácil/Normal/Difícil), resumen "N jugadores en la mesa · mano inicial de 5 o 4 cartas." con la descripción de la dificultad, y "Sentarse a la mesa".
  - Al sentarse, `LocalCast` queda fijado y `ShuffleRivals()` sortea los otros cuatro personajes para los bots (`RivalCast` en `RivalsUi.inl` usa ese sorteo). Ningún bot repite tu personaje salvo con 5 rivales.
- **Fin de la partida** (`ScreensUi.inl`; sustituye el recuadro de `PolishUi.inl`):
  - Ganador grande con la luna detrás, "EL ÚLTIMO EN PIE" o "LA ÚLTIMA EN PIE" según `bFeminine` (más " · TÚ" si ganas) y el nombre en Pirata 230.
  - Sin superviviente: "NADIE QUEDA EN PIE" y "Empate".
  - Panel "Orden de caída": bustos grises numerados y lo que eliminó a cada uno. La causa se toma del registro del turno en que cae: bala revelada ("Bite the Dust! de Lecler"), carta jugada ("Switcheroo de Veyra Calder") o "Veneno".
  - "Otra ronda" (`StartDuel`), "Volver al menú" (`ExitDuel`) y "Ver el registro de la partida" (abre el historial expandido sobre la mesa terminada).
  - La pantalla espera a que termine el momento de impacto.
- **Escenarios QA nuevos:** `screen_home`, `screen_setup` (elige a Veyra, 4 rivales, Normal; se sienta y comprueba que los bots no repiten personaje), `screen_victory` y `screen_draw` (tres o cuatro caídas con causa leída del registro).
- **Compilación:** los parches de Live Coding dejaron de activarse a las 18:23 porque Smart App Control de Windows bloqueaba los binarios nuevos. El usuario lo desactivó, y la etapa 6 se compiló completa con `Build.bat`. El editor se abre con `-ModelContextProtocolStartServer` para que unreal-mcp responda.
- **Capturas sin bandas negras:** `Scripts/crop_qa_capture.py` recorta las capturas de la ventana PIE al área 16:9 de la mesa y las deja a 1280×720.
- **Verificación:** HookOrCrook.* 33/33. QA `screen_home`, `screen_setup`, `screen_victory`, `screen_draw` con passed=1. Capturas: `Saved/Screenshots/RedesignV1_6_home.png`, `_setup.png`, `_victory.png`, `_draw.png`.
## Rediseño v1: verificación de lo pendiente de las etapas 3 a 5 — 11/12/2026

Hecha en el mismo editor y PIE, después de cerrar la etapa 6. Escenarios QA nuevos: `verify_drum`, `verify_restock`, `verify_wall`, `verify_explorer_actions`, `verify_explorer_bullets`, `verify_defense_flow` y `verify_defense_big`. Todas las capturas están en `Saved/Screenshots/`, recortadas a 16:9 con `Scripts/crop_qa_capture.py`.

| # | Punto | Estado | Evidencia |
|---|---|---|---|
| 1 | Giro del tambor y vuelo de la bala | Verificado | `HOC_VERIFY drum spin=60.0 time=0.35 remaining=14->13` y `restock spin=360.0 time=0.90`; `Verify_1_drum_spin/_flight/_landed.png` (la bala llega a "Última: Bite the Dust!"), `Verify_1_restock.png` |
| 2 | Cartas jugables levantadas sobre "MAZO DE BALAS" / "Última" | Pendiente (diseño) | `Verify_2_3_wall.png`, `Verify_4_panel.png`: con 7 o más cartas, las jugables (suben 220, según el documento) tapan la etiqueta del tambor y el hueco de "Última" |
| 3 | Mano con muchas jugables: ¿pared? | Pendiente (diseño) | `Verify_2_3_wall.png`: con 12 cartas (10 jugables) se forma una pared escalonada; las no jugables quedan delante de las jugables vecinas |
| 4 | Detalle al pasar el cursor, panel con carta, historial y pausa | Verificado | `Verify_4_hover.png`, `_panel.png`, `_history.png`, `_pause.png`. Observaciones: el detalle y el historial tapan la placa del rival de la derecha, y la pausa conserva el estilo antiguo (azul y Roboto) |
| 5 | Explorador de descartes y pila pendiente con miniaturas viejas | Corregido | Ahora usan el arte nuevo (`T_Hand_XX` para acciones; caras de bala de la etapa 5 con su brillo) y el explorador pasa a la paleta del saloon. `Verify_5_explorer_actions.png`, `_explorer_bullets.png`, `_stack.png`. Sigue pendiente: los textos de la pila tapan la placa del rival de la derecha |
| 6 | Ventana de defensa a mano, de punta a punta | Verificado | Clic en Steel Shield, clic en "Jugar", resolución y vuelta a la mesa: `HOC_VERIFY defense_flow picked=1 played=1 blocked=1 wounds=1 moment=0`; `Verify_6_defense_flow.png` |
| 7 | Retratos de eliminados no del todo grises | Corregido | `Scripts/generate_gray_portraits.py` + `apply_gray_portraits.py` crean `T_Portrait_<key>_Gray`; `PortraitFor(Cast,bGray)` los usa en tu lugar, en el impacto y en el orden de caída. `RedesignV1_5_impact.png`, `Verify_7_falls.png` |
| 8 | Fila de cartas con manos muy grandes en defensa | Verificado | `Verify_8_defense_big.png`: 12 cartas caben entre tu placa y el panel; se leen el tipo y el comienzo del nombre |
| 9 | Capturas de la etapa 5 sin bandas negras | Corregido | `RedesignV1_5_defense.png`, `_defense_pick.png`, `_impact.png`, `_impact_live.png` rehechas a 1280×720 |

Compilación con Live Coding correcta tras cada cambio. HookOrCrook.* 33/33. Todos los escenarios QA con passed=1.
## Rediseño v1: decisiones de diseño tras la verificación — 12/12/2026

La sesión principal aprobó la etapa 6 y resolvió las decisiones pendientes. Esto es lo aplicado:

| Decisión | Cambio | Evidencia |
|---|---|---|
| 1. Subida de las jugables (puntos 2 y 3) | `FHookHandFanLayout::PlayableLift(Count)`: 200 (+40 de foco, unas 220) hasta 6 cartas; desde 7, 22 menos por carta hasta 90 con 11 o más. `SafeLift(Index,Count)` calcula cuánto puede subir cada carta sin que su borde superior entre en la franja de los rótulos (x 1460 a 2200, y < 1632: "MAZO DE BALAS" / "RECARGAR EL TAMBOR" y "Última: …"). `CardLift` toma la menor de las dos, con un mínimo de 90. La separación entre cartas no cambia: con 10 jugables y subida de 90 ya no se ve una pared. `REDISENO_V1.md` está actualizado. | `HOC_VERIFY verify_wall7 hand=9 playable=7 lift=90-134`, `verify_wall hand=12 playable=10 lift=90-90` (holgura -2 px, dentro del margen de la franja). `Verify_Fix_hand7.png`, `Verify_Fix_hand10.png`, `Verify_Fix_defense_big.png` |
| 2. Detalle, historial y pila no tapan a los rivales | Historial: columna izquierda (`FeedRect`, x 40 a 520, y 300 a 1180), con Barlow Condensed. Detalle de carta y pila: franja derecha (`RightBandRect`, x 2976 a 3776), desde debajo de la placa de rival más baja de esa zona hasta y 1676. Mientras la franja está ocupada, el panel de acción no dibuja fase ni instrucción. Con la carta seleccionada, el estado ("Lista para jugar." o el motivo) va al pie del detalle; con la pila, la instrucción va al pie de la pila. La pila pasa a una cuadrícula de 2 × 2 con insignias de orden; `StackCellRect` sirve para dibujar y para el clic. | `Verify_Fix_hover.png`, `Verify_Fix_panel.png`, `Verify_Fix_history.png`, `Verify_Fix_stack.png`, `Verify_Fix_stack_targets.png`, `Verify_Fix_rivals5.png` |
| 3. Menú de pausa | Fondo #0A0503, panel `SetupPanelBrush`, título "Pausa" en Pirata One con brillo, "Continuar partida" con el botón pólvora y el resto con los botones secundarios del menú, todo en Barlow Condensed. La geometría (`PauseAt`) no cambia. | `Verify_Fix_pause.png` |
| 4. Con 5 rivales uno repite tu personaje | Se queda como está. | — |

Pruebas ajustadas:
- QA `player`: ahora exige que la carta jugable suba al menos `MinPlayableLift`; antes pedía 200.
- QA `stack` / `stack_targets`: hacen clic en `StackCellRect(0/2)` en lugar de en coordenadas fijas.
- `verify_wall` / `verify_wall7` / `verify_defense_big`: comprueban además la subida mínima y la holgura con los rótulos.

Ninguno de estos cambios toca una regla del juego.

Live Coding correcto (dos compilaciones). HookOrCrook.* 33/33. QA con passed=1: `verify_wall7`, `verify_wall`, `hover`, `attack`, `history`, `pause`, `stack`, `stack_targets`, `player`, `player_defense`, `verify_defense_flow`, `verify_defense_big` y `rivals5`.

Fuera de lo pedido: en algunas capturas sigue apareciendo el aviso "TU TURNO" en Roboto en el centro, sobre el rival de enfrente. Es del estilo antiguo y no lo he tocado.
## Rediseño v1: panel de acción más bajo — 12/12/2026

Pedido del usuario: bajar el panel de acción y su texto para que tapen menos el lado derecho de la mesa, bajo el jugador de la derecha. En su captura había marcado el rótulo de fase, la instrucción ("Decide …") y el botón. Ese texto es lo que llamó "log de eventos"; el historial ya estaba en la columna izquierda desde el ajuste anterior.

- **Desplazamiento:** todo el panel baja 140. Botón principal en y 1830 a 2003, antes 1690 a 1863. Botón secundario en y 2026 a 2116, antes 1892 a 1998, y 16 más bajo de alto (90 en vez de 106). La instrucción termina en y 1801, antes 1661.
- **Resultado:** el rótulo de fase ya no se pega al mazo de acciones y queda 44 de margen hasta el borde inferior. La mano no se toca.
- **Franja derecha:** el detalle de carta y la pila de acciones pendientes crecen esas mismas 140; ahora terminan en y 1816.
- **Aviso de avance asistido:** "Sin respuestas · continuando" y su barra bajan a y 2058 / 2092.
- Las pruebas usan `PrimaryRect()` / `SecondaryRect()`, así que no ha hecho falta ajustarlas.

Compilación:
- Antes de esta tarea, el editor (abierto a las 9:48 sin unreal-mcp) se reinició con aprobación del usuario.
- Primero se hizo una compilación completa sin el cambio, para la captura de antes.
- El cambio se aplicó después con Live Coding.

Resultado: HookOrCrook.* 33/33. QA con passed=1: `attack`, `rivals5`, `stack`, `stack_targets`, `player`, `player_defense`, `verify_defense_flow` y `hover`.

Capturas: `PanelLow_before_attack/rivals5/stack.png` y `PanelLow_after_attack/rivals5/stack/player/defense/defense_flow/hover/stack_targets.png`.
### Ajuste: panel pegado al borde inferior — 12/12/2026

El usuario lo esperaba más abajo, así que el panel se pega al borde inferior y se compacta:
- **Botón principal:** y 1904 a 2054, 150 de alto (antes 173). La textura del botón se escala a ese alto y el texto llega hasta Pirata One de 82 (antes 91).
- **Botón secundario:** y 2068 a 2142, 74 de alto, con el texto en Barlow de 40. Queda a 18 del borde de 2160.
- **Texto:** la instrucción termina en y 1886, con 56 entre líneas (antes 60), y el rótulo de fase queda 50 por encima (antes 73).
- **Franja derecha:** el detalle de carta y la pila terminan en y 1888.
- **Aviso de avance asistido:** pasa a y 2098, con la barra en y 2136.
- En total el panel bajó 214 respecto al original y se ve mucho más del lado derecho de la mesa. La mano no se toca.

Resultado:
- Live Coding correcto. HookOrCrook.* 33/33.
- QA con passed=1: `rivals5`, `attack`, `stack`, `player`, `player_defense`, `stack_targets`, `verify_defense_flow` y `hover`.
- Capturas: `PanelLow2_after_rivals5/attack/stack.png`, que se comparan con `PanelLow_before_*`.

### Log de eventos siempre visible y cara del objetivo — 12/12/2026

Pedido del usuario: "la idea es que el log se mantenga siempre visible y con fondo transparente encima del boton de accion y quiero que a parte de la carta jugada si esta dirigida a alguien se vea el circulo con la cara de a quien fue dirigida".

- **Log sobre el botón** (`DrawEventStrip` en `CleanTableUi.inl`): las últimas 6 entradas del registro, sin fondo, con sombra para que se lean sobre el tapete. Ocupa la banda derecha (x 2976–3776, desde debajo de las placas de los rivales hasta y 1716), justo encima del rótulo de fase y del botón. La entrada más nueva va abajo y las viejas se atenúan. Barlow 36, hasta 2 líneas por entrada; la flecha "→" se muestra como "»" porque Barlow no la trae. Las acciones van en dorado y el daño en rojo.
- **Cara del objetivo**: si una línea "X juega <carta> → <jugador>" va dirigida a alguien, sale su retrato en círculo (aro latón, gris si está eliminado) al final de la línea del log. La carta que queda arriba del descarte de acciones lleva también la cara de su objetivo en la esquina inferior derecha (`DrawLastPlayedTarget`). En la pila de acciones pendientes, el detalle muestra "Objetivo:" con las caras.
- **Cuándo cede el sitio**: el log se oculta mientras la banda derecha está ocupada (detalle de carta al pasar el ratón, pila de acciones pendientes) y durante los momentos a pantalla completa (defensa, impacto, victoria). Si el historial completo está abierto, el log también se oculta para no duplicarlo.
- No tapa la mano ni las placas: la banda arranca por debajo de las placas que la cruzan (`RightBandTop`) y termina encima del panel de acción.
- Los objetivos se leen del texto del registro (`Duel.Events`). No se ha tocado `LocalDuelState.h`, `DuelActions.inl` ni `SimulationBotPolicy.inl`.
- QA nuevo: `log_target` mete en el descarte una carta dirigida a ti y otra a un rival, y comprueba que la de arriba muestra al rival (Bot 1) y que el log está visible.
- Verificación: Live Coding sin errores; HookOrCrook.* 33/33; QA `log_target`, `rivals5`, `attack`, `stack`, `stack_targets`, `hover`, `player`, `player_defense`, `verify_defense_flow`, `verify_defense_big`, `history`, `moment_defense` y `screen_victory` con passed=1. Capturas: `Saved/Screenshots/LogStrip2_*`.

### Ajuste: caras del log y aviso "TU TURNO" — 12/12/2026

Retoques pedidos a través de la sesión del motor; el usuario delegó las decisiones de diseño.

- **Caras del log**: en las líneas de dos renglones la cara quedaba encima del texto. Ahora cada línea con objetivo reserva una columna a la derecha (78 por cara, aro incluido, más 14 de margen). El texto se parte antes de esa columna y nunca pasa por debajo, y la cara se alinea con el primer renglón.
- **Aviso "TU TURNO" quitado**: se quitó el aviso flotante del centro de la mesa (`PolishUi.inl`), que salía sobre el rival del centro al empezar cada turno; con un rival, mostraba su nombre. La barra de turno y el log ya dicen de quién es el turno. Ninguna prueba ni escenario QA dependía de él.
- Verificación: Live Coding sin errores; HookOrCrook.* 33/33; QA `log_target`, `rivals5`, `attack`, `stack`, `stack_targets`, `verify_defense_flow`, `player` y `hover` con passed=1. Captura de la carta dirigida: `Saved/Screenshots/LogStrip3_target.png`.

## Rediseño v1 · Etapa 7: duelo como espectador — 13/12/2026

**Qué se hizo** (`SpectatorUi.inl`, nuevo; enganches en `TableUi.h`, `MomentsUi.inl`, `ArenaFlowUi.inl`, `CleanTableUi.inl`, `BetaMenu.inl`). No se tocaron `LocalDuelState.h`, `DuelActions.inl` ni `SimulationBotPolicy.inl`.

- **Cuándo aparece:** en la defensa de cualquier bala cuyo objetivo no eres tú: un bot que defiende, el daño secundario de Bite the Dust, un desvío y la bala extra de High Noon. Incluye las ventanas Response/ActionChoice abiertas desde la defensa. Si el objetivo eres tú, se usa sin cambios la ventana de defensa de la etapa 5. Con @#$%! el motor no pasa por la defensa, así que el duelo no se abre y se va directo al impacto.
- **Escena:**
  - Defensor a la izquierda (x 96, alto 1824, brillo 90 %) y atacante (`EffectSender`) espejado a la derecha (x 2712, alto 1920, contorno rojo suave).
  - Barras de cine de 134, fondo radial #3A1512 → #1A0A08 → #0A0404 y franja roja a −8°.
  - Kicker "TURNO N · ESTÁS MIRANDO" (Barlow 700 41, #D9B48A) y título en Pirata One 144 con sus variantes: "dispara a", "recibe la mordida", "desvía el disparo a", "la serpiente muerde a".
  - Bala de 624×864 rotada −3°.
- **Estado:** píldora "<defensor> elige su defensa" con puntos animados. Cuando el defensor juega, pasa a "<defensor> juega <carta>" con la miniatura de la carta.
- **Objetivos de la bala** (solo con más de uno): panel en (2832, 202) de 720 de ancho.
  - Defensor actual con anillo rojo y "defendiendo ahora".
  - Los que esperan, atenuados y con el motivo ("por Bullseyes · espera").
  - Los resueltos con ✓ y el resultado (−N, bloqueó, esquivó, desvió).
  - El duelo no se cierra entre objetivos: queda un margen de 0,35 s y un fundido de figuras de 0,2 s.
- **Panel de respuesta** en (960, 1570), 1920 de ancho.
  - Tu retrato con aro de latón y "PUEDES RESPONDER CON".
  - Grandes, solo las cartas que el motor te deja jugar ahora (`CardPlayable`); el resto de la mano, pequeño y atenuado.
  - Botón dorado "Responder" (#E8B84A → #A77A2C, texto #1B0D09). Abre la mesa normal con la carta ya elegida; el duelo vuelve cuando la jugada se resuelve.
  - Sin cartas jugables muestra solo "Sin respuestas posibles".
- **Barra de avance:**
  - "Sigue solo en N s" y botón "Saltar". Reemplaza el aviso del avance asistido mientras el duelo está abierto, con el mismo temporizador y la misma lógica de `FHookUiAdvancePolicy`.
  - Con un bot decidiendo, el tiempo es el retraso del rival, estirado a un "beat" de 2,2 s (1,1 s en "Rápida") para que la escena se pueda leer.
  - "Saltar", o cualquier tecla, equivale a pasar. Si el bot decide, adelanta su jugada. Escape abre la pausa.
- **"Cámara de duelo"** en Opciones del menú principal (ahora habilitado) y en la pausa (sexta fila). Se guarda en `GameUserSettings.ini`, sección `[HookOrCrook.Options]`, clave `DuelCamera`.
  - "Siempre" (por defecto).
  - "Solo cuando me afecta" (solo la etapa 5).
  - "Rápida" (mitad de duración, sin animación de entrada).
- **Ritmo:** entrada y salida de 0,3 s.

**QA nuevos** (todos passed=1):

| Escenario | Qué comprueba | HOC_VERIFY |
|---|---|---|
| `spectator_basic` | Bot 1 dispara a Bot 2. Sin respuestas posibles, "Saltar" pasa la prioridad y con el bot decidiendo adelanta su turno. | pass, passed, shown, botskip = 1 |
| `spectator_respond` | Bot 2 bloquea con Steel Shield y, desde el panel, respondes con Outlawed. La mesa se abre con la carta elegida, la jugada entra en la pila contra el Shield y el duelo vuelve. | offer, table, played, back = 1 |
| `spectator_multi` | Bullseyes con dos objetivos. Lista Bot 2 "defendiendo ahora" y Bot 3 "por Bullseyes · espera"; tras resolver, Bot 2 queda "✓ −1", Bot 3 pasa a defender y el duelo sigue abierto. | queue, advanced, open = 1 |
| `spectator_setting` | Con "Solo cuando me afecta" el duelo no aparece. No se guarda: es una prueba. | hidden = 1 |

**Resultado:**
- Build completo y Live Coding correctos.
- HookOrCrook.* 33/33.
- Regresiones en passed=1: `verify_defense_flow`, `moment_defense`, `pause`, `pause_flow`, `screen_home`, `screen_setup`, `stack`, `rivals5`, `assist`.
- Capturas: `Saved/Screenshots/RedesignV1_7_basic.png`, `_respond.png`, `_multi.png`, `_setting.png` (mesa normal, sin duelo) y `_pause.png` (pausa con "Cámara de duelo · Siempre").

**Pruebas ajustadas:**
- `assist` fallaba si se corría después de `stack`: ese escenario deja el puntero simulado (`AimMouse`) encima de la pila y el avance asistido lo tomaba como "leyendo la mesa". No venía de esta etapa. Ahora `assist` limpia el puntero y el hover al empezar.
- El smoke `RunActionUiSmoke` fija la cámara en "Siempre" sin guardarla.
- La pausa tiene 6 filas: Y = 712 + i·146, alto 116. La navegación con teclado ahora usa `%6`.
## Rediseño v1: cierre de pendientes visuales — 15/12/2026

El usuario aprobó cerrar los cuatro pendientes que no necesitaban material suyo ("Sí, los cuatro") y eligió el nombre del forajido ("Jesse Hook"). Lo trajo la sesión "Motor de reglas al reglamento v0.8".

| Pendiente | Qué se hizo |
|---|---|
| Nombre del forajido | `CastInfo` en `RivalsUi.inl`: "[Nombre pendiente]" pasa a "Jesse Hook". Se ve en la placa, el log, los títulos de los momentos, la elección de pistolero y la victoria. Desaparece el "[" que en Pirata One parecía una "l". |
| Reparto provisional | No hizo falta cambiar código. En el juego siempre se entra por "Sentarse a la mesa", que sortea los bots (`ShuffleRivals`); "Otra ronda" y el botón de nueva partida conservan esa mesa. El orden fijo de la etapa 2 solo lo alcanzan los escenarios QA, que vacían `RivalShuffle` para tener resultados deterministas. Quedó anotado en el comentario de `RivalCast`. |
| Figuras solapadas con 5 rivales | `RivalSeat`: con 5 rivales el arco va de x 300 a 3540 (antes de 480 a 3360) y las escalas son 0,80 / 0,86 / 0,90 / 0,86 / 0,80 (antes 0,85 solo en los extremos). Con 1 a 4 rivales nada cambia. Las zonas de clic salen de `RivalSeat`, así que se movieron solas. |
| "Tu personaje tiene el turno" con el turno de otro | No es un error del juego. El motor escribe "Tu personaje" solo cuando el que actúa eres tú. El escenario `rivals5` arrancaba tu turno y luego pasaba el turno a Veyra a mano, así que en el log quedaban tus líneas. Ahora el escenario reescribe el log con el turno de Veyra y fija las heridas previas, para que no salgan los "+3" y "+4" de animación. |
| `REDISENO_V1.md` | Nombre del forajido, asientos con 5 rivales, la franja derecha hasta y 1888, "Opciones" activo y una sección nueva, "Pendientes visuales", con lo cerrado, lo abierto y lo decidido. |

**Sigue abierto, a la espera de arte del usuario:** figuras `_Full` de 2048 px o más. Las actuales miden unos 1000 px y en el duelo a pantalla completa se ven blandas.

**Resultado:**
- Live Coding correcto. HookOrCrook.* 33/33.
- QA con passed=1: `rivals5`, `rivals3`, `rivals1`, `aim_flow`, `six_players`, `screen_victory`, `screen_setup`, `screen_home`, `spectator_multi`, `stack_targets` y `verify_defense_flow`.
- Capturas en `Saved/Screenshots/`: `Pending_before_rivals5/rivals3/setup.png` y `Pending_after_rivals5/rivals3/victory.png`.
## Rediseño v1: registro a la izquierda y panel de acción limpio — 15/12/2026

El usuario aprobó las dos cosas ("adelante"). El mensaje llegó desde la sesión "Motor de reglas al reglamento v0.8".

**Registro a la izquierda** (`CleanTableUi.inl`, `PlayerAreaUi.inl`, `TableUi.h`):
- **Posición:** el log sin fondo pasa de encima del botón de acción a la izquierda: `EventStripRect` = x 60 a 1180, y 1306 a 1516, entre las placas y tu retrato. Mismo formato que antes: Barlow 36 con sombra, la línea más nueva abajo y la cara del objetivo en su columna. Caben unas 4 líneas.
- **Pestañas:** encima, "REGISTRO" con una flecha de trazo (`LogTabRect`, x 40 a 250, y 1238 a 1292) y "Ver todo" (`LogAllRect`, x 262 a 400).
  - La pestaña oculta o muestra el log. Oculto, solo quedan las dos pestañas y la flecha apunta a la derecha.
  - La tecla L hace lo mismo y, si el historial completo está abierto, lo cierra.
- **Estado guardado:** `GameUserSettings.ini`, sección `[HookOrCrook.Options]`, clave `EventLogHidden`. Visible por defecto. Las escenas QA no escriben la preferencia (`bLogPrefsLocked`).
- **Historial completo:** "Ver todo" o el botón de arriba a la derecha lo abren en la misma columna (`FeedRect`, x 40 a 760, y 300 a 1500), con el botón "Cerrar". Esc o L también lo cierran. Mientras está abierto tapa la figura del rival del extremo izquierdo, pero no su placa.
- **Cuándo se oculta solo:** en la ventana de defensa, el duelo de espectador, el impacto, la victoria y el explorador de descartes. Ya no depende de la franja derecha, porque no la comparte.

**Panel de acción limpio** (`LocalDuelUi.inl`):
- Sin el rótulo de fase ("PREPARAR EL DISPARO"), que ya está en las pastillas de la barra de turno.
- **Esperando a otro:** nada encima del botón. El botón dice "Esperando a <nombre>…", por ejemplo "Esperando a Veyra Calder…" (antes, "Esperando al rival...").
- **Tu decisión, o mientras apuntas:** solo la instrucción concreta, por ejemplo "Juega cartas de Ataque o revela la bala contra Lecler.".
- **Sin cambios:**
  - Con una carta elegida, el estado ("Lista para jugar." o el motivo de bloqueo) sigue al pie del detalle en la franja derecha.
  - La pila de acciones pendientes conserva su indicación al pie.
  - La elección en la mano (Shocker!, Guns Down, Second Wind) conserva el nombre de la carta como rótulo, porque explica por qué se elige.

**QA:**
- **Escenas nuevas:**
  - `log_left`: comprueba con 5, 1 y 3 rivales que ni el log ni las pestañas tocan una placa ni tu retrato. También los clics en la pestaña (ocultar y mostrar), "Ver todo", "Cerrar", la tecla L, y que en tu turno haya instrucción y "¡Disparar!".
  - `log_hidden`: la misma escena, dejando el log oculto para la captura.
- **Ajuste:** `rivals5` exige además que el botón diga "Esperando a Veyra Calder…".

**Resultado:**
- Live Coding correcto. HookOrCrook.* 33/33.
- QA con passed=1: `log_left`, `log_hidden`, `history`, `rivals5`, `attack`, `log_target`, `hover`, `stack_targets`, `player`, `verify_defense_flow`, `spectator_basic`, `pause_flow`, `screen_victory` y `assist`.

**Capturas** en `Saved/Screenshots/`:
- Antes: `LogLeft_before_turn/waiting/history/log.png`.
- Después: `LogLeft_after_turn/waiting/history/log/hidden.png`.

**Observación:** cuando tu flecha de objetivo apunta a un rival de la izquierda, cruza las últimas líneas del log. Se sigue leyendo gracias a la sombra del texto.
## Rediseño v1: estilo nuevo de las cartas de bala — 15/12/2026

El usuario aprobó la propuesta ("me gusta"), con los colores por categoría tal como se mostraron. El mensaje llegó desde la sesión "Motor de reglas al reglamento v0.8". La hoja de muestra es `Saved/Screenshots/BulletStyle_proposal.png`.

**Qué cambió:** solo arte. No se tocó código ni materiales: las texturas nuevas se importan con el mismo nombre que las anteriores.
- **`T_Bullet_XX`** (`/Game/HookOrCrook/Textures/Bullets`): la carta de mesa, a 560 × 800 (proporción 0,7, la de la carta 3D).
  - Ajustes iguales a `import_bullets.py`: sin sRGB, TC_EDITOR_ICON. `M_Bullet_XX` la sigue elevando a 2,2 y usa su alfa como máscara (esquinas redondeadas).
  - Se ve en la revelación 3D, en el descarte de balas de la mesa y en la elección de bala (`BulletInspectBrushes`).
- **`T_BulletFace_XX`** (`/Game/HookOrCrook/Textures/Redesign/Moments`): la cara grande, a 928 × 1216 con el margen de 80 para el brillo, que ahora es del color de la categoría en vez de siempre rojo.
  - Ajustes iguales a la etapa 5.
  - Se ve en la ventana de defensa, el duelo de espectador, el explorador de descartes y las acciones pendientes.
- **Diseño:** el arte llena la carta, con un borde de 10 del color de la categoría y radio 24. Abajo, una franja oscura con el nombre (Pirata One) y la categoría (Barlow Condensed 700 espaciada). Arriba a la derecha, una ficha de latón con dos balas. En la cara grande, además, el efecto (Barlow Condensed 600). Los colores están en `REDISENO_V1.md`.
- **Scripts:**
  - `Scripts/generate_redesign_bullets.py` (`--preview` genera la hoja de muestra; sin argumentos, las 10 balas en `SourceArt/Redesign/Bullets`).
  - `Scripts/apply_redesign_bullets.py` (`py` en la consola del editor).
  - `generate_redesign_moments.py` y `apply_redesign_moments.py` ya no generan ni importan `T_BulletFace_XX`, para no pisarlas.
- **Sin cambios:** el reverso (`M_BulletBack`), el tambor y la explosión ilustrada de @#$%!. El arte original queda en `SourceArt/BulletMini`.
- **Copia de seguridad:** `Saved/Backups/BeforeBulletStyle_20261215`, con las texturas y los materiales de balas, las `T_BulletFace` anteriores y los scripts de la etapa 5.

**Resultado:**
- HookOrCrook.* 33/33.
- QA con passed=1: `rounded_discards`, `moment_defense`, `verify_explorer_bullets`, `moment_impact`, `verify_defense_flow`, `verify_drum`, `verify_restock`, `spectator_multi` y `window_defense`.
- `spectator_basic` da passed=1 con el PIE recién abierto, pero falla a veces (`shown=0`) cuando se corre después de otras escenas o dos veces seguidas. El fallo depende del estado que deja la escena anterior; este cambio no tocó código.

**Capturas** en `Saved/Screenshots/`:
- Antes: `Bullet_before_table/defense/spectator/explorer.png`.
- Después: `Bullet_after_table/defense/spectator/explorer/window/impact/flow/drum/restock/multi.png`.
### Ajuste: iconos en blanco y negro — 15/12/2026

El usuario pidió: "talvez que mantengas los iconos negro y blanco para mejor contraste".
- **Icono de efecto:** vuelve el de la carta original, blanco sobre una ficha negra #141619 (78 de diseño), encima del nombre a la izquierda, en la misma esquina que antes. Bite the Dust!, Rattlesnake! y Freeze! conservan además su burbuja con el icono secundario.
  - **De dónde sale:** no hay iconos sueltos; solo existen dentro de las cartas mini de 280 × 400 (`SourceArt/BulletMini`). Se recortan de zonas fijas (el principal en x 15–93, y 308–375; la burbuja con centro (105, 295) y radio 24). Se separan del arte por blancura y se reescalan con LANCZOS y un realce de contraste para que el borde siga nítido.
  - **Calidad:** en la cara grande se nota un poco el reescalado. Para nitidez perfecta harían falta los iconos en vector.
- **Ficha de las dos balas:** pasa de latón a negro con las balas en blanco, como la original. Interpreté "los iconos" como las dos esquinas de la carta vieja.
- **Resultado:**
  - HookOrCrook.* 33/33.
  - QA con passed=1: `spectator_basic` (con el PIE recién abierto), `rounded_discards`, `moment_defense`, `verify_explorer_bullets`, `verify_defense_flow` y `moment_impact`.
- **Capturas:** `Saved/Screenshots/Bullet_icons_table/defense/spectator/explorer/flow/impact.png`.

## Compilación limpia y `spectator_basic` estable — 15/12/2026

- **Compilación completa** (`Build.bat HookOrCrookEditor Win64 Development`) con el editor cerrado: quedan atrás los parches de Live Coding que causaron los dos cierres (`SHookFigmaTable::Pirata()` leyendo `PirataComposite` en la estructura vieja). Regla desde ahora: si un cambio agrega o mueve miembros de una clase con instancias vivas, se compila completo con el editor cerrado.
- **Por qué fallaba `spectator_basic` según el orden:**
  - `shown=0`: `SpectatorBeatKey` (qué disparo ya recibió la pausa extra de lectura) no se borraba. Si el disparo nuevo tenía la misma clave (objetivo × 100000 + número de efecto, como al repetir la escena), no se aplicaba la pausa. En una partida real le pasaba lo mismo al primer disparo de una partida nueva. Corrección: `ResetSpectatorShot()` también pone `SpectatorBeatKey=INDEX_NONE` (`SpectatorUi.inl`).
  - `ConservesCards` falso: la preparación de las escenas de espectador (`TableUi.h`) no devolvía al mazo una carta que la escena anterior dejó en `ResolvingCard`. Ahora la devuelve. Es solo código de QA; no se tocó `LocalDuelState.h`.
- **Resultado:**
  - HookOrCrook.* 33/33.
  - `spectator_basic` pasa dos veces seguidas, después de `moment_defense`, después de `verify_restock` y después de las otras escenas de espectador.
  - QA con passed=1: `spectator_respond`, `spectator_multi`, `spectator_setting`, `rounded_discards`, `moment_defense`, `verify_restock`, `log_left`, `rivals5`, `verify_defense_flow`, `assist`, `screen_victory` y `screen_home`.
