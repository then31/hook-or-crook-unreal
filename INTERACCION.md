# Hook or Crook — primera interacción para PC

Abre unreal.uproject, espera a que se cargue MainTable y pulsa Play.

- Pasa el ratón por una carta para verla ampliada.
- Haz clic para seleccionarla. Otro clic en la misma carta la deselecciona.
- Elige uno de los cinco rivales y pulsa Jugar carta.
- La carta sale de la mano y aparece en el panel de la mesa con su destinatario.
- Cancelar conserva las cartas. Reiniciar prueba repone las cuatro cartas.

Esta es una prueba local de interfaz. Elegir un rival para cualquier carta sirve para comprobar el recorrido; todavía no representa las restricciones ni los efectos del reglamento. No hay turnos, bots ni conexión multijugador en esta entrega.

Implementación: módulo HookOrCrook, controlador HookTableController y estado independiente InteractionState. La interfaz usa Slate nativo, con escalado uniforme y recursos del proyecto. Los Blueprints y el mapa siguen siendo editables.

Compilación: HookOrCrookEditor / Win64 / Development. Dependencias instaladas: Visual Studio Build Tools 2022 17.14, MSVC 14.44, Windows SDK 10.0.26100 y .NET Framework SDK 4.8.

Prueba automatizada: HookOrCrook.Interaction.SelectionAndConservation. Comprueba selecciones inválidas, requisito de objetivo, cancelación, cambio de carta, rechazo de doble jugada y conservación de las cuatro cartas.

## Mano en abanico
Las cartas se superponen y se elevan al señalarlas o seleccionarlas. No hay un límite de cartas en mano. Usa la rueda sobre el abanico o las flechas laterales para recorrer manos grandes. El contador muestra la cantidad actual, sin máximo. El botón + Carta de prueba permite ampliar la mano de esta demo; no representa todavía el robo reglamentario. Las copias tienen identidades independientes. Prueba adicional: HookOrCrook.Interaction.LargeHand (120 cartas).

## Cartas físicas y fondo original
La mano usa actores 3D con anverso, reverso y canto. La cámara está en perspectiva. La selección se comprueba contra la geometría visible y las cartas se elevan y se trasladan al centro con interpolación. El fondo es bg_game.png importado sin modificar el original, colocado sobre un plano. La ampliación de lectura y los botones siguen siendo interfaz. Las cartas fuera del área visible se ocultan y no interceptan clics; no se descartan ni limitan la mano. El mapa anterior está respaldado en Saved/Backups/BeforePhysicalCards.

## Bala protagonista
El mazo de balas está a la izquierda y el de acciones a la derecha. Eat Lead es una bala visual de muestra en el centro; todavía no se roba ni se resuelve automáticamente. Las acciones jugadas se colocan en el espacio lateral derecho. El abanico es más frontal, compacto y con las cartas centrales delante; mantiene grosor 3D y mano sin límite.
