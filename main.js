// IP Address of ESP32 (Ensure CORS is enabled on ESP32)
const base = "http://192.168.1.200";

// Local State Tracking
let ledStates = new Array(16).fill(false);


// ================= Shift Register =================
const shiftGrid = document.getElementById("shiftGrid");

// Initialize Buttons
function initGrid() {
    shiftGrid.innerHTML = "";
    for (let i = 0; i < 16; i++) {
        const btn = document.createElement("button");
        btn.innerText = i;
        btn.className = "led-btn inactive";
        btn.id = `led-${i}`;
        btn.onclick = () => toggleLed(i);
        shiftGrid.appendChild(btn);
    }
}

function toggleLed(id) {
    const btn = document.getElementById(`led-${id}`);
    const isTurningOn = !ledStates[id]; // Toggle logic
    const endpoint = isTurningOn ? "/on" : "/off";

    // Optimistic UI Update (Change color immediately)
    btn.classList.toggle("active", isTurningOn);
    btn.classList.toggle("inactive", !isTurningOn);

    fetch(`${base}${endpoint}?id=${id}`)
        .then(res => res.json())
        .then(data => {
            if (data.success) {
                ledStates[id] = isTurningOn;
            } else {
                // Revert if error
                btn.classList.toggle("active", !isTurningOn);
                btn.classList.toggle("inactive", isTurningOn);
            }
        })
        .catch(() => {
            // Revert on network error
            btn.classList.toggle("active", !isTurningOn);
            btn.classList.toggle("inactive", isTurningOn);
        });
}

function setAll(state) {
    const endpoint = state ? "/allOn" : "/allOff";
    fetch(base + endpoint)
        .then(res => res.json())
        .then(data => {
            if (data.success) {
                ledStates.fill(state);
                updateGridVisuals();
            }
        });
}

function rgb(state) {
    const endpoint = "/RGB?id=" + state;
    fetch(base + endpoint)
        .then(res => res.json())
        .then(data => {
            if (data.success) {
                // Optionally update UI or show status
            }
        });
}
function stopRgb() {
    const endpoint = "/stop";
    fetch(base + endpoint)
        .then(res => res.json())
        .then(data => {
            if (data.success) {
                // Optionally update UI or show status
            }
        });
}

function updateGridVisuals() {
    ledStates.forEach((isOn, i) => {
        const btn = document.getElementById(`led-${i}`);
        if (isOn) {
            btn.className = "led-btn active";
        } else {
            btn.className = "led-btn inactive";
        }
    });
}

// Run on load
initGrid();
