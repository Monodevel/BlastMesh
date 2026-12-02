# BlastMesh

Integración nueva para una BASE MeshCore sobre Heltec WiFi LoRa 32 V3 (ESP32-S3 y SX1262).

## Estado real

Integración de desarrollo `BlastMesh-0.1.0-dev` para Heltec V3.
**Fuentes compilables y pruebas de host; aún sin validación física ni release estable.**
La compatibilidad de extremo a extremo con bridge-msc y el mapa requiere banco físico.
Los firmwares rb, hu y bmn anteriores no son versiones de este proyecto.

## Objetivo

- Repetidor LoRa autónomo, independiente del servidor y de Internet.
- Observer nativo por Wi-Fi hacia `mqtt-msc.meshchile.cl`, compatible con el mapa nacional.
- Companion por USB directo para `bridge-msc` en Linux.
- Configuración por consola; sin interfaz web, mux ni observer externo.
- Control de duplicados, reinyecciones, colas y tiempo de aire.
- Room Server fuera del alcance inicial.

## Configuración de radio de referencia

| Parámetro | Valor |
|---|---|
| Frecuencia | 927.875 MHz |
| BW | 62.5 kHz |
| SF | 8 |
| CR | 5 |

La potencia, identidad, ubicación y credenciales serán configurables y persistentes.
No se incluyen contraseñas ni identidades privadas.

## Documentación

- [Compilar y configurar Heltec V3](docs/HELTEC_V3.md)
- [Procedencia y licencias](UPSTREAM.md)
- [Arquitectura](docs/ARQUITECTURA.md)
- [Validación y criterios de aceptación](docs/VALIDACION.md)
- [Plan de desarrollo](docs/PLAN.md)

## Descargar

```bash
git clone https://github.com/Monodevel/BlastMesh.git
cd BlastMesh
```

No ejecutar los flasheadores de entregas anteriores sobre este árbol.
La bajada USB/hub a RF está bloqueada por defecto. `base.tx on` sólo la habilita hasta reiniciar.
El control global de bucles entre gateways aún requiere coordinación y trabajo en bridge-msc.
La integración reutilizará componentes upstream con procedencia y licencias documentadas;
“desde cero” se refiere a la integración, no a reescribir la pila de radio o criptografía.
