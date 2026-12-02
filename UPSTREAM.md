# Procedencia

Base: agessaman/MeshCore, commit `860011d2dc4d01ecc3719f795821e4a755970a53`.
https://github.com/agessaman/MeshCore/commit/860011d2dc4d01ecc3719f795821e4a755970a53

El archivo upstream se verifica por SHA256 antes de preparar fuentes. Ver tools/prepare.py.
MeshCore usa licencia MIT, copyright 2025 Scott Powell / rippleradios.com.
Se conserva LICENSE y el archivo license.txt original en el árbol materializado.
Las dependencias conservan sus licencias propias (Crypto, RadioLib, PsychicMqttClient, etc.).
La integración nueva está en firmware/overlay; no contiene binarios ni claves de las entregas rb/hu/bmn.
Los archivos completos MyMesh.h, MyMesh.cpp y main.cpp derivan de esa revisión MIT.
El resto del upstream no se duplica en Git: prepare.py lo materializa automáticamente en .build.

El perfil hereda la definición upstream de Heltec V3, desactiva web, OTA web, importación/exportación
privada y sensores opcionales; añade la integración USB y radio 927.875/62.5/SF8/CR5.
La sustitución de diagnósticos Serial por blastLog sólo afecta código de aplicación:
no modifica el framework, la UART de transporte ni la validación TLS.

Esto no es un Companion general para aplicaciones móviles: implementa el subconjunto
APP_START, DEVICE_QUERY, tiempo, lectura/escritura de canales, envío/lectura de mensajes y CLI
necesario para integrar y comprobar bridge-msc. Contactos, DM y BLE quedan fuera del alcance.
