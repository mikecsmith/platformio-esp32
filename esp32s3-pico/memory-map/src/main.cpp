#include <Arduino.h>

const char *flash_data_string = "DROM_CHECK_STRING";
void dummy_function() { asm("nop"); }

struct BoardDiagnostics {
  const char *chipModel;
  uint8_t chipRevision;
  uint32_t cpuFreqMhz;

  uint32_t flashSizeBytes;
  uint32_t psramSizeBytes;
  uint32_t freeHeapBytes;
  uint32_t freePsramBytes;

  uintptr_t addrIROM;  // Instruction ROM (Code)
  uintptr_t addrDROM;  // Data ROM (Consts)
  uintptr_t addrPSRAM; // External RAM

  bool psramTestPassed;
};

BoardDiagnostics boardStats;

void collectDiagnostics(BoardDiagnostics &stats) {
  stats.chipModel = ESP.getChipModel();
  stats.chipRevision = ESP.getChipRevision();
  stats.cpuFreqMhz = ESP.getCpuFreqMHz();

  stats.flashSizeBytes = ESP.getFlashChipSize();
  stats.psramSizeBytes = ESP.getPsramSize();
  stats.freeHeapBytes = ESP.getFreeHeap();
  stats.freePsramBytes = ESP.getFreePsram();

  stats.addrIROM = (uintptr_t)&dummy_function;
  stats.addrDROM = (uintptr_t)flash_data_string;

  void *ptr = ps_malloc(1024);
  if (ptr) {
    stats.addrPSRAM = (uintptr_t)ptr;
    stats.psramTestPassed = true;
    free(ptr); // Don't leak memory during a test
  } else {
    stats.addrPSRAM = 0;
    stats.psramTestPassed = false;
  }
}

void printDiagnostics(Stream &out, const BoardDiagnostics &stats) {
  out.println("\n==========================================");
  out.println("      ESP32-S3 SYSTEM DIAGNOSTICS");
  out.println("==========================================");

  out.printf("[CHIP] Model:    ESP32-%s (Rev %d)\n", stats.chipModel,
             stats.chipRevision);
  out.printf("[CHIP] Speed:    %u MHz\n", stats.cpuFreqMhz);
  out.println("------------------------------------------");

  float flashMB = stats.flashSizeBytes / (1024.0 * 1024.0);
  out.printf("[FLASH] Size:    %.1f MB (%u Bytes)\n", flashMB,
             stats.flashSizeBytes);

  if (stats.flashSizeBytes < 16000000) {
    out.println(
        "  >>> WARNING: < 16MB Flash detected! Check partition scheme.");
  } else {
    out.println("  >>> OK: 16MB Flash detected.");
  }

  float psramMB = stats.psramSizeBytes / (1024.0 * 1024.0);
  out.printf("[PSRAM] Size:    %.1f MB (%u Bytes)\n", psramMB,
             stats.psramSizeBytes);
  out.printf("[PSRAM] Free:    %u Bytes\n", stats.freePsramBytes);

  if (stats.psramSizeBytes == 0) {
    out.println("  >>> CRITICAL: No PSRAM detected! Check build flags.");
  } else if (stats.psramTestPassed) {
    out.println("  >>> OK: PSRAM Allocation Test Passed.");
  } else {
    out.println("  >>> ERROR: PSRAM detected but Allocation Failed!");
  }
  out.println("------------------------------------------");

  out.println("[MEMORY MAP - VIRTUAL ADDRESSES]");
  out.printf("  0x%08X  [IROM]  Flash Instructions (Code)\n", stats.addrIROM);
  out.printf("  0x%08X  [DROM]  Flash Data (Consts)\n", stats.addrDROM);

  if (stats.psramTestPassed) {
    out.printf("  0x%08X  [PSRAM] External RAM Heap\n", stats.addrPSRAM);
  } else {
    out.println("  UNKNOWN     [PSRAM] Not Addressable");
  }

  if (stats.addrPSRAM >= 0x3C000000 && stats.addrPSRAM < 0x3D000000) {
    out.println("\n  >>> WARNING: PSRAM is overlapping DROM range (0x3C...)!");
  } else if (stats.addrPSRAM >= 0x3D000000) {
    out.println("\n  >>> OK: PSRAM is in the correct high window (0x3D...).");
  }

  out.println("==========================================\n");
}

void setup() {
  Serial.begin(115200);

  long timeout = millis() + 2000;
  while (!Serial && millis() < timeout)
    ;

  collectDiagnostics(boardStats);

  printDiagnostics(Serial, boardStats);
}

void loop() { delay(1000); }
