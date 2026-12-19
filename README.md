# SpotifyBar

**La canción que suena, en tu barra de tareas. En unos 4 MB de memoria.**

![SpotifyBar mostrando una canción, en reproducción y en pausa](docs/captura.png)

SpotifyBar es un widget para Windows 11 que muestra lo que estás escuchando en Spotify y te deja controlarlo sin cambiar de ventana. Es un único `.exe` de 132 KB: sin instalador, sin iniciar sesión y sin conexiones propias a internet.

## ¿Por qué existe?

Saltar una canción no debería obligarte a salir de lo que estás haciendo, buscar la ventana de Spotify y volver. Tampoco debería costarte cientos de megas tener un botón de pausa a mano.

La barra de tareas siempre está a la vista y suele tener un hueco libre. SpotifyBar lo aprovecha.

## Qué hace

| Acción | Resultado |
|---|---|
| **⏮ Anterior** | Vuelve al principio de la canción. Si ya estás al principio, pasa a la anterior |
| **⏯ Pausa / Reproducir** | Lo que esperas |
| **⏭ Siguiente** | Salta a la siguiente canción |
| **Clic en la canción** | Abre Spotify |
| **Ratón sobre la canción** | Si el título o el artista no caben, el texto se desliza |
| **Clic derecho** | Menú para iniciar con Windows o salir |

Además, procura no molestar:

- **Se adapta al hueco libre.** Si el botón Inicio se mueve al abrir aplicaciones, el widget se recoloca. Si no cabe, se oculta en lugar de tapar iconos.
- **Desaparece cuando no hace falta:** con Spotify cerrado o con algo a pantalla completa.
- **Sigue el tema de Windows,** claro u oscuro.

## Cómo usarlo

1. Descarga [`SpotifyBar.exe`](SpotifyBar.exe) y guárdalo en la carpeta donde quieras tenerlo.
2. Ábrelo con doble clic y pon música en la aplicación de Spotify.
3. Si quieres que arranque solo: clic derecho en el widget → **Iniciar con Windows**.

> [!NOTE]
> El `.exe` no está firmado, así que Windows puede mostrar el aviso «Windows protegió su PC». Puedes continuar desde **Más información**, o revisar el código y compilarlo tú.

**Para desinstalarlo,** desmarca «Iniciar con Windows», pulsa «Salir» y borra el archivo.

### Requisitos

- Windows 11 de 64 bits.
- La aplicación de Spotify para Windows. La versión web en el navegador no es compatible.
- **No necesitas Premium.** Las cuentas gratuitas mantienen los límites de Spotify, como los saltos de canción.

## Cuánto consume

| | |
|---|---|
| Memoria privada | 4,2 MB |
| CPU | 0,22 s por minuto (un 0,4 % de un núcleo) |
| Tamaño | 132 KB |

Medido en un solo equipo con Windows 11 y Spotify en reproducción. En el tuyo puede variar.

## Cómo funciona

Windows ya sabe qué está sonando: es la misma información que aparece junto al control de volumen. SpotifyBar la lee de ahí, mediante los [controles multimedia del sistema](https://learn.microsoft.com/uwp/api/windows.media.control), y envía las órdenes por el mismo camino. Por eso no necesita tu cuenta ni la API de Spotify.

Está escrito en C++ con Win32 y GDI+, sin frameworks, y todo el código está en [`SpotifyBar.cpp`](SpotifyBar.cpp).

## Compilarlo

Necesitas [MSYS2](https://www.msys2.org/) instalado en `C:\msys64`, con el compilador de UCRT64:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc
```

Cierra el widget si lo tienes abierto y ejecuta:

```bat
compilar.cmd
```

No hace falta Visual Studio ni el SDK de Windows.

## Próximos pasos

- [ ] **Controlar otros dispositivos.** Ver y cambiar lo que suena en el móvil, la tele u otro PC sin abrir Spotify en este. Será opcional y necesitará Spotify Premium, porque lo exige la API de Spotify.

¿Has encontrado un fallo o tienes una idea? Abre un [issue](https://github.com/agomesc1503/SpotifyBar/issues).

## Licencia

[MIT](LICENSE): puedes usarlo, modificarlo y compartirlo, conservando el aviso de autoría.

---

*Proyecto personal, sin relación con Spotify AB. Spotify es una marca registrada de Spotify AB.*
