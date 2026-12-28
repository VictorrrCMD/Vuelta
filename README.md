<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/portada-oscuro.gif">
    <img src="docs/portada-claro.gif" width="100%" alt="Vuelta. Mueve el cursor en un círculo cada 3 minutos y lo deja donde estaba. A la derecha, la ventana de la app con la cuenta regresiva.">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/VictorrrCMD/Vuelta/releases/latest/download/Vuelta-Instalador.exe"><img src="docs/descargar.png" width="252" height="48" alt="Descargar para Windows"></a>
</p>

<p align="center">
  Para Windows 10 y 11 de 64 bits, probada en Windows 11. No pide permisos de administrador.<br>
  ¿Prefieres no instalar nada? Usa la <a href="https://github.com/VictorrrCMD/Vuelta/releases/latest/download/Vuelta-portable.exe">versión portable</a>.
</p>

## Instalar

1. Descarga `Vuelta-Instalador.exe` y ábrelo.
2. Pulsa **Instalar** y después **Finalizar**.

El instalador no está firmado, así que Windows puede mostrar el aviso "Windows protegió su PC". Para seguir, pulsa **Más información** y luego **Ejecutar de todas formas**.

Vuelta queda en la bandeja, junto al reloj, y arranca con Windows. Si no ves el icono, está en la flecha **^**: arrástralo a la barra para tenerlo a mano.

## Usar

| Acción | Resultado |
| --- | --- |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>G</kbd> | Activa o pausa, desde cualquier programa |
| Doble clic en el icono | Activa o pausa |
| Clic en el icono | Abre o cierra la ventana |
| Clic derecho en el icono | Menú, con la opción de salir |

Vuelta no se cruza con lo que estés haciendo. Si usas el mouse o el teclado cuando toca el círculo, espera a que pares 2 segundos. Si mueves el mouse a la mitad, te devuelve el control.

## Cuánto ocupa

Es un `.exe` de unos 170 KB escrito en C con la API de Windows, sin dependencias. Con la ventana cerrada usa unos 2 MB de memoria privada, y en una medición de 50 segundos en reposo no llegó a gastar tiempo de CPU.

## Desinstalar

En **Configuración > Aplicaciones > Aplicaciones instaladas**, busca Vuelta y pulsa **Desinstalar**. Se borran también sus ajustes y el arranque con Windows.

Si usas la versión portable, apaga **Abrir con Windows** en la ventana, sal desde el menú del icono y borra el archivo.

<details>
<summary><b>Compilar desde el código</b></summary>

<br>

Hace falta Visual Studio, o sus Build Tools, con las herramientas de C++.

```
compilar.cmd
```

Genera `Vuelta.exe` en la raíz. Para crear también el instalador, con [Inno Setup](https://jrsoftware.org/isinfo.php) 7:

```
ISCC.exe instalador\vuelta.iss
```

Los ajustes están al principio de `src/vuelta.c`:

| Constante | Qué cambia |
| --- | --- |
| `PERIODO_MS` | Tiempo entre vueltas |
| `RADIO` | Radio del círculo, en píxeles a escala 100 % |
| `PAUSA_MS` | Tiempo sin actividad antes de mover el cursor |
| `ATAJO_MODS`, `ATAJO_TECLA`, `ATAJO_TEXTO` | Combinación de teclas |

</details>
