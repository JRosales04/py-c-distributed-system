/* 
rpc.x

rpcgen -N -M -a rpc.x

- N para procedimientos con múltiples argumentos.
- M para codigo que pueda ser usado por varios hilos.
- a para que genere todos los ficheros, incluido un Makefile de plantilla para la compilación.
*/

program SERVER_RPC_PROG {
    version SERVER_RPC_VERS {
        int register_operation(string nombre_usuario<256>, string operacion<32>, string archivo<256>, string fecha_hora<256>) = 1;
    } = 1;
} = 100495802;