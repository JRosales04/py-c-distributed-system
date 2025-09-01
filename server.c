// Declaración de librerías
#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <dirent.h>
#include <sys/stat.h>
#include <ctype.h>

#include "op-server.h"
#include "logrpc.h"

// Mutex para proteger el directorio de usuarios
pthread_mutex_t mutex;

// Cliente RPC
CLIENT *clnt;

// Función para enviar los datos al servidor RPC
int enviar_datos_rpc(char *nombre_usuario, char *operacion, char *archivo, char *fecha_hora) {

    enum clnt_stat retval_1;
    int result_1;
    // Enviamos los datos al servidor RPC
    retval_1 = register_operation_1(nombre_usuario, operacion, archivo, fecha_hora, &result_1, clnt);
	if (retval_1 != RPC_SUCCESS) {
		clnt_perror (clnt, "call failed");
	}
	
    // printf("Resultado RPC: %d\n", result_1);

    return 0;
}

// Función para obtener la IP del servidor
char *obtener_ip_servidor() {
    
    static char server_ip[INET_ADDRSTRLEN];
    struct sockaddr_in server_addr;
    struct sockaddr_in actual_addr;
    
    // Creamos el socket
    int socket_server = socket(AF_INET, SOCK_DGRAM, 0) ;
    if (socket_server < 0) {
        perror("Error: el socket del servidor no se ha podido crear");
        return NULL;
    }

    // Configuración del socket
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr("8.8.8.8");
    server_addr.sin_port = htons(6000);

    // Conectamos el socket
    if (connect(socket_server, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Error: no se ha podido conectar al socket del servidor");
        close(socket_server);
        return NULL;
    }
    
    // Obtenemos la IP local del servidor
    socklen_t len = sizeof(actual_addr);
    if (getsockname(socket_server, (struct sockaddr *)&actual_addr, &len) < 0) {
        perror("Error: no se ha podido obtener la IP local");
        close(socket_server);
        return NULL;
    }
    inet_ntop(AF_INET, &(actual_addr.sin_addr), server_ip, sizeof(server_ip));

    // Cerramos el socket
    close(socket_server);

    // Devolvemos la IP del servidor
    return server_ip;
}

// Función de servicio
void *servicio(void *arg) {
    
    // Resultado de la operación
    int resultado;

    // Socket del cliente
    int socket_cliente = *(int *)arg;

    // Identificamos el pid del hilo
    pthread_t self = pthread_self();
    // fprintf(stderr, "Hilo %lu\n", self);

    // Operación a realizar
    char operacion[256];

    // Leemos la petición del socket del cliente
    // printf("Leyendo petición\n");

    // Comprobamos que hemos leido toda la cadena
    int bytes_operacion = 0;
    bytes_operacion = leer_peticion(socket_cliente, operacion, sizeof(operacion)+1);
    if (bytes_operacion <= 0){
        // printf("Error: no se ha podido leer la petición del cliente");
        close(socket_cliente);
        exit(0);
    }
    
    // Fecha y hora del web-service
    char fecha_hora[256];
    
    // Comprobamos que hemos leido toda la cadena
    int bytes_fecha_hora = 0;
    bytes_fecha_hora = leer_peticion(socket_cliente, fecha_hora, sizeof(fecha_hora)+1);
    if (bytes_fecha_hora <= 0){
        // printf("Error: no se ha podido leer la fecha y hora del cliente");
        close(socket_cliente);
        exit(0);
    }
    // printf("Fecha y Hora: %s\n", fecha_hora);
    
    /* ---------------------------------------------------------------------------------------------------
    ########################################### FUNCIÓN REGISTER #########################################
    --------------------------------------------------------------------------------------------------- */
    if (strcmp(operacion, "REGISTER") == 0) {
        
        // Obtenemos el nombre de usuario
        char nombre_usuario[256];
        int bytes_usuario = leer_peticion(socket_cliente, nombre_usuario, sizeof(nombre_usuario)+1);
        
        if (bytes_usuario <= 0){
            // printf("Error: no se ha podido leer la petición del cliente");
            close(socket_cliente);
            exit(0);
        }
        // printf("Nombre de usuario: %s\n", nombre_usuario);

        // Sección crítica: bloqueamos el mutex
        pthread_mutex_lock(&mutex);

        // Enviamos los datos al servidor RPC
        enviar_datos_rpc(nombre_usuario, operacion, "", fecha_hora);
        
        // Registramos el nuevo usuario
        resultado = registrar_usuario(nombre_usuario);
        // printf("Resultado: %d\n", resultado);
        
        // Completamos la línea de comandos
        printf("OPERATION %s FROM %s\n", operacion, nombre_usuario);
        
        // Sección crítica: desbloqueamos el mutex
        pthread_mutex_unlock(&mutex);
        
        
        // Convertimos el resultado a un byte (se traduce como un caracter de control)
        char byte = '0' + resultado;
        char cadena[2] = {byte, '\0'};
        // printf("Byte: %s\n", cadena);

        // Enviamos la respuesta al cliente
        if (escribir_respuesta(socket_cliente, cadena, sizeof(cadena)) == -1){
            // printf("Error: no se ha podido enviar la respuesta al cliente");
            close(socket_cliente);
            pthread_exit(0);
        }
    } 
    
    /* ---------------------------------------------------------------------------------------------------
    ######################################### FUNCIÓN UNREGISTER #########################################
    --------------------------------------------------------------------------------------------------- */
    else if (strcmp(operacion, "UNREGISTER") == 0){
        
        // Obtenemos el nombre de usuario
        char nombre_usuario[256];
        int bytes_usuario = leer_peticion(socket_cliente, nombre_usuario, sizeof(nombre_usuario)+1);
        
        if (bytes_usuario <= 0){
            // printf("Error: no se ha podido leer la petición del cliente");
            close(socket_cliente);
            exit(0);
        }
        // printf("Nombre de usuario: %s\n", nombre_usuario);

        // Sección crítica: bloqueamos el mutex
        pthread_mutex_lock(&mutex);

        // Enviamos los datos al servidor RPC
        enviar_datos_rpc(nombre_usuario, operacion, "", fecha_hora);

        // Desregistramos el usuario
        resultado = eliminar_usuario(nombre_usuario);
        // printf("Resultado: %d\n", resultado);
        
        // Completamos la línea de comandos
        printf("OPERATION %s FROM %s\n", operacion, nombre_usuario);

        // Sección crítica: desbloqueamos el mutex
        pthread_mutex_unlock(&mutex);
           
        
        // Convertimos el resultado a un byte (se traduce como un caracter de control)
        char byte = '0' + resultado;
        char cadena[2] = {byte, '\0'};
        // printf("Byte: %s\n", cadena);

        // Enviamos la respuesta al cliente
        if (escribir_respuesta(socket_cliente, cadena, sizeof(cadena)) == -1){
            // printf("Error: no se ha podido enviar la respuesta al cliente");
            close(socket_cliente);
            pthread_exit(0);
        }
    }

    /* ---------------------------------------------------------------------------------------------------
    ########################################### FUNCIÓN CONNECT ##########################################
    --------------------------------------------------------------------------------------------------- */
    else if (strcmp(operacion, "CONNECT") == 0){
        
        // Obtenemos el nombre de usuario
        char nombre_usuario[256];
        int bytes_usuario = leer_peticion(socket_cliente, nombre_usuario, sizeof(nombre_usuario)+1);
        
        if (bytes_usuario <= 0){
            // printf("Error: no se ha podido leer la petición del cliente");
            close(socket_cliente);
            exit(0);
        }
        // printf("Nombre de usuario: %s\n", nombre_usuario);

        // Obtenemos el puerto del usuario
        char puerto_usuario[256];
        int bytes_puerto = leer_peticion(socket_cliente, puerto_usuario, sizeof(puerto_usuario)+1);
        
        if (bytes_puerto <= 0){
            // printf("Error: no se ha podido leer la petición del cliente");
            close(socket_cliente);
            exit(0);
        }
        
        // Obtenemos la IP del usuario
        char ip_usuario[256];
        struct sockaddr_in addr;
        socklen_t addr_len = sizeof(addr);
        if (getsockname(socket_cliente, (struct sockaddr *)&addr, &addr_len) == 0) {
            inet_ntop(AF_INET, &addr.sin_addr, ip_usuario, sizeof(ip_usuario));
        }
        
        // printf("IP local: %s, Puerto: %s\n", ip_usuario, puerto_usuario);
        
        // Sección crítica: bloqueamos el mutex
        pthread_mutex_lock(&mutex);

        // Enviamos los datos al servidor RPC
        enviar_datos_rpc(nombre_usuario, operacion, "", fecha_hora);

        // Conectamos al usuario
        resultado = conectar_usuario(nombre_usuario, ip_usuario, puerto_usuario);
        // printf("Resultado: %d\n", resultado);
        
        // Completamos la línea de comandos
        printf("OPERATION %s FROM %s\n", operacion, nombre_usuario);

        // Sección crítica: desbloqueamos el mutex
        pthread_mutex_unlock(&mutex);
           
        
        // Convertimos el resultado a un byte (se traduce como un caracter de control)
        char byte = '0' + resultado;
        char cadena[2] = {byte, '\0'};
        // printf("Byte: %s\n", cadena);

        // Enviamos la respuesta al cliente
        if (escribir_respuesta(socket_cliente, cadena, sizeof(cadena)) == -1){
            // printf("Error: no se ha podido enviar la respuesta al cliente");
            close(socket_cliente);
            pthread_exit(0);
        }
    }

    /* ---------------------------------------------------------------------------------------------------
    ######################################### FUNCIÓN DISCONNECT #########################################
    --------------------------------------------------------------------------------------------------- */
    else if (strcmp(operacion, "DISCONNECT") == 0){
        
        // Obtenemos el nombre de usuario
        char nombre_usuario[256];
        int bytes_usuario = leer_peticion(socket_cliente, nombre_usuario, sizeof(nombre_usuario)+1);
        
        if (bytes_usuario <= 0){
            // printf("Error: no se ha podido leer la petición del cliente");
            close(socket_cliente);
            exit(0);
        }
        // printf("Nombre de usuario: %s\n", nombre_usuario);

        // Sección crítica: bloqueamos el mutex
        pthread_mutex_lock(&mutex);

        // Enviamos los datos al servidor RPC
        enviar_datos_rpc(nombre_usuario, operacion, "", fecha_hora);

        // Conectamos al usuario
        resultado = desconectar_usuario(nombre_usuario);
        // printf("Resultado: %d\n", resultado);
        
        // Completamos la línea de comandos
        printf("OPERATION %s FROM %s\n", operacion, nombre_usuario);

        // Sección crítica: desbloqueamos el mutex
        pthread_mutex_unlock(&mutex);
           
        
        // Convertimos el resultado a un byte (se traduce como un caracter de control)
        char byte = '0' + resultado;
        char cadena[2] = {byte, '\0'};
        // printf("Byte: %s\n", cadena);

        // Enviamos la respuesta al cliente
        if (escribir_respuesta(socket_cliente, cadena, sizeof(cadena)) == -1){
            // printf("Error: no se ha podido enviar la respuesta al cliente");
            close(socket_cliente);
            pthread_exit(0);
        }
    }

    /* ---------------------------------------------------------------------------------------------------
    ########################################### FUNCIÓN PUBLISH ##########################################
    --------------------------------------------------------------------------------------------------- */
    else if (strcmp(operacion, "PUBLISH") == 0){
        
        // Obtenemos el nombre de usuario
        char nombre_usuario[256];
        int bytes_usuario = leer_peticion(socket_cliente, nombre_usuario, sizeof(nombre_usuario)+1);
        
        if (bytes_usuario <= 0){
            // printf("Error: no se ha podido leer la petición del cliente");
            close(socket_cliente);
            exit(0);
        }
        // printf("Nombre de usuario: %s\n", nombre_usuario);
        
        char nombre_fichero[256];
        int bytes_fichero = leer_peticion(socket_cliente, nombre_fichero, sizeof(nombre_fichero)+1);
        
        if (bytes_fichero <= 0){
            // printf("Error: no se ha podido leer la petición del cliente");
            close(socket_cliente);
            exit(0);
        }

        char descripcion[256];
        int bytes_desc = leer_peticion(socket_cliente, descripcion, sizeof(descripcion)+1);
        
        if (bytes_desc <= 0){
            // printf("Error: no se ha podido leer la petición del cliente");
            close(socket_cliente);
            exit(0);
        }
        // Sección crítica: bloqueamos el mutex
        pthread_mutex_lock(&mutex);

        // Enviamos los datos al servidor RPC
        enviar_datos_rpc(nombre_usuario, operacion, nombre_fichero, fecha_hora);

        // Conectamos al usuario
        resultado = publicar_archivo(nombre_usuario, nombre_fichero, descripcion);
        // printf("Resultado: %d\n", resultado);
        
        // Completamos la línea de comandos
        printf("OPERATION %s FROM %s\n", operacion, nombre_usuario);

        // Sección crítica: desbloqueamos el mutex
        pthread_mutex_unlock(&mutex);
        
        // Convertimos el resultado a un byte (se traduce como un caracter de control)
        char byte = '0' + resultado;
        char cadena[2] = {byte, '\0'};
        // printf("Byte: %s\n", cadena);

        // Enviamos la respuesta al cliente
        if (escribir_respuesta(socket_cliente, cadena, sizeof(cadena)) == -1){
            // printf("Error: no se ha podido enviar la respuesta al cliente");
            close(socket_cliente);
            pthread_exit(0);
        }
    }

    /* ---------------------------------------------------------------------------------------------------
    ########################################### FUNCIÓN DELETE ##########################################
    --------------------------------------------------------------------------------------------------- */
    else if (strcmp(operacion, "DELETE") == 0){
        
        // Obtenemos el nombre de usuario
        char nombre_usuario[256];
        int bytes_usuario = leer_peticion(socket_cliente, nombre_usuario, sizeof(nombre_usuario)+1);
        
        if (bytes_usuario <= 0){
            // printf("Error: no se ha podido leer la petición del cliente");
            close(socket_cliente);
            exit(0);
        }
        // printf("Nombre de usuario: %s\n", nombre_usuario);
        
        char nombre_fichero[256];
        int bytes_fichero = leer_peticion(socket_cliente, nombre_fichero, sizeof(nombre_fichero)+1);
        
        if (bytes_fichero <= 0){
            // printf("Error: no se ha podido leer la petición del cliente");
            close(socket_cliente);
            exit(0);
        }

        // Sección crítica: bloqueamos el mutex
        pthread_mutex_lock(&mutex);

        // Enviamos los datos al servidor RPC
        enviar_datos_rpc(nombre_usuario, operacion, nombre_fichero, fecha_hora);

        // Conectamos al usuario
        resultado = borrar_archivo(nombre_usuario, nombre_fichero);
        // printf("Resultado: %d\n", resultado);
        
        // Completamos la línea de comandos
        printf("OPERATION %s FROM %s\n", operacion, nombre_usuario);

        // Sección crítica: desbloqueamos el mutex
        pthread_mutex_unlock(&mutex);
        
        // Convertimos el resultado a un byte (se traduce como un caracter de control)
        char byte = '0' + resultado;
        char cadena[2] = {byte, '\0'};
        // printf("Byte: %s\n", cadena);

        // Enviamos la respuesta al cliente
        if (escribir_respuesta(socket_cliente, cadena, sizeof(cadena)) == -1){
            // printf("Error: no se ha podido enviar la respuesta al cliente");
            close(socket_cliente);
            pthread_exit(0);
        }
    }

    /* ---------------------------------------------------------------------------------------------------
    ########################################### FUNCIÓN LIST_USERS #######################################
    --------------------------------------------------------------------------------------------------- */
    else if (strcmp(operacion, "LIST_USERS") == 0){
        
        // Obtenemos el nombre de usuario
        char nombre_usuario[256];
        int bytes_usuario = leer_peticion(socket_cliente, nombre_usuario, sizeof(nombre_usuario)+1);
        
        if (bytes_usuario <= 0){
            // printf("Error: no se ha podido leer la petición del cliente");
            close(socket_cliente);
            exit(0);
        }
        // printf("Nombre de usuario: %s\n", nombre_usuario);
        
        // Declaramos el número de usuarios
        int numero_usuarios = 0;

        // Sección crítica: bloqueamos el mutex
        pthread_mutex_lock(&mutex);

        // Enviamos los datos al servidor RPC
        enviar_datos_rpc(nombre_usuario, operacion, "", fecha_hora);

        // Conectamos al usuario
        resultado = listar_usuarios(nombre_usuario, &numero_usuarios);
        // printf("Resultado: %d\n", resultado);
        // printf("Numero de usuarios: %d\n", numero_usuarios);

        // Completamos la línea de comandos
        printf("OPERATION %s FROM %s\n", operacion, nombre_usuario);

        // Sección crítica: desbloqueamos el mutex
        pthread_mutex_unlock(&mutex);
        
        // Convertimos el resultado a un byte (se traduce como un caracter de control)
        char byte = '0' + resultado;
        char cadena[2] = {byte, '\0'};
        // printf("Byte: %s\n", cadena);

        // Enviamos la respuesta al cliente
        if (escribir_respuesta(socket_cliente, cadena, sizeof(cadena)) == -1){
            // printf("Error: no se ha podido enviar la respuesta al cliente");
            close(socket_cliente);
            pthread_exit(0);
        }

        if (resultado == 0) {
            // Enviamos el número de usuarios
            char num = '0' + numero_usuarios;
            char cadena_num[2] = {num, '\0'};
            // printf("Cadena num: %s\n", cadena_num);
            if (escribir_respuesta(socket_cliente, cadena_num, sizeof(cadena_num)) == -1){
                // printf("Error: no se ha podido enviar la respuesta al cliente");
                close(socket_cliente);
                pthread_exit(0);
            }

            // Abrimos el fichero de datos de los usuarios
            char almacen[1024];
            FILE *fichero = fopen("datos_users.txt", "r");
            if (fichero == NULL) {
                // printf("Error: no se ha podido abrir el fichero de datos de los usuarios");
                close(socket_cliente);
                pthread_exit(0);
            }

            // Hacemos un bucle para enviar los usuarios
            for (int i = 0; i < numero_usuarios; i++) {
                if (fgets(almacen, sizeof(almacen), fichero) != NULL) {
                    almacen[strcspn(almacen, "\n")] = '\0'; // Elimina el salto de línea
            
                    char *token = strtok(almacen, ":");
                    while (token != NULL) {
                        if (strlen(token) > 0) { // Ignorar tokens vacíos
                            // printf("Enviando: %s\n", token); // Depuración
                            if (escribir_respuesta(socket_cliente, token, strlen(token) + 1) == -1) {
                                printf("Error: no se ha podido enviar la respuesta al cliente\n");
                                close(socket_cliente);
                                pthread_exit(0);
                            }
                        }
                        token = strtok(NULL, ":");
                    }
                } else {
                    printf("No se pudo leer la línea o el archivo está vacío\n");
                }
            }
            // Cerramos el fichero
            fclose(fichero);

            // Borramos el fichero de los datos
            if (remove("datos_users.txt") < 0) {
                // printf("Error al borrar el fichero de datos de los usuarios\n");
                close(socket_cliente);
                pthread_exit(0);
        }
    }
    }

    /* ---------------------------------------------------------------------------------------------------
    ######################################### FUNCIÓN LIST_CONTENT #######################################
    --------------------------------------------------------------------------------------------------- */
    else if (strcmp(operacion, "LIST_CONTENT") == 0){
        
        // Obtenemos el nombre de usuario
        char nombre_usuario[256];
        int bytes_usuario = leer_peticion(socket_cliente, nombre_usuario, sizeof(nombre_usuario)+1);
        
        if (bytes_usuario <= 0){
            // printf("Error: no se ha podido leer la petición del cliente");
            close(socket_cliente);
            exit(0);
        }
        // printf("Nombre de usuario: %s\n", nombre_usuario);

        // Obtenemos el nombre del usuario del que queremos conocer sus archivos
        char otro_usuario[256];
        int bytes_otro = leer_peticion(socket_cliente, otro_usuario, sizeof(otro_usuario)+1);
        
        if (bytes_otro <= 0){
            // printf("Error: no se ha podido leer la petición del cliente");
            close(socket_cliente);
            exit(0);
        }
        // printf("Nombre de usuario: %s\n", otro_usuario);
        
        // Asignamos un contador del número de archivos publicados
        int numero_archivos = 0;

        // Sección crítica: bloqueamos el mutex
        pthread_mutex_lock(&mutex);

        // Enviamos los datos al servidor RPC
        enviar_datos_rpc(nombre_usuario, operacion, "", fecha_hora);

        resultado = listar_archivos(nombre_usuario, otro_usuario, &numero_archivos);
        // printf("Resultado: %d\n", resultado);
        // printf("Numero de archivos: %d\n", numero_archivos);

        // Completamos la línea de comandos
        printf("OPERATION %s FROM %s\n", operacion, nombre_usuario);

        // Sección crítica: desbloqueamos el mutex
        pthread_mutex_unlock(&mutex);
        
        // Convertimos el resultado a un byte (se traduce como un caracter de control)
        char byte = '0' + resultado;
        char cadena[2] = {byte, '\0'};
        // printf("Byte: %s\n", cadena);

        // Enviamos la respuesta al cliente
        if (escribir_respuesta(socket_cliente, cadena, sizeof(cadena)) == -1){
            // printf("Error: no se ha podido enviar la respuesta al cliente");
            close(socket_cliente);
            pthread_exit(0);
        }

        if (resultado == 0) {
            // Enviamos el número de archivos
            char num = '0' + numero_archivos;
            char cadena_num[2] = {num, '\0'};
            // printf("Cadena num: %s\n", cadena_num);
            if (escribir_respuesta(socket_cliente, cadena_num, sizeof(cadena_num)) == -1){
                // printf("Error: no se ha podido enviar la respuesta al cliente");
                close(socket_cliente);
                pthread_exit(0);
            }
            // Abrimos el fichero de datos de los usuarios
            char almacen[1024];
            FILE *fichero = fopen("published_files.txt", "r");
            if (fichero == NULL) {
                // printf("Error: no se ha podido abrir el fichero de datos de los usuarios");
                close(socket_cliente);
                pthread_exit(0);
            }
            // Hacemos un bucle para enviar los usuarios
            for (int i = 0; i < numero_archivos; i++) {
                if (fgets(almacen, sizeof(almacen), fichero) != NULL) {
                    almacen[strcspn(almacen, "\n")] = '\0';
            
                    char *token = strtok(almacen, ":");
                    while (token != NULL) {
                        if (strlen(token) > 0) {
                            // printf("Enviando: %s\n", token);
                            if (escribir_respuesta(socket_cliente, token, strlen(token) + 1) == -1) {
                                printf("Error: no se ha podido enviar la respuesta al cliente\n");
                                close(socket_cliente);
                                pthread_exit(0);
                            }
                        }
                        token = strtok(NULL, ":");
                    }
                } else {
                    printf("No se pudo leer la línea o el archivo está vacío\n");
                }
            }
            // Cerramos el fichero
            fclose(fichero);

            // Borramos el fichero de los datos
            if (remove("published_files.txt") < 0) {
                // printf("Error al borrar el fichero de datos de los usuarios\n");
                close(socket_cliente);
                pthread_exit(0);
            }
        }
    }
    
    
    // Cerramos el socket del cliente
    close(socket_cliente);

    // Finalizamos el hilo
    pthread_exit(0);
}

int main(char argc, char *argv[]){
    
    // Inicializamos el directorio de usuarios
    if (crear_directorio("users") == 2){
        // perror("Error al crear el directorio de usuarios\n");
        return -1;
    };

    // Inicializamos el directorio de archivos
    if (crear_directorio("files") == 2){
        // perror("Error al crear el directorio de usuarios\n");
        return -1;
    };

    // Comprobamos el numero de argumentos
    if (argc != 3) {
        // perror("Error: El número de argumentos no es correcto");
        return -1;
    }

    // Variables de comunicaciones
    struct sockaddr_in server_addr ;
    int socket_server, result;

    // Mutex para proteger el acceso al directorio de usuarios
    pthread_mutex_init(&mutex, NULL);

    // Condición de finalización
    int error;

    // Creamos el socket
    socket_server = socket(AF_INET, SOCK_STREAM, 0) ;
    if (socket_server < 0) {
        // perror("Error: el socket del servidor no se ha podido crear");
        return -2;
    }

    // Buscamos si podemos reutilizar la dirección del socket
    int val = 1;
    setsockopt(socket_server, SOL_SOCKET, SO_REUSEADDR, (char *) &val, sizeof(int));

    // Configuración del socket
    bzero((char *)&server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(atoi(argv[2]));
    // printf("Debug: Socket creado\n");
    // Asignamos la dirección local del socket (IP)
    result = bind(socket_server, (const struct sockaddr *)&server_addr, sizeof(server_addr));
    if (result == -1) {
        // perror("Error: no se ha asignado la dirección IP del servidor");
        return -2;
    }
    // printf("Debug: Bind realizado con éxito\n");
    // Obtenemos la IP del servidor
    char *ip = obtener_ip_servidor();

    // Obtenemos la IP del servidor RPC desde la variable de entorno configurada
    char *host = getenv("LOG_RPC_IP");
    // printf("LOG_RPC_IP: %s\n", host);

    // Comprobamos si la variable de entorno está configurada
    if (host == NULL) {
        fprintf(stderr, "Error: la variable de entorno LOG_RPC_IP no está configurada\n");
        return -1;
    }

    // Creamos el cliente RPC
    clnt = clnt_create (host, SERVER_RPC_PROG, SERVER_RPC_VERS, "tcp");
	if (clnt == NULL) {
		clnt_pcreateerror (host);
		exit (1);
	}

    printf("s> init server %s:%d\n", ip, atoi(argv[2]));
    
    // Establecemos las conexiones en un bucle infinito
    while (true) {

        // Comenzamos la línea de comandos
        printf("s> ");
        fflush(stdout);

        // Empezamos a escuhar peticiones
        result = listen(socket_server, SOMAXCONN);
        if (result == -1) {
            // perror("Error: no se han podido recibir peticiones");
            error = -1;
            break;
        }
        // printf("Servidor listo\nEsperando conexión...\n");
        
        // Declaramos un socket para el cliente
        int socket_client ;
        struct sockaddr_in client_addr ;
        socklen_t size ;
        
        // Aceptamos la conexión
        size = sizeof(client_addr) ;
        socket_client = accept(socket_server, (struct sockaddr *)&client_addr, (socklen_t *)&size);
        if (socket_client < 0) {
            // perror("Error: la conexión no ha sido aceptada");
            error = -1;
            break;
        }
        // fprintf(stderr, "Conexión aceptada de IP: %s y puerto: %d\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
        
        // Creamos el hilo bajo demanda
        pthread_t thread;
        if (pthread_create(&thread, NULL, servicio, (void *)&socket_client)){
            // perror("Error: no se ha podido crear el pool de threads\n");
            return -1;
        }

        // Elimina el hilo automaticamente cuando termina su tarea
        pthread_join(thread, 0);
    }
    
    // Cerramos el cliente RPC
    clnt_destroy(clnt);

    // Liberamos recursos
    pthread_mutex_destroy(&mutex);
    // printf("Servidor cerrado\n");

    // Cerramos el socket del servidor
    close(socket_server);

    // Control de errores de comunicaciones
    if (error == -1){
        return 2;
    }
    
    // Devolvemos 0 si todo ha ido bien
    return 0;
}