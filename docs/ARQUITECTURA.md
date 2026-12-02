# Arquitectura acordada

## Responsabilidades

Heltec: repetición LoRa, captura observer, MQTT del mapa y protocolo Companion USB.
Linux: bridge de canales al hub, selección de canales, filtros de procedencia y política de inyección.
El observer del mapa y el hub de canales son servicios distintos; publicar al primero no confirma entrega al segundo.

USB tendrá un único propietario: bridge-msc durante operación, consola durante mantenimiento.
La administración deberá pausar y restaurar el bridge sin que un cron reabra el puerto.
No habrá reinicios programados cada diez minutos.

## Protección RF

- Repetición nativa conserva identidad y mecanismos de deduplicación MeshCore.
- Una inyección del hub genera una publicación nueva: debe contabilizarse separadamente.
- El bridge debe recordar mensajes publicados e inyectados y evitar su reexportación.
- La deduplicación por ID MQTT no basta si otro gateway cambia ID o envoltura.
- La correlación por canal, autor y texto requiere ventana acotada y pruebas contra falsos positivos.
- No eliminar prefijos arbitrarios del texto de usuarios para inferir procedencia.
- Límites de mensajes, bytes y tiempo de aire estimado; medición real cuando esté disponible.
- Colas con capacidad, caducidad y contadores explícitos; sin ráfagas de recuperación.
- Tráfico del broker del mapa nunca se convierte automáticamente en transmisiones LoRa.
- Observer no debe bloquear el bucle de radio ante desconexión o cola llena.

## Varios gateways

Dos gateways independientes en una misma cobertura pueden inyectar simultáneamente un mensaje del hub.
Una caché local no garantiza evitar esa carrera. Hace falta un único gateway de bajada asignado,
o un mecanismo de coordinación compatible entre gateways.
Hasta verificar esa coordinación, la política inicial será conservadora: bajada hub a RF desactivada por defecto.
La subida RF al hub y la repetición nativa se validarán por separado.

## Recursos y seguridad

Sin servidor web de administración ni mux. Wi-Fi queda para el observer.
Sin asignaciones o colas ilimitadas; reconexión con espera progresiva.
TLS y autenticación del broker se conservarán; no deshabilitar validación para resolver problemas.
Credenciales fuera del repositorio y de los registros.
Room Server queda aplazado.

## Dependencias

Antes de integrar: fijar commit de MeshCore/MeshChile y bridge-msc, verificar licencias,
documentar cambios y compatibilidad de protocolo. No copiar binarios ni parches de las entregas anteriores.
