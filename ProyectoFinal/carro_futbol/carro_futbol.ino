// ============================================================
//  CARRITO FUTBOL - ESP32 + TB6612FNG
//  Dos modos, elegidos con una constante (como en el Proyecto Final):
//    MODO_AUTONOMO 1 -> obedece a la laptop por Bluetooth Classic
//                       (comandos M,izq,der / S / K) con failsafe
//    MODO_AUTONOMO 0 -> control Xbox por BLE (Proyecto 1)
//  Cambiar la constante y volver a subir el sketch.
//  Pines, escribirMotores(), rampa(), PWM_MINIMO, inversiones de motor
//  y el servo de tiro se comparten entre los dos modos.
//
//  Monitor Serie (115200) en modo autonomo:
//    [BT] M,115,-115 -> GIRA EN SU SITIO A LA DERECHA   (cada vez que cambia)
//    >>> FAILSAFE / >>> Laptop CONECTADA                (eventos)
//    Bloque de estado cada 0.5 s con ruedas y pines del TB6612
//    Tambien acepta comandos escritos en el Monitor Serie (para probar).
// ============================================================
#include <Arduino.h>
#include <ESP32Servo.h>

#define MODO_AUTONOMO 1   // 1 = obedece a la laptop | 0 = control Xbox (Proyecto 1)

#if MODO_AUTONOMO
  #include "BluetoothSerial.h"
  #if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
    #error "Bluetooth Classic no esta habilitado: usa una placa ESP32 (no S3/C3)"
  #endif
  BluetoothSerial SerialBT;
#else
  #include <BLEGamepadClient.h>
  XboxController controller;
#endif

Servo brazoServo;

// Pines TB6612FNG
const int pinPWMA = 14;
const int pinAIN1 = 27;
const int pinAIN2 = 26;
const int pinBIN1 = 25;
const int pinBIN2 = 33;
const int pinPWMB = 32;
const int pinSTBY = 4;

// Servo SG90 (mecanismo de tiro)
const int pinSERVO = 13;
const int POS_REPOSO = 0;
const int POS_GOLPE  = 90;

// LED integrado
//  Xbox:      parpadea buscando control, fijo si esta conectado
//  Autonomo:  parpadea sin comandos de la laptop, fijo si llegan comandos
const int pinLED = 2;

// ================== AJUSTES COMUNES ==================
// prueba_ruedas.py mostro: al pedir la rueda IZQUIERDA se movia la DERECHA
// (y al reves), y las dos hacia atras. Por eso:
const bool INTERCAMBIAR_MOTORES = true;  // true = rueda izq en la salida B, der en la A
const bool INVERTIR_MOTOR_A = true;   // rueda IZQUIERDA (si gira al reves, cambia)
const bool INVERTIR_MOTOR_B = true;   // rueda DERECHA   (si gira al reves, cambia)

const int PWM_MINIMO = 110;            // por debajo de esto los motores no arrancan

// Balance de ruedas: baja el factor de la rueda MAS RAPIDA (1.00 = sin cambio).
// prueba_motores.py: con M,150,150 el carro se iba a la DERECHA -> la izquierda
// va mas rapido. Si aun se va a la derecha, baja A (0.85, 0.80...);
// si ahora se va a la izquierda, subelo.
const float FACTOR_MOTOR_A = 0.90;    // izquierda
const float FACTOR_MOTOR_B = 1.00;    // derecha
const unsigned long PERIODO_CONTROL = 10;

// Tiro
const unsigned long TIEMPO_GOLPE   = 120;
const unsigned long TIEMPO_RECARGA = 300;

const bool DEBUG = true;

// ================== AJUSTES MODO XBOX ==================
const bool INVERTIR_Y = false;        // si empujas arriba y va hacia atras, pon true
const bool INVERTIR_X = false;        // si gira al lado contrario, pon true
const float ZONA_MUERTA = 0.12;
const int   NIVELES[3]  = {150, 210, 255};  // R2: 3 niveles (baja, media, alta)
int nivel = 1;                              // arranca en media
const int PASO_ACEL = 25;                   // aceleracion limitada por tick

// R4: se detiene siempre que el control se desconecta.
// Opcional: detener si la palanca no cambia en este tiempo
const bool USAR_WATCHDOG = false;
const unsigned long TIEMPO_FAILSAFE = 1000;

// ================== AJUSTES MODO AUTONOMO ==================
const char* NOMBRE_BT = "CarroFutbol_ID3";      // nombre con el que se empareja en Windows
const unsigned long TIMEOUT_PC = 500;       // ms sin comandos -> alto total (failsafe)
const int PASO_ACEL_PC = 15;                // rampa por tick con comandos de la laptop
// =======================================================

const int PWM_FREQ = 20000;
const int PWM_RES  = 8;

// Estado de motores (con signo: positivo adelante, negativo atras)
int actualA = 0;
int actualB = 0;

// Lo que realmente se escribio al TB6612 (ya con INVERTIR_MOTOR_*), para el diagnostico
int salidaA = 0;
int salidaB = 0;

// Estado del tiro
enum EstadoTiro { TIRO_LIBRE, TIRO_EXTENDIDO, TIRO_RECARGA };
EstadoTiro estadoTiro = TIRO_LIBRE;
unsigned long inicioTiro = 0;

unsigned long ultimoControl = 0;
unsigned long ultimoDebug = 0;

// ---------- Motores (compartido) ----------
void direccionMotor(int in1, int in2, int valor) {
  if (valor > 0) {
    digitalWrite(in1, HIGH); digitalWrite(in2, LOW);
  } else if (valor < 0) {
    digitalWrite(in1, LOW);  digitalWrite(in2, HIGH);
  } else {
    digitalWrite(in1, HIGH); digitalWrite(in2, HIGH);  // freno corto
  }
}

// Aplica el balance sin bajar de PWM_MINIMO (para que la rueda siempre arranque)
int ajustarRueda(int v, float factor) {
  if (v == 0) return 0;
  int m = (int)(abs(v) * factor);
  if (m < PWM_MINIMO) m = PWM_MINIMO;
  return v > 0 ? m : -m;
}

// a = rueda IZQUIERDA, b = rueda DERECHA (siempre, sin importar el cableado)
void escribirMotores(int a, int b) {
  a = ajustarRueda(a, FACTOR_MOTOR_A);   // balance por rueda
  b = ajustarRueda(b, FACTOR_MOTOR_B);
  if (INVERTIR_MOTOR_A) a = -a;          // sentido por rueda
  if (INVERTIR_MOTOR_B) b = -b;
  if (INTERCAMBIAR_MOTORES) {            // cableado: izq va a la salida B, der a la A
    int t = a; a = b; b = t;
  }
  // desde aqui: a = salida A del TB6612, b = salida B
  salidaA = a;
  salidaB = b;
  direccionMotor(pinAIN1, pinAIN2, a);
  direccionMotor(pinBIN1, pinBIN2, b);
  ledcWrite(pinPWMA, abs(a));
  ledcWrite(pinPWMB, abs(b));
}

void detenerTodo() {
  actualA = 0;
  actualB = 0;
  escribirMotores(0, 0);
}

// Aceleracion limitada; frenar o bajar velocidad es inmediato
int rampa(int actual, int objetivo, int paso) {
  if ((actual > 0 && objetivo < 0) || (actual < 0 && objetivo > 0)) actual = 0;
  if (abs(objetivo) <= abs(actual)) return objetivo;
  if (objetivo > 0) return min(actual + paso, objetivo);
  return max(actual - paso, objetivo);
}

// ---------- Tiro (servo, compartido) ----------
void iniciarTiro() {
  if (estadoTiro != TIRO_LIBRE) return;
  if (!brazoServo.attached()) brazoServo.attach(pinSERVO, 500, 2400);
  brazoServo.write(POS_GOLPE);
  inicioTiro = millis();
  estadoTiro = TIRO_EXTENDIDO;
}

void actualizarTiro(unsigned long ahora) {
  switch (estadoTiro) {
    case TIRO_EXTENDIDO:
      if (ahora - inicioTiro >= TIEMPO_GOLPE) {
        brazoServo.write(POS_REPOSO);
        estadoTiro = TIRO_RECARGA;
      }
      break;
    case TIRO_RECARGA:
      if (ahora - inicioTiro >= TIEMPO_GOLPE + TIEMPO_RECARGA) {
        brazoServo.detach();
        estadoTiro = TIRO_LIBRE;
      }
      break;
    default:
      break;
  }
}

// ============================================================
//  MODO AUTONOMO: la laptop manda, el carro obedece
// ============================================================
#if MODO_AUTONOMO

int objPCA = 0, objPCB = 0;            // objetivo de cada rueda (ya escalado a PWM)
unsigned long ultimoComandoPC = 0;
bool recibioComando = false;           // aun no llega ningun comando valido
char ultimoTexto[32] = "(ninguno)";    // ultimo comando M recibido, tal cual

// Diagnostico: solo se imprime cuando algo CAMBIA (no 30 veces por segundo)
const char* ultimaDescripcion = "";
bool clienteBT = false;
bool enFailsafe = true;

// Dos fuentes de comandos: 0 = Bluetooth (laptop), 1 = USB (Monitor Serie)
const char* NOMBRE_FUENTE[2] = {"BT", "USB"};
char bufFuente[2][32];
int  nBufFuente[2] = {0, 0};
bool desbordeFuente[2] = {false, false};

// Convierte -255..255 de la laptop en PWM util: el 0 sigue siendo 0 y
// cualquier otro valor se estira entre PWM_MINIMO y 255.
int escalarPC(int v) {
  v = constrain(v, -255, 255);
  if (abs(v) < 3) return 0;            // ruido: no mover
  int pwm = PWM_MINIMO + (int)((abs(v) / 255.0f) * (255 - PWM_MINIMO));
  return v > 0 ? pwm : -pwm;
}

// ---------- Traducir numeros a palabras ----------
const char* sentido(int v) {
  if (v > 0) return "adelante";
  if (v < 0) return "atras";
  return "detenida";
}

// Que movimiento piden las dos ruedas (izquierda = A, derecha = B),
// visto desde el carro mirando hacia su frente.
const char* describirMovimiento(int izq, int der) {
  if (izq == 0 && der == 0) return "DETENIDO";
  if (izq > 0 && der < 0)   return "GIRA EN SU SITIO A LA DERECHA";
  if (izq < 0 && der > 0)   return "GIRA EN SU SITIO A LA IZQUIERDA";
  if (der == 0)             return izq > 0 ? "PIVOTEA A LA DERECHA (solo rueda izq)"
                                           : "PIVOTEA A LA IZQUIERDA hacia atras (solo rueda izq)";
  if (izq == 0)             return der > 0 ? "PIVOTEA A LA IZQUIERDA (solo rueda der)"
                                           : "PIVOTEA A LA DERECHA hacia atras (solo rueda der)";
  // Las dos ruedas en el mismo sentido
  int mayor = max(abs(izq), abs(der));
  bool casiIguales = abs(abs(izq) - abs(der)) <= mayor * 15 / 100;
  if (izq > 0) {
    if (casiIguales) return "AVANZA RECTO";
    return abs(izq) > abs(der) ? "AVANZA CURVANDO A LA DERECHA"
                               : "AVANZA CURVANDO A LA IZQUIERDA";
  }
  if (casiIguales) return "RETROCEDE RECTO";
  return "RETROCEDE CURVANDO";
}

// Pines de direccion que pone direccionMotor() para un valor con signo
int pinIn1(int v) { return v < 0 ? 0 : 1; }
int pinIn2(int v) { return v > 0 ? 0 : 1; }

// ---------- Comandos ----------
// M,izq,der  -> velocidades de las ruedas (A = izquierda, B = derecha)
// S          -> alto total
// K          -> patear (servo)
void procesarLineaPC(char* l, const char* origen) {
  int a, b;
  if (l[0] == 'M' && sscanf(l, "M,%d,%d", &a, &b) == 2) {
    objPCA = escalarPC(a);
    objPCB = escalarPC(b);
    ultimoComandoPC = millis();
    recibioComando = true;
    strncpy(ultimoTexto, l, sizeof(ultimoTexto) - 1);
    ultimoTexto[sizeof(ultimoTexto) - 1] = 0;

    const char* d = describirMovimiento(objPCA, objPCB);
    if (DEBUG && d != ultimaDescripcion) {   // solo cuando cambia el tipo de movimiento
      Serial.printf("[%s] %-14s -> %s  (izq PWM %+d, der PWM %+d)\n",
                    origen, l, d, objPCA, objPCB);
      ultimaDescripcion = d;
    }
  } else if (l[0] == 'S') {
    objPCA = 0;
    objPCB = 0;
    ultimoComandoPC = millis();
    recibioComando = true;
    if (DEBUG) Serial.printf("[%s] S              -> ALTO (paro desde la laptop)\n", origen);
    ultimaDescripcion = describirMovimiento(0, 0);
  } else if (l[0] == 'K') {
    if (DEBUG) {
      if (estadoTiro == TIRO_LIBRE) Serial.printf("[%s] K              -> PATADA (servo a %d grados)\n", origen, POS_GOLPE);
      else                          Serial.printf("[%s] K              -> patada ignorada: el servo aun se esta recargando\n", origen);
    }
    iniciarTiro();
    ultimoComandoPC = millis();
    recibioComando = true;
  } else if (l[0] != 0) {
    // Cualquier otra cosa se ignora y NO renueva el failsafe
    if (DEBUG) Serial.printf("[%s] \"%s\" -> comando no reconocido, se ignora\n", origen, l);
  }
}

// Lee caracteres de una fuente y procesa cada linea completa
void leerFuente(Stream& s, int f) {
  while (s.available()) {
    char c = s.read();
    if (c == '\n') {
      bufFuente[f][nBufFuente[f]] = 0;
      if (desbordeFuente[f]) {
        if (DEBUG) Serial.printf("[%s] linea demasiado larga, se descarta\n", NOMBRE_FUENTE[f]);
      } else {
        procesarLineaPC(bufFuente[f], NOMBRE_FUENTE[f]);
      }
      nBufFuente[f] = 0;
      desbordeFuente[f] = false;
    } else if (c != '\r') {
      if (nBufFuente[f] < (int)sizeof(bufFuente[f]) - 1) bufFuente[f][nBufFuente[f]++] = c;
      else desbordeFuente[f] = true;   // linea demasiado larga: se descarta
    }
  }
}

void leerPC() {
  leerFuente(SerialBT, 0);   // laptop por Bluetooth
  leerFuente(Serial, 1);     // tambien se puede escribir en el Monitor Serie
}

// Resumen completo cada 0.5 s
void imprimirEstado(unsigned long ahora, bool hayComandos) {
  Serial.println("------------------------------------------------------------");
  Serial.printf("Bluetooth : %s\n", clienteBT ? "laptop conectada" : "NADIE conectado");
  if (hayComandos)
    Serial.printf("Comandos  : llegando (ultimo hace %lu ms): %s\n",
                  ahora - ultimoComandoPC, ultimoTexto);
  else
    Serial.println("Comandos  : NO llegan -> FAILSAFE, carro detenido");
  Serial.printf("Se pide   : %s\n", describirMovimiento(objPCA, objPCB));
  Serial.printf("Rueda izq : objetivo %+4d | actual %+4d (%s)\n", objPCA, actualA, sentido(actualA));
  Serial.printf("Rueda der : objetivo %+4d | actual %+4d (%s)\n", objPCB, actualB, sentido(actualB));
  Serial.printf("Pines     : AIN1=%d AIN2=%d PWMA=%3d | BIN1=%d BIN2=%d PWMB=%3d | STBY=1\n",
                pinIn1(salidaA), pinIn2(salidaA), abs(salidaA),
                pinIn1(salidaB), pinIn2(salidaB), abs(salidaB));
}

void iniciarModo() {
  SerialBT.begin(NOMBRE_BT);
  Serial.printf("Modo AUTONOMO. Bluetooth: \"%s\" (empareja y usa el COM saliente)\n", NOMBRE_BT);
  Serial.println("Comandos: M,izq,der (-255..255) | S = alto | K = patada");
  Serial.println("Tambien puedes escribirlos aqui (Monitor Serie con 'Nueva linea').");
  Serial.println("Ojo: el failsafe detiene el carro 0.5 s despues de cada comando.");
  Serial.println("Esperando comandos de la laptop...");
}

void loopAutonomo() {
  unsigned long ahora = millis();
  actualizarTiro(ahora);               // el servo sigue igual
  leerPC();

  // Avisos cuando la laptop se conecta o desconecta por Bluetooth
  bool c = SerialBT.hasClient();
  if (c != clienteBT) {
    clienteBT = c;
    if (DEBUG) Serial.println(c ? ">>> Laptop CONECTADA por Bluetooth"
                                : ">>> Laptop DESCONECTADA del Bluetooth");
  }

  // FAILSAFE: sin comandos recientes, alto total
  bool hayComandos = recibioComando && (ahora - ultimoComandoPC) <= TIMEOUT_PC;
  if (!hayComandos) {
    objPCA = 0;
    objPCB = 0;
  }
  if (hayComandos == enFailsafe) {     // cambio de estado
    enFailsafe = !hayComandos;
    if (DEBUG) {
      if (enFailsafe) Serial.printf(">>> FAILSAFE: %lu ms sin comandos -> ALTO TOTAL\n", TIMEOUT_PC);
      else            Serial.println(">>> Llegan comandos: el carro obedece a la laptop");
    }
    ultimaDescripcion = "";            // volver a describir el siguiente comando
  }
  digitalWrite(pinLED, hayComandos ? HIGH : (ahora / 250) % 2);

  if (ahora - ultimoControl >= PERIODO_CONTROL) {
    ultimoControl = ahora;
    actualA = rampa(actualA, objPCA, PASO_ACEL_PC);
    actualB = rampa(actualB, objPCB, PASO_ACEL_PC);
    escribirMotores(actualA, actualB);

    if (DEBUG && ahora - ultimoDebug >= 500) {
      imprimirEstado(ahora, hayComandos);
      ultimoDebug = ahora;
    }
  }
}

// ============================================================
//  MODO XBOX (Proyecto 1): control manual por BLE
// ============================================================
#else

bool prevLB = false, prevRB = false, prevTiro = false;
float ultX = 0, ultY = 0;
unsigned long ultimoCambio = 0;
unsigned long reportes = 0;

int valorPWM(float v) {
  float a = fabsf(v);
  if (a < 0.03) return 0;
  int pwm = PWM_MINIMO + (int)(a * (NIVELES[nivel] - PWM_MINIMO));
  return v > 0 ? pwm : -pwm;
}

// Mezcla tipo "arcade": Y = avance, X = giro
void calcularObjetivo(float x, float y, int &objA, int &objB) {
  float mag = sqrtf(x * x + y * y);
  if (mag < ZONA_MUERTA) { objA = 0; objB = 0; return; }
  if (mag > 1.0f) { x /= mag; y /= mag; mag = 1.0f; }
  float escala = (mag - ZONA_MUERTA) / (1.0f - ZONA_MUERTA);
  x = x / mag * escala;
  y = y / mag * escala;

  float izq = y + x;  // motor A = izquierdo
  float der = y - x;  // motor B = derecho
  float mx = fmaxf(fabsf(izq), fabsf(der));
  if (mx > 1.0f) { izq /= mx; der /= mx; }

  objA = valorPWM(izq);
  objB = valorPWM(der);
}

void iniciarModo() {
  controller.begin();
  Serial.println("Modo XBOX. Esperando control Xbox...");
  ultimoCambio = millis();
}

void loopXbox() {
  unsigned long ahora = millis();
  actualizarTiro(ahora);

  // ---- Control desconectado: detener todo (R4) ----
  if (!controller.isConnected()) {
    detenerTodo();
    prevLB = prevRB = prevTiro = false;
    ultimoCambio = ahora;
    digitalWrite(pinLED, (ahora / 250) % 2);   // parpadea

    static unsigned long ultimoMensaje = 0;
    if (ahora - ultimoMensaje > 1000) {
      Serial.println("Control no conectado...");
      ultimoMensaje = ahora;
    }
    delay(10);
    return;
  }

  digitalWrite(pinLED, HIGH);                  // fijo = conectado

  XboxControlsState s;
  controller.read(&s);

  // ---- Botones ----
  // RB sube de nivel, LB baja de nivel (R2)
  bool lb = s.leftBumper, rb = s.rightBumper;
  if (rb && !prevRB && nivel < 2) { nivel++; Serial.printf("Nivel %d\n", nivel + 1); }
  if (lb && !prevLB && nivel > 0) { nivel--; Serial.printf("Nivel %d\n", nivel + 1); }
  prevLB = lb;
  prevRB = rb;

  // A o gatillo derecho: tiro
  bool pedirTiro = s.buttonA || (s.rightTrigger > 0.5);
  if (pedirTiro && !prevTiro) iniciarTiro();
  prevTiro = pedirTiro;

  // ---- Conteo de reportes (para el watchdog y el diagnostico) ----
  if (s.leftStickX != ultX || s.leftStickY != ultY) {
    ultX = s.leftStickX;
    ultY = s.leftStickY;
    ultimoCambio = ahora;
    reportes++;
  }

  // ---- Control de motores cada 10 ms ----
  if (ahora - ultimoControl >= PERIODO_CONTROL) {
    ultimoControl = ahora;

    float x = s.leftStickX;
    float y = s.leftStickY;
    if (INVERTIR_Y) y = -y;
    if (INVERTIR_X) x = -x;

    int objA, objB;
    calcularObjetivo(x, y, objA, objB);

    // Boton B = alto de emergencia
    if (s.buttonB) { objA = 0; objB = 0; }

    // Failsafe opcional por falta de cambios en la palanca (R4)
    if (USAR_WATCHDOG && (objA != 0 || objB != 0) && (ahora - ultimoCambio >= TIEMPO_FAILSAFE)) {
      objA = 0;
      objB = 0;
    }

    actualA = rampa(actualA, objA, PASO_ACEL);
    actualB = rampa(actualB, objB, PASO_ACEL);
    escribirMotores(actualA, actualB);

    if (DEBUG && ahora - ultimoDebug >= 250) {
      Serial.printf("X:%6.2f Y:%6.2f | A:%4d B:%4d | nivel:%d | rep/s:%lu\n",
                    x, y, actualA, actualB, nivel + 1, reportes * 4);
      reportes = 0;
      ultimoDebug = ahora;
    }
  }
}

#endif

// ============================================================
void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.println("========================================");
#if MODO_AUTONOMO
  Serial.println("   CARRITO FUTBOL - MODO AUTONOMO (PC)");
#else
  Serial.println("   CARRITO FUTBOL - CONTROL XBOX");
#endif
  Serial.println("========================================");

  // 1) Servo PRIMERO (igual que cuando ya te funcionaba)
  ESP32PWM::allocateTimer(0);
  brazoServo.setPeriodHertz(50);
  brazoServo.attach(pinSERVO, 500, 2400);
  brazoServo.write(POS_REPOSO);
  delay(400);
  brazoServo.detach();

  // 2) Driver
  pinMode(pinAIN1, OUTPUT);
  pinMode(pinAIN2, OUTPUT);
  pinMode(pinBIN1, OUTPUT);
  pinMode(pinBIN2, OUTPUT);
  pinMode(pinSTBY, OUTPUT);
  digitalWrite(pinSTBY, HIGH);
  pinMode(pinLED, OUTPUT);

  // Aviso de reinicio con el LED (para diagnosticar sin cable USB):
  //   parpadeo RAPIDO 3 s  -> el ultimo reinicio fue por BAJO VOLTAJE
  //   3 destellos LENTOS   -> fue por un error del programa o watchdog
  //   nada                 -> encendido normal
  esp_reset_reason_t motivo = esp_reset_reason();
  Serial.printf("Motivo del ultimo reinicio: %d %s\n", motivo,
                motivo == ESP_RST_BROWNOUT ? "(BAJO VOLTAJE)" :
                motivo == ESP_RST_POWERON  ? "(encendido normal)" : "");
  if (motivo == ESP_RST_BROWNOUT) {
    for (int i = 0; i < 30; i++) { digitalWrite(pinLED, i % 2); delay(100); }
  } else if (motivo == ESP_RST_PANIC || motivo == ESP_RST_INT_WDT ||
             motivo == ESP_RST_TASK_WDT || motivo == ESP_RST_WDT) {
    for (int i = 0; i < 6; i++) { digitalWrite(pinLED, i % 2 == 0); delay(500); }
  }
  digitalWrite(pinLED, LOW);

  // 3) PWM de motores
  ledcAttachChannel(pinPWMA, PWM_FREQ, PWM_RES, 4);
  ledcAttachChannel(pinPWMB, PWM_FREQ, PWM_RES, 5);

  detenerTodo();

  // 4) Comunicacion segun el modo (Bluetooth Classic o control Xbox)
  iniciarModo();
}

void loop() {
#if MODO_AUTONOMO
  loopAutonomo();      // laptop: M,izq,der
#else
  loopXbox();          // control Xbox
#endif
}
