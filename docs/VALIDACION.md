# Criterios de aceptación

Ninguna imagen se etiquetará estable sólo porque compila o recibe PUBACK.

| Prueba | Resultado exigido |
|---|---|
| Arranque sin Linux | Repetición LoRa operativa |
| Wi-Fi o broker caído | Radio operativa, memoria acotada, reconexión progresiva |
| Companion USB | Identificación, canales, envío y lectura con bridge-msc |
| Consola | Acceso exclusivo, diagnóstico claro y restauración del servicio |
| RF a hub | Mensaje único confirmado por consumidor independiente |
| Hub a RF | Un envío controlado, recibido por otro nodo físico |
| Eco RF de una inyección | No se vuelve a publicar al hub |
| Dos gateways | Política documentada; sin prometer exclusión con caché local |
| Mensajes iguales legítimos | No descartarlos indefinidamente |
| Reconexión con pendientes | Caducidad y límites; sin descarga masiva |
| Carga sostenida | Colas, heap y tiempo de aire registrados |
| Mapa | Identidad y posición visibles en mapa; PUBACK solo no basta |
| Persistencia | Reinicio conserva configuración e identidad |
| Código publicado | Sin secretos, cachés de compilación ni binarios antiguos |

Mantener pruebas unitarias para políticas de tráfico y pruebas de integración del protocolo.
Las pruebas de banco necesitan al menos otro nodo LoRa y observación independiente del broker.
Separar resultados simulados, compilación y comprobación física en cada release.
