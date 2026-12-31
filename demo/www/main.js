// Demo page: runs the emulated ESP32-C5, shows the serial console and keeps the settings.

import { clearSettings, loadSettings, saveSettings } from "./settings-store.js";
import { drawXiao } from "./xiao.js";

const CONSOLE_LINES = 500;

const statusElement = document.getElementById("status");
const consoleElement = document.getElementById("console");
const commandForm = document.getElementById("command-form");
const commandInput = document.getElementById("command");
const commandButtons = document.querySelectorAll("#commands button");
const restartButton = document.getElementById("restart");
const resetButton = document.getElementById("reset");

function showError(text) {
  statusElement.textContent = `The demo stopped: ${text}`;
  statusElement.className = "error";
}

function showOutput(text) {
  consoleElement.textContent = (consoleElement.textContent + text).split("\n").slice(-CONSOLE_LINES).join("\n");
  consoleElement.scrollTop = consoleElement.scrollHeight;
}

async function start() {
  drawXiao(document.getElementById("device"), false); // The firmware does not use the LED
  const response = await fetch("firmware.bin");
  if (!response.ok) throw new Error(`cannot load the firmware (HTTP ${response.status})`);
  const firmware = await response.arrayBuffer();

  const worker = new Worker("emulator-worker.js", { type: "module" });
  worker.onmessage = ({ data }) => {
    if (data.error) showError(data.error);
    else if (data.nvs) saveSettings(data.nvs);
    else {
      statusElement.textContent = "Running";
      showOutput(data.output);
    }
  };
  worker.onerror = (event) => showError(event.message);
  worker.postMessage({ firmware, nvs: loadSettings() }, [firmware]);

  const send = (command) => worker.postMessage({ input: `${command}\r` });
  commandForm.onsubmit = (event) => {
    event.preventDefault();
    send(commandInput.value);
    commandInput.value = "";
  };
  for (const button of commandButtons) button.onclick = () => send(button.textContent);
  restartButton.onclick = () => worker.postMessage({ restart: true });
  resetButton.onclick = () => {
    worker.terminate(); // So that it does not save the settings again
    clearSettings();
    location.reload();
  };
  statusElement.textContent = "Starting...";
}

start().catch((error) => showError(error.message));
