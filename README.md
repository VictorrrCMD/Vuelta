# Vuelta

Utilidad de bandeja para Windows 11 que mueve el cursor en un círculo pequeño cada 3 minutos y lo deja en el mismo píxel donde estaba.

Está escrita en C con la API de Windows. Es un solo `.exe` de unos 170 KB, sin instalador ni dependencias.

## Uso

| Acción | Resultado |
| --- | --- |
| `Ctrl + Alt + G` | Activa o pausa |
| Doble clic en el icono | Activa o pausa |
| Clic en el icono | Abre o cierra la ventana |
| Clic derecho en el icono | Menú, con la opción de salir |

La primera vez que se abre queda registrada para arrancar con Windows. Se puede quitar desde la ventana, con el interruptor **Abrir con Windows**.

Si estás usando el mouse o el teclado cuando toca la vuelta, espera a que pares 2 segundos. Si mueves el mouse a mitad del círculo, te devuelve el control.

## Compilar

Hace falta Visual Studio, o sus Build Tools, con las herramientas de C++.

```
compilar.cmd
```

Genera `Vuelta.exe` en la raíz del proyecto.

## Ajustes

Están al principio de `src/vuelta.c`:

- `PERIODO_MS`: tiempo entre vueltas
- `RADIO`: radio del círculo, en píxeles a escala 100 %
- `PAUSA_MS`: tiempo sin actividad antes de mover el cursor
- `ATAJO_MODS`, `ATAJO_TECLA` y `ATAJO_TEXTO`: combinación de teclas

## Desinstalar

Apaga **Abrir con Windows**, sal desde el menú del icono y borra la carpeta. Los ajustes quedan en `HKCU\Software\Vuelta`.
