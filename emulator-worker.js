// Runs the ESP32-C5 emulator, so that the page stays responsive.
//
// Receives { firmware: ArrayBuffer, nvs: Uint8Array | null } once,
// then { input: string } for serial input or { restart: true } to restart the chip.
// Posts { output: string } for serial output, { nvs: Uint8Array } when the settings change
// and { error: string } when the emulator stops.

import init, { WasmEmulator } from "./emulator/pkg/esp_emu.js";
import { CosimPump } from "./emulator/cosim.js";

// Same partition as in build.sh
const NVS_OFFSET = 0x9000;
const NVS_SIZE = 0x5000;
const NVS_CHECK_INTERVAL_MS = 1000;

let emulator;

const postError = (error) => postMessage({ error: String(error?.message ?? error) });

const readNvs = () => emulator.flash_state().slice(NVS_OFFSET, NVS_OFFSET + NVS_SIZE);

/** Returns a function that posts the settings when they differ from the last time. */
function nvsWatcher() {
  let last = readNvs();
  let nextCheck = 0;
  return () => {
    if (performance.now() < nextCheck) return;
    nextCheck = performance.now() + NVS_CHECK_INTERVAL_MS;
    const nvs = readNvs();
    if (nvs.every((byte, i) => byte === last[i])) return;
    last = nvs;
    postMessage({ nvs });
  };
}

async function run({ firmware, nvs }) {
  await init();
  const flash = new Uint8Array(firmware);
  if (nvs) flash.set(nvs, NVS_OFFSET);

  const machine = new WasmEmulator("esp32c5");
  machine.load_default_rom();
  machine.set_console("usb-jtag"); // The firmware uses the USB port of the board for Serial
  machine.load_firmware(flash);
  emulator = machine;
  new CosimPump(emulator).start((output) => postMessage({ output }), postError, { onBatch: nvsWatcher() });
}

onmessage = ({ data }) => {
  if (data.firmware) run(data).catch(postError);
  else if (data.restart) emulator?.restart();
  else emulator?.uart_input(new TextEncoder().encode(data.input));
};
