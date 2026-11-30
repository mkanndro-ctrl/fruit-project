#include <ESP32Servo.h>
#include <math.h>

#define USE_SIM 1                       // 1 = fruit model, 0 = real HX711
const int PIN_DT = 4, PIN_SCK = 5, PIN_SERVO = 18;
const int PIN_HARD = 34, PIN_BTN = 15;
const float DMAX = 2.0, DSTEP = 0.05;   // mm
const int NL = 40, NR = 50;
const float DT_REC = 0.02;              // s
const float NOISE_N = 0.02;             // fixed sensor noise (N)
float HX_OFFSET = 0, HX_SCALE = 1000.0; // real sensor calibration

Servo act;
float dL[NL + 1], fL[NL + 1];
float simK, simTau;                     // fruit model parameters
float Kall[20], Rall[20], REFall[20];
int cnt = 0;

long hx711Read() {
  while (digitalRead(PIN_DT)) {}
  long v = 0;
  for (int i = 0; i < 24; i++) {
    digitalWrite(PIN_SCK, 1); delayMicroseconds(1);
    v = (v << 1) | digitalRead(PIN_DT);
    digitalWrite(PIN_SCK, 0); delayMicroseconds(1);
  }
  digitalWrite(PIN_SCK, 1); delayMicroseconds(1); digitalWrite(PIN_SCK, 0);
  if (v & 0x800000) v |= 0xFF000000;
  return v;
}

float noise(float a) { return a * (random(-100, 101) / 100.0); }

float forceLoad(float d) {
#if USE_SIM
  return simK * d + noise(NOISE_N);
#else
  return (hx711Read() - HX_OFFSET) / HX_SCALE;
#endif
}
float forceRecover(float t) {
#if USE_SIM
  return simK * DMAX * exp(-t / simTau) + noise(NOISE_N * 0.5);
#else
  return (hx711Read() - HX_OFFSET) / HX_SCALE;
#endif
}

void moveTo(float d) { act.write((int)(d / DMAX * 60)); }

float slope(const float *x, const float *y, int n) {
  if (n < 2) return 0;
  float sx = 0, sy = 0, sxx = 0, sxy = 0;
  for (int i = 0; i < n; i++) { sx += x[i]; sy += y[i]; sxx += x[i] * x[i]; sxy += x[i] * y[i]; }
  return (n * sxy - sx * sy) / (n * sxx - sx * sx);
}

float pearson(const float *a, const float *b, int n) {
  float ma = 0, mb = 0;
  for (int i = 0; i < n; i++) { ma += a[i]; mb += b[i]; }
  ma /= n; mb /= n;
  float sab = 0, saa = 0, sbb = 0;
  for (int i = 0; i < n; i++) {
    sab += (a[i] - ma) * (b[i] - mb);
    saa += (a[i] - ma) * (a[i] - ma);
    sbb += (b[i] - mb) * (b[i] - mb);
  }
  return sab / sqrt(saa * sbb);
}

void measure(float &stiff, float &rate) {
  for (int i = 0; i <= NL; i++) {                 // loading
    dL[i] = i * DSTEP; moveTo(dL[i]); delay(15);
    fL[i] = forceLoad(dL[i]);
  }
  stiff = slope(dL, fL, NL + 1);
  int m = 0; float lt[NR], lf[NR];                // recovery
  moveTo(0);
  for (int i = 0; i < NR; i++) {
    float t = i * DT_REC, f = forceRecover(t);
    if (f > 0.05) { lt[m] = t; lf[m] = log(f); m++; }
    delay(5);
  }
  rate = -slope(lt, lf, m);                       // ln F = ln F0 - t/tau
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_DT, INPUT); pinMode(PIN_SCK, OUTPUT);
  pinMode(PIN_BTN, INPUT_PULLUP);
  act.attach(PIN_SERVO); moveTo(0);
  randomSeed(7);
  Serial.println("Potentiometer = fruit firmness, button = measure");
}

void loop() {
  static float shown = -10;
  float ref = 10 + analogRead(PIN_HARD) / 4095.0 * 50;        // 10..60 N
  if (fabs(ref - shown) >= 2) {
    Serial.printf("firmness: %.0f N\n", ref);
    shown = ref;
  }

  if (digitalRead(PIN_BTN) == LOW && cnt < 20) {
    simK = ref / 10.0 * (1 + noise(0.05));
    simTau = (0.8 - 0.01 * ref) * (1 + noise(0.05));
    measure(Kall[cnt], Rall[cnt]);
    REFall[cnt] = ref;
    Serial.printf("#%d ref=%.0f N  stiffness=%.2f N/mm  recovery=%.2f 1/s\n",
                  cnt + 1, ref, Kall[cnt], Rall[cnt]);
    cnt++;
    if (cnt >= 3) {
      Serial.printf("r(stiffness, ref) = %.3f\n", pearson(Kall, REFall, cnt));
      Serial.printf("r(recovery, ref) = %.3f\n", pearson(Rall, REFall, cnt));
    }
    delay(400);
  }
  delay(20);
}
