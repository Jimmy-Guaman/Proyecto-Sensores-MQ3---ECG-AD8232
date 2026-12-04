// Configuracion de pines en Proteus
const int POT_RV1_PIN        = A0;  // Potenciometro RV1: simulacion de nivel de alcohol (g/L estimados)
const int MQ3_OUT_PIN        = A1;  // Salida analogica del sensor MQ3
const int ECG_OUTPUT_PIN     = A2;  // Salida analogica OUTPUT del modulo AD8232
const int ECG_LO_PLUS_PIN    = 10;  // Pin LO+ del AD8232
const int ECG_LO_MINUS_PIN   = 11;  // Pin LO- del AD8232

// Umbral de referencia (conductor particular, Art. 385 COIP: desde 0.30 g/L)
// Con RV1 al 50% (ADC ~ 512) -> ~0.30 g/L estimados en escala de 0.00 a 0.60 g/L
const float UMBRAL_GL_PARTICULAR = 0.30;
const int UMBRAL_EBRIO_ADC       = 512; // ~2.50 V (50% de RV1)

unsigned long ultimoEnvio = 0;
const unsigned long INTERVALO_MS = 500;
int pulsoBase = 74;

void setup() {
  Serial.begin(9600);

  pinMode(POT_RV1_PIN, INPUT);
  pinMode(MQ3_OUT_PIN, INPUT);
  pinMode(ECG_OUTPUT_PIN, INPUT);
  pinMode(ECG_LO_PLUS_PIN, INPUT);
  pinMode(ECG_LO_MINUS_PIN, INPUT);

  Serial.println("=============================================================================");
  Serial.println("  SIMULACION PROTEUS: ALCOHOL EN SANGRE (g/L - REF. ART. 385 COIP) + PULSO");
  Serial.println("=============================================================================");
  delay(400);
}

void loop() {
  if (millis() - ultimoEnvio >= INTERVALO_MS) {
    ultimoEnvio = millis();

    // 1. Lectura de RV1 (A0) para probar subidas y bajadas en tiempo real
    int rv1Adc = analogRead(POT_RV1_PIN);
    float rv1Volt = (rv1Adc / 1023.0) * 5.0;
    float rv1Pct = (rv1Adc / 1023.0) * 100.0;

    // Estimacion referencial en gramos por litro de sangre (0.00 a 0.60 g/L)
    float alcoholGL = (rv1Adc / 1023.0) * 0.60;
    bool superaUmbral = (alcoholGL >= UMBRAL_GL_PARTICULAR);
    String estadoAlcohol = superaUmbral ? "EBRIO (>=0.30 g/L)" : "SOBRIO (<0.30 g/L)";

    // 2. Pulso cardiaco: estable en reposo cuando esta SOBRIO, acelerado cuando esta EBRIO
    int bpmActual;
    String estadoPulso;

    if (!superaUmbral) {
      int variacionReposo = ((millis() / 500) % 3) - 1; // -1, 0, +1
      bpmActual = pulsoBase + variacionReposo;
      estadoPulso = "ESTABLE (REPOSO)";
    } else {
      int extraPorNivel = map(rv1Adc, UMBRAL_EBRIO_ADC, 1023, 32, 54);
      int oscilacionPulso = ((millis() / 500) % 5) - 2; // -2 a +2 BPM
      bpmActual = pulsoBase + extraPorNivel + oscilacionPulso;
      estadoPulso = "ACELERADO (TAQUICARDIA)";
    }

    // 3. Lectura de referencia del MQ3 (A1)
    float mq3Volt = (analogRead(MQ3_OUT_PIN) / 1023.0) * 5.0;

    // Salida ordenada en el Virtual Terminal
    Serial.print("RV1: ");
    Serial.print(rv1Pct, 0);
    Serial.print("% (");
    Serial.print(rv1Volt, 2);
    Serial.print("V) | Alc. est: ");
    Serial.print(alcoholGL, 2);
    Serial.print(" g/L | ");
    Serial.print(estadoAlcohol);
    Serial.print(" || Pulso: ");
    Serial.print(bpmActual);
    Serial.print(" BPM (");
    Serial.print(estadoPulso);
    Serial.print(") | MQ3: ");
    Serial.print(mq3Volt, 2);
    Serial.println("V");
  }
}
