
from http.server import BaseHTTPRequestHandler, HTTPServer
from datetime import datetime

# Servidor HTTP que responde con la fecha y hora actual
class RequestHandler(BaseHTTPRequestHandler):
    
    # Solicitud GET
    def do_GET(self):
        # Establecemos el encabezado para indicar que la respuesta es de tipo texto
        self.send_response(200)
        self.send_header('Content-type', 'text/plain')
        self.end_headers()
        
        # Obtenemos la fecha y hora actual
        # print("Request received")
        fecha_hora = datetime.now().strftime('%d/%m/%Y %H:%M:%S')
        #print("Current date and time:", fecha_hora)
        
        # Enviamos la fecha y hora como respuesta
        self.wfile.write(fecha_hora.encode('utf-8'))

# Configuración del servidor
def run(server_class=HTTPServer, handler_class=RequestHandler, port=50000):
    server_address = ('', port)
    httpd = server_class(server_address, handler_class)
    print(f"Servicio HTTP escuchando en http://localhost:{port}")
    httpd.serve_forever()

# Ejecutamos el servicio web
if __name__ == '__main__':
    run()