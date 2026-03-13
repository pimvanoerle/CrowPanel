/*
 * V3.0 GT911 diagnostic — PCA9557 readback + read probe for GT911
 */
#include <Wire.h>

static void pca_write(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(0x18);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

static uint8_t pca_read(uint8_t reg) {
  Wire.beginTransmission(0x18);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom((uint8_t)0x18, (uint8_t)1);
  return Wire.available() ? Wire.read() : 0xFF;
}

void tryReadGT911(uint8_t addr, const char *label) {
  // Try a 1-byte read from address
  Wire.requestFrom(addr, (uint8_t)1);
  bool got = Wire.available() > 0;
  uint8_t b = got ? Wire.read() : 0xFF;
  Serial.printf("  Read probe 0x%02X [%s]: %s (got=0x%02X)\n",
                addr, label, got ? "ACK" : "NAK", b);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== V3.0 PCA9557 readback + GT911 read-probe ===");

  pinMode(38, OUTPUT);
  digitalWrite(38, LOW);
  Wire.begin(19, 20);
  delay(100);

  // Read initial PCA9557 state
  Serial.printf("PCA9557 initial: Config=0x%02X Output=0x%02X Input=0x%02X\n",
                pca_read(0x03), pca_read(0x01), pca_read(0x00));

  // Assert reset: IO0=LOW(RST), IO1=LOW(INT), IO2-IO7=HIGH
  pca_write(0x03, 0x00);  // all output
  pca_write(0x01, 0xFC);
  delay(10);
  Serial.printf("After 0xFC write: Output=0x%02X (expected 0xFC)\n", pca_read(0x01));

  delay(20);

  // Release RST: IO0=HIGH, IO1=LOW(INT→0x14), IO2-IO7=HIGH
  pca_write(0x01, 0xFD);
  delay(10);
  Serial.printf("After 0xFD write: Output=0x%02X (expected 0xFD)\n", pca_read(0x01));

  delay(300);  // long wait for GT911 to boot

  // Read probe GT911 (not just write probe — some chips only ACK reads)
  Serial.println("Probing GT911 with read (may ACK without write probe):");
  tryReadGT911(0x14, "addr 0x14");
  tryReadGT911(0x5D, "addr 0x5D");

  // Also write probe (standard scan)
  Serial.println("Write probe scan:");
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0 && addr != 0x18) {
      Serial.printf("  Write probe found: 0x%02X\n", addr);
    }
  }

  // Release INT
  pca_write(0x03, 0x02);
  delay(200);
  Serial.println("After INT release — write probe scan:");
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0 && addr != 0x18) {
      Serial.printf("  Found: 0x%02X\n", addr);
    }
  }
  tryReadGT911(0x14, "addr 0x14 post-INT-release");
  tryReadGT911(0x5D, "addr 0x5D post-INT-release");

  Serial.println("=== Done ===");
}

void loop() {}
