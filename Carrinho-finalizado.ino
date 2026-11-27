#include <SoftwareSerial.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET     -1 
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

SoftwareSerial BTSerial(12, 13); // RX, TX

// ==========================================
// DEFINIÇÃO DAS PORTAS (DO SEU CÓDIGO FUNCIONAL)
// ==========================================
const uint8_t ena1 = 6;  // Enable Esquerdo (mais forte)
const uint8_t in1 = 8;   // Direção 1 Esquerdo
const uint8_t in2 = 7;   // Direção 2 Esquerdo

const uint8_t in3 = 10;  // Direção 1 Direito
const uint8_t in4 = 9;   // Direção 2 Direito
const uint8_t ena2 = 11; // Enable Direito (mais fraco)

// Sensores infravermelhos
const uint8_t sensorDireitaD0 = 2;
const uint8_t sensorEsquerdaD0 = 3;

// ==========================================
// VELOCIDADES DO SEGUE-LINHA (INTOCADAS)
// ==========================================
const uint8_t velEsq = 90;
const uint8_t velDir = 90;

const uint8_t velCurvaEsq = 100;
const uint8_t velCurvaDir = 100;

// ==========================================
// VARIÁVEIS DE CONTROLE (MODOS + COMBO POWER-UP)
// ==========================================
bool modoSegueLinha = false; // Começa parado no Modo Bluetooth
bool oledAtivo = false;

int8_t time = 0; 
bool pressed_power = false, cooldown_power = false, power = false;
unsigned long tempoAnterior = 0;
unsigned long tempoInicioPower = 0;
unsigned long tempoAnteriorOLED = 0;

char direcaoAtual = 'S'; // Guarda a direção atual (S = Stop)

void setup() {
  Serial.begin(9600);
  
  pinMode(ena1, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  pinMode(ena2, OUTPUT);
  
  pinMode(sensorEsquerdaD0, INPUT);
  pinMode(sensorDireitaD0, INPUT);

  parar();
  delay(500);
  
  if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    oledAtivo = true;
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println(F("Sistema Pronto"));
    display.display();
  } else {
    Serial.println(F("Falha ao encontrar o display SSD1306"));
  }

  BTSerial.begin(9600);
  Serial.println(F("Pronto para Bluetooth..."));
}

void loop() {
  // 1. Leitura constante do Bluetooth (sem descartar '0')
  while (BTSerial.available() > 0) {
    char data = BTSerial.read();
    Serial.print(F("Recebido: "));
    Serial.println(data);

    // Botão do App ('M' ou '2') alterna entre Segue-Linha e Bluetooth
    if (data == 'T' || data == '2') {
      modoSegueLinha = !modoSegueLinha;
      direcaoAtual = 'S';
      power = false; // Cancela combo se trocar de modo por segurança
      parar();
    }
    // Comandos exclusivos do Modo Bluetooth
    else if (!modoSegueLinha) {
      if (data == 'C') {
        if (!power && !cooldown_power) {
          pressed_power = true;
        } else {
          Serial.println(F("Ignorado: em uso/recarga."));
        }
      } 
      else if (data == 'F' || data == 'B' || data == 'L' || data == 'R') {
        direcaoAtual = data;
      }
      else if (data == '0' || data == 'S') {
        direcaoAtual = 'S';
      }
    }
  }

  // 2. Executa o modo ativo
  if (modoSegueLinha) {
    executarSegueLinha();
  } else {
    executarModoBluetooth();
  }

  // 3. Atualização do Display OLED (a cada 200ms para não travar os sensores)
  if (oledAtivo && (millis() - tempoAnteriorOLED >= 200)) {
    tempoAnteriorOLED = millis();
    atualizarDisplay();
  }
}

// ==========================================
// LÓGICA DO MODO SEGUE-LINHA (EXATA DO SEU CÓDIGO)
// ==========================================
void executarSegueLinha() {
  int leituraEsquerda = digitalRead(sensorEsquerdaD0);
  int leituraDireita  = digitalRead(sensorDireitaD0);

  if (leituraEsquerda == LOW && leituraDireita == LOW) {
    andarParaFrente();
  }
  else if (leituraEsquerda == HIGH && leituraDireita == LOW) {
    virarEsquerda();
  }
  else if (leituraEsquerda == LOW && leituraDireita == HIGH) {
    virarDireita();
  }
  else {
    andarParaFrenteDevagar();
  }
}

// ==========================================
// LÓGICA DO MODO BLUETOOTH + COMBO POWER-UP
// ==========================================
void executarModoBluetooth() {
  unsigned long agora = millis();

  // Inicia o Power-Up (10 segundos ativos)
  if (pressed_power && !cooldown_power && !power) {
    power = true;
    time = 10;
    cooldown_power = false;
    pressed_power = false;    
    tempoAnterior = agora;
    tempoInicioPower = agora;
  }

  // Contagem regressiva do Power-Up (10s -> entra em recarga de 20s)
  if (power) {
    if (agora - tempoAnterior >= 1000) {
      time--;
      tempoAnterior = agora;
    }
    if (time <= 0) {
      power = false;
      cooldown_power = true;
      time = 20; // Tempo de recarga de 20 segundos
      direcaoAtual = 'S';
      btParar();
    }
  }
  // Contagem regressiva da Recarga (20s)
  else if (cooldown_power) {
    if (agora - tempoAnterior >= 1000) {
      time--;
      tempoAnterior = agora;
    }
    if (time <= 0) {
      power = false;
      cooldown_power = false;
      time = 0;
    }
  }

  // Execução dos movimentos:
  if (power) {
    // Ciclo de 2500ms (2,5s) repetido durante os 10s:
    // 0 a 1200ms -> Estocada Vibratória
    // 1200 a 2500ms -> Giro Espada
    unsigned long faseCiclo = (agora - tempoInicioPower) % 2500;

    if (faseCiclo < 1200) {
      // Estocada Vibratória: 80ms empurrando a 255 + 80ms de freio ativo
      if ((faseCiclo / 80) % 2 == 0) {
        btFrente(255);
      } else {
        parar(); // Freio eletromagnético seco para dar o tranco da estocada
      }
    } else {
      // Giro Espada: gira no próprio eixo em potência máxima
      btDireita(255);
    }
  } 
  else {
    // Controle manual normal (inclusive durante os 20s de recarga)
    uint8_t velocidade = 150;
    if (direcaoAtual == 'F') btFrente(velocidade);
    else if (direcaoAtual == 'B') btTras(velocidade);
    else if (direcaoAtual == 'L') btEsquerda(velocidade);
    else if (direcaoAtual == 'R') btDireita(velocidade);
    else btParar();
  }
}

// ==========================================
// ATUALIZAÇÃO DO DISPLAY OLED
// ==========================================
void atualizarDisplay() {
  display.clearDisplay();
  display.setCursor(0, 0);

  if (modoSegueLinha) {
    display.print(F("MODO: SEGUE-LINHA"));

    display.setCursor(0, 20);
    display.print(F("Esq: "));
    display.print(digitalRead(sensorEsquerdaD0) ? F("PRETO") : F("BRANCO"));

    display.setCursor(0, 40);
    display.print(F("Dir: "));
    display.print(digitalRead(sensorDireitaD0) ? F("PRETO") : F("BRANCO"));
  } 
  else {
    if (power) {
      unsigned long faseCiclo = (millis() - tempoInicioPower) % 2500;
      if (faseCiclo < 1200) display.print(F("ATK: ESTOCADA!"));
      else display.print(F("ATK: GIRO ESPADA!"));
    } 
    else if (cooldown_power) {
      display.print(F("RECARREGANDO..."));
    } 
    else {
      display.print(F("MODO: BLUETOOTH"));
    }

    display.setCursor(0, 20); 
    if (power) display.print(F("Restante: "));
    else if (cooldown_power) display.print(F("Recarga: "));
    else display.print(F("Power: PRONTO "));
    
    if (power || cooldown_power) {
      display.print(time);
      display.println(F("s"));
    }
    
    display.setCursor(0, 40); 
    display.print(F("Direcao: "));
    display.println(power ? 'A' : direcaoAtual); // 'A' = Ataque Automático
  }

  display.display();
}

// ==========================================
// FUNÇÕES DE MOVIMENTO DO SEGUE-LINHA (INTOCADAS)
// ==========================================
void andarParaFrente() {
  analogWrite(ena1, velEsq);
  analogWrite(ena2, velDir);

  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void andarParaFrenteDevagar() {
  analogWrite(ena1, velEsq - 5);
  analogWrite(ena2, velDir - 5);

  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void virarEsquerda() {
  analogWrite(ena1, 255);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, HIGH);

  analogWrite(ena2, velCurvaDir);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void virarDireita() { 
  analogWrite(ena1, velCurvaEsq);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);

  analogWrite(ena2, 255);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, HIGH);
}

void parar() {
  analogWrite(ena1, 255);
  analogWrite(ena2, 255);

  digitalWrite(in1, HIGH);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, HIGH);
}

// ==========================================
// FUNÇÕES DE MOVIMENTO DO MODO BLUETOOTH
// ==========================================
void btFrente(uint8_t velocidade) {
  analogWrite(ena1, velocidade);
  analogWrite(ena2, velocidade);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void btTras(uint8_t velocidade) {
  analogWrite(ena1, velocidade);
  analogWrite(ena2, velocidade);
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
}

void btEsquerda(uint8_t velocidade) {
  analogWrite(ena1, velocidade);
  analogWrite(ena2, velocidade);
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void btDireita(uint8_t velocidade) {
  analogWrite(ena1, velocidade);
  analogWrite(ena2, velocidade);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
}

void btParar() {
  analogWrite(ena1, 0);
  analogWrite(ena2, 0);
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
}