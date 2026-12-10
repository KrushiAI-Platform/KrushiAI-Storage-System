const API_URL = window.location.origin;

const cropSelect = document.getElementById("cropSelect");
const selectCropBtn = document.getElementById("selectCropBtn");

const selectedCropText = document.getElementById("selectedCrop");
const tempRange = document.getElementById("tempRange");
const humidityRange = document.getElementById("humidityRange");
const gasRange = document.getElementById("gasRange");
const message = document.getElementById("message");


// =====================================
// TRACK USER SELECTION
// =====================================

let confirmedCrop = null;
let userIsSelecting = false;


// =====================================
// LOAD CROPS
// =====================================

async function loadCrops() {

    try {

        const response = await fetch(
            `${API_URL}/api/crops`,
            {
                cache: "no-store"
            }
        );

        if (!response.ok) {
            throw new Error("Failed to load crops");
        }

        const crops = await response.json();

        console.log("CROPS:", crops);

        cropSelect.innerHTML =
            `<option value="">Select Crop</option>`;

        Object.keys(crops).forEach(key => {

            const option =
                document.createElement("option");

            option.value = key;
            option.textContent = crops[key].name;

            cropSelect.appendChild(option);
        });

        await loadCurrentStatus();

    } catch (error) {

        console.error(
            "LOAD CROPS ERROR:",
            error
        );
    }
}


// =====================================
// LOAD CURRENT CONFIRMED CROP
// =====================================

async function loadCurrentStatus() {

    try {

        const response = await fetch(
            `${API_URL}/api/status`,
            {
                cache: "no-store"
            }
        );

        const data = await response.json();

        console.log(
            "CURRENT BACKEND CROP:",
            data.selectedCrop
        );

        if (
            data.selectedCrop &&
            data.thresholds
        ) {

            confirmedCrop =
                data.selectedCrop;

            cropSelect.value =
                confirmedCrop;

            displayCrop(
                data.thresholds
            );
        }

        updateSensorDisplay(data);

    } catch (error) {

        console.error(
            "INITIAL STATUS ERROR:",
            error
        );
    }
}


// =====================================
// USER CHANGES DROPDOWN
// =====================================

cropSelect.addEventListener(
    "change",
    function () {

        userIsSelecting = true;

        console.log(
            "USER IS SELECTING:",
            cropSelect.value
        );

        // Show that this is a pending selection
        message.textContent =
            "Crop selected. Click 'Select Crop' to confirm.";
    }
);


// =====================================
// SELECT CROP BUTTON
// =====================================

selectCropBtn.addEventListener(
    "click",
    async function () {

        const crop =
            cropSelect.value;

        console.log(
            "CONFIRMING CROP:",
            crop
        );

        if (!crop) {

            message.textContent =
                "Please select a crop.";

            return;
        }

        selectCropBtn.disabled = true;

        try {

            const response =
                await fetch(
                    `${API_URL}/api/select-crop`,
                    {
                        method: "POST",

                        headers: {
                            "Content-Type":
                                "application/json"
                        },

                        body: JSON.stringify({
                            crop: crop
                        })
                    }
                );

            const data =
                await response.json();

            console.log(
                "SELECT CROP RESPONSE:",
                data
            );

            if (!response.ok) {

                throw new Error(
                    data.error ||
                    "Crop selection failed"
                );
            }

            // -----------------------------
            // CONFIRM NEW CROP
            // -----------------------------

            confirmedCrop =
                data.selectedCrop;

            userIsSelecting = false;

            cropSelect.value =
                confirmedCrop;

            displayCrop(
                data.crop
            );

            message.textContent =
                `${data.crop.name} selected successfully.`;

            console.log(
                "CONFIRMED CROP:",
                confirmedCrop
            );

        } catch (error) {

            console.error(
                "SELECT CROP ERROR:",
                error
            );

            message.textContent =
                "Unable to select crop.";

        } finally {

            selectCropBtn.disabled = false;
        }
    }
);


// =====================================
// DISPLAY CROP DATA
// =====================================

function displayCrop(crop) {

    if (!crop) {
        return;
    }

    selectedCropText.textContent =
        crop.name;

    if (crop.temperature) {

        tempRange.textContent =
            `${crop.temperature.min} - ${crop.temperature.max} °C`;
    }

    if (crop.humidity) {

        humidityRange.textContent =
            `${crop.humidity.min} - ${crop.humidity.max} %`;
    }

    if (crop.gas) {

        gasRange.textContent =
            `≤ ${crop.gas.max}`;
    }
}


// =====================================
// SENSOR DATA
// =====================================

function updateSensorDisplay(data) {

    if (!data || !data.sensor) {
        return;
    }

    const temperature =
        document.getElementById("temperature");

    const humidity =
        document.getElementById("humidity");

    const gas =
        document.getElementById("gas");

    const systemStatus =
        document.getElementById("systemStatus");

    if (temperature) {

        temperature.textContent =
            `${data.sensor.temperature} °C`;
    }

    if (humidity) {

        humidity.textContent =
            `${data.sensor.humidity} %`;
    }

    if (gas) {

        gas.textContent =
            data.sensor.gas;
    }

    if (systemStatus) {

        systemStatus.textContent =
            data.status;
    }
}


// =====================================
// LIVE STATUS
// =====================================

async function updateStatus() {

    try {

        const response =
            await fetch(
                `${API_URL}/api/status`,
                {
                    cache: "no-store"
                }
            );

        const data =
            await response.json();

        // ---------------------------------
        // IMPORTANT FIX
        // ---------------------------------
        //
        // Do NOT overwrite the dropdown
        // while the user is choosing another
        // crop.
        //
        // ---------------------------------

        if (!userIsSelecting) {

            if (
                data.selectedCrop &&
                data.thresholds
            ) {

                confirmedCrop =
                    data.selectedCrop;

                cropSelect.value =
                    confirmedCrop;

                displayCrop(
                    data.thresholds
                );
            }
        }

        updateSensorDisplay(data);

    } catch (error) {

        console.error(
            "LIVE STATUS ERROR:",
            error
        );
    }
}


// =====================================
// START
// =====================================

loadCrops();

setInterval(
    updateStatus,
    2000
);