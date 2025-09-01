
# Proyecto SSDD Makefile - Partes 1, 2 y 3

# Parámetros
CLIENT = server
SERVER = server_rpc

SOURCES.x = logrpc.x
PY_SERVER = client.py
WEB_PY = web-service.py

TARGETS = logrpc.h logrpc_xdr.c logrpc_clnt.c logrpc_svc.c
TARGETS_CLNT.c = logrpc_clnt.c server.c logrpc_xdr.c op-server.c
TARGETS_SVC.c = logrpc_svc.c server_rpc.c logrpc_xdr.c

OBJECTS_CLNT = $(TARGETS_CLNT.c:%.c=%.o)
OBJECTS_SVC = $(TARGETS_SVC.c:%.c=%.o)

CPPFLAGS += -D_REENTRANT
CFLAGS += -g -I/usr/include/tirpc
LDLIBS += -lnsl -lpthread -ldl -ltirpc
RPCGENFLAGS = -N -M

# Reglas principales
all: $(CLIENT) $(SERVER)

$(TARGETS): $(SOURCES.x)
	rpcgen $(RPCGENFLAGS) $(SOURCES.x)

$(OBJECTS_CLNT): $(TARGETS_CLNT.c)
$(OBJECTS_SVC):  $(TARGETS_SVC.c)

$(CLIENT): $(OBJECTS_CLNT)
	$(LINK.c) -o $@ $^ $(LDLIBS)

$(SERVER): $(OBJECTS_SVC)
	$(LINK.c) -o $@ $^ $(LDLIBS)

# Limpieza
clean:
	$(RM) core *.o $(CLIENT) $(SERVER) $(TARGETS)
	@if [ -d "files" ]; then rm -rf files; fi
	@if [ -d "users" ]; then rm -rf users; fi

# Ejecuciones
run-server:
	export LOG_RPC_IP=$(LOG_RPC_IP) && ./$(CLIENT) -p $(PORT)

run-rpcserver:
	./$(SERVER)

run-client:
	python3 $(PY_SERVER) -s $(IP) -p $(PORT)

run-web:
	python3 $(WEB_PY)
