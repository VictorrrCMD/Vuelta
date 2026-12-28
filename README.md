<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/img/portada-oscuro.gif">
    <img src="docs/img/portada-claro.gif" width="100%" alt="Vuelta. Mueve el cursor en un círculo cada cierto tiempo y lo deja donde estaba. A la derecha, la ventana de la app con la cuenta regresiva.">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/VictorrrCMD/Vuelta/releases/latest/download/Vuelta-Instalador.exe"><img src="docs/img/descargar.png" width="252" height="48" alt="Descargar para Windows"></a>
</p>

<p align="center">
  <a href="docs/manual.md">Manual de usuario</a> &nbsp;|&nbsp;
  <a href="https://github.com/VictorrrCMD/Vuelta/releases">Versiones</a> &nbsp;|&nbsp;
  <a href="https://github.com/VictorrrCMD/Vuelta/releases/latest/download/Vuelta-portable.exe">Versión portable</a> &nbsp;|&nbsp;
  <a href="https://github.com/VictorrrCMD/Vuelta/issues">Reportar un problema</a>
</p>

Vuelta es una app de bandeja para Windows. Cada cierto tiempo mueve el cursor en un círculo pequeño y lo deja en el mismo píxel donde estaba. Puede hacerlo siempre, o quedarse en pausa mientras usas el equipo y activarse sola cuando te vas.

- Da una vuelta cada 3 minutos, o cada cuanto elijas entre 5 segundos y 120 minutos.
- No estorba: si estás usando el mouse o el teclado, espera. Si mueves el mouse a media vuelta, te lo devuelve.
- Se activa, se pausa o da una vuelta con atajos de teclado, desde cualquier programa.
- Pesa unos 180 KB y no se conecta a internet.

## Instalar

1. Descarga [`Vuelta-Instalador.exe`](https://github.com/VictorrrCMD/Vuelta/releases/latest/download/Vuelta-Instalador.exe) y ábrelo.
2. Pulsa **Instalar** y después **Finalizar**.

Funciona en Windows 10 y 11 de 64 bits, y está probada en Windows 11. No pide permisos de administrador.

> [!NOTE]
> El instalador no está firmado, así que Windows puede mostrar el aviso "Windows protegió su PC". Para seguir, pulsa **Más información** y luego **Ejecutar de todas formas**.

## Usar

| Acción | Resultado |
| --- | --- |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>H</kbd> | Da una vuelta en ese instante |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>G</kbd> | Activa o pausa |
| Doble clic en el icono de la bandeja | Activa o pausa |
| Clic en el icono | Abre o cierra la ventana |
| Clic derecho en el icono | Abre el menú |

El tiempo, el tamaño de la vuelta y la activación automática se cambian en los ajustes, que se abren con el engranaje.

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/img/ajustes-oscuro.png">
    <img src="docs/img/ajustes-claro.png" width="368" alt="Ventana de ajustes: cada cuánto se da una vuelta, el interruptor Activarse sola con su tiempo sin actividad, y tres tamaños de vuelta: pequeña, mediana y grande.">
  </picture>
</p>

El [manual de usuario](docs/manual.md) explica cada control y qué hacer si algo no sale como esperas.

## Consumo

Está escrita en C con la API de Windows, sin dependencias. Con la ventana cerrada usa unos 2 MB de memoria privada, y en una medición de 50 segundos en reposo no llegó a gastar tiempo de CPU.

## Compilar

Hace falta Visual Studio, o sus Build Tools, con las herramientas de C++.

```
compilar.cmd
```

Genera `Vuelta.exe` en la raíz. Para crear también el instalador, con [Inno Setup](https://jrsoftware.org/isinfo.php) 7:

```
ISCC.exe instalador\vuelta.iss
```

<details>
<summary>Constantes de <code>src/vuelta.c</code> que no están en los ajustes</summary>

<br>

| Constante | Qué cambia |
| --- | --- |
| `TAMANOS` | Radio y duración de cada tamaño |
| `PAUSA_MS` | Tiempo sin actividad antes de mover el cursor |
| `ATAJO_MODS`, `ATAJO_TECLA`, `ATAJO_TEXTO` | Atajo de activar y pausar |
| `ATAJO2_TECLA`, `ATAJO2_TEXTO` | Atajo de dar una vuelta |

</details>
