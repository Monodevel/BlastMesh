# Plan de desarrollo

1. **Especificación inicial**: alcance y riesgos registrados en este repositorio.
2. **Selección upstream (firmware fijado en UPSTREAM.md)**: commits y licencias verificados para repetidor, observer y Companion.
3. **Integración Heltec (desarrollo implementado; banco pendiente)**: perfil de compilación, consola, persistencia y diagnóstico.
4. **Bridge**: política conservadora, prevención de ecos, límites y métricas; decidir fork o contribución upstream.
5. **Validación**: pruebas automatizadas, compilación reproducible y banco físico.
6. **Entrega**: fuentes, imágenes, hashes, instrucciones de instalación y límites conocidos.

Pendiente identificar al operador de cl-bridge y si comparte cobertura con la BASE.
No asumir que una publicación duplicada en el mapa demuestra un bucle infinito.
No activar bajada nacional masiva para probar conectividad.
