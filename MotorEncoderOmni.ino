const byte Encoder_C1 = 2; //canal 1 - conta os pulsos
const byte Encoder_C2 = 4; //canal 2 - diz a direção

volatile long pulsos = 0; //contador de pulsos - volatile para dizer que a variável pode mudar inesperadamente

//pinos PWM
#define ENA 6 
#define IN1 7
#define IN2 8

const float pulsosPorVolta = 313; //PPR do encoder considerando a redução

unsigned long tempoAnterior = 0;
const int intervalo = 100;

float rpm = 0;
float pwm = 0;

int sentidoAtual = 1;
int sentidoDesejado = 1;

void setup()
{
  Serial.begin(57600);

  pinMode(A0, INPUT);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(Encoder_C1, INPUT_PULLUP);
  pinMode(Encoder_C2, INPUT_PULLUP);

  //sempre que o pino 2 subir de LOW para HIGH, executa encoderISR() imediatamente
  attachInterrupt(digitalPinToInterrupt(Encoder_C1), encoderISR, RISING);
}

void loop()
{
  //Aqui é do potenciômetro

  int valor = analogRead(A0);
  
  //converte a leitura analógica para os valores de PWM
  int comando = map(valor, 0, 1023, -255, 255);

  //faz a lógica do sentido de rotação a partir do potenciômetro
  if (comando >= 0)
  {
  sentidoDesejado = 1;
  }
    else
    {
    sentidoDesejado = -1;
    }

  int pwmAlvo = abs(comando); //intensidade de rotação (converte pra módulo o sinal de PWM)

  // =========================
  // ETAPA 1: SE VAI MUDAR DIREÇÃO → ZERA PWM PRIMEIRO
  // =========================
  if (sentidoDesejado != sentidoAtual)
  {
    pwm = 0; //faz com que pare totalmente
  }

  // só muda direção quando PWM já está zerado
  if (pwm < 5 && sentidoDesejado != sentidoAtual)
  {
    sentidoAtual = sentidoDesejado;

    if (sentidoAtual == 1)
    {
      digitalWrite(IN1, HIGH);
      digitalWrite(IN2, LOW);
    }
    else
    {
      digitalWrite(IN1, LOW);
      digitalWrite(IN2, HIGH);
    }
  }

  // =========================
  // RAMP DE VELOCIDADE
  // =========================
  pwm = pwm + (pwmAlvo - pwm) * 0.15;

  if (pwm > 255) pwm = 255;
  if (pwm < 0) pwm = 0;

  analogWrite(ENA, pwm);

  
  unsigned long agora = millis(); //guarda quanto tempo o programa ta rodando

  if (agora - tempoAnterior >= intervalo)
  {
    tempoAnterior = agora;

    noInterrupts(); //pausa as interrupções para medida segura
    long cont = pulsos;
    pulsos = 0; //zera para a próxima medição
    interrupts(); // permite as interrupções novamente

    rpm = (cont * 60000.0) / (pulsosPorVolta * intervalo); //Aqui ele calcula a rotação do motor


    //aparece no monitor serial os RPM
    Serial.print("PWM: ");
    Serial.print(pwm);

    Serial.print(" | RPM: ");
    Serial.println(rpm);
  }
}

//Contador de pulsos
void encoderISR()
{
  if (digitalRead(Encoder_C2) == HIGH)
    pulsos++;
  else
    pulsos--;
}