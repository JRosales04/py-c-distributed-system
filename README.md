# P2P-DSS: Diseño e implementación de un sistema P2P

## :ok_man: Autores

- Javier Rosales Lozano
- Alejandro López Sancho

Última modificación: 30/08/2025

## :globe_with_meridians: Descripción

Trabajo de prácticas (2024-2025) para la asignatura de Sistemas Distribuidos del Grado de Ingeniería Informática.

Universidad Carlos III de Madrid.

## :book: Resumen

Creación de un sistema distribuido P2P de distribución de ficheros entre clientes, que permita a estos realizar operaciones como el registro, la conexión al sistema, la publicación de archivos o el envío de éstos a otros clientes.

El proyecto global consta de tres partes, desarrolladas de manera gradual conforme se avanzaban en las partes:

<table>
  <thead>
    <tr>
      <th>Fase</th>
      <th>Descripción</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td>1. Arquitectura P2P cliente-servidor y cliente-cliente</td>
      <td>
        Creación de la arquitectura principal entre clientes en lenguaje Python y servidor en lenguaje C, y desarrollo de las funciones principales del sistema. Programación de la parte de comunicación entre clientes con Python.
      </td>
    </tr>
    <tr>
      <td>2. Servicio Web</td>
      <td>
        Desarrollo de un script de Python que ejecute un servicio web que devuelva información a los clientes y éstos la envíen al servidor por cada petición.
      </td>
    </tr>
    <tr>
      <td>3. RPC</td>
      <td>
        Ampliación de las partes anteriores con un servidor RPC que almacenará un registro de todas las peticiones recibidas por el servidor inicial.
      </td>
    </tr>
  </tbody>
</table>

## :construction: Estructura del proyecto

```plaintext
p2p-dss/
├── docs/                       # Documentación del proyecto
│   ├── arquitectura.png        # Esquema de la arquitectura final
│   ├── pruebas.xlsx            # Registro de pruebas y tests
│   ├── enunciados/             # Enunciados de las partes descritas
│   └── memoria.pdf/            # Memoria final del proyecto
├── client.py                   # Cliente en Python para interactuar con el servidor principal
├── logrpc.x                    # Definición de la interfaz RPC (usada por rpcgen)
├── Makefile                    # Makefile para compilar y ejecutar el proyecto
├── Makefile.logrpc             # Makefile generado por rpcgen (no se usa)
├── op-server.c                 # Operaciones auxiliares del servidor principal
├── op-server.h                 # Archivo de cabecera del código anterior
├── web-service.py              # Servicio Web HTTP que proporciona fecha y hora actual
├── server.c                    # Servidor principal en C
├── server_rpc.c                # Servidor RPC en C para registro de logs
└── README.md                   # Este archivo
```

## :link: Dependencias

<img src="https://go-skill-icons.vercel.app/api/icons?i=c,python,bash,cmake&theme=dark&titles=true"/>

## :pencil: Requisitos

- gcc v13.3.0
- python v3.12.3
- cmake v3.28.3

## :inbox_tray: Instalación y uso

1. __Clonar el repositorio__.

```bash
git clone https://github.com/username/myhomie-app.git
```

Reemplaza `username` por tu nombre de usuario de Github.

2. __Creación de archivos__.

En la raíz del proyecto, ejecuta:

```bash
make clean
make all
```

Para la creación de los compilables del proyecto.

3. __Ejecución del sistema__.

Para ejecutar el sistema es preciso ejecutar cada uno de los siguientes procesos en una terminal distinta:

- Servicio Web: `web-service.py`

```bash
python3 web-service.py
```
Por defecto escucha en el puerto 50000. Si está ocupado, modifica la variable `port` en el script.
Si se ejecuta en distintas interfaces, se debe cambiar el módulo `client.py` y asignar la dirección IP del servicio web:

```bash
@staticmethod
    def obtener_fecha_hora():
        # Hacemos una solicitud GET al servicio web
        response = requests.get('http://localhost:50000')       # CAMBIAR localhost POR IP DE web-service.py PARA GUERNIKA
```

- Servidor RPC: `server_rpc.c`

```bash
make run-rpcserver
```

- Servidor P2P: `server.c`

```bash
make run-server LOG_RPC_IP=<IP_DEL_SERVIDOR_RPC> PORT=<PUERTO_DONDE_SE_EJECUTA_ESTE_SERVIDOR>
```

- Cliente: `client.py`

```bash
make run-client IP=<IP_DEL_SERVIDOR_PRINCIPAL> PORT=<PUERTO_DEL_SERVIDOR_PRINCIPAL>
```
4. __Limpieza de compilables__.

```bash
make clean
```

### Notas importantes

- **Comprobar IPs**: Se debe usar `ip a` o `hostname -I` para conocer la IP de la máquina o nodo de ejecución.
- **Puerto ocupado**: Si algún puerto está ocupado (error "Address already in use"), se debe utilizar otro puerto disponible.

## :round_pushpin: Características del sistema

El sistema permite realizar las siguientes operaciones en la interfaz del cliente:

| Operación                 | Comando                               | Descripción                                                     |
|---------------------------|---------------------------------------|-----------------------------------------------------------------|
| Registrar usuario         | register <username>                   | Registra el usuario en el sistema                               |
| Dar de baja usuario       | unregister <username>                 | Elimina al usuario del registro del sistema                     |
| Conectar usuario          | connect <username>                    | Conecta un usuario registrado al servidor                       |
| Desconectar usuario       | disconnect <username>                 | Acaba la conexión con el servidor                               |
| Listado de usuarios       | list_users                            | Devuelve la lista de usuarios conectados al servidor            |
| Listado de publicaciones  | list_content <username>               | Listado de publicaciones colgadas por un usuario                |
| Publicación de archivos   | publish <file> <desc>                 | Publicación de archivo por nombre y descripción de éste         |
| Descarga de ficheros      | get_file <username> <file> <destiny>  | Descarga del fichero publicado por un usuario y almacenamiento en un fichero de destino |

El sistema funciona de la siguiente manera:

- El servicio web se ejecuta en el lado del cliente, y cada vez que reciba peticiones por parte de éste le devolverá el timestamp actual (fecha y hora).

- El servidor RPC centraliza las operaciones recibidas por el servidor de la primera parte. Éste último actúa como cliente del servidor RPC, al cual le manda los logs que debe imprimir (usuario, operación, archivo y timestamp).

- El servidor principal se encarga de gestionar las peticiones de los clientes relacionadas con el sistema de archivos. Éste recibirá mediante conexión TCP/IP por sockets ONC los argumentos de la petición, y devolverá al cliente un byte de codificación que marcará cómo se ha realizado la operación (dependiendo de la operación, enviará más resultados al cliente).

- Los clientes de realizan las peticiones al servidor de la primera parte. Antes de realizar cualquier operación para mandar la petición, consultará al servicio web el timestamp para enviárselo.
