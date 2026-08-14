// =====================================
// CANVAS
// =====================================

const canvas =
  document.getElementById(
    "thermalCanvas"
  );

const ctx =
  canvas.getContext("2d");

// =====================================
// ORIGINAL AMG8833 GRID
// =====================================

const ORIGINAL_SIZE = 8;

// =====================================
// INTERPOLATED GRID
// 8x8 -> 32x32
// =====================================

const INTERPOLATED_SIZE = 32;

// =====================================
// DISPLAY PIXEL SIZE
// =====================================

const CELL_SIZE = 15;

// =====================================
// CANVAS SIZE
// =====================================

canvas.width =
  INTERPOLATED_SIZE * CELL_SIZE;

canvas.height =
  INTERPOLATED_SIZE * CELL_SIZE;

// =====================================
// ADVANCED THERMAL COLOR MAP
// HUMAN-LIKE THERMAL EFFECT
// =====================================

function getColor(
  temp,
  minTemp,
  maxTemp
) {

  // =================================
  // NORMALIZE TEMPERATURE
  // =================================

  let ratio =

    (temp - minTemp) /

    (maxTemp - minTemp);

  // LIMIT BETWEEN 0-1

  ratio = Math.max(
    0,
    Math.min(1, ratio)
  );

  // =================================
  // THERMAL GRADIENT COLORS
  // =================================

  let r = 0;
  let g = 0;
  let b = 0;

  // =================================
  // BLACK -> BLUE
  // =================================

  if(ratio < 0.15) {

    r = 0;

    g = 0;

    b =
      80 + ratio * 900;
  }

  // =================================
  // BLUE -> CYAN
  // =================================

  else if(ratio < 0.30) {

    r = 0;

    g =
      (ratio - 0.15) * 1700;

    b = 255;
  }

  // =================================
  // CYAN -> GREEN
  // =================================

  else if(ratio < 0.45) {

    r = 0;

    g = 255;

    b =
      255 -
      (ratio - 0.30) * 1700;
  }

  // =================================
  // GREEN -> YELLOW
  // =================================

  else if(ratio < 0.60) {

    r =
      (ratio - 0.45) * 1700;

    g = 255;

    b = 0;
  }

  // =================================
  // YELLOW -> ORANGE
  // =================================

  else if(ratio < 0.75) {

    r = 255;

    g =
      255 -
      (ratio - 0.60) * 1000;

    b = 0;
  }

  // =================================
  // ORANGE -> RED
  // =================================

  else if(ratio < 0.90) {

    r = 255;

    g =
      120 -
      (ratio - 0.75) * 800;

    b = 0;
  }

  // =================================
  // RED -> WHITE HOT
  // =================================

  else {

    r = 255;

    g = 255;

    b =
      (ratio - 0.90) * 2550;
  }

  return `rgb(${r},${g},${b})`;
}

// =====================================
// BILINEAR INTERPOLATION
// 8x8 -> 32x32
// =====================================

function interpolateGrid(data) {

  let result = [];

  for(
    let y = 0;
    y < INTERPOLATED_SIZE;
    y++
  ) {

    for(
      let x = 0;
      x < INTERPOLATED_SIZE;
      x++
    ) {

      // =================================
      // SCALE TO 8x8 GRID
      // =================================

      let gx =
        (x / (INTERPOLATED_SIZE - 1))
        * (ORIGINAL_SIZE - 1);

      let gy =
        (y / (INTERPOLATED_SIZE - 1))
        * (ORIGINAL_SIZE - 1);

      // =================================
      // NEIGHBOR PIXELS
      // =================================

      let x0 = Math.floor(gx);

      let y0 = Math.floor(gy);

      let x1 = Math.min(
        x0 + 1,
        ORIGINAL_SIZE - 1
      );

      let y1 = Math.min(
        y0 + 1,
        ORIGINAL_SIZE - 1
      );

      // =================================
      // FRACTIONAL POSITION
      // =================================

      let dx = gx - x0;

      let dy = gy - y0;

      // =================================
      // ORIGINAL PIXELS
      // =================================

      let q11 =
        data[y0 * ORIGINAL_SIZE + x0];

      let q21 =
        data[y0 * ORIGINAL_SIZE + x1];

      let q12 =
        data[y1 * ORIGINAL_SIZE + x0];

      let q22 =
        data[y1 * ORIGINAL_SIZE + x1];

      // =================================
      // BILINEAR INTERPOLATION
      // =================================

      let interpolatedValue =

        q11 * (1 - dx) * (1 - dy) +

        q21 * dx * (1 - dy) +

        q12 * (1 - dx) * dy +

        q22 * dx * dy;

      result.push(
        interpolatedValue
      );
    }
  }

  return result;
}

// =====================================
// DRAW THERMAL IMAGE
// =====================================

function drawThermal(data) {

  // =================================
  // FIND MIN/MAX TEMP
  // =================================

  let minTemp =
    Math.min(...data);

  let maxTemp =
    Math.max(...data);

  // =================================
  // CLEAR PREVIOUS FRAME
  // =================================

  ctx.clearRect(
    0,
    0,
    canvas.width,
    canvas.height
  );

  // =================================
  // DRAW INTERPOLATED IMAGE
  // =================================

  for(
    let y = 0;
    y < INTERPOLATED_SIZE;
    y++
  ) {

    for(
      let x = 0;
      x < INTERPOLATED_SIZE;
      x++
    ) {

      let index =
        y * INTERPOLATED_SIZE + x;

      let temp =
        data[index];

      // =================================
      // ADVANCED COLOR
      // =================================

      ctx.fillStyle =
        getColor(
          temp,
          minTemp,
          maxTemp
        );

      // =================================
      // DRAW PIXEL
      // =================================

      ctx.fillRect(
        x * CELL_SIZE,
        y * CELL_SIZE,
        CELL_SIZE,
        CELL_SIZE
      );
    }
  }
}

// =====================================
// FETCH COMPLETE SENSOR DATA
// =====================================

async function fetchAllData() {

  try {

    // =================================
    // UPDATE THIS IP IF ESP CHANGES
    // =================================

    const response =
      await fetch(
        "http://10.102.7.41/all"
      );

    const data =
      await response.json();

    // =================================
    // INTERPOLATE 8x8 -> 32x32
    // =================================

    const interpolatedData =
      interpolateGrid(
        data.pixels
      );

    // =================================
    // DRAW THERMAL IMAGE
    // =================================

    drawThermal(
      interpolatedData
    );

    // =================================
    // ENVIRONMENT VALUES
    // =================================

    document.getElementById(
      "temp"
    ).innerHTML =
      data.temperature + " °C";

    document.getElementById(
      "hum"
    ).innerHTML =
      data.humidity + " %";

    document.getElementById(
      "pres"
    ).innerHTML =
      data.pressure + " hPa";

    document.getElementById(
      "gas"
    ).innerHTML =
      data.gas + " KΩ";

    // =================================
    // DETECTION VALUES
    // =================================

    document.getElementById(
      "blob"
    ).innerHTML =
      data.blob;

    document.getElementById(
      "maxTemp"
    ).innerHTML =
      data.maxTemp + " °C";

    document.getElementById(
      "human"
    ).innerHTML =
      data.human;

    document.getElementById(
      "air"
    ).innerHTML =
      data.air;

    document.getElementById(
      "mode"
    ).innerHTML =
      data.mode;
  }

  catch(error) {

    console.log(
      "Fetch Error:",
      error
    );
  }
}

// =====================================
// AUTO REFRESH
// =====================================

setInterval(
  fetchAllData,
  300
);

// =====================================
// INITIAL START
// =====================================

fetchAllData();