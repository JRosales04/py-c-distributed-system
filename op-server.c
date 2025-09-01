// Declaración de librerías
#include <fcntl.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdint.h>


#include "op-server.h"

// Definición de constantes
#define MAX 1024

/*---------------------------------- FUNCIONES DE FICHEROS Y DIRECTORIOS --------------------------------*/

int crear_directorio(char *ruta_directorio) {
    // Si el directorio no existe, lo creamos
    DIR *dir = opendir(ruta_directorio);
    if (dir == NULL) {
        // Intentar crear el directorio
        if (mkdir(ruta_directorio, 0777) < 0) {
            perror("Error al crear el directorio");
            return 2;
        }
    } else {
        // Si el directorio ya existe, cerrarlo
        if (closedir(dir) < 0) {
            perror("Error al cerrar el directorio");
            return 2;
        }
    }

    // Devolvemos 0 si todo está bien
    return 0;
}

int buscar(char *file_name, DIR *directorio) {

    // Abrimos el directorio
    struct dirent *entrada;

    // Nombre del usuario
    char file_txt[512];
    
    // Leemos las entradas del directorio
    while ((entrada = readdir(directorio)) != NULL) {

        // Leemos solo los ficheros, ignoramos la raiz del directorio
        if (entrada->d_name[0] != '.') {
            char clave[MAX];
            sprintf(clave, "%s", entrada->d_name);
            snprintf(file_txt, sizeof(file_txt), "%s.txt", file_name);
            // Comparamos el fichero leido y key.txt
            if (strcmp(clave, file_txt) == 0){
                // Devolvemos 1 si existe
                return 1;
            }
        }
    }
    // Devolvemos 0 si no existe
    return 0;
}

int buscar_archivo(char *file_name, DIR *directorio) {

    // Abrimos el directorio
    struct dirent *entrada;

    // Nombre del usuario
    char file_txt[512];
    
    // Leemos las entradas del directorio
    while ((entrada = readdir(directorio)) != NULL) {

        // Leemos solo los ficheros, ignoramos la raiz del directorio
        if (entrada->d_name[0] != '.') {
            char clave[MAX];
            sprintf(clave, "%s", entrada->d_name);
            snprintf(file_txt, sizeof(file_txt), "%s", file_name);
            // Comparamos el fichero leido y key.txt
            if (strcmp(clave, file_txt) == 0){
                // Devolvemos 1 si existe
                return 1;
            }
        }
    }
    // Devolvemos 0 si no existe
    return 0;
}

int buscar_usuarios_conectados(DIR *directorio, int *numero_usuarios) {
    
    // Abrimos el directorio
    struct dirent *entrada;

    // Inicializamos el contador de usuarios
    *numero_usuarios = 0;

    // Creamos variables temporales para almacenar la IP y el puerto
    char ip_usuario[256];
    char puerto_usuario[256];

    // Definimos el fichero que va a guardar los datos
    char *fichero = "datos_users.txt";	

    // Leemos las entradas del directorio
    while ((entrada = readdir(directorio)) != NULL) {

        // Leemos solo los ficheros, ignoramos la raiz del directorio
        if (entrada->d_name[0] != '.') {
            char clave[300];
            sprintf(clave, "%s", entrada->d_name);
            // printf("Clave: %s\n", clave);

            // Abrimos el fichero de texto con el nombre del usuario
            char ruta[512];
            snprintf(ruta, sizeof(ruta), "users/%s", clave);
            // printf("Ruta: %s\n", ruta);
            int fd = open(ruta, O_RDWR);
            if (fd < 0) {
                // perror("Error al abrir el archivo\n");
                return 2;
            }

            // Leemos el contenido del fichero
            char buffer[512];
            int bytes_leidos = read(fd, buffer, sizeof(buffer));
            if (bytes_leidos < 0) {
                // perror("Error al leer el archivo\n");
                close(fd);
                return 2;
            }
            // printf("Contenido del fichero: %s\n", buffer);
            // printf("Bytes leidos: %d\n", bytes_leidos);
            // Cerramos el fichero
            if (close(fd) < 0) {
                // perror("Error al cerrar el archivo\n");
                return 2;
            }
            // Comprobamos si el usuario está conectado (si el fichero no está vacío)
            if (bytes_leidos > 0) {
                // Aumentamos el contador de usuarios
                (*numero_usuarios)++; 
                
                // Separamos la IP y el puerto
                char *token = strtok(buffer, ":");
                if (token != NULL) {
                    snprintf(ip_usuario, sizeof(ip_usuario), "%s", token);
                    // printf("IP: %s\n", ip_usuario);
                }
                token = strtok(NULL, "\n");
                if (token != NULL) {
                    snprintf(puerto_usuario, sizeof(puerto_usuario), "%s", token);
                    // printf("Puerto: %s\n", puerto_usuario);
                }
                // printf("IP: %s, Puerto: %s\n", ip_usuario, puerto_usuario);
                // Guardamos la IP y el puerto en el fichero
                FILE *fp = fopen(fichero, "a");
                if (fp == NULL) {
                    // perror("Error al abrir el fichero\n");
                    return 2;
                }
                // Quitamos el .txt del nombre del usuario
                char *nombre_usuario = strtok(clave, ".");
                // Escribimos la IP y el puerto en el fichero
                fprintf(fp, "%s:%s:%s\n", nombre_usuario, ip_usuario, puerto_usuario);
                // Cerramos el fichero
                if (fclose(fp) < 0) {
                    // perror("Error al cerrar el fichero\n");
                    return 2;
                }
            }
        }
    }
    // Devolvemos 0 si no existe
    return 0;
}

int buscar_ficheros_publicados(DIR* dir_userfiles, int* numero_archivos, char* otro_usuario){
    
    // Abrimos el directorio
    struct dirent *entrada;

    // Inicializamos el contador de archivos
    *numero_archivos = 0;

    // Definimos el fichero que va a guardar los datos
    char *fichero = "published_files.txt";	
    
    // Leemos las entradas del directorio
    while ((entrada = readdir(dir_userfiles)) != NULL) {

        // Leemos solo los ficheros, ignoramos la raiz del directorio
        if (entrada->d_name[0] != '.') {
            char clave[300];
            sprintf(clave, "%s", entrada->d_name);
            // printf("Clave: %s\n", clave);

            // Aumentamos el contador de usuarios
            (*numero_archivos)++;
            
            // Creamos el fichero de texto temporal
            FILE *fp = fopen(fichero, "a");
            if (fp == NULL) {
                // perror("Error al abrir el fichero\n");
                return 2;
            }

            // Quitamos el .txt del nombre del archivo
            char *nombre_archivo = strtok(clave, "\0");
            
            // Escribimos la entrada en el fichero
            fprintf(fp, "%s\n", nombre_archivo);
            
            // Cerramos el fichero
            if (fclose(fp) < 0) {
                // perror("Error al cerrar el fichero\n");
                return 2;
            }
        }
    }
    
    // Devolvemos 0 si OK
    return 0;
}

/*------------------------------------ FUNCIONES DE COMUNICACIONES -------------------------------------*/

int leer_peticion(int socket_cliente, char *peticion, int longitud_peticion) {
    int total_leidos = 0;
    char c;
    // Leemos la petición del socket del cliente
    while (total_leidos < longitud_peticion - 1) {
        // printf("Leyendo: %s\n", peticion);
        int leido = read(socket_cliente, &c, 1);
        if (leido <= 0) {
            break;
        }
        peticion[total_leidos++] = c;
        // Identificamos el delimitador que indica el fin de cadena para salir del bucle
        if (c == '\0') {
            break;
        }
    }
    // Aseguramos que el buffer esté correctamente terminado en '\0'
    peticion[total_leidos] = '\0';
    // printf("Total leidos: %d\n", total_leidos);
    return total_leidos;
}

int escribir_respuesta(int socket_cliente, char *respuesta, int longitud_respuesta) {
    int total_enviados = 0;
    // Leemos la petición del socket del cliente
    while (total_enviados < longitud_respuesta) {
        // printf("Escribiendo: %s\n", respuesta);
        int enviado = write(socket_cliente, &respuesta[total_enviados], 1);
        if (enviado < 0) {
            // perror("Error al enviar la respuesta\n");
            break;
        }
        total_enviados += enviado;
    }
    // printf("Total enviados: %d\n", total_enviados);
    return total_enviados;
}

/*-------------------------------------- FUNCIONES DEL SERVIDOR ---------------------------------------*/

int registrar_usuario(char *nombre_usuario) {
    
    // Abrimos el directorio de usuarios
    struct dirent *entrada;
    DIR *dir_users;
    if ((dir_users = opendir("users")) == NULL){
        // perror("Error al abrir el directorio\n");
        return 2;
    }

    // Comprobamos si el usuario ya existe
    if (buscar(nombre_usuario, dir_users) == 1){
        // perror("Error al insertar el usuario (el usuario ya existe)\n");
        closedir(dir_users);
        return 1;
    } 

    // Creamos la ruta del fichero
    char ruta[512];
    snprintf(ruta, sizeof(ruta), "users/%s.txt", nombre_usuario);
    // printf("Ruta: %s\n", ruta);

    // Creamos el fichero de texto con el nombre del usuario
    int fd = open(ruta, O_WRONLY | O_CREAT | O_TRUNC, 0664);

    // Comprobamos si se ha creado el fichero
    if (fd < 0) {
        // perror("Error al abrir/crear el archivo\n");
        closedir(dir_users);
        return 2;
    }

    // Cerramos el fichero
    if (close(fd) < 0) {
        // perror("Error al cerrar el archivo\n");
        closedir(dir_users);
        return 2;
    }

    // Cerramos el directorio
    closedir(dir_users);

    // Abrimos el directorio de archivos
    DIR *dir_files;
    if ((dir_files = opendir("files")) == NULL){
        // perror("Error al abrir el directorio\n");
        return 2;
    }

    // Creamos el directorio del usuario en files
    char directorio[512];
    snprintf(directorio, sizeof(directorio), "files/%s", nombre_usuario);
    if (crear_directorio(directorio) == 2){
        // perror("Error al crear el directorio de archivos del usuario\n");
        return 2;
    }

    // Cerramos el directorio de archivos
    closedir(dir_files);

    // Devolvemos 0 si ok
    return 0;
}

int eliminar_usuario(char *nombre_usuario) {
    
    // Abrimos el directorio de usuarios
    struct dirent *entrada;
    DIR *dir;
    if ((dir = opendir("users")) == NULL){
        // perror("Error al abrir el directorio\n");
        return 2;
    }

    // Comprobamos si el usuario ya existe
    if (buscar(nombre_usuario, dir) == 0){
        // perror("Error al borrar el usuario (el usuario existe)\n");
        closedir(dir);
        return 1;
    } 

    // Creamos la ruta del fichero
    char ruta[512];
    snprintf(ruta, sizeof(ruta), "users/%s.txt", nombre_usuario);
    // printf("Ruta: %s\n", ruta);

    // Borramos el fichero de texto con el nombre del usuario
    int fd = remove(ruta);

    // Comprobamos si se ha borrado el fichero
    if (fd < 0) {
        // perror("Error al borrar el archivo\n");
        closedir(dir);
        return 2;
    }

    // Cerramos el directorio
    closedir(dir);

    // Devolvemos 0 si ok
    return 0;
}

int conectar_usuario(char *nombre_usuario, char *IP_usuario, char *puerto_usuario) {
    
    // Abrimos el directorio de usuarios
    struct dirent *entrada;
    DIR *dir;
    if ((dir = opendir("users")) == NULL){
        // perror("Error al abrir el directorio\n");
        return 3;
    }

    // Comprobamos si el usuario no existe
    if (buscar(nombre_usuario, dir) == 0){
        // perror("Error al conectar el usuario (el usuario no existe)\n");
        closedir(dir);
        return 1;
    }

    // Creamos la ruta del fichero
    char ruta[512];
    snprintf(ruta, sizeof(ruta), "users/%s.txt", nombre_usuario);

    // Abrimos el fichero de texto con el nombre del usuario
    int fd = open(ruta, O_RDWR);
    if (fd < 0) {
        // perror("Error al abrir/crear el archivo\n");
        closedir(dir);
        return 3;
    }
    
    // Leemos el contenido del fichero
    char buffer[512];
    int bytes_leidos = read(fd, buffer, sizeof(buffer));
    if (bytes_leidos < 0) {
        // perror("Error al leer el archivo\n");
        close(fd);
        closedir(dir);
        return 3;
    }
    // printf("Contenido del fichero: %s\n", buffer);
    
    // Comprobamos si el usuario ya está conectado (si el fichero no está vacío)
    if (bytes_leidos > 0) {
        // printf("El usuario ya está conectado\n");
        close(fd);
        closedir(dir);
        return 2;
    }
    // Si no está conectado, escribimos la IP y el puerto en el fichero
    else {
        char buffer_conexion[512];
        snprintf(buffer_conexion, sizeof(buffer_conexion), "%s:%s\n", IP_usuario, puerto_usuario);
        int bytes_escritos = write(fd, buffer_conexion, strlen(buffer_conexion));
        if (bytes_escritos < 0) {
            // perror("Error al escribir en el archivo\n");
            close(fd);
            closedir(dir);
            return 3;
        }
    }

    // Cerramos el fichero
    if (close(fd) < 0) {
        // perror("Error al cerrar el archivo\n");
        closedir(dir);
        return 3;
    }

    // Cerramos el directorio
    closedir(dir);

    // Devolvemos 0 si ok
    return 0;
}

int desconectar_usuario(char *nombre_usuario) {
    
    // Abrimos el directorio de usuarios
    struct dirent *entrada;
    DIR *dir;
    if ((dir = opendir("users")) == NULL){
        // perror("Error al abrir el directorio\n");
        return 3;
    }

    // Comprobamos si el usuario ya existe
    if (buscar(nombre_usuario, dir) == 0){
        // perror("Error al conectar el usuario (el usuario no existe)\n");
        closedir(dir);
        return 1;
    }

    // Creamos la ruta del fichero
    char ruta[512];
    snprintf(ruta, sizeof(ruta), "users/%s.txt", nombre_usuario);

    // Abrimos el fichero de texto con el nombre del usuario
    int fd = open(ruta, O_RDWR);
    if (fd < 0) {
        // perror("Error al abrir/crear el archivo\n");
        closedir(dir);
        return 3;
    }
    
    // Leemos el contenido del fichero
    char buffer[512];
    int bytes_leidos = read(fd, buffer, sizeof(buffer));
    if (bytes_leidos < 0) {
        // perror("Error al leer el archivo\n");
        close(fd);
        closedir(dir);
        return 3;
    }
    // printf("Contenido del fichero: %s\n", buffer);
    
    // Comprobamos si el usuario ya está conectado (si el fichero está vacío)
    if (bytes_leidos == 0) {
        // printf("El usuario no está desconectado\n");
        close(fd);
        closedir(dir);
        return 2;
    }
    // Si no está desconectado, borramos el contenido del fichero
    else {
        // Borramos el contenido del fichero
        if (ftruncate(fd, 0) < 0) {
            // perror("Error al borrar el contenido del archivo\n");
            close(fd);
            closedir(dir);
            return 3;
        }
    }

    // Cerramos el fichero
    if (close(fd) < 0) {
        // perror("Error al cerrar el archivo\n");
        closedir(dir);
        return 3;
    }

    // Cerramos el directorio
    closedir(dir);

    // Devolvemos 0 si ok
    return 0;
}

int publicar_archivo(char *nombre_usuario, char *nombre_fichero, char *descripcion) {
    
    // Abrimos el directorio de usuarios
    struct dirent *entrada;
    DIR *dir_users;
    if ((dir_users = opendir("users")) == NULL){
        // perror("Error al abrir el directorio\n");
        return 4;
    }

    // Comprobamos si el usuario existe
    if (buscar(nombre_usuario, dir_users) == 0){
        // perror("Error al publicar el archivo (el usuario no existe)\n");
        closedir(dir_users);
        return 1;
    } 

    // Creamos la ruta del fichero del usuario
    char ruta_usuario[512];
    snprintf(ruta_usuario, sizeof(ruta_usuario), "users/%s.txt", nombre_usuario);

    // Abrimos el fichero de texto con el nombre del usuario
    int fd_user = open(ruta_usuario, O_RDWR);
    if (fd_user < 0) {
        // perror("Error al abrir/crear el archivo\n");
        closedir(dir_users);
        return 4;
    }
    
    // Leemos el contenido del fichero
    char buffer[512];
    int bytes_leidos = read(fd_user, buffer, sizeof(buffer));
    if (bytes_leidos < 0) {
        // perror("Error al leer el archivo\n");
        close(fd_user);
        closedir(dir_users);
        return 4;
    }
    // printf("Contenido del fichero: %s\n", buffer);
    
    // Comprobamos si el usuario no está conectado (si el fichero está vacío)
    if (bytes_leidos == 0) {
        // printf("El usuario no está conectado\n");
        close(fd_user);
        closedir(dir_users);
        return 2;
    }
    
    // Cerramos el directorio de usuarios
    closedir(dir_users);
    
    // Abrimos el directorio de archivos
    DIR *dir_files;
    if ((dir_files = opendir("files")) == NULL){
        // perror("Error al abrir el directorio\n");
        return 4;
    }

    char ruta_directorio[512];
    snprintf(ruta_directorio, sizeof(ruta_directorio), "files/%s", nombre_usuario);

    DIR *dir_userfiles;
    if ((dir_userfiles = opendir(ruta_directorio)) == NULL){
        // perror("Error al abrir el directorio\n");
        closedir(dir_files);
        return 4;
    }

    // Creamos la ruta del fichero a publicar sin files ni txt
    char fichero_txt[512];
    snprintf(fichero_txt, sizeof(fichero_txt), "%s", nombre_fichero);

    // Comprobamos si el fichero ya existe
    if (buscar_archivo(fichero_txt, dir_userfiles) == 1){
        // perror("Error al publicar el archivo (el fichero ya existe)\n");
        closedir(dir_userfiles);
        closedir(dir_files);
        return 3;
    }

    // Creamos la ruta del fichero a publicar
    char ruta_fichero[512];
    snprintf(ruta_fichero, sizeof(ruta_fichero), "files/%s/%s", nombre_usuario, nombre_fichero);
    // printf("Ruta: %s\n", ruta);

    // Creamos el fichero de texto a publicar
    int fd_file = open(ruta_fichero, O_WRONLY | O_CREAT | O_TRUNC, 0664);

    // Comprobamos si se ha creado el fichero
    if (fd_file < 0) {
        // perror("Error al abrir/crear el archivo\n");
        closedir(dir_userfiles);
        closedir(dir_files);
        return 4;
    }

    // Escribimos la descripción en el fichero
    int bytes_escritos = write(fd_file, descripcion, strlen(descripcion));
    if (bytes_escritos < 0) {
        // perror("Error al escribir en el archivo\n");
        close(fd_file);
        closedir(dir_userfiles);
        closedir(dir_files);
        return 4;
    }

    // Cerramos el fichero
    if (close(fd_file) < 0) {
        // perror("Error al cerrar el archivo\n");
        closedir(dir_files);
        return 4;
    }

    // Cerramos el directorio de archivos
    closedir(dir_userfiles);
    
    // Cerramos el directorio
    closedir(dir_files);
    
    // Devolvemos 0 si ok
    return 0;
}

int borrar_archivo(char *nombre_usuario, char *nombre_fichero) {
    
    // Abrimos el directorio de usuarios
    struct dirent *entrada;
    DIR *dir_users;
    if ((dir_users = opendir("users")) == NULL){
        // perror("Error al abrir el directorio\n");
        return 4;
    }

    // Comprobamos si el usuario existe
    if (buscar(nombre_usuario, dir_users) == 0){
        // perror("Error al publicar el archivo (el usuario no existe)\n");
        closedir(dir_users);
        return 1;
    }

    // Creamos la ruta del fichero del usuario
    char ruta_usuario[512];
    snprintf(ruta_usuario, sizeof(ruta_usuario), "users/%s.txt", nombre_usuario);

    // Abrimos el fichero de texto con el nombre del usuario
    int fd_user = open(ruta_usuario, O_RDWR);
    if (fd_user < 0) {
        // perror("Error al abrir/crear el archivo\n");
        closedir(dir_users);
        return 4;
    }
    
    // Leemos el contenido del fichero
    char buffer[512];
    int bytes_leidos = read(fd_user, buffer, sizeof(buffer));
    if (bytes_leidos < 0) {
        // perror("Error al leer el archivo\n");
        close(fd_user);
        closedir(dir_users);
        return 4;
    }
    // printf("Contenido del fichero: %s\n", buffer);
    
    // Comprobamos si el usuario no está conectado (si el fichero está vacío)
    if (bytes_leidos == 0) {
        // printf("El usuario no está conectado\n");
        close(fd_user);
        closedir(dir_users);
        return 2;
    }
    
    // Cerramos el directorio de usuarios
    closedir(dir_users);
    
    // Abrimos el directorio de archivos
    DIR *dir_files;
    if ((dir_files = opendir("files")) == NULL){
        // perror("Error al abrir el directorio\n");
        return 4;
    }

    char ruta_directorio[512];
    snprintf(ruta_directorio, sizeof(ruta_directorio), "files/%s", nombre_usuario);

    DIR *dir_userfiles;
    if ((dir_userfiles = opendir(ruta_directorio)) == NULL){
        // perror("Error al abrir el directorio\n");
        closedir(dir_files);
        return 4;
    }

    // Creamos la ruta del fichero a publicar sin files ni txt
    char fichero_txt[512];
    snprintf(fichero_txt, sizeof(fichero_txt), "%s", nombre_fichero);

    // Comprobamos si el fichero ya existe
    char directorio_usuario[512];
    snprintf(directorio_usuario, sizeof(directorio_usuario), "files/%s", nombre_usuario);
    if (buscar_archivo(fichero_txt, dir_userfiles) == 0){
        // perror("Error al publicar el archivo (el fichero no existe)\n");
        closedir(dir_userfiles);
        closedir(dir_files);
        return 3;
    }

    // Creamos la ruta del fichero a publicar
    char ruta_fichero[512];
    snprintf(ruta_fichero, sizeof(ruta_fichero), "files/%s/%s", nombre_usuario, nombre_fichero);
    // printf("Ruta: %s\n", ruta);

    // Borramos el fichero de texto con el nombre del usuario
    int fd_file = remove(ruta_fichero);
    // Comprobamos si se ha creado el fichero
    if (fd_file < 0) {
        // perror("Error al borrar el archivo\n");
        closedir(dir_userfiles);
        closedir(dir_files);
        return 4;
    }

    // Cerramos el directorio de archivos
    closedir(dir_userfiles);

    // Cerramos el directorio
    closedir(dir_files);
    
    // Devolvemos 0 si ok
    return 0;
}

int listar_usuarios(char *nombre_usuario, int *numero_usuarios) {
    
    // Abrimos el directorio de usuarios
    struct dirent *entrada;
    DIR *dir_users;
    if ((dir_users = opendir("users")) == NULL){
        // perror("Error al abrir el directorio\n");
        return 3;
    }

    // Comprobamos si el usuario existe
    if (buscar(nombre_usuario, dir_users) == 0){
        // perror("Error al publicar el archivo (el usuario no existe)\n");
        closedir(dir_users);
        return 1;
    } 

    // Creamos la ruta del fichero del usuario
    char ruta_usuario[512];
    snprintf(ruta_usuario, sizeof(ruta_usuario), "users/%s.txt", nombre_usuario);

    // Abrimos el fichero de texto con el nombre del usuario
    int fd_user = open(ruta_usuario, O_RDWR);
    if (fd_user < 0) {
        // perror("Error al abrir/crear el archivo\n");
        closedir(dir_users);
        return 3;
    }
    
    // Leemos el contenido del fichero
    char buffer[512];
    int bytes_leidos = read(fd_user, buffer, sizeof(buffer));
    if (bytes_leidos < 0) {
        // perror("Error al leer el archivo\n");
        close(fd_user);
        closedir(dir_users);
        return 3;
    }
    // printf("Contenido del fichero: %s\n", buffer);
    
    // Comprobamos si el usuario no está conectado (si el fichero está vacío)
    if (bytes_leidos == 0) {
        // printf("El usuario no está conectado\n");
        close(fd_user);
        closedir(dir_users);
        return 2;
    }
    
    // Reiniciamos el directorio de usuarios
    rewinddir(dir_users);

    if (buscar_usuarios_conectados(dir_users, numero_usuarios) != 0){
        // perror("Error al listar los usuarios conectados\n");
        closedir(dir_users);
        return 3;
    }

    // Cerramos el directorio de usuarios
    closedir(dir_users);
    
    // Devolvemos 0 si ok
    return 0;
}

int listar_archivos(char *nombre_usuario, char* otro_usuario, int *numero_archivos) {
    
    // Abrimos el directorio de usuarios
    struct dirent *entrada;
    DIR *dir_users;
    if ((dir_users = opendir("users")) == NULL){
        // perror("Error al abrir el directorio\n");
        return 4;
    }

    // Comprobamos si el usuario existe
    if (buscar(nombre_usuario, dir_users) == 0){
        // perror("Error al publicar el archivo (el usuario no existe)\n");
        closedir(dir_users);
        return 1;
    } 

    // Creamos la ruta del fichero del usuario
    char ruta_usuario[512];
    snprintf(ruta_usuario, sizeof(ruta_usuario), "users/%s.txt", nombre_usuario);

    // Abrimos el fichero de texto con el nombre del usuario
    int fd_user = open(ruta_usuario, O_RDWR);
    if (fd_user < 0) {
        // perror("Error al abrir/crear el archivo\n");
        closedir(dir_users);
        return 4;
    }
    
    // Leemos el contenido del fichero
    char buffer[512];
    int bytes_leidos = read(fd_user, buffer, sizeof(buffer));
    if (bytes_leidos < 0) {
        // perror("Error al leer el archivo\n");
        close(fd_user);
        closedir(dir_users);
        return 4;
    }
    // printf("Contenido del fichero: %s\n", buffer);
    
    // Comprobamos si el usuario no está conectado (si el fichero está vacío)
    if (bytes_leidos == 0) {
        // printf("El usuario no está conectado\n");
        close(fd_user);
        closedir(dir_users);
        return 2;
    }
    
    // Reiniciamos el directorio de usuarios
    rewinddir(dir_users);

    // Comprobamos si el otro usuario existe
    if (buscar(otro_usuario, dir_users) == 0){
        // perror("Error al publicar el archivo (el usuario no existe)\n");
        closedir(dir_users);
        return 3;
    } 

    // Cerramos el directorio de usuarios
    closedir(dir_users);
    
    // Abrimos el directorio de archivos
    DIR *dir_files;
    if ((dir_files = opendir("files")) == NULL){
        // perror("Error al abrir el directorio\n");
        return 4;
    }

    // Creamos la ruta al directorio de ficheros del otro usuario
    char ruta_directorio[512];
    snprintf(ruta_directorio, sizeof(ruta_directorio), "files/%s", otro_usuario);

    // Abrimos el directorio de ficheros del otro usuario
    DIR *dir_userfiles;
    if ((dir_userfiles = opendir(ruta_directorio)) == NULL){
        // perror("Error al abrir el directorio\n");
        closedir(dir_files);
        return 4;
    }
    
    if (buscar_ficheros_publicados(dir_userfiles, numero_archivos, otro_usuario) != 0){
        // perror("Error al listar los usuarios conectados\n");
        closedir(dir_userfiles);
        closedir(dir_files);
        return 4;
    }

    // Cerramos el directorio de usuarios
    closedir(dir_users);
    
    // Devolvemos 0 si ok
    return 0;
}