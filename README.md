# SpotifyBar

**La canción que suena, en tu barra de tareas. En unos 5 MB de memoria.**

![SpotifyBar mostrando una canción, en reproducción y en pausa](docs/captura.png)

SpotifyBar es un widget para Windows 11 que muestra lo que estás escuchando en Spotify y te deja controlarlo sin cambiar de ventana. Es un único `.exe` de 219 KB, sin instalador. No pide iniciar sesión, y solo se conecta a internet para [buscar versiones nuevas](#actualizaciones), que puedes desactivar, y para controlar [otros dispositivos](#otros-dispositivos-opcional), si lo activas.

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
| **Rueda del ratón** | Sube o baja el volumen de Spotify |
| **Arrastrar el widget** | Lo mueve por la barra de tareas, también a la de otra pantalla |
| **Arrastrar un borde** | Cambia su ancho |
| **Clic central** | Deja solo la portada y los botones, o vuelve a mostrar el texto |
| **Clic derecho** | Volumen, tamaños predefinidos, solo portada y botones, bloquear o restablecer la posición, conectar otros dispositivos, actualizaciones, iniciar con Windows y salir |

### A tu medida

Hazlo tan ancho o tan pequeño como quieras, y enseñará lo que quepa: primero los botones, luego la portada y después el título y el artista. El widget recuerda cómo lo dejaste, y si ya está a tu gusto puedes bloquearlo para no moverlo sin querer.

Puede ir a cualquiera de los dos lados de los iconos, siempre que haya hueco, tanto si están centrados como alineados a la izquierda.

¿Varias pantallas? Arrástralo hasta la barra de la que quieras. Si no hay barra en las demás, actívala en **Configuración → Personalización → Barra de tareas → Comportamientos de la barra de tareas**. Si desconectas esa pantalla, el widget pasa a la principal y vuelve cuando la conectes.

El volumen es solo el de Spotify. En este PC se cambia en el mezclador de Windows, así que no mueve el control de la aplicación de Spotify. En [otro dispositivo](#otros-dispositivos-opcional) cambia el de ese dispositivo, si lo permite.

### Sin molestar

- **Se adapta al hueco libre.** Tiene en cuenta el botón de Widgets (el del tiempo), el buscador, los iconos y los widgets de otros programas, y se recoloca cuando cambian. Si no cabe con el ancho que elegiste, se estrecha, y si el texto ya no se leería, deja solo la portada y los botones. Si tampoco caben, se oculta en lugar de tapar iconos.
- **Desaparece cuando no hace falta:** si no hay nada que mostrar o con algo a pantalla completa. Si necesitas su menú mientras está oculto, abre otra vez el `.exe`.
- **Sigue el tema de Windows,** claro u oscuro.

## Otros dispositivos (opcional)

¿Escuchas Spotify en el móvil, un altavoz u otro PC? El widget también puede mostrarlo y controlarlo, aunque Spotify no esté abierto en este equipo. Viene desactivado y necesita **Spotify Premium**, porque lo exige la API de Spotify.

1. Abre el menú del widget (clic derecho) y elige **Conectar mis otros dispositivos…**
2. Crea una app en el [panel de Spotify](https://developer.spotify.com/dashboard) con esta Redirect URI, y pulsa **Add** para añadirla: `http://127.0.0.1:8000/callback`
3. Copia el **Client ID** de tu app en el widget y acepta el permiso en el navegador. El *Client Secret* no hace falta: no lo compartas.

Cada persona usa su propio Client ID porque Spotify limita las apps personales a unos pocos usuarios.

- **Manda lo que esté sonando.** Si suena en este PC, verás eso. Si no, lo del otro dispositivo.
- **Los cambios tardan unos segundos** en aparecer: pregunta cada 5 segundos si suena algo o hay una sesión privada, y cada 15 si no.
- **Tu cuenta sigue siendo tuya.** El widget no ve tu contraseña. Solo pide permiso para leer y controlar la reproducción, y lo guarda cifrado en tu usuario de Windows.
- **Para quitarlo,** elige **Desconectar mis otros dispositivos**. También puedes retirar el permiso desde [las apps de tu cuenta](https://www.spotify.com/account/apps/).

Si el otro dispositivo está en **sesión privada**, Spotify no comparte lo que suena y el widget te avisará. Desactívala allí para verlo.

Algunos dispositivos no admiten control remoto: en ellos verás la canción, pero con los botones apagados.

## Cómo usarlo

1. Descarga [`SpotifyBar.exe`](SpotifyBar.exe) y guárdalo en la carpeta donde quieras tenerlo.
2. Ábrelo con doble clic y pon música en la aplicación de Spotify.
3. Si quieres que arranque solo: clic derecho en el widget → **Iniciar con Windows**. Si más adelante cambias el `.exe` de carpeta, ábrelo una vez desde la nueva y el arranque se actualizará solo.

> [!NOTE]
> El `.exe` no está firmado, así que Windows puede mostrar el aviso «Windows protegió su PC». Algún antivirus también puede marcarlo por precaución: al ser un programa nuevo y sin firma, los sistemas automáticos no lo conocen. Un nombre como `ML.Attribute` indica una estimación automática, no un virus identificado. Si prefieres no fiarte, revisa el código y [compílalo tú](#compilarlo).

**Para desinstalarlo,** desmarca «Iniciar con Windows», pulsa «Salir» y borra el archivo. Tus ajustes se guardan en la clave `HKEY_CURRENT_USER\Software\SpotifyBar` del registro, que también puedes borrar.

### Actualizaciones

Al arrancar y una vez al día, el widget pregunta a GitHub si hay una versión nueva. Si la hay, verás un punto verde en la portada y **Actualizar a la versión…** en el menú (clic derecho). Al pulsarlo, descarga el nuevo `.exe`, comprueba que ha llegado intacto, se sustituye y se vuelve a abrir. Conserva tus ajustes y, si algo falla, sigue con la versión que tenías.

**Nunca se actualiza sin que lo pidas.** Para que tampoco busque, desmarca **Actualizaciones → Buscar una vez al día**. Las versiones anteriores a la 2.0.0 no tienen esta función: hay que descargar la nueva a mano una vez.

### Requisitos

- Windows 11 de 64 bits.
- La aplicación de Spotify para Windows, salvo que solo quieras controlar otros dispositivos.
- **No necesitas Premium** para controlar el Spotify de este PC. Las cuentas gratuitas mantienen los límites de Spotify, como los saltos de canción.

## Cuánto consume

| | |
|---|---|
| Memoria privada | 5 MB (unos 7 MB con otros dispositivos conectados) |
| CPU | 0,22 s por minuto (un 0,4 % de un núcleo) |
| Tamaño | 219 KB |

Medido en un solo equipo con Windows 11 y Spotify en reproducción en ese mismo PC. En el tuyo puede variar.

## Cómo funciona

Windows ya sabe qué está sonando: es la misma información que aparece junto al control de volumen. SpotifyBar la lee de ahí, mediante los [controles multimedia del sistema](https://learn.microsoft.com/uwp/api/windows.media.control), y envía las órdenes por el mismo camino. Por eso no necesita tu cuenta ni la API de Spotify. Para saber dónde hay sitio, consulta la posición de los botones de la barra con [UI Automation](https://learn.microsoft.com/windows/win32/winauto/entry-uiauto-win32). Solo los [otros dispositivos](#otros-dispositivos-opcional) usan la [API web de Spotify](https://developer.spotify.com/documentation/web-api), con autorización PKCE.

Está escrito en C++ con Win32 y GDI+, sin frameworks, y el código está en [`SpotifyBar.cpp`](SpotifyBar.cpp) (el widget), [`SpotifyWeb.h`](SpotifyWeb.h) (otros dispositivos) y [`SpotifyUpdate.h`](SpotifyUpdate.h) (actualizaciones).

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

## Ayuda e ideas

¿Has encontrado un fallo o tienes una idea? Abre un [issue](https://github.com/agomesc1503/SpotifyBar/issues).

## Licencia

[MIT](LICENSE): puedes usarlo, modificarlo y compartirlo, conservando el aviso de autoría.

---

*Proyecto personal, sin relación con Spotify AB. Spotify es una marca registrada de Spotify AB.*
