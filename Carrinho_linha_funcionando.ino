// Definição das portas da ponte H L298N
const int ena1 = 6;  // Enable Esquerdo (mais forte)
const int in1 = 8;   // Direção 1 Esquerdo
const int in2 = 7;   // Direção 2 Esquerdo

const int in3 = 10;  // Direção 1 Direito
const int in4 = 9;   // Direção 2 Direito
const int ena2 = 11; // Enable Direito (mais fraco)

// Definição das portas dos sensores infravermelhos
const int sensorDireitaD0 = 2;
const int sensorEsquerdaD0 = 3;

// Velocidades equilibradas
const int velEsq = 90;
const int velDir = 90;

const int velCurvaEsq = 100;
const int velCurvaDir = 100;

void setup() {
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
}

void loop() {
  // Leitura dos sensores (LOW = Branco, HIGH = Preto)
  int leituraEsquerda = digitalRead(sensorEsquerdaD0);
  int leituraDireita  = digitalRead(sensorDireitaD0);

  // 1. Ambos no branco -> Linha está no meio, segue em frente
  if (leituraEsquerda == LOW && leituraDireita == LOW) {
    andarParaFrente();
  }
  // 2. Sensor esquerdo pisou na linha -> Vira para a ESQUERDA para centralizar
  else if (leituraEsquerda == HIGH && leituraDireita == LOW) {
    virarEsquerda();
  }
  // 3. Sensor direito pisou na linha -> Vira para a DIREITA para centralizar
  else if (leituraEsquerda == LOW && leituraDireita == HIGH) {
    virarDireita();
  }
  // 4. Ambos no preto -> Para
  else {
    parar();
  }
}

void andarParaFrente() {
  analogWrite(ena1, velEsq);
  analogWrite(ena2, velDir);

  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void virarEsquerda() {
  // Trava a roda esquerda no chão
  analogWrite(ena1, 255);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, HIGH);

  // Gira a roda direita para frente
  analogWrite(ena2, velCurvaDir);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void virarDireita() { 
  // Gira a roda esquerda para frente
  analogWrite(ena1, velCurvaEsq);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);

  // Trava a roda direita no chão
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