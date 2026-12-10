const express = require("express");
const cors = require("cors");
const path = require("path");
const crops = require("./crops");

const app = express();

const PORT = 3000;


// =====================================================
// MIDDLEWARE
// =====================================================

app.use(cors());

app.use(express.json());

app.use(
    express.static(
        path.join(__dirname, "../public")
    )
);


// =====================================================
// SYSTEM DATA
// =====================================================

let systemData = {

    selectedCrop: null,

    thresholds: null,

    sensor: {
        temperature: 0,
        humidity: 0,
        gas: 0
    },

    status: "NO CROP SELECTED",

    devices: {
        fan: false,
        relay: false,
        greenLed: false,
        redLed: false,
        buzzer: false
    },

    lastUpdate: null
};


// =====================================================
// HOME PAGE
// =====================================================

app.get("/", (req, res) => {

    res.sendFile(
        path.join(
            __dirname,
            "../public/index.html"
        )
    );
});


// =====================================================
// GET ALL CROPS
// =====================================================

app.get("/api/crops", (req, res) => {

    console.log("[API] Sending crop list");

    res.json(crops);
});


// =====================================================
// SELECT CROP
// =====================================================

app.post("/api/select-crop", (req, res) => {

    console.log();
    console.log("========================================");
    console.log(" CROP SELECTION REQUEST");
    console.log("========================================");

    console.log("Received:", req.body);


    const cropName =
        String(req.body.crop || "")
            .trim()
            .toLowerCase();


    if (!cropName) {

        return res.status(400).json({

            success: false,

            error: "Crop is required"

        });
    }


    if (!crops[cropName]) {

        console.log(
            "[ERROR] Crop not found:",
            cropName
        );

        return res.status(404).json({

            success: false,

            error: "Crop not found"

        });
    }


    // -------------------------------------------------
    // SAVE SELECTED CROP
    // -------------------------------------------------

    systemData.selectedCrop =
        cropName;


    systemData.thresholds =
        crops[cropName];


    // -------------------------------------------------
    // RESET STATUS
    // -------------------------------------------------

    systemData.status =
        "WAITING FOR SENSOR";


    console.log(
        "Selected crop:",
        systemData.selectedCrop
    );

    console.log(
        "Thresholds:",
        JSON.stringify(
            systemData.thresholds,
            null,
            2
        )
    );


    // -------------------------------------------------
    // RESPONSE
    // -------------------------------------------------

    res.json({

        success: true,

        selectedCrop:
            systemData.selectedCrop,

        crop:
            systemData.thresholds

    });
});


// =====================================================
// GET CURRENT STATUS
// =====================================================

app.get("/api/status", (req, res) => {

    res.json(systemData);
});


// =====================================================
// ESP32 CONFIGURATION
// =====================================================

app.get("/api/esp32/config", (req, res) => {

    console.log();
    console.log("========================================");
    console.log(" ESP32 CONFIG REQUEST");
    console.log("========================================");

    console.log(
        "Selected crop:",
        systemData.selectedCrop
    );


    // -------------------------------------------------
    // NO CROP SELECTED
    // -------------------------------------------------

    if (
        !systemData.selectedCrop ||
        !systemData.thresholds
    ) {

        console.log(
            "[ESP32] No crop selected"
        );

        return res.json({

            crop: null,

            thresholds: null

        });
    }


    // -------------------------------------------------
    // SEND CONFIGURATION
    // -------------------------------------------------

    const response = {

        crop:
            systemData.selectedCrop,

        thresholds:
            systemData.thresholds

    };


    console.log(
        "[ESP32] Sending:"
    );

    console.log(
        JSON.stringify(
            response,
            null,
            2
        )
    );


    res.json(response);
});


// =====================================================
// RECEIVE SENSOR DATA FROM ESP32
// =====================================================

app.post("/api/sensor", (req, res) => {

    console.log();
    console.log("========== ESP32 SENSOR DATA ==========");


    const temperature =
        Number(req.body.temperature);


    const humidity =
        Number(req.body.humidity);


    const gas =
        Number(req.body.gas);


    // -------------------------------------------------
    // SAVE SENSOR VALUES
    // -------------------------------------------------

    systemData.sensor = {

        temperature:
            Number.isFinite(temperature)
                ? temperature
                : 0,

        humidity:
            Number.isFinite(humidity)
                ? humidity
                : 0,

        gas:
            Number.isFinite(gas)
                ? gas
                : 0

    };


    // -------------------------------------------------
    // SAVE DEVICE STATES
    // -------------------------------------------------

    systemData.status =
        req.body.status ||
        "UNKNOWN";


    systemData.devices = {

        fan:
            Boolean(req.body.fan),

        relay:
            Boolean(req.body.relay),

        greenLed:
            Boolean(req.body.greenLed),

        redLed:
            Boolean(req.body.redLed),

        buzzer:
            Boolean(req.body.buzzer)

    };


    systemData.lastUpdate =
        new Date().toISOString();


    console.log(
        "Temperature:",
        systemData.sensor.temperature
    );

    console.log(
        "Humidity:",
        systemData.sensor.humidity
    );

    console.log(
        "Gas:",
        systemData.sensor.gas
    );

    console.log(
        "Status:",
        systemData.status
    );

    console.log(
        "======================================"
    );


    res.json({

        success: true

    });
});


// =====================================================
// SERVER
// =====================================================

app.listen(
    PORT,
    "0.0.0.0",
    () => {

        console.log();
        console.log("========================================");
        console.log(" KRUSHIAI STORAGE MONITORING");
        console.log("========================================");

        console.log(
            `Server running on port ${PORT}`
        );

        console.log(
            `Local: http://localhost:${PORT}`
        );

        console.log(
            `ESP32 endpoint: /api/esp32/config`
        );

        console.log(
            `Sensor endpoint: /api/sensor`
        );

        console.log("========================================");
        console.log();
    }
);