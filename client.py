
# Importación de librerías y módulos
from enum import Enum
import argparse
import requests
import os
import socket
import threading

class client :

    # ******************** TYPES *********************
    # *
    # * @brief Return codes for the protocol methods
    class RC(Enum) :
        OK = 0
        ERROR = 1
        USER_ERROR = 2

    # ****************** ATTRIBUTES ******************
    # Nombre del cliente
    _nombre = None

    # IP y puerto del servidor
    _server = None
    _port = -1
    
    # Estado en el servidor
    _conectado = False

    # Socket de comunicación con el servidor
    _socket_server = None
    
    # Socket y puerto del hilo (recepcion peticiones clientes)
    _socket_hilo = None
    _puerto_hilo = -1

    # Socket, puerto e IP para conectarnos a otro cliente
    _socket_cliente = None
    _ip_cliente = None
    _puerto_cliente = None
    
    # Diccionario para guardar los datos de list_users
    _users = {}
    
    # Hilo para recibir mensajes de otros clientes
    hilo = None
    parar_hilo = threading.Event()

    # ******************** CLIENT METHODS *******************

    @staticmethod
    def obtener_fecha_hora():
        # Hacemos una solicitud GET al servicio web
        response = requests.get('http://localhost:50000')       # CAMBIAR localhost POR IP DE web-service.py PARA GUERNIKA
        if response.status_code == 200:
            # La respuesta es la fecha y hora actual
            # print("Fecha y hora actual:", response.text)
            return response.text
        else:
            print("Error al obtener la fecha y hora.")
            return None
    
    @staticmethod
    def readString(sock):
        # Función para leer un string del socket
        a = ''
        while True:
            msg = sock.recv(1)
            # Si recibimos el caracter de control '\0', salimos del bucle
            if (msg == b'\0'):
                break
            a += msg.decode()
        # Devolvemos el string leído
        return(a)
    
    @staticmethod
    def createSocket() :
        try:
            # Creamos el socket del cliente y nos conectamos al servidor
            client._socket_server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            client._socket_server.connect((client._server, client._port))
            return 0
            # print(f"Connected to server {client._server} on port {client._port}")
        except Exception as e:
            # Si hay un error lanzamos la excepción
            print(f"Exception: error connecting to server: {e}")
            return 1
    
    @staticmethod
    def connectUser(user_ip, user_port):
        try:
            # Creamos el socket del cliente y nos conectamos al servidor
            client._socket_cliente = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            client._socket_cliente.connect((user_ip, user_port))
            return 0
            # print(f"Connected to user {user_ip} on port {user_port}")
        except Exception as e:
            # Si hay un error lanzamos la excepción
            print(f"Exception: error connecting to user: {e}")
            return 1
    
    @staticmethod
    def buscarPuerto():
        # Creamos un socket y lo conectamos a un puerto libre (0 selecciona un puerto libre automáticamente)
        socket_temp = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        socket_temp.bind(('0.0.0.0', 0))
        puerto = socket_temp.getsockname()[1]
        # Cerramos el socket y devolvemos el puerto
        socket_temp.close()
        return puerto
    
    @staticmethod
    def receiveMessages(sock):
        
        # print(f"Thread Name: {threading.current_thread().name}")
        # Añadimos una cola de peticiones y un timeout para comprobar si hay mensajes
        sock.listen(5)
        sock.settimeout(1)
        # print(f"Thread ID: {threading.get_ident()}")
        
        # Comprobamos si el hilo debe detenerse
        while not client.parar_hilo.is_set():
            try:
                # Esperamos a que un cliente se conecte
                client_sock, addr = sock.accept()
                # print(f"Connection from {addr} has been established!")
                
                # Cuando establecemos la conexión, recibimos la operación
                try:
                    operation = client.readString(client_sock)
                except:
                    client_sock.close()
                # print(f"Received operation: {operation}")
                
                # Si la operación es "GET_FILE", recibimos el nombre del archivo
                if operation == "GET_FILE":
                    # Recibimos el nombre del archivo
                    try:
                        fileName = client.readString(client_sock)
                    except:
                        client_sock.close()
                    # print(f"Received file name: {fileName}")
                    
                    # Buscamos si el fichero existe en la raíz local
                    if os.path.isfile(fileName):
                        # Si existe, enviamos el byte de respuesta al cliente
                        try:
                            client_sock.sendall(b'0\0')
                        except:
                            client_sock.close()
                        # Almacenamos el tamaño del fichero
                        size = os.path.getsize(fileName)
                        # Enviamos el tamaño del fichero al cliente
                        try:
                            client_sock.sendall(f"{size}\0".encode('utf-8'))
                        except:
                            client_sock.close()
                        
                        # Abrimos el fichero en modo lectura
                        try:
                            with open(fileName, 'rb') as f:
                                # Leemos el fichero byte a byte y lo enviamos al cliente
                                while True:
                                    data = f.read(1024)
                                    if not data:
                                        break
                                    # Enviamos el byte al cliente
                                    client_sock.sendall(data)
                            
                            # Cerramos el fichero
                            f.close()
                        except:
                            client_sock.close()
                    else:
                        # Si no existe, enviamos el byte de respuesta al cliente
                        try:
                            client_sock.sendall(b'1\0')
                        except:
                            client_sock.close()
                    
                    # Cerramos el socket
                    client_sock.close()
            except socket.timeout:
                # Si no hay conexión y se ha agotado el timeout, continuamos esperando
                continue
        
        # Cerramos el socket al finalizar la recepción de mensajes
        sock.close()
        # print("Socket closed")

    # ******************** COMMS METHODS *******************
    @staticmethod
    def register(user) :

        # Creamos el socket del cliente y nos conectamos al servidor
        creado = client.createSocket()
        if creado != 0:
            print("c> REGISTER FAIL")
            return 2     
        
        # Enviamos el mensaje de la operación "REGISTER" al servidor
        operation = "REGISTER\0".encode('utf-8')
        # print(f"Sending operation: {operation}")
        try: 
            client._socket_server.sendall(operation)
        except:
            print("c> REGISTER FAIL")
            return 2    
        
        # Obtenemos la fecha y hora actual del web-service
        fecha_hora = client.obtener_fecha_hora()
        if fecha_hora == None:
            print("c> REGISTER FAIL")
            return 2     
        fecha_hora = f"{fecha_hora}\0".encode("utf-8")
        # print(f"Sending date and time: {fecha_hora}")
        try: 
            client._socket_server.sendall(fecha_hora)
        except:
            print("c> REGISTER FAIL")
            return 2    
        # print(f"c> {fecha_hora}")
        
        # Enviamos el nombre de usuario al servidor
        usuario = f"{user}\0".encode("utf-8")
        # print(f"Sending user: {usuario}")
        try:
            client._socket_server.sendall(usuario)
        except:
            print("c> REGISTER FAIL")
            return 2     
        
        # Recibimos la respuesta del servidor
        try:
            byte = client.readString(client._socket_server)
        except:
            print("c> REGISTER FAIL")
            return 2 
        # print(f"Received byte: {byte}")
        
        # Cerramos el socket del cliente
        client._socket_server.close()
        
        # Procesamos la respuesta del servidor
        if byte == '0':
            print("c> REGISTER OK")
            client._nombre = user
            return 0
        elif byte == '1':
            print("c> REGISTER FAIL, USERNAME IN USE")
            return 1
        elif byte == '2':
            print("c> REGISTER FAIL")
            return 2
   
    @staticmethod
    def unregister(user) :
        
        #  Creamos el socket del cliente y nos conectamos al servidor
        creado = client.createSocket()
        if creado != 0:
            print("c> UNREGISTER FAIL")
            return 2

        # Enviamos el mensaje de la operación "UNREGISTER" al servidor
        operation = "UNREGISTER\0".encode('utf-8')
        try:
            client._socket_server.sendall(operation)
        except:
            print("c> UNREGISTER FAIL")
            return 2

        # Obtenemos la fecha y hora actual del web-service
        fecha_hora = client.obtener_fecha_hora()
        if fecha_hora == None:
            print("c> UNREGISTER FAIL")
            return 2
        
        fecha_hora = f"{fecha_hora}\0".encode("utf-8")
        # print(f"Sending date and time: {fecha_hora}")
        try:
            client._socket_server.sendall(fecha_hora)
        except:
            print("c> UNREGISTER FAIL")
            return 2
        # print(f"c> {fecha_hora}")

        # Enviamos el nombre de usuario al servidor
        usuario = f"{user}\0".encode("utf-8")
        # print(f"Sending user: {usuario}")
        try:
            client._socket_server.sendall(usuario)
        except:
            print("c> UNREGISTER FAIL")
            return 2
        
        # Recibimos la respuesta del servidor
        try:
            byte = client.readString(client._socket_server)
        except:
            print("c> UNREGISTER FAIL")
            return 2
        # print(f"Received byte: {byte}")
        
        # Cerramos el socket del cliente
        client._socket_server.close()
                
        # Procesamos la respuesta del servidor
        if byte == '0':
            print("c> UNREGISTER OK")
            client._nombre = None
            if client._socket_hilo:
                client.parar_hilo.set()
                if client.hilo:
                    client.hilo.join()
                    client.hilo = None
                    client._socket_hilo = None
                    client.parar_hilo.clear()
            return 0
        elif byte == '1':
            print("c> USERNAME DOES NOT EXIST")
            return 1
        elif byte == '2':
            print("c> UNREGISTER FAIL")
            return 2   

    @staticmethod
    def connect(user):
                
        # Comprobamos si el socket del hilo ya está creado y escuchando
        if not client._socket_hilo:
            try:
                # Buscamos un puerto libre para el cliente
                client._puerto_hilo = client.buscarPuerto()
                # print(f"Port found: {client._puerto_hilo}")

                # Creamos un socket TCP/IP para recibir conexiones de otros usuarios
                client._socket_hilo = socket.socket(socket.AF_INET, socket.SOCK_STREAM)

                # Buscamos si podemos reutilizar la dirección del socket
                client._socket_hilo.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)

                # Configuración del socket
                client._socket_hilo.bind(('0.0.0.0', client._puerto_hilo))

                # Obtenemos la IP asignada al socket
                actual_addr = client._socket_hilo.getsockname()
                server_ip = actual_addr[0]
                # print(f"Server IP: {server_ip}, Port: {client._puerto_hilo}")            
                                    
                # Creamos el hilo para recibir mensajes del servidor
                client.hilo = threading.Thread(target=client.receiveMessages, args=(client._socket_hilo,), daemon=True)
                # print(f"Thread created: {client.hilo.name}")
                client.hilo.start()
            except:
                print("c> CONNECT FAIL")
                return 3

        # Creamos el socket del cliente y nos conectamos al servidor
        creado = client.createSocket()
        if creado != 0:
            print("c> CONNECT FAIL")
            return 3

        # Enviamos el mensaje de la operación "CONNECT" al servidor
        operation = "CONNECT\0".encode('utf-8')
        try:
            client._socket_server.sendall(operation)
        except:
            print("c> CONNECT FAIL")
            return 3

        # Obtenemos la fecha y hora actual del web-service
        fecha_hora = client.obtener_fecha_hora()
        if fecha_hora == None:
            print("c> CONNECT FAIL")
            return 3
        fecha_hora = f"{fecha_hora}\0".encode("utf-8")
        # print(f"Sending date and time: {fecha_hora}")
        try:
            client._socket_server.sendall(fecha_hora)
        except:
            print("c> CONNECT FAIL")
            return 3
        # print(f"c> {fecha_hora}")

        # Enviamos el nombre de usuario al servidor
        usuario = f"{user}\0".encode("utf-8")
        # print(f"Sending user: {usuario}")
        try:
            client._socket_server.sendall(usuario)
        except:
            print("c> CONNECT FAIL")
            return 3

        # Enviamos el puerto al servidor
        puerto = f"{client._puerto_hilo}\0".encode("utf-8")
        # print(f"Sending port: {puerto}")
        try:
            client._socket_server.sendall(puerto)
        except:
            print("c> CONNECT FAIL")
            return 3
        
        # Recibimos la respuesta del servidor
        try:
            byte = client.readString(client._socket_server)
        except:
            print("c> CONNECT FAIL")
            return 3
        # print(f"Received byte: {byte}")
        
        # Cerramos el socket del cliente
        client._socket_server.close()
        
        # Procesamos la respuesta del servidor
        if byte == '0':
            print("c> CONNECT OK")
            # Actulizamos el nombre del cliente
            client._nombre = user
            client._conectado = True
            return 0
        elif byte == '1':
            print("c> CONNECT FAIL, USER DOES NOT EXIST")
            client._conectado = False
            client.parar_hilo.set()
            if client.hilo:
                client.hilo.join()
                client.hilo = None
                client._socket_hilo = None
                client.parar_hilo.clear()
            return 1
        elif byte == '2':
            print("c> CONNECT FAIL, USER ALREADY CONNECTED")
            client._conectado = False
            client.parar_hilo.set()
            if client.hilo:
                client.hilo.join()
                client.hilo = None
                client._socket_hilo = None
                client.parar_hilo.clear()
            return 2
        elif byte == '3':
            print("c> CONNECT FAIL")
            client._conectado = False
            client.parar_hilo.set()
            if client.hilo:
                client.hilo.join()
                client.hilo = None
                client._socket_hilo = None
                client.parar_hilo.clear()
            return 3
    
    @staticmethod
    def disconnect(user) :
               
        # Creamos el socket del cliente y nos conectamos al servidor
        creado = client.createSocket()
        if creado != 0:
            print("c> DISCONNECT FAIL")
            return 3

        # Enviamos el mensaje de la operación "DISCONNECT" al servidor
        operation = "DISCONNECT\0".encode('utf-8')
        try:
            client._socket_server.sendall(operation)
        except:
            print("c> DISCONNECT FAIL")
            return 3

        # Obtenemos la fecha y hora actual del web-service
        fecha_hora = client.obtener_fecha_hora()
        if fecha_hora == None:
            print("c> DISCONNECT FAIL")
            return 3
        fecha_hora = f"{fecha_hora}\0".encode("utf-8")
        # print(f"Sending date and time: {fecha_hora}")
        try:
            client._socket_server.sendall(fecha_hora)
        except:
            print("c> DISCONNECT FAIL")
            return 3
        # print(f"c> {fecha_hora}")

        # Enviamos el nombre de usuario al servidor
        usuario = f"{user}\0".encode("utf-8")
        # print(f"Sending user: {usuario}")
        try:
            client._socket_server.sendall(usuario)
        except:
            print("c> DISCONNECT FAIL")
            return 3

        # Recibimos la respuesta del servidor
        try:
            byte = client.readString(client._socket_server)
        except:
            print("c> DISCONNECT FAIL")
            return 3
        # print(f"Received byte: {byte}")
        
        # Cerramos el socket del cliente
        client._socket_server.close()
        
        # Procesamos la respuesta del servidor
        if byte == '0':
            print("c> DISCONNECT OK")
            client._conectado = False
            client.parar_hilo.set()
            if client.hilo:
                client.hilo.join()
                client.hilo = None
                client._socket_hilo = None
                client.parar_hilo.clear()
            return 0
        elif byte == '1':
            print("c> DISCONNECT FAIL, USER DOES NOT EXIST")
            return 1
        elif byte == '2':
            print("c> DISCONNECT FAIL, USER NOT CONNECTED")
            return 2 
        elif byte == '3':
            print("c> DISCONNECT FAIL")
            return 3
        
    @staticmethod
    def publish(fileName, description) :

        # Creamos el socket del cliente y nos conectamos al servidor
        creado = client.createSocket()
        if creado != 0:
            print("c> PUBLISH FAIL")
            return 4

        # Enviamos el mensaje de la operación "PUBLISH" al servidor
        operation = "PUBLISH\0".encode('utf-8')
        try:
            client._socket_server.sendall(operation)
        except:
            print("c> PUBLISH FAIL")
            return 4

        # Obtenemos la fecha y hora actual del web-service
        fecha_hora = client.obtener_fecha_hora()
        if fecha_hora == None:
            print("c> PUBLISH FAIL")
            return 4
        fecha_hora = f"{fecha_hora}\0".encode("utf-8")
        # print(f"Sending date and time: {fecha_hora}")
        try:
            client._socket_server.sendall(fecha_hora)
        except:
            print("c> PUBLISH FAIL")
            return 4
        # print(f"c> {fecha_hora}")
        
        # Enviamos el nombre de usuario al servidor
        usuario = f"{client._nombre}\0".encode("utf-8")
        # print(f"Sending user: {usuario}")
        try:
            client._socket_server.sendall(usuario)
        except:
            print("c> PUBLISH FAIL")
            return 4

        # Enviamos el nombre de usuario al servidor
        nombre_archivo = f"{fileName}\0".encode("utf-8")
        # print(f"Sending filename: {fileName}")
        try:
            client._socket_server.sendall(nombre_archivo)
        except:
            print("c> PUBLISH FAIL")
            return 4
        
        # Enviamos el nombre de usuario al servidor
        descripcion = f"{description}\0".encode("utf-8")
        # print(f"Sending description: {description}")
        try:
            client._socket_server.sendall(descripcion)
        except:
            print("c> PUBLISH FAIL")
            return 4
        
        # Recibimos la respuesta del servidor
        try:
            byte = client.readString(client._socket_server)
        except:
            print("c> PUBLISH FAIL")
            return 4
        # print(f"Received byte: {byte}")
        
        # Cerramos el socket del cliente
        client._socket_server.close()
        
        # Procesamos la respuesta del servidor
        if byte == '0':
            print("c> PUBLISH OK")
            return 0
        elif byte == '1':
            print("c> PUBLISH FAIL, USER DOES NOT EXIST")
            return 1
        elif byte == '2':
            print("c> PUBLISH FAIL, USER NOT CONNECTED")
            return 2  
        elif byte == '3':
            print("c> PUBLISH FAIL, CONTENT ALREADY PUBLISHED")
            return 3
        elif byte == '4':
            print("c> PUBLISH FAIL")
            return 4

    @staticmethod
    def delete(fileName) :
        # Creamos el socket del cliente y nos conectamos al servidor
        creado = client.createSocket()
        if creado != 0:
            print("c> DELETE FAIL")
            return 4

        # Enviamos el mensaje de la operación "REGISTER" al servidor
        operation = "DELETE\0".encode('utf-8')
        try:
            client._socket_server.sendall(operation)
        except:
            print("c> DELETE FAIL")
            return 4

        # Obtenemos la fecha y hora actual del web-service
        fecha_hora = client.obtener_fecha_hora()
        if fecha_hora == None:
            print("c> DELETE FAIL")
            return 4
        fecha_hora = f"{fecha_hora}\0".encode("utf-8")
        # print(f"Sending date and time: {fecha_hora}")
        try:
            client._socket_server.sendall(fecha_hora)
        except:
            print("c> DELETE FAIL")
            return 4
        # print(f"c> {fecha_hora}")

        # Enviamos el nombre de usuario al servidor
        usuario = f"{client._nombre}\0".encode("utf-8")
        # print(f"Sending user: {usuario}")
        try:
            client._socket_server.sendall(usuario)
        except:
            print("c> DELETE FAIL")
            return 4

        # Enviamos el nombre de usuario al servidor
        nombre_archivo = f"{fileName}\0".encode("utf-8")
        # print(f"Sending filename: {fileName}")
        try:
            client._socket_server.sendall(nombre_archivo)
        except:
            print("c> DELETE FAIL")
            return 4
        
        # Recibimos la respuesta del servidor
        try:
            byte = client.readString(client._socket_server)
        except:
            print("c> DELETE FAIL")
            return 4
        # print(f"Received byte: {byte}")
        
        # Cerramos el socket del cliente
        client._socket_server.close()
        
        # Procesamos la respuesta del servidor
        if byte == '0':
            print("c> DELETE OK")
            return 0
        elif byte == '1':
            print("c> DELETE FAIL , USER DOES NOT EXIST")
            return 1
        elif byte == '2':
            print("c> DELETE FAIL, USER NOT CONNECTED")
            return 2   
        elif byte == '3':
            print("c> DELETE FAIL, CONTENT NOT PUBLISHED")
            return 3
        elif byte == '4':
            print("c> DELETE FAIL")
            return 4

    @staticmethod
    def listusers() :
        # Creamos el socket del cliente y nos conectamos al servidor
        creado = client.createSocket()
        if creado != 0:
            print("c> LIST_USERS FAIL")
            return 3

        # Enviamos el mensaje de la operación "LIST_USERS" al servidor
        operation = "LIST_USERS\0".encode('utf-8')
        try:
            client._socket_server.sendall(operation)
        except:
            print("c> LIST_USERS FAIL")
            return 3

        # Obtenemos la fecha y hora actual del web-service
        fecha_hora = client.obtener_fecha_hora()
        if fecha_hora == None:
            print("c> LIST_USERS FAIL")
            return 3
        fecha_hora = f"{fecha_hora}\0".encode("utf-8")
        # print(f"Sending date and time: {fecha_hora}")
        try:
            client._socket_server.sendall(fecha_hora)
        except:
            print("c> LIST_USERS FAIL")
            return 3
        # print(f"c> {fecha_hora}")

        # Enviamos el nombre de usuario al servidor
        usuario = f"{client._nombre}\0".encode("utf-8")
        # print(f"Sending user: {usuario}")
        try:
            client._socket_server.sendall(usuario)
        except:
            print("c> LIST_USERS FAIL")
            return 3
        
        # Recibimos la respuesta del servidor
        try:
            byte = client.readString(client._socket_server)
        except:
            print("c> LIST_USERS FAIL")
            return 3
        # print(f"Received byte: {byte}")

        if byte == '0':
            # Recibimos el número de usuarios conectados
            try:
                usuarios = client.readString(client._socket_server)
            except:
                print("c> LIST_USERS FAIL")
                return 3
            # print(f"Received users: {usuarios}")
            # Pasamos el número de usuarios a entero
            usuarios = int(usuarios)
            # print(f"Number of users: {usuarios}")
            texto = ""
            # Reiniciamos el diccionario de usuarios conectados
            client._users = {}
            # Por cada usuario conectado, recibimos su nombre, IP y puerto
            while usuarios > 0:
                # Recibimos el nombre de usuario del servidor
                try:
                    nombre_otro = client.readString(client._socket_server)
                except:
                    print("c> LIST_USERS FAIL")
                    return 3
                try:
                    IP_otro = client.readString(client._socket_server)
                except:
                    print("c> LIST_USERS FAIL")
                    return 3
                try:
                    puerto_otro = client.readString(client._socket_server)
                except:
                    print("c> LIST_USERS FAIL")
                    return 3
                # Guardamos las instancias en el diccionario
                if nombre_otro != client._nombre:
                    client._users[nombre_otro] = (IP_otro, puerto_otro)
                # Imprimimos el nombre, IP y puerto del usuario
                texto += f"\n\t{nombre_otro} {IP_otro} {puerto_otro}"
                # print(f"Received user: {nombre_otro}, IP: {IP_otro}, Port: {puerto_otro}")
                usuarios -= 1
            
        # Cerramos el socket del cliente
        client._socket_server.close()
        # print(f"Users: {client._users}")
        
        # Procesamos la respuesta del servidor
        if byte == '0':
            print("c> LIST_USERS OK" + texto)
            return 0
        elif byte == '1':
            print("c> LIST_USERS FAIL, USERNAME DOES NOT EXIST")
            return 1
        elif byte == '2':
            print("c> LIST_USERS FAIL, USER NOT CONNECTED")
            return 2
        elif byte == '3':
            print("c> LIST_USERS FAIL")
            return 3

    @staticmethod
    def listcontent(user) :
        # Creamos el socket del cliente y nos conectamos al servidor
        creado = client.createSocket()
        if creado != 0:
            print("c> LIST_CONTENT FAIL")
            return 4

        # Enviamos el mensaje de la operación "LIST_CONTENT" al servidor
        operation = "LIST_CONTENT\0".encode('utf-8')
        try:
            client._socket_server.sendall(operation)
        except:
            print("c> LIST_CONTENT FAIL")
            return 4

        # Obtenemos la fecha y hora actual del web-service
        fecha_hora = client.obtener_fecha_hora()
        if fecha_hora == None:
            print("c> LIST_CONTENT FAIL")
            return 4
        fecha_hora = f"{fecha_hora}\0".encode("utf-8")
        # print(f"Sending date and time: {fecha_hora}")
        try:
            client._socket_server.sendall(fecha_hora)
        except:
            print("c> LIST_CONTENT FAIL")
            return 4
        # print(f"c> {fecha_hora}")

        # Enviamos el nombre de usuario al servidor
        usuario = f"{client._nombre}\0".encode("utf-8")
        # print(f"Sending user: {usuario}")
        try:
            client._socket_server.sendall(usuario)
        except:
            print("c> LIST_CONTENT FAIL")
            return 4

        # Enviamos el nombre de usuario al cual queremos consultar sus archivos al servidor
        otro_usuario = f"{user}\0".encode("utf-8")
        # print(f"Sending user: {usuario}")
        try:
            client._socket_server.sendall(otro_usuario)
        except:
            print("c> LIST_CONTENT FAIL")
            return 4
        
        # Recibimos la respuesta del servidor
        try:
            byte = client.readString(client._socket_server)
        except:
            print("c> LIST_CONTENT FAIL")
            return 4
        # print(f"Received byte: {byte}")

        if byte == '0':
            # Recibimos el número de archivos publicados por el usuario
            try:
                archivos = client.readString(client._socket_server)
            except:
                print("c> LIST_CONTENT FAIL")
                return 4
            # print(f"Received files: {archivos}")
            # Pasamos el número de archivos a entero
            archivos = int(archivos)
            # print(f"Number of files: {usuarios}")
            texto = ""
            # Por cada archivo publicado, recibimos su nombre
            while archivos > 0:
                # Recibimos el nombre del archivo del servidor
                try:
                    nombre_archivo = client.readString(client._socket_server)
                except:
                    print("c> LIST_CONTENT FAIL")
                    return 4
                texto += f"\n\t{nombre_archivo}"
                # print(f"Received file: {nombre_archivo}")
                archivos -= 1
            
        # Cerramos el socket del cliente
        client._socket_server.close()
        
        # Procesamos la respuesta del servidor
        if byte == '0':
            print("c> LIST_CONTENT OK" + texto)
            return 0
        elif byte == '1':
            print("c> LIST_CONTENT FAIL, USERNAME DOES NOT EXIST")
            return 1
        elif byte == '2':
            print("c> LIST_CONTENT FAIL, USER NOT CONNECTED")
            return 2
        elif byte == '3':
            print("c> LIST_CONTENT FAIL, REMOTE USER DOES NOT EXIST")
            return 3
        elif byte == '4':
            print("c> LIST_CONTENT FAIL")
            return 4

    @staticmethod
    def getfile(user, remote_FileName, local_FileName) :
        
        # Si el cliente no está conectado, no podemos enviar el archivo
        if not client._conectado:
            print("Exception: client is not connected to server")
            return 2
        
        # Almacenamos la IP y el puerto del cliente al que nos queremos conectar
        client._ip_cliente, client._puerto_cliente = client._users[user]
        # print(f"Client IP: {client._ip_cliente}, Port: {client._puerto_cliente}")
        
        # Creamos el socket del cliente y nos conectamos al otro usuario
        creado = client.connectUser(client._ip_cliente, int(client._puerto_cliente))
        if creado != 0:
            print("c> GET_FILE FAIL")
            return 2
        
        # Enviamos el mensaje de la operación "GET_FILE" al otro usuario
        operation = "GET_FILE\0".encode('utf-8')
        try:
            client._socket_cliente.sendall(operation)
        except:
            print("c> GET_FILE FAIL")
            return 2

        # Enviamos el nombre de archivo al usuario
        ruta = f"{remote_FileName}\0".encode("utf-8")
        # print(f"Sending user: {ruta}")
        try:
            client._socket_cliente.sendall(ruta)
        except:
            print("c> GET_FILE FAIL")
            return 2
        
        # Recibimos la respuesta del servidor
        try:
            byte = client.readString(client._socket_cliente)
        except:
            print("c> GET_FILE FAIL")
            return 2
        # print(f"Received byte: {byte}")

        if byte == '0':
            
            # Almacenamos la longitud del fichero a copiar
            try:
                tamaño = client.readString(client._socket_cliente)
            except:
                print("c> GET_FILE FAIL")
                return 2
            # print(f"Received file size: {tamaño}")
            
            # Pasamos el tamaño a entero
            longitud = int(tamaño)
            
            # Definimos el contador de texto leido
            leidos = 0
            
            # Abrimos el fichero en modo escritura
            try:
                with open(local_FileName, 'wb') as f:
                
                    # Leemos todo el archivo
                    while leidos < longitud:
                    
                        # Leemos el fichero de 1024 en 1024 bytes
                        data = client._socket_cliente.recv(1024)

                        # Si no hay más datos, salimos del bucle
                        if not data:
                            break
                        
                        # Escribimos el bloque en el fichero
                        f.write(data)
                        leidos += len(data)

                        # Si el tamaño del bloque es menor que 1024, salimos del bucle
                        if len(data) < 1024:
                            break
                
                    # Si no se ga copiado el archivo entero, lo borramos
                    if leidos < longitud:
                        os.remove(local_FileName)
            except:
                print("c> GET_FILE FAIL")
                return 2
                       
            # Cerramos el socket del cliente
            client._socket_cliente.close()
        
        # Procesamos la respuesta del cliente
        if byte == '0':
            print("c> GET_FILE OK")
            return 0
        elif byte == '1':
            print("c> GET_FILE FAIL, FILE NOT EXIST")
            return 1
        elif byte == '2':
            print("c> GET_FILE FAIL")
            return 2

    # *
    # **
    # * @brief Command interpreter for the client. It calls the protocol functions.
    @staticmethod
    def shell():

        while (True) :
            try :
                command = input("c> ")
                line = command.split(" ")
                if (len(line) > 0):

                    line[0] = line[0].upper()

                    if (line[0]=="REGISTER") :
                        if (len(line) == 2) :
                            client.register(line[1])
                        else :
                            print("Syntax error. Usage: REGISTER <userName>")

                    elif(line[0]=="UNREGISTER") :
                        if (len(line) == 2) :
                            client.unregister(line[1])
                        else :
                            print("Syntax error. Usage: UNREGISTER <userName>")

                    elif(line[0]=="CONNECT") :
                        if (len(line) == 2) :
                            client.connect(line[1])
                        else :
                            print("Syntax error. Usage: CONNECT <userName>")
                    
                    elif(line[0]=="PUBLISH") :
                        if (len(line) >= 3) :
                            #  Remove first two words
                            description = ' '.join(line[2:])
                            client.publish(line[1], description)
                        else :
                            print("Syntax error. Usage: PUBLISH <fileName> <description>")

                    elif(line[0]=="DELETE") :
                        if (len(line) == 2) :
                            client.delete(line[1])
                        else :
                            print("Syntax error. Usage: DELETE <fileName>")

                    elif(line[0]=="LIST_USERS") :
                        if (len(line) == 1) :
                            client.listusers()
                        else :
                            print("Syntax error. Use: LIST_USERS")

                    elif(line[0]=="LIST_CONTENT") :
                        if (len(line) == 2) :
                            client.listcontent(line[1])
                        else :
                            print("Syntax error. Usage: LIST_CONTENT <userName>")

                    elif(line[0]=="DISCONNECT") :
                        if (len(line) == 2) :
                            client.disconnect(line[1])
                        else :
                            print("Syntax error. Usage: DISCONNECT <userName>")

                    elif(line[0]=="GET_FILE") :
                        if (len(line) == 4) :
                            client.getfile(line[1], line[2], line[3])
                        else :
                            print("Syntax error. Usage: GET_FILE <userName> <remote_fileName> <local_fileName>")

                    elif(line[0]=="QUIT") :
                        if (len(line) == 1) :
                            if (client._nombre == None):
                                break
                            else:
                                print("Exception: user still connected")
                        else :
                            print("Syntax error. Use: QUIT")
                    else :
                        print("Error: command " + line[0] + " not valid.")
            except Exception as e:
                print("Exception: " + str(e))

    # *
    # * @brief Prints program usage
    @staticmethod
    def usage() :
        print("Usage: python3 client.py -s <server> -p <port>")

    # *
    # * @brief Parses program execution arguments
    @staticmethod
    def parseArguments(argv) :
        parser = argparse.ArgumentParser()
        parser.add_argument('-s', type=str, required=True, help='Server IP')
        parser.add_argument('-p', type=int, required=True, help='Server Port')
        args = parser.parse_args()

        if (args.s is None):
            parser.error("Usage: python3 client.py -s <server> -p <port>")
            return False

        if ((args.p < 1024) or (args.p > 65535)):
            parser.error("Error: Port must be in the range 1024 <= port <= 65535");
            return False;
        
        client._server = args.s
        client._port = args.p

        return True

    # ******************** MAIN *********************
    @staticmethod
    def main(argv) :
        if (not client.parseArguments(argv)) :
            client.usage()
            return
        client.shell()
        print("+++ FINISHED +++")
    

if __name__=="__main__":
    client.main([])