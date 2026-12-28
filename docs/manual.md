# Manual de usuario

Para Vuelta 1.2. [Volver a la página principal](../README.md)

- [Primeros pasos](#primeros-pasos)
- [El icono de la bandeja](#el-icono-de-la-bandeja)
- [La ventana](#la-ventana)
- [Los ajustes](#los-ajustes)
- [Que solo trabaje cuando no estás](#que-solo-trabaje-cuando-no-estás)
- [Atajos de teclado](#atajos-de-teclado)
- [Si algo no sale como esperas](#si-algo-no-sale-como-esperas)
- [Actualizar y desinstalar](#actualizar-y-desinstalar)

## Primeros pasos

1. Instala Vuelta y ábrela. También está en el menú Inicio.
2. No tienes que configurar nada: ya está activa y da la primera vuelta a los 3 minutos.
3. Cierra la ventana. Vuelta sigue funcionando en la bandeja, junto al reloj, y arranca con Windows.

## El icono de la bandeja

Si no lo ves, está en la flecha **^**. Arrástralo a la barra para tenerlo a mano.

| | Estado |
| :---: | --- |
| <picture><source media="(prefers-color-scheme: dark)" srcset="img/icono-activa-oscuro.png"><img src="img/icono-activa-claro.png" width="48" alt="Anillo con un punto verde"></picture> | **Activa.** Da vueltas cada cierto tiempo. |
| <picture><source media="(prefers-color-scheme: dark)" srcset="img/icono-pausa-oscuro.png"><img src="img/icono-pausa-claro.png" width="48" alt="Anillo sin punto"></picture> | **En pausa.** No mueve el cursor. |

Un clic abre o cierra la ventana, y un doble clic activa o pausa. Con el clic derecho sale el menú, que es también donde se cierra la app por completo:

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="img/menu-oscuro.png">
    <img src="img/menu-claro.png" width="337" alt="Menú del icono: Abrir, Pausar, Dar una vuelta ahora, Ajustes y Salir.">
  </picture>
</p>

## La ventana

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="img/ventana-oscuro.png">
    <img src="img/ventana-claro.png" width="460" alt="Ventana principal con cinco controles numerados, de arriba abajo: engranaje, cuenta regresiva, Activo, Abrir con Windows y Dar una vuelta ahora.">
  </picture>
</p>

1. **Engranaje.** Abre los ajustes.
2. **Cuenta regresiva.** Lo que falta para la próxima vuelta.
3. **Activo.** Activa o pausa las vueltas.
4. **Abrir con Windows.** Si lo apagas, tendrás que abrir Vuelta a mano cada vez.
5. **Dar una vuelta ahora.** Mueve el cursor en ese momento, aunque esté en pausa. La cuenta empieza de nuevo.

## Los ajustes

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="img/ajustes-numerados-oscuro.png">
    <img src="img/ajustes-numerados-claro.png" width="460" alt="Ajustes con cinco controles numerados, de arriba abajo: Una vuelta cada, Activarse sola, Sin actividad por, Tamaño de la vuelta y Dar una vuelta ahora.">
  </picture>
</p>

1. **Una vuelta cada.** El tiempo entre vueltas, en minutos y segundos. Va de 5 segundos a 120 minutos.
2. **Activarse sola.** Vuelta trabaja solo cuando no estás. Viene apagada.
3. **Sin actividad por.** Cuánto tiempo sin tocar el mouse ni el teclado cuenta como que te fuiste.
4. **Tamaño de la vuelta.** La pequeña mide 28 píxeles de ancho; la mediana, 80, y la grande, 180. Si tu pantalla usa una escala mayor al 100 %, crecen en la misma proporción.
5. **Dar una vuelta ahora.** Sirve para ver el tamaño que elegiste.

Los cambios se guardan solos. Para volver, usa la flecha o la tecla <kbd>Esc</kbd>.

## Que solo trabaje cuando no estás

1. Abre los ajustes y enciende **Activarse sola**.
2. En **Sin actividad por**, escribe cuánto debe esperar antes de activarse.
3. En **Una vuelta cada**, escribe cada cuánto quieres la vuelta mientras no estás.

La ventana muestra que está esperando:

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="img/espera-oscuro.png">
    <img src="img/espera-claro.png" width="368" alt="Ventana principal en pausa. Dentro del anillo se lee: 3:00, cuando te ausentes.">
  </picture>
</p>

Con los tiempos de la imagen anterior, Vuelta se activa después de 5 minutos sin actividad, da una vuelta en ese momento y luego una cada 3. Cuando vuelves a tocar el mouse o el teclado, se pausa.

Si la activas tú, con el interruptor o con el atajo, sigue activa aunque estés usando el equipo, hasta que la pauses.

> [!IMPORTANT]
> Elige una espera más corta que la que tiene tu equipo para suspenderse. Si se suspende antes, Vuelta no alcanza a activarse.

## Atajos de teclado

| Atajo | Resultado |
| --- | --- |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>H</kbd> | Da una vuelta en ese instante, desde cualquier programa |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>G</kbd> | Activa o pausa, desde cualquier programa |
| <kbd>↑</kbd> y <kbd>↓</kbd> | En los ajustes, suben o bajan el tiempo que estás editando |
| <kbd>Esc</kbd> | Sale de los ajustes o cierra la ventana |

## Si algo no sale como esperas

**La cuenta llegó a cero y el cursor no se movió.** Vuelta espera a que pases 2 segundos sin usar el mouse ni el teclado. Mientras tanto, la ventana dice "esperando pausa".

**La vuelta se cortó a la mitad.** Moviste el mouse o pulsaste un botón, y Vuelta te devolvió el control.

**Junto a un atajo dice "ocupado".** Otro programa ya usa esa combinación. Ciérralo y vuelve a abrir Vuelta, o usa el icono de la bandeja.

**Activarse sola está encendida y no se activa.** Comprueba que el equipo no se suspenda antes de que se cumpla la espera. Otro programa que mueva el mouse también cuenta como actividad.

**Windows muestra "Windows protegió su PC".** El instalador no está firmado. Pulsa **Más información** y luego **Ejecutar de todas formas**.

Si es otra cosa, [cuéntalo aquí](https://github.com/VictorrrCMD/Vuelta/issues).

## Actualizar y desinstalar

Vuelta no busca actualizaciones. Para tener la última versión, descarga el [instalador](https://github.com/VictorrrCMD/Vuelta/releases/latest/download/Vuelta-Instalador.exe) y ábrelo: reemplaza la anterior y conserva tus ajustes.

Para quitarla, ve a **Configuración > Aplicaciones > Aplicaciones instaladas**, busca Vuelta y pulsa **Desinstalar**. Se borran también sus ajustes y el arranque con Windows.

Si usas la versión portable, apaga **Abrir con Windows**, elige **Salir** en el menú del icono y borra el archivo.
