🛰️ CanSat Telemetry & Control Module (ESP32 / ESP-IDF)

Prototipo funcional de un Módulo de Telemetría y Adquisición de Datos estilo CanSat diseñado para cargas útiles en globos estratosféricos y experimentos de instrumentación espacial.

Este proyecto implementa una arquitectura de firmware multinúcleo en C nativo (ESP-IDF v6.0.1) sobre FreeRTOS, separando el procesamiento de radiofrecuencia (Bluetooth Classic SPP) en el Núcleo 0 (PRO_CPU) de la lógica de sensores y actuación en el Núcleo 1 (APP_CPU).

🎯 Características Principales

Arquitectura Multinúcleo Eficiente:

Core 0 (PRO_CPU): Asignado a la pila de radiofrecuencia Bluedroid y a la tarea de gestión del controlador Bluetooth Classic (SPP).

Core 1 (APP_CPU): Reservado para el bucle principal de adquisición de datos, lectura analógica (ADC) y la Máquina de Estados Finitos (FSM).

Comunicación Serie Inalámbrica por Aire (SPP): Permite recibir comandos y transmitir telemetría en tiempo real hacia una aplicación terminal móvil (Serial Bluetooth Terminal).

Intercomunicación Inter-Core con Latencia Cero: Uso de Colas de FreeRTOS (QueueHandle_t) con política de sobrescritura (xQueueOverwrite) para garantizar que la tarea consumidora en el Core 1 siempre reciba la instrucción más reciente sin sufrir bloqueos ni acumulación de retardo (lag).

Robustez y Diagnóstico de Errores: Manejo de excepciones e inicialización mediante macros ESP_ERROR_CHECK(), asegurando un reinicio controlado y trazabilidad mediante los logs de consola en caso de fallos de inicialización de hardware.

🏗️ Arquitectura del Sistema

[ Teléfono Móvil (App BT Terminal) ]
                 │
                 │ (Bluetooth Classic - SPP)
                 ▼
    [ Antena RF / Módem ESP32 ]
                 │
                 ▼
  ╔═══════════════════════════════════════════════════════════╗
  ║                      NÚCLEO 0 (PRO_CPU)                   ║
  ║  - Pila Bluedroid & Driver SPP                            ║
  ║  - Callback de Eventos: esp_spp_cb()                      ║
  ║  - Tarea Inalámbrica: bt_telemetry_task (Prioridad 5)     ║
  ║  - Sanitización de Cadenas (\r, \n) y Parseo (atoi)       ║
  ╚═══════════════════════════════════════════════════════════╝
                 │
                 │  xQueueOverwrite(xServoQueue, &comando)
                 ▼
  ╔═══════════════════════════════════════════════════════════╗
  ║             COLA DE FREERTOS: xServoQueue                 ║
  ╚═══════════════════════════════════════════════════════════╝
                 │
                 │  xQueueReceive(xServoQueue, &comando, timeout)
                 ▼
  ╔═══════════════════════════════════════════════════════════╗
  ║                      NÚCLEO 1 (APP_CPU)                   ║
  ║  - Tarea Principal: app_main()                            ║
  ║  - Máquina de Estados Finitos (FSM) del CanSat            ║
  ║  - Lectura Analógica (ADC) / Sensores / Actuadores        ║
  ╚═══════════════════════════════════════════════════════════╝


📁 Estructura del Repositorio

El proyecto sigue la estructura estándar modular recomendada para ESP-IDF en PlatformIO:

CanSat_Telemetry/
├── .gitignore               # Filtro de archivos compilados e índices locales
├── CMakeLists.txt           # Script de construcción CMake principal (Raíz)
├── README.md                # Documentación del proyecto
├── platformio.ini           # Configuración de entornos de PlatformIO
├── sdkconfig.defaults       # Configuraciones persistentes del SDK de Espressif
└── src/                     # Código fuente de la aplicación
    ├── CMakeLists.txt       # Registro del componente de código
    ├── main.c               # Punto de entrada principal (app_main)
    ├── bt_manager.c         # Implementación del módulo de Bluetooth Classic SPP
    └── bt_manager.h         # Cabecera pública del módulo de Bluetooth


⚙️ Configuración Obligatoria Inicial (menuconfig)

⚠️ ¡ATENCIÓN TRAS CLONAR / HACER PULL! > El archivo local de compilación sdkconfig está excluido del repositorio en .gitignore. Por esta razón, después de clonar o descargar este proyecto por primera vez, debes habilitar explícitamente el hardware y la pila Bluetooth mediante menuconfig antes de compilar.

Pasos de Configuración:

Abre la terminal en VS Code / PlatformIO CLI y ejecuta:

pio run -t menuconfig


Navega con las flechas y la tecla Espacio para habilitar las siguientes opciones:

Component config $\rightarrow$ Bluetooth:

[*] Bluetooth (Marcar con asterisco)

Bluetooth host $\rightarrow$ Seleccionar Bluedroid - Dual-mode

Bluedroid Options:

[*] Classic Bluetooth (Marcar)

[*] SPP (Serial Port Profile) (Marcar)

Bluetooth controller mode:

Seleccionar Dual Mode (o BR/EDR Only)

Guarda los cambios presionando la tecla S, confirma con Enter y sal con Esc.

🚀 Compilación y Carga del Firmware

Requisitos Previos

VS Code con la extensión PlatformIO IDE.

Drivers del puente USB-UART CP210x o CH340 instalados.

Tarjeta de desarrollo ESP32 DevKit V1.

Pasos para Ejecutar:

Clonar el repositorio:

git clone [https://github.com/TU_USUARIO/CanSat_Telemetry.git](https://github.com/TU_USUARIO/CanSat_Telemetry.git)
cd CanSat_Telemetry


Configurar menuconfig:
Sigue la guía de la sección anterior (pio run -t menuconfig).

Compilar el proyecto:
Presiona el botón de Build (✓) en la barra inferior de PlatformIO o ejecuta en la terminal:

pio run


Subir firmware a la ESP32:
Conecta la tarjeta por USB y presiona el botón Upload (→) o ejecuta:

pio run -t upload


Abrir Monitor Serie:
Abre el monitor serie a 115200 baudios (pio device monitor) para visualizar los logs de arranque y eventos de conexión.

📱 Prueba de Telemetría desde un Dispositivo Móvil

Descarga e instala la app Serial Bluetooth Terminal (disponible en Google Play Store / App Store).

Enciende el Bluetooth de tu teléfono y busca el dispositivo nombrado CanSat_BT_Carlos.

Vincula el dispositivo e inicia la conexión desde la aplicación.

Envía un número o comando desde la terminal móvil (ej. 180 o 90).

En la consola serie de la computadora observarás la recepción asíncrona del mensaje y su traspaso seguro hacia la cola del Core 1:

I (120412) BT_MANAGER: ¡Celular Conectado exitosamente!
I (127462) BT_MANAGER: Datos recibidos por BT (6 bytes)
I (127462) BT_MANAGER: Texto recibido: 180
I (127462) BT_MANAGER: Valor numerico extraido: 180
I (127463) MAIN: Comando procesado en Core 1: 180


🛣️ Próximas Etapas del Desarrollo

[x] Implementación de módulo Bluetooth Classic SPP en Núcleo 0.

[x] Intercomunicación multinúcleo con Colas de FreeRTOS (QueueHandle_t).

[ ] Configuración del periférico ADC1 (pines GPIO 34/35) para lectura de Joystick/Sensores analógicos con la API adc_oneshot.

[ ] Control de servomotor mediante modulación por ancho de pulso (PWM / LEDC).

[ ] Integración de sensores I2C (BMP280 para altitud barométrica y MPU6050 para IMU/orientación).

[ ] Registro de telemetría local en tarjeta MicroSD (SPI) en formato CSV.

👤 Autor

Carlos Estudiante de Ingeniería - Universidad Nacional Autónoma de México (UNAM) Proyecto enfocado en el desarrollo de portafolio técnico para la integración de instrumentación espacial.